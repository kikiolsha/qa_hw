#include "pages/ajax_page.hpp"

#include "webdriver/wait.hpp"

namespace qa::web {

AjaxPage::AjaxPage(BrowserSession &browser, const TestConfig &config)
    : browser_(browser), site_url_(config.site_url_), wait_timeout_(config.wait_timeout_),
      poll_interval_(config.poll_interval_) {}

Result<void> AjaxPage::Open() const {
  return browser_.Navigate(site_url_ + "/ajax");
}

Result<void> AjaxPage::Trigger() const {
  auto button = browser_.FindCss("#ajaxButton");
  if (!button)
    return std::unexpected(button.error());
  return browser_.Click(*button);
}

Result<std::string> AjaxPage::WaitForLoadedText() const {
  auto ready = WaitUntil(
      [this]() -> Result<bool> {
        auto label = browser_.FindCss("#content p.bg-success");
        if (!label) {
          if (label.error().kind_ == ErrorKind::kNoSuchElement)
            return false;
          return std::unexpected(label.error());
        }
        return browser_.IsDisplayed(*label);
      },
      wait_timeout_, poll_interval_, "the AJAX result label");
  if (!ready)
    return std::unexpected(ready.error());
  auto label = browser_.FindCss("#content p.bg-success");
  if (!label)
    return std::unexpected(label.error());
  return browser_.Text(*label);
}

Result<void> AjaxPage::ClickLoadedLabel() const {
  auto label = browser_.FindCss("#content p.bg-success");
  if (!label)
    return std::unexpected(label.error());
  return browser_.Click(*label);
}

}  // namespace qa::web
