#pragma once

#include "core/result.hpp"

#include <chrono>
#include <filesystem>
#include <string>
#include <string_view>

namespace pizza::testing {

struct TestConfig {
  std::string base_url_{"http://localhost:18081"};
  std::chrono::milliseconds request_timeout_{5000};
  std::chrono::milliseconds connect_timeout_{1000};
  std::filesystem::path results_directory_{"allure-results"};

  [[nodiscard]] static Result<TestConfig> FromEnvironment();
  [[nodiscard]] static Result<std::chrono::milliseconds> ParseTimeout(std::string_view text);
  [[nodiscard]] Result<void> Validate() const;
};

}  // namespace pizza::testing
