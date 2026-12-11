#include "clients/orders_client.hpp"

#include <format>

namespace pizza::testing {
namespace {
std::string OrderPath(std::string_view id) {
  return std::format("/orders/{}", EncodeUrlComponent(id));
}
std::string ReasonQuery(std::optional<std::string_view> reason) {
  return reason ? "?reason=" + EncodeUrlComponent(*reason) : "";
}
}  // namespace

HttpResult OrdersClient::CreateRaw(std::optional<std::string> body) const {
  return http_.Send({HttpMethod::kPost, "/orders", std::move(body)});
}
HttpResult OrdersClient::List() const {
  return http_.Send({HttpMethod::kGet, "/orders", std::nullopt});
}
HttpResult OrdersClient::Get(std::string_view id) const {
  return http_.Send({HttpMethod::kGet, OrderPath(id), std::nullopt});
}
HttpResult OrdersClient::ChangeStatus(std::string_view id, std::string_view status) const {
  return ChangeStatusBody(id, Json{{"status", status}});
}
HttpResult OrdersClient::ChangeStatusBody(std::string_view id, const Json &body) const {
  return http_.SendJson(HttpMethod::kPatch, OrderPath(id) + "/status", body);
}
HttpResult OrdersClient::Cancel(std::string_view id, std::optional<std::string_view> reason) const {
  return http_.Send({HttpMethod::kDelete, OrderPath(id) + ReasonQuery(reason), std::nullopt});
}
HttpResult OrdersClient::Remove(std::string_view id, std::optional<std::string_view> reason) const {
  return http_.Send(
      {HttpMethod::kDelete, OrderPath(id) + "/remove" + ReasonQuery(reason), std::nullopt});
}

}  // namespace pizza::testing
