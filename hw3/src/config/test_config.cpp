#include "config/test_config.hpp"

#include <charconv>
#include <cstdlib>
#include <format>
#include <optional>

namespace qa::web {
namespace {
std::optional<std::string_view> Environment(const char *name) {
  if (const char *value = std::getenv(name))
    return value;
  return std::nullopt;
}

bool IsHttpUrl(std::string_view value) {
  if (!(value.starts_with("http://") || value.starts_with("https://")))
    return false;
  const auto separator = value.find("://");
  const auto authority = value.substr(separator + 3);
  return !authority.empty() && !authority.starts_with('/') &&
         value.find_first_of("?# \t\r\n") == std::string_view::npos;
}
}  // namespace

Result<std::chrono::milliseconds> TestConfig::ParseDuration(std::string_view value) {
  long milliseconds{};
  const auto [end, error] =
      std::from_chars(value.data(), value.data() + value.size(), milliseconds);
  if (error != std::errc{} || end != value.data() + value.size() || milliseconds <= 0 ||
      milliseconds > 300'000) {
    return std::unexpected(
        Error{ErrorKind::kConfiguration, "Duration must be an integer from 1 to 300000 ms"});
  }
  return std::chrono::milliseconds{milliseconds};
}

Result<void> TestConfig::Validate() const {
  if (!IsHttpUrl(site_url_) || !IsHttpUrl(webdriver_url_)) {
    return std::unexpected(Error{ErrorKind::kConfiguration,
                                 "SITE_URL and WEBDRIVER_URL must be absolute HTTP(S) URLs"});
  }
  if (wait_timeout_.count() <= 0 || poll_interval_.count() <= 0 || poll_interval_ > wait_timeout_ ||
      results_directory_.empty()) {
    return std::unexpected(
        Error{ErrorKind::kConfiguration,
              "Require 0 < poll interval <= wait timeout and a results directory"});
  }
  return {};
}

Result<TestConfig> TestConfig::FromEnvironment() {
  TestConfig config;
  if (const auto value = Environment("SITE_URL"))
    config.site_url_ = *value;
  if (const auto value = Environment("WEBDRIVER_URL"))
    config.webdriver_url_ = *value;
  if (const auto value = Environment("ALLURE_RESULTS_DIR"))
    config.results_directory_ = *value;
  if (const auto value = Environment("HEADLESS")) {
    if (*value != "true" && *value != "false")
      return std::unexpected(Error{ErrorKind::kConfiguration, "HEADLESS must be true or false"});
    config.headless_ = *value == "true";
  }
  if (const auto value = Environment("ACCEPT_INSECURE_CERTS")) {
    if (*value != "true" && *value != "false") {
      return std::unexpected(
          Error{ErrorKind::kConfiguration, "ACCEPT_INSECURE_CERTS must be true or false"});
    }
    config.accept_insecure_certs_ = *value == "true";
  }
  for (const auto &[name, destination] : {std::pair{"WAIT_TIMEOUT_MS", &config.wait_timeout_},
                                          std::pair{"POLL_INTERVAL_MS", &config.poll_interval_}}) {
    if (const auto value = Environment(name)) {
      auto parsed = ParseDuration(*value).transform_error([name](Error error) {
        error.message_ = std::format("{}: {}", name, error.message_);
        return error;
      });
      if (!parsed)
        return std::unexpected(parsed.error());
      *destination = *parsed;
    }
  }
  while (config.site_url_.ends_with('/'))
    config.site_url_.pop_back();
  while (config.webdriver_url_.ends_with('/'))
    config.webdriver_url_.pop_back();
  return config.Validate().transform([&config] { return config; });
}

}  // namespace qa::web
