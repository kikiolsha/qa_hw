#pragma once

#include "webdriver/browser_session.hpp"

#include <chrono>
#include <string>
#include <string_view>

namespace qa::web {

class AjaxPage {
public:
  AjaxPage(BrowserSession &browser, const TestConfig &config);

  [[nodiscard]] Result<void> Open() const;
  [[nodiscard]] Result<void> Trigger() const;
  [[nodiscard]] Result<std::string> WaitForLoadedText() const;
  [[nodiscard]] Result<void> ClickLoadedLabel() const;

private:
  BrowserSession &browser_;
  std::string site_url_;
  std::chrono::milliseconds wait_timeout_;
  std::chrono::milliseconds poll_interval_;
};

}  // namespace qa::web
