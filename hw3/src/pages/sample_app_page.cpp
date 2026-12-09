#include "pages/sample_app_page.hpp"

namespace qa::web {

SampleAppPage::SampleAppPage(BrowserSession &browser, std::string_view site_url)
    : browser_(browser), site_url_(site_url) {}

Result<void> SampleAppPage::Open() const {
  return browser_.Navigate(site_url_ + "/sampleapp");
}

Result<void> SampleAppPage::Login(std::string_view user_name, std::string_view password) const {
  auto user_input = browser_.FindCss("[name='UserName']");
  if (!user_input)
    return std::unexpected(user_input.error());
  auto password_input = browser_.FindCss("[name='Password']");
  if (!password_input)
    return std::unexpected(password_input.error());
  if (auto cleared = browser_.Clear(*user_input); !cleared)
    return std::unexpected(cleared.error());
  if (auto typed = browser_.Type(*user_input, user_name); !typed)
    return std::unexpected(typed.error());
  if (auto cleared = browser_.Clear(*password_input); !cleared)
    return std::unexpected(cleared.error());
  if (auto typed = browser_.Type(*password_input, password); !typed)
    return std::unexpected(typed.error());
  auto button = browser_.FindCss("#login");
  if (!button)
    return std::unexpected(button.error());
  return browser_.Click(*button);
}

Result<void> SampleAppPage::Logout() const {
  auto button = browser_.FindCss("#login");
  if (!button)
    return std::unexpected(button.error());
  return browser_.Click(*button);
}

Result<std::string> SampleAppPage::Status() const {
  auto status = browser_.FindCss("#loginstatus");
  if (!status)
    return std::unexpected(status.error());
  return browser_.Text(*status);
}

Result<std::string> SampleAppPage::ButtonText() const {
  auto button = browser_.FindCss("#login");
  if (!button)
    return std::unexpected(button.error());
  return browser_.Text(*button);
}

}  // namespace qa::web
