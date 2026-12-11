#pragma once

#include "http/http_client.hpp"

#include <gtest/gtest.h>

namespace pizza::testing::reporting {

class AllureReporter final : public ::testing::EmptyTestEventListener {
public:
  explicit AllureReporter(TestConfig config);
  void OnTestStart(const ::testing::TestInfo &info) override;
  void OnTestPartResult(const ::testing::TestPartResult &result) override;
  void OnTestEnd(const ::testing::TestInfo &info) override;
  [[nodiscard]] bool Failed() const {
    return failed_;
  }

  static void RecordExchange(const HttpRequest &request, const HttpResult &response);

private:
  void WriteJson(const std::filesystem::path &path, const Json &value);
  void AddExchange(const HttpRequest &request, const HttpResult &response);
  void ReportError(std::string_view message);

  TestConfig config_;
  Json current_;
  bool transport_failed_{};
  bool failed_{};
  static thread_local AllureReporter *active_;
};

}  // namespace pizza::testing::reporting
