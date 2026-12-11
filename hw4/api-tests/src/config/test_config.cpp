#include "config/test_config.hpp"

#include <charconv>
#include <cstdlib>
#include <format>
#include <optional>

namespace pizza::testing {
namespace {
std::optional<std::string_view> Environment(const char *name) {
  if (const auto *value = std::getenv(name)) {
    return value;
  }
  return std::nullopt;
}
}  // namespace

Result<std::chrono::milliseconds> TestConfig::ParseTimeout(std::string_view text) {
  long value{};
  const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
  if (error != std::errc{} || end != text.data() + text.size() || value <= 0 || value > 300'000) {
    return std::unexpected(
        Error{ErrorKind::kConfiguration, "Timeout must be an integer between 1 and 300000 ms"});
  }
  return std::chrono::milliseconds{value};
}

Result<void> TestConfig::Validate() const {
  const auto scheme_end = base_url_.find("://");
  const auto authority = scheme_end == std::string::npos
                             ? std::string_view{}
                             : std::string_view{base_url_}.substr(scheme_end + 3);
  if (!(base_url_.starts_with("http://") || base_url_.starts_with("https://")) ||
      authority.empty() || authority.starts_with('/') ||
      base_url_.find_first_of("?# \t\r\n") != std::string::npos) {
    return std::unexpected(
        Error{ErrorKind::kConfiguration,
              "API_BASE_URL must be an absolute HTTP(S) URL without query or fragment"});
  }
  if (connect_timeout_.count() <= 0 || request_timeout_ < connect_timeout_ ||
      request_timeout_.count() > 300'000 || results_directory_.empty()) {
    return std::unexpected(Error{
        ErrorKind::kConfiguration,
        "Require 0 < connect timeout <= request timeout <= 300000 ms and a results directory"});
  }
  return {};
}

Result<TestConfig> TestConfig::FromEnvironment() {
  TestConfig config;
  if (const auto value = Environment("API_BASE_URL")) {
    config.base_url_ = *value;
  }
  while (config.base_url_.ends_with('/')) {
    config.base_url_.pop_back();
  }
  if (const auto value = Environment("ALLURE_RESULTS_DIR")) {
    config.results_directory_ = *value;
  }
  for (const auto &[name, destination] :
       {std::pair{"API_REQUEST_TIMEOUT_MS", &config.request_timeout_},
        std::pair{"API_CONNECT_TIMEOUT_MS", &config.connect_timeout_}}) {
    if (const auto value = Environment(name)) {
      auto parsed = ParseTimeout(*value).transform_error([name](Error error) {
        error.message_ = std::format("{}: {}", name, error.message_);
        return error;
      });
      if (!parsed) {
        return std::unexpected(parsed.error());
      }
      *destination = *parsed;
    }
  }
  return config.Validate().transform([&config] { return config; });
}

}  // namespace pizza::testing
