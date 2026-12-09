#include "pages/ajax_page.hpp"
#include "reporting/allure_reporter.hpp"
#include "support/browser_fixture.hpp"

#include <gtest/gtest.h>

namespace qa::web {
namespace {

class AjaxData : public BrowserFixture {};

TEST_F(AjaxData, WaitsForLoadedLabelAndClicksIt) {
  const AjaxPage page{Browser(), Config()};
  Require(page.Open());
  reporting::AllureReporter::RecordStep("Open AJAX Data");
  Require(page.Trigger());
  reporting::AllureReporter::RecordStep("Trigger AJAX request");
  const auto text = Require(page.WaitForLoadedText());
  reporting::AllureReporter::RecordStep("Wait for visible AJAX result");
  EXPECT_EQ(text, "Data loaded with AJAX get request.");
  Require(page.ClickLoadedLabel());
  reporting::AllureReporter::RecordStep("Click loaded label");
}

}  // namespace
}  // namespace qa::web
