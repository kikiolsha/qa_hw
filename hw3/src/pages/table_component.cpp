#include "pages/table_component.hpp"

#include <algorithm>
#include <format>
#include <ranges>
#include <vector>

namespace qa::web {

TableComponent::TableComponent(BrowserSession &browser) : browser_(browser) {}

Result<std::string> TableComponent::Cell(std::string_view row_name,
                                         std::string_view column_name) const {
  auto header_elements = browser_.FindCssAll("[role='table'] [role='columnheader']");
  if (!header_elements)
    return std::unexpected(header_elements.error());
  std::vector<std::string> headers;
  headers.reserve(header_elements->size());
  for (const auto &header : *header_elements) {
    auto text = browser_.Text(header);
    if (!text)
      return std::unexpected(text.error());
    headers.push_back(std::move(*text));
  }
  const auto name_position = std::ranges::find(headers, "Name");
  const auto column_position = std::ranges::find(headers, column_name);
  if (name_position == headers.end() || column_position == headers.end()) {
    return std::unexpected(
        Error{ErrorKind::kProtocol, std::format("Missing table column {} or Name", column_name)});
  }
  const auto name_index = static_cast<std::size_t>(std::distance(headers.begin(), name_position));
  const auto column_index =
      static_cast<std::size_t>(std::distance(headers.begin(), column_position));
  auto rows = browser_.FindCssAll("[role='table'] [role='rowgroup'] [role='row']");
  if (!rows)
    return std::unexpected(rows.error());
  for (const auto &row : *rows) {
    auto row_headers = browser_.FindWithinCss(row, "[role='columnheader']");
    if (!row_headers)
      return std::unexpected(row_headers.error());
    if (!row_headers->empty())
      continue;
    auto cells = browser_.FindWithinCss(row, "[role='cell']");
    if (!cells)
      return std::unexpected(cells.error());
    if (cells->size() != headers.size()) {
      return std::unexpected(
          Error{ErrorKind::kProtocol,
                std::format("Table row has {} cells, expected {}", cells->size(), headers.size())});
    }
    auto name = browser_.Text((*cells)[name_index]);
    if (!name)
      return std::unexpected(name.error());
    if (*name == row_name)
      return browser_.Text((*cells)[column_index]);
  }
  return std::unexpected(
      Error{ErrorKind::kNoSuchElement, std::format("Missing table row {}", row_name)});
}

}  // namespace qa::web
