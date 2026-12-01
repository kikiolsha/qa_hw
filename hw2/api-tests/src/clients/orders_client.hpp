#pragma once

#include "http/http_client.hpp"

namespace pizza::testing {

class OrdersClient {
public:
  explicit OrdersClient(const HttpClient &http) : http_(http) {}

  template <JsonSerializable Payload>
  [[nodiscard]] HttpResult Create(const Payload &payload) const {
    return http_.SendJson(HttpMethod::kPost, "/orders", payload);
  }

  [[nodiscard]] HttpResult CreateRaw(std::optional<std::string> body) const;
  [[nodiscard]] HttpResult List() const;
  [[nodiscard]] HttpResult Get(std::string_view id) const;
  [[nodiscard]] HttpResult ChangeStatus(std::string_view id, std::string_view status) const;
  [[nodiscard]] HttpResult ChangeStatusBody(std::string_view id, const Json &body) const;
  [[nodiscard]] HttpResult Cancel(std::string_view id,
                                  std::optional<std::string_view> reason) const;
  [[nodiscard]] HttpResult Remove(std::string_view id,
                                  std::optional<std::string_view> reason) const;

private:
  const HttpClient &http_;
};

}  // namespace pizza::testing
