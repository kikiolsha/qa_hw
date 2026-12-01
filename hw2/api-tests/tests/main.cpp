#include "config/test_config.hpp"
#include "http/http_client.hpp"
#include "reporting/allure_reporter.hpp"

#include <iostream>

int main(int argc, char **argv) {
  using namespace pizza::testing;
  ::testing::InitGoogleTest(&argc, argv);
  if (::testing::GTEST_FLAG(list_tests))
    return RUN_ALL_TESTS();
  const auto config = TestConfig::FromEnvironment();
  if (!config) {
    std::cerr << config.error().message_ << '\n';
    return 2;
  }
  try {
    const auto health = HttpClient{*config}.Send({HttpMethod::kGet, "/orders", std::nullopt});
    if (!health || health->status_code_ != 200) {
      std::cerr << "API preflight failed: " << (health ? health->body_ : health.error().message_)
                << '\n';
      return 2;
    }
    auto reporter = std::make_unique<reporting::AllureReporter>(*config);
    auto *reporter_state = reporter.get();
    ::testing::UnitTest::GetInstance()->listeners().Append(reporter.release());
    const int status = RUN_ALL_TESTS();
    return reporter_state->Failed() ? 2 : status;
  } catch (const std::exception &error) {
    std::cerr << "Test runner error: " << error.what() << '\n';
    return 2;
  }
}
