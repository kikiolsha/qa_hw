#include "config/test_config.hpp"
#include "reporting/allure_reporter.hpp"

#include <gtest/gtest.h>

#include <iostream>
#include <memory>

int main(int argc, char **argv) {
  using namespace qa::web;
  ::testing::InitGoogleTest(&argc, argv);
  if (::testing::GTEST_FLAG(list_tests))
    return RUN_ALL_TESTS();
  auto config = TestConfig::FromEnvironment();
  if (!config) {
    std::cerr << config.error().message_ << '\n';
    return 2;
  }
  try {
    auto reporter = std::make_unique<reporting::AllureReporter>(*config);
    auto *reporter_state = reporter.get();
    ::testing::UnitTest::GetInstance()->listeners().Append(reporter.release());
    const int test_status = RUN_ALL_TESTS();
    return reporter_state->Failed() ? 2 : test_status;
  } catch (const std::exception &error) {
    std::cerr << "Test runner error: " << error.what() << '\n';
    return 2;
  }
}
