#include "webdriver/browser_session.hpp"

#include <format>

namespace qa::web {
namespace {
constexpr std::string_view kElementKey = "element-6066-11e4-a52e-4f735466cecf";

Error ProtocolError(std::string_view message) {
  return Error{ErrorKind::kProtocol, std::string{message}};
}

}  // namespace

BrowserSession::BrowserSession(std::string webdriver_url, std::string session_id)
    : transport_(std::move(webdriver_url)), session_id_(std::move(session_id)) {}

BrowserSession::~BrowserSession() {
  if (!session_id_.empty()) {
    const auto closed =
        transport_.Send(HttpMethod::kDelete, std::format("/session/{}", session_id_));
    (void)closed;
  }
}

Result<std::unique_ptr<BrowserSession>> BrowserSession::Start(const TestConfig &config) {
  Json arguments = Json::array({"--window-size=1440,900"});
  if (config.headless_)
    arguments.push_back("--headless=new");
  const Json capabilities{{"capabilities",
                           {{"alwaysMatch",
                             {{"browserName", "chrome"},
                              {"acceptInsecureCerts", config.accept_insecure_certs_},
                              {"goog:chromeOptions", {{"args", arguments}}}}}}}};
  auto reply =
      HttpTransport{config.webdriver_url_}.Send(HttpMethod::kPost, "/session", capabilities);
  if (!reply)
    return std::unexpected(reply.error());
  if (reply->status_code_ < 200 || reply->status_code_ >= 300 || !reply->body_.is_object() ||
      !reply->body_.contains("value") || !reply->body_["value"].is_object() ||
      !reply->body_["value"].value("sessionId", Json{}).is_string()) {
    return std::unexpected(ProtocolError(
        std::format("Cannot start browser: HTTP {} {}", reply->status_code_, reply->body_.dump())));
  }
  return std::unique_ptr<BrowserSession>{new BrowserSession{
      config.webdriver_url_, reply->body_["value"]["sessionId"].get<std::string>()}};
}

Result<Json> BrowserSession::Command(HttpMethod method, std::string_view path,
                                     std::optional<Json> body) const {
  auto reply =
      transport_.Send(method, std::format("/session/{}{}", session_id_, path), std::move(body));
  if (!reply)
    return std::unexpected(reply.error());
  if (!reply->body_.is_object() || !reply->body_.contains("value")) {
    return std::unexpected(ProtocolError(std::format("Missing WebDriver value: HTTP {} {}",
                                                     reply->status_code_, reply->body_.dump())));
  }
  const auto &value = reply->body_.at("value");
  if (reply->status_code_ < 200 || reply->status_code_ >= 300) {
    const auto error_name = value.is_object() ? value.value("error", std::string{}) : "";
    const auto message = value.is_object() ? value.value("message", std::string{}) : value.dump();
    const auto kind =
        error_name == "no such element" ? ErrorKind::kNoSuchElement : ErrorKind::kProtocol;
    return std::unexpected(Error{kind, std::format("WebDriver {}: {}", error_name, message)});
  }
  return value;
}

Result<void> BrowserSession::Navigate(std::string_view url) const {
  auto response = Command(HttpMethod::kPost, "/url", Json{{"url", url}});
  if (!response)
    return std::unexpected(response.error());
  return {};
}

Result<ElementRef> BrowserSession::ParseElement(const Json &value) const {
  if (!value.is_object() || !value.contains(kElementKey) || !value.at(kElementKey).is_string())
    return std::unexpected(ProtocolError("Invalid WebDriver element reference"));
  return ElementRef{value.at(kElementKey).get<std::string>()};
}

Result<std::vector<ElementRef>> BrowserSession::ParseElements(const Json &value) const {
  if (!value.is_array())
    return std::unexpected(ProtocolError("Expected an array of WebDriver elements"));
  std::vector<ElementRef> elements;
  elements.reserve(value.size());
  for (const auto &item : value) {
    auto element = ParseElement(item);
    if (!element)
      return std::unexpected(element.error());
    elements.push_back(std::move(*element));
  }
  return elements;
}

Result<ElementRef> BrowserSession::FindCss(std::string_view selector) const {
  auto response =
      Command(HttpMethod::kPost, "/element", Json{{"using", "css selector"}, {"value", selector}});
  if (!response)
    return std::unexpected(response.error());
  return ParseElement(*response);
}

Result<std::vector<ElementRef>> BrowserSession::FindCssAll(std::string_view selector) const {
  auto response =
      Command(HttpMethod::kPost, "/elements", Json{{"using", "css selector"}, {"value", selector}});
  if (!response)
    return std::unexpected(response.error());
  return ParseElements(*response);
}

Result<std::vector<ElementRef>> BrowserSession::FindWithinCss(const ElementRef &parent,
                                                              std::string_view selector) const {
  auto response = Command(HttpMethod::kPost, std::format("/element/{}/elements", parent.id_),
                          Json{{"using", "css selector"}, {"value", selector}});
  if (!response)
    return std::unexpected(response.error());
  return ParseElements(*response);
}

Result<void> BrowserSession::PerformElementAction(const ElementRef &element,
                                                  std::string_view action,
                                                  std::optional<Json> body) const {
  auto response = Command(HttpMethod::kPost, std::format("/element/{}/{}", element.id_, action),
                          std::move(body));
  if (!response)
    return std::unexpected(response.error());
  return {};
}

Result<void> BrowserSession::Click(const ElementRef &element) const {
  return PerformElementAction(element, "click", Json::object());
}

Result<void> BrowserSession::Clear(const ElementRef &element) const {
  return PerformElementAction(element, "clear", Json::object());
}

Result<void> BrowserSession::Type(const ElementRef &element, std::string_view value) const {
  return PerformElementAction(element, "value", Json{{"text", value}});
}

Result<std::string> BrowserSession::Text(const ElementRef &element) const {
  auto response = Command(HttpMethod::kGet, std::format("/element/{}/text", element.id_));
  if (!response)
    return std::unexpected(response.error());
  if (!response->is_string())
    return std::unexpected(ProtocolError("WebDriver element text must be a string"));
  return response->get<std::string>();
}

Result<bool> BrowserSession::IsDisplayed(const ElementRef &element) const {
  auto response = Command(HttpMethod::kGet, std::format("/element/{}/displayed", element.id_));
  if (!response)
    return std::unexpected(response.error());
  if (!response->is_boolean())
    return std::unexpected(ProtocolError("WebDriver displayed value must be a boolean"));
  return response->get<bool>();
}

Result<std::string> BrowserSession::Screenshot() const {
  auto response = Command(HttpMethod::kGet, "/screenshot");
  if (!response)
    return std::unexpected(response.error());
  if (!response->is_string())
    return std::unexpected(ProtocolError("WebDriver screenshot must be base64 text"));
  return response->get<std::string>();
}

Result<std::string> BrowserSession::PageSource() const {
  auto response = Command(HttpMethod::kGet, "/source");
  if (!response)
    return std::unexpected(response.error());
  if (!response->is_string())
    return std::unexpected(ProtocolError("WebDriver page source must be text"));
  return response->get<std::string>();
}

}  // namespace qa::web
