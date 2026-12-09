#pragma once

#include "config/test_config.hpp"
#include "webdriver/http_transport.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <string_view>

namespace qa::web::reporting {

class AllureReporter final : public ::testing::EmptyTestEventListener {
public:
  explicit AllureReporter(const TestConfig &config);

  void OnTestStart(const ::testing::TestInfo &info) override;
  void OnTestPartResult(const ::testing::TestPartResult &result) override;
  void OnTestEnd(const ::testing::TestInfo &info) override;

  [[nodiscard]] bool Failed() const;
  static void RecordStep(std::string_view name, bool passed = true);
  static void AttachText(std::string_view name, std::string_view value, std::string_view mime_type,
                         std::string_view extension);
  static void AttachPngBase64(std::string_view name, std::string_view encoded);

private:
  void WriteJson(const std::filesystem::path &path, const Json &value);
  void AddAttachment(std::string_view name, std::string_view value, std::string_view mime_type,
                     std::string_view extension);
  void ReportError(std::string_view message);

  std::filesystem::path results_directory_;
  Json current_;
  bool failed_{};
  static thread_local AllureReporter *active_;
};

}  // namespace qa::web::reporting
