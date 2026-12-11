#pragma once

#include "config/test_config.hpp"

#include <nlohmann/json.hpp>

#include <concepts>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace pizza::testing {

using Json = nlohmann::json;

template <typename Payload>
concept JsonSerializable = requires(const Payload &payload) {
  { Json(payload) } -> std::same_as<Json>;
};

enum class HttpMethod { kGet, kPost, kPatch, kDelete };
[[nodiscard]] std::string_view MethodName(HttpMethod method);
[[nodiscard]] std::string EncodeUrlComponent(std::string_view value);

struct HttpRequest {
  HttpMethod method_;
  std::string path_;
  std::optional<std::string> body_;
};

struct HttpResponse {
  long status_code_{};
  std::map<std::string, std::string, std::less<>> headers_;
  std::string body_;
  std::chrono::milliseconds elapsed_{};

  [[nodiscard]] Result<Json> ParseJson() const;
  [[nodiscard]] std::string_view Header(std::string_view lower_case_name) const;
};

using HttpResult = Result<HttpResponse>;
using ExchangeObserver = std::function<void(const HttpRequest &, const HttpResult &)>;

class HttpClient {
public:
  explicit HttpClient(TestConfig config, ExchangeObserver observer = {});

  [[nodiscard]] HttpResult Send(const HttpRequest &request) const;

  template <JsonSerializable Payload>
  [[nodiscard]] HttpResult SendJson(HttpMethod method, std::string path,
                                    const Payload &payload) const {
    return Send({method, std::move(path), Json(payload).dump()});
  }

private:
  [[nodiscard]] HttpResult Perform(const HttpRequest &request) const;
  TestConfig config_;
  ExchangeObserver observer_;
};

}  // namespace pizza::testing
