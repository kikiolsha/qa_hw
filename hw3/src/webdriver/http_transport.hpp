#pragma once

#include "core/result.hpp"

#include <nlohmann/json.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace qa::web {

using Json = nlohmann::json;

enum class HttpMethod { kGet, kPost, kDelete };

struct HttpReply {
  long status_code_{};
  Json body_;
};

class HttpTransport {
public:
  explicit HttpTransport(std::string base_url);

  [[nodiscard]] Result<HttpReply> Send(HttpMethod method, std::string_view path,
                                       std::optional<Json> body = std::nullopt) const;

private:
  std::string base_url_;
};

}  // namespace qa::web
