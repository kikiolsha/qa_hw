#pragma once

#include "config/test_config.hpp"
#include "webdriver/browser_session.hpp"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <utility>

namespace qa::web {

template <typename Value> [[nodiscard]] Value Require(Result<Value> result) {
  if (!result)
    throw std::runtime_error(result.error().message_);
  return std::move(*result);
}

inline void Require(Result<void> result) {
  if (!result)
    throw std::runtime_error(result.error().message_);
}

class BrowserFixture : public ::testing::Test {
protected:
  void SetUp() override;
  void TearDown() override;

  [[nodiscard]] BrowserSession &Browser() const;
  [[nodiscard]] const TestConfig &Config() const;

private:
  TestConfig config_;
  std::unique_ptr<BrowserSession> browser_;
};

}  // namespace qa::web
