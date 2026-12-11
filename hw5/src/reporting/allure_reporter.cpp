#include "reporting/allure_reporter.hpp"

#include <chrono>
#include <format>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

namespace qa::web::reporting {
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

std::string DecodeBase64(std::string_view encoded) {
  constexpr std::string_view kAlphabet =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string bytes;
  bytes.reserve(encoded.size() * 3 / 4);
  unsigned int buffer{};
  int bits{};
  for (const char character : encoded) {
    if (character == '=')
      break;
    const auto position = kAlphabet.find(character);
    if (position == std::string_view::npos)
      throw std::runtime_error("Invalid base64 screenshot");
    buffer = (buffer << 6) | static_cast<unsigned int>(position);
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      bytes.push_back(static_cast<char>((buffer >> bits) & 0xffU));
    }
  }
  return bytes;
}
}  // namespace

thread_local AllureReporter *AllureReporter::active_ = nullptr;

AllureReporter::AllureReporter(const TestConfig &config)
    : results_directory_(config.results_directory_) {
  std::filesystem::create_directories(results_directory_);
  std::ofstream environment{results_directory_ / "environment.properties"};
  environment.exceptions(std::ios::badbit | std::ios::failbit);
  environment << "SITE_URL=" << config.site_url_ << "\nWEBDRIVER_URL=" << config.webdriver_url_
              << "\nC++=23\nBrowser=Chrome\n";
}

bool AllureReporter::Failed() const {
  return failed_;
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
    const auto full_name = std::format("{}.{}", info.test_suite_name(), info.name());
    current_ = Json{{"uuid", UniqueId()},
                    {"name", info.name()},
                    {"fullName", full_name},
                    {"historyId", full_name},
                    {"testCaseId", full_name},
                    {"start", NowMs()},
                    {"stage", "running"},
                    {"steps", Json::array()},
                    {"attachments", Json::array()},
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
    current_["status"] = info.result()->Skipped()  ? "skipped"
                         : info.result()->Passed() ? "passed"
                                                   : "failed";
    current_["stage"] = "finished";
    current_["stop"] = NowMs();
    WriteJson(results_directory_ / (current_.at("uuid").get<std::string>() + "-result.json"),
              current_);
  } catch (const std::exception &error) {
    ReportError(error.what());
  }
  active_ = nullptr;
}

void AllureReporter::RecordStep(std::string_view name, bool passed) {
  if (!active_)
    return;
  try {
    const auto now = NowMs();
    active_->current_["steps"].push_back(
        {{"name", name}, {"status", passed ? "passed" : "failed"}, {"start", now}, {"stop", now}});
  } catch (const std::exception &error) {
    active_->ReportError(error.what());
  }
}

void AllureReporter::AddAttachment(std::string_view name, std::string_view value,
                                   std::string_view mime_type, std::string_view extension) {
  const auto source = std::format("{}-attachment.{}", UniqueId(), extension);
  std::ofstream output{results_directory_ / source, std::ios::binary};
  output.exceptions(std::ios::badbit | std::ios::failbit);
  output.write(value.data(), static_cast<std::streamsize>(value.size()));
  output.close();
  current_["attachments"].push_back({{"name", name}, {"source", source}, {"type", mime_type}});
}

void AllureReporter::AttachText(std::string_view name, std::string_view value,
                                std::string_view mime_type, std::string_view extension) {
  if (!active_)
    return;
  try {
    active_->AddAttachment(name, value, mime_type, extension);
  } catch (const std::exception &error) {
    active_->ReportError(error.what());
  }
}

void AllureReporter::AttachPngBase64(std::string_view name, std::string_view encoded) {
  if (!active_)
    return;
  try {
    active_->AddAttachment(name, DecodeBase64(encoded), "image/png", "png");
  } catch (const std::exception &error) {
    active_->ReportError(error.what());
  }
}

}  // namespace qa::web::reporting
