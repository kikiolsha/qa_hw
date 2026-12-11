#pragma once

#include "config/test_config.hpp"
#include "webdriver/http_transport.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace qa::web {

struct ElementRef {
  std::string id_;
};

class BrowserSession {
public:
  BrowserSession(const BrowserSession &) = delete;
  BrowserSession &operator=(const BrowserSession &) = delete;
  ~BrowserSession();

  [[nodiscard]] static Result<std::unique_ptr<BrowserSession>> Start(const TestConfig &config);
  [[nodiscard]] Result<void> Navigate(std::string_view url) const;
  [[nodiscard]] Result<ElementRef> FindCss(std::string_view selector) const;
  [[nodiscard]] Result<std::vector<ElementRef>> FindCssAll(std::string_view selector) const;
  [[nodiscard]] Result<std::vector<ElementRef>> FindWithinCss(const ElementRef &parent,
                                                              std::string_view selector) const;
  [[nodiscard]] Result<void> Click(const ElementRef &element) const;
  [[nodiscard]] Result<void> Clear(const ElementRef &element) const;
  [[nodiscard]] Result<void> Type(const ElementRef &element, std::string_view value) const;
  [[nodiscard]] Result<std::string> Text(const ElementRef &element) const;
  [[nodiscard]] Result<bool> IsDisplayed(const ElementRef &element) const;
  [[nodiscard]] Result<std::string> Screenshot() const;
  [[nodiscard]] Result<std::string> PageSource() const;

private:
  BrowserSession(std::string webdriver_url, std::string session_id);
  [[nodiscard]] Result<Json> Command(HttpMethod method, std::string_view path,
                                     std::optional<Json> body = std::nullopt) const;
  [[nodiscard]] Result<ElementRef> ParseElement(const Json &value) const;
  [[nodiscard]] Result<std::vector<ElementRef>> ParseElements(const Json &value) const;
  [[nodiscard]] Result<void> PerformElementAction(const ElementRef &element,
                                                  std::string_view action,
                                                  std::optional<Json> body = std::nullopt) const;

  HttpTransport transport_;
  std::string session_id_;
};

}  // namespace qa::web
