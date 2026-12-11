#pragma once

#include "webdriver/browser_session.hpp"

#include <string>
#include <string_view>

namespace qa::web {

class SampleAppPage {
public:
  SampleAppPage(BrowserSession &browser, std::string_view site_url);

  [[nodiscard]] Result<void> Open() const;
  [[nodiscard]] Result<void> Login(std::string_view user_name, std::string_view password) const;
  [[nodiscard]] Result<void> Logout() const;
  [[nodiscard]] Result<std::string> Status() const;
  [[nodiscard]] Result<std::string> ButtonText() const;

private:
  BrowserSession &browser_;
  std::string site_url_;
};

}  // namespace qa::web
