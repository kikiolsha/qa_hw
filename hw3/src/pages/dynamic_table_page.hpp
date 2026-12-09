#pragma once

#include "pages/table_component.hpp"

#include <string>
#include <string_view>

namespace qa::web {

class DynamicTablePage {
public:
  DynamicTablePage(BrowserSession &browser, std::string_view site_url);

  [[nodiscard]] Result<void> Open() const;
  [[nodiscard]] Result<std::string> ChromeCpu() const;
  [[nodiscard]] Result<std::string> ReferenceCpu() const;

private:
  BrowserSession &browser_;
  std::string site_url_;
  TableComponent table_;
};

}  // namespace qa::web
