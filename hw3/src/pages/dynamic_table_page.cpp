#include "pages/dynamic_table_page.hpp"

namespace qa::web {

DynamicTablePage::DynamicTablePage(BrowserSession &browser, std::string_view site_url)
    : browser_(browser), site_url_(site_url), table_(browser) {}

Result<void> DynamicTablePage::Open() const {
  return browser_.Navigate(site_url_ + "/dynamictable");
}

Result<std::string> DynamicTablePage::ChromeCpu() const {
  return table_.Cell("Chrome", "CPU");
}

Result<std::string> DynamicTablePage::ReferenceCpu() const {
  auto label = browser_.FindCss("p.bg-warning");
  if (!label)
    return std::unexpected(label.error());
  auto text = browser_.Text(*label);
  if (!text)
    return std::unexpected(text.error());
  constexpr std::string_view kPrefix = "Chrome CPU: ";
  if (!text->starts_with(kPrefix)) {
    return std::unexpected(
        Error{ErrorKind::kProtocol, "Dynamic Table reference label has an unexpected format"});
  }
  return text->substr(kPrefix.size());
}

}  // namespace qa::web
