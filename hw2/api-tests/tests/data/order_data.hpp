#pragma once

#include "http/http_client.hpp"

#include <array>
#include <iosfwd>
#include <vector>

namespace pizza::testing::data {

enum class PizzaSize { kSmall, kMedium, kLarge };
[[nodiscard]] std::string_view SizeName(PizzaSize size);

struct Address {
  std::string city_{"Amsterdam"};
  std::string street_{"Damrak"};
  std::string house_{"1"};
  std::optional<std::string> apartment_{"12"};
  std::string postcode_{"1012"};
};
struct PizzaItem {
  std::string name_{"Margherita"};
  PizzaSize size_{PizzaSize::kMedium};
  int quantity_{1};
};
struct CreateOrderPayload {
  Address address_;
  std::vector<PizzaItem> items_{PizzaItem{}};
};
void to_json(Json &json, const Address &address);
void to_json(Json &json, const PizzaItem &item);
void to_json(Json &json, const CreateOrderPayload &payload);

struct InvalidOrderCase {
  std::string name_;
  Json payload_;
};
void PrintTo(const InvalidOrderCase &value, std::ostream *output);
[[nodiscard]] std::vector<InvalidOrderCase> InvalidOrders();
[[nodiscard]] CreateOrderPayload MixedOrder();

inline constexpr std::array<std::string_view, 6> kOrderStatuses{
    "CREATED", "PAID", "COOKING", "OUT_FOR_DELIVERY", "DELIVERED", "CANCELLED"};
inline constexpr std::string_view kMissingOrderId = "00000000-0000-4000-8000-000000000000";

}  // namespace pizza::testing::data
