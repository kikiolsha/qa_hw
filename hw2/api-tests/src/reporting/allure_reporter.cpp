#include "reporting/allure_reporter.hpp"

#include <format>
#include <fstream>
#include <iostream>
#include <random>

namespace pizza::testing::reporting {
namespace {
std::int64_t NowMs() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

std::string UniqueId() {
  static thread_local std::mt19937_64 generator{std::random_device{}()};
  return std::format("{:016x}{:016x}", generator(), generator());
}
}  // namespace

thread_local AllureReporter *AllureReporter::active_ = nullptr;

AllureReporter::AllureReporter(TestConfig config) : config_(std::move(config)) {
  std::filesystem::create_directories(config_.results_directory_);
  std::ofstream environment{config_.results_directory_ / "environment.properties"};
  environment.exceptions(std::ios::badbit | std::ios::failbit);
  environment << "API_BASE_URL=" << config_.base_url_ << "\nC++=23\nHTTP=libcurl\n";
}

void AllureReporter::WriteJson(const std::filesystem::path &path, const Json &value) {
  std::ofstream output{path};
  output.exceptions(std::ios::badbit | std::ios::failbit);
  output << value.dump(2) << '\n';
}

void AllureReporter::ReportError(std::string_view message) {
  failed_ = true;
  std::cerr << "Allure reporting error: " << message << '\n';
}

void AllureReporter::OnTestStart(const ::testing::TestInfo &info) {
  try {
    active_ = this;
    transport_failed_ = false;
    const auto full_name = std::format("{}.{}", info.test_suite_name(), info.name());
    current_ = Json{{"uuid", UniqueId()},
                    {"name", info.name()},
                    {"fullName", full_name},
                    {"historyId", full_name},
                    {"testCaseId", full_name},
                    {"start", NowMs()},
                    {"stage", "running"},
                    {"steps", Json::array()},
                    {"labels", Json::array({{{"name", "suite"}, {"value", info.test_suite_name()}},
                                            {{"name", "framework"}, {"value", "GoogleTest"}},
                                            {{"name", "language"}, {"value", "C++23"}}})}};
    if (info.value_param()) {
      current_["parameters"] = Json::array({{{"name", "case"}, {"value", info.value_param()}}});
    }
  } catch (const std::exception &error) {
    ReportError(error.what());
  }
}

void AllureReporter::OnTestPartResult(const ::testing::TestPartResult &result) {
  if (!result.failed())
    return;
  try {
    const auto trace = std::format("{}:{}\n{}", result.file_name() ? result.file_name() : "unknown",
                                   result.line_number(), result.message());
    auto &details = current_["statusDetails"];
    if (details.is_null())
      details = Json{{"message", ""}, {"trace", ""}};
    details["message"] = details.at("message").get<std::string>() + result.summary() + "\n";
    details["trace"] = details.at("trace").get<std::string>() + trace + "\n";
  } catch (const std::exception &error) {
    ReportError(error.what());
  }
}

void AllureReporter::OnTestEnd(const ::testing::TestInfo &info) {
  try {
    const auto &result = *info.result();
    current_["status"] = result.Skipped()    ? "skipped"
                         : result.Passed()   ? "passed"
                         : transport_failed_ ? "broken"
                                             : "failed";
    current_["stage"] = "finished";
    current_["stop"] = NowMs();
    for (int index = 0; index < result.test_property_count(); ++index) {
      const auto &property = result.GetTestProperty(index);
      current_["labels"].push_back({{"name", property.key()}, {"value", property.value()}});
      if (std::string_view{property.key()} == "knownBug")
        current_["statusDetails"]["known"] = true;
    }
    WriteJson(config_.results_directory_ /
                  (current_.at("uuid").get<std::string>() + "-result.json"),
              current_);
  } catch (const std::exception &error) {
    ReportError(error.what());
  }
  active_ = nullptr;
}

void AllureReporter::RecordExchange(const HttpRequest &request, const HttpResult &response) {
  if (!active_)
    return;
  try {
    active_->AddExchange(request, response);
  } catch (const std::exception &error) {
    active_->ReportError(error.what());
  }
}

void AllureReporter::AddExchange(const HttpRequest &request, const HttpResult &response) {
  const auto attachment_name = UniqueId() + "-attachment.json";
  Json exchange{{"request",
                 {{"method", MethodName(request.method_)},
                  {"url", config_.base_url_ + request.path_},
                  {"body", request.body_ ? Json(*request.body_) : Json(nullptr)}}}};
  if (response) {
    exchange["response"] = {{"status", response->status_code_},
                            {"headers", response->headers_},
                            {"body", response->body_},
                            {"elapsedMs", response->elapsed_.count()}};
  } else {
    transport_failed_ = true;
    exchange["transportError"] = response.error().message_;
  }
  WriteJson(config_.results_directory_ / attachment_name, exchange);
  const auto stop = NowMs();
  current_["steps"].push_back(
      {{"name", std::format("{} {}", MethodName(request.method_), request.path_)},
       {"status", response ? "passed" : "broken"},
       {"start", stop - (response ? response->elapsed_.count() : 0)},
       {"stop", stop},
       {"attachments", Json::array({{{"name", "HTTP exchange"},
                                     {"source", attachment_name},
                                     {"type", "application/json"}}})}});
}

}  // namespace pizza::testing::reporting
