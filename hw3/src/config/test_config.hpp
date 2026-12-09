#pragma once

#include "core/result.hpp"

#include <chrono>
#include <filesystem>
#include <string>
#include <string_view>

namespace qa::web {

struct TestConfig {
  std::string site_url_{"http://www.uitestingplayground.com"};
  std::string webdriver_url_{"http://127.0.0.1:4444"};
  std::chrono::milliseconds wait_timeout_{25'000};
  std::chrono::milliseconds poll_interval_{200};
  std::filesystem::path results_directory_{"allure-results"};
  bool headless_{true};
  bool accept_insecure_certs_{false};

  [[nodiscard]] static Result<TestConfig> FromEnvironment();
  [[nodiscard]] static Result<std::chrono::milliseconds> ParseDuration(std::string_view value);
  [[nodiscard]] Result<void> Validate() const;
};

}  // namespace qa::web
