#pragma once

#include "webdriver/browser_session.hpp"

#include <string>
#include <string_view>

namespace qa::web {

class TableComponent {
public:
  explicit TableComponent(BrowserSession &browser);

  [[nodiscard]] Result<std::string> Cell(std::string_view row_name,
                                         std::string_view column_name) const;

private:
  BrowserSession &browser_;
};

}  // namespace qa::web
