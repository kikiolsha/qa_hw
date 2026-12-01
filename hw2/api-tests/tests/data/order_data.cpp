#include "data/order_data.hpp"

#include <ostream>
#include <utility>

namespace pizza::testing::data {

std::string_view SizeName(PizzaSize size) {
  switch (size) {
  case PizzaSize::kSmall:
    return "SMALL";
  case PizzaSize::kMedium:
    return "MEDIUM";
  case PizzaSize::kLarge:
    return "LARGE";
  }
  std::unreachable();
}
void to_json(Json &json, const Address &address) {
  json = {{"city", address.city_},
          {"street", address.street_},
          {"house", address.house_},
          {"apartment", address.apartment_ ? Json(*address.apartment_) : Json(nullptr)},
          {"postcode", address.postcode_}};
}
void to_json(Json &json, const PizzaItem &item) {
  json = {{"name", item.name_}, {"size", SizeName(item.size_)}, {"qty", item.quantity_}};
}
void to_json(Json &json, const CreateOrderPayload &payload) {
  json = {{"address", payload.address_}, {"items", payload.items_}};
}
static_assert(JsonSerializable<CreateOrderPayload>);

CreateOrderPayload MixedOrder() {
  return {.address_ = {},
          .items_ = {{"Margherita", PizzaSize::kMedium, 2}, {"Pepperoni", PizzaSize::kLarge, 1}}};
}

void PrintTo(const InvalidOrderCase &value, std::ostream *output) {
  *output << value.name_;
}

std::vector<InvalidOrderCase> InvalidOrders() {
  const Json valid = CreateOrderPayload{};
  std::vector<InvalidOrderCase> cases;
  const auto add = [&](std::string name, std::string_view pointer, Json value) {
    auto payload = valid;
    payload[Json::json_pointer{std::string{pointer}}] = std::move(value);
    cases.push_back({std::move(name), std::move(payload)});
  };
  add("EmptyItems", "/items", Json::array());
  add("NullItems", "/items", nullptr);
  add("NullAddress", "/address", nullptr);
  add("EmptyCity", "/address/city", "");
  add("BlankStreet", "/address/street", "   ");
  add("NullHouse", "/address/house", nullptr);
  add("EmptyPostcode", "/address/postcode", "");
  add("BlankName", "/items/0/name", "  ");
  add("NullName", "/items/0/name", nullptr);
  add("UnknownSize", "/items/0/size", "HUGE");
  add("BlankSize", "/items/0/size", " ");
  add("NullSize", "/items/0/size", nullptr);
  add("ZeroQuantity", "/items/0/qty", 0);
  add("NegativeQuantity", "/items/0/qty", -1);
  add("NullItem", "/items/0", nullptr);
  auto missing_items = valid;
  missing_items.erase("items");
  cases.push_back({"MissingItems", std::move(missing_items)});
  auto missing_address = valid;
  missing_address.erase("address");
  cases.push_back({"MissingAddress", std::move(missing_address)});
  return cases;
}

}  // namespace pizza::testing::data
