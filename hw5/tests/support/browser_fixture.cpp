#include "support/browser_fixture.hpp"

#include "reporting/allure_reporter.hpp"

namespace qa::web {

void BrowserFixture::SetUp() {
  auto config = TestConfig::FromEnvironment();
  ASSERT_TRUE(config.has_value()) << config.error().message_;
  config_ = std::move(*config);
  auto browser = BrowserSession::Start(config_);
  ASSERT_TRUE(browser.has_value()) << browser.error().message_;
  browser_ = std::move(*browser);
}

void BrowserFixture::TearDown() {
  if (HasFailure() && browser_) {
    if (auto screenshot = browser_->Screenshot())
      reporting::AllureReporter::AttachPngBase64("Browser screenshot", *screenshot);
    if (auto source = browser_->PageSource())
      reporting::AllureReporter::AttachText("Page source", *source, "text/html", "html");
  }
  browser_.reset();
}

BrowserSession &BrowserFixture::Browser() const {
  return *browser_;
}

const TestConfig &BrowserFixture::Config() const {
  return config_;
}

}  // namespace qa::web
