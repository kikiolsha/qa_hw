#include "pages/sample_app_page.hpp"
#include "reporting/allure_reporter.hpp"
#include "support/browser_fixture.hpp"

#include <gtest/gtest.h>

#include <ostream>

namespace qa::web {
namespace {

class SampleApp : public BrowserFixture {};

TEST_F(SampleApp, ValidLoginAndLogout) {
  const SampleAppPage page{Browser(), Config().site_url_};
  Require(page.Open());
  reporting::AllureReporter::RecordStep("Open Sample App");
  EXPECT_EQ(Require(page.Status()), "User logged out.");
  Require(page.Login("qa-student", "pwd"));
  reporting::AllureReporter::RecordStep("Log in with valid credentials");
  EXPECT_EQ(Require(page.Status()), "Welcome, qa-student!");
  EXPECT_EQ(Require(page.ButtonText()), "Log Out");
  Require(page.Logout());
  reporting::AllureReporter::RecordStep("Log out");
  EXPECT_EQ(Require(page.Status()), "User logged out.");
  EXPECT_EQ(Require(page.ButtonText()), "Log In");
}

struct InvalidLoginCase {
  std::string_view name_;
  std::string_view user_name_;
  std::string_view password_;
};

void PrintTo(const InvalidLoginCase &value, std::ostream *stream) {
  *stream << value.name_;
}

class InvalidLogin : public BrowserFixture,
                     public ::testing::WithParamInterface<InvalidLoginCase> {};

TEST_P(InvalidLogin, RejectsCredentials) {
  const SampleAppPage page{Browser(), Config().site_url_};
  Require(page.Open());
  Require(page.Login(GetParam().user_name_, GetParam().password_));
  reporting::AllureReporter::RecordStep("Submit invalid credentials");
  EXPECT_EQ(Require(page.Status()), "Invalid username/password");
  EXPECT_EQ(Require(page.ButtonText()), "Log In");
}

INSTANTIATE_TEST_SUITE_P(Validation, InvalidLogin,
                         ::testing::Values(InvalidLoginCase{"WrongPassword", "qa-student", "wrong"},
                                           InvalidLoginCase{"EmptyUserName", "", "pwd"}),
                         [](const auto &case_info) { return std::string{case_info.param.name_}; });

}  // namespace
}  // namespace qa::web
