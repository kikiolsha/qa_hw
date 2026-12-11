#include "support/api_fixture.hpp"

#include <tuple>

namespace pizza::testing {
namespace {
struct PricingCase {
  std::string name_;
  data::PizzaSize size_;
  int quantity_;
  double expected_total;
};
void PrintTo(const PricingCase &value, std::ostream *output) {
  *output << value.name_;
}

class OrderPricing : public ApiFixture, public ::testing::WithParamInterface<PricingCase> {};

TEST_P(OrderPricing, CalculatesTotalFromSizeAndQuantity) {
  const auto &test_case = GetParam();
  const auto order = CreateOrder(
      {.address_ = {}, .items_ = {{"Any pizza", test_case.size_, test_case.quantity_}}});
  EXPECT_EQ(order.at("totalAmount"), test_case.expected_total);
  EXPECT_EQ(order.at("currency"), "EUR");
  EXPECT_EQ(order.at("status"), "CREATED");
  EXPECT_TRUE(order.at("cancellationReason").is_null());
}
INSTANTIATE_TEST_SUITE_P(
    SizesAndQuantities, OrderPricing,
    ::testing::Values(PricingCase{"SmallOne", data::PizzaSize::kSmall, 1, 8.0},
                      PricingCase{"SmallThree", data::PizzaSize::kSmall, 3, 24.0},
                      PricingCase{"MediumOne", data::PizzaSize::kMedium, 1, 10.0},
                      PricingCase{"MediumTwo", data::PizzaSize::kMedium, 2, 20.0},
                      PricingCase{"LargeOne", data::PizzaSize::kLarge, 1, 12.0},
                      PricingCase{"LargeThree", data::PizzaSize::kLarge, 3, 36.0}),
    [](const auto &case_info) { return case_info.param.name_; });

class CreateOrder : public ApiFixture {};

TEST_F(CreateOrder, ReturnsLocationAndPersistsMixedOrder) {
  const auto payload = data::MixedOrder();
  const auto response = RequireResponse(orders_.Create(payload), 201);
  const auto order = RequireValue(response.ParseJson());
  RequireContract(contracts::Order(order));
  const auto id = order.at("id").get<std::string>();
  EXPECT_EQ(response.Header("location"), "/orders/" + id);
  EXPECT_EQ(order.at("address"), Json(payload.address_));
  EXPECT_EQ(order.at("items"), Json(payload.items_));
  EXPECT_EQ(order.at("totalAmount"), 32.0);
  EXPECT_EQ(RequireJson(orders_.Get(id), 200), order);
}

TEST_F(CreateOrder, AllowsOmittedApartment) {
  Json payload = data::CreateOrderPayload{};
  payload["address"].erase("apartment");
  const auto order = RequireJson(orders_.Create(payload), 201);
  RequireContract(contracts::Order(order));
  EXPECT_TRUE(order.at("address").at("apartment").is_null());
}

TEST_F(CreateOrder, NormalizesItemNameAndSize) {
  Json payload = data::CreateOrderPayload{};
  payload["items"][0]["name"] = "  Margherita  ";
  payload["items"][0]["size"] = " medium ";
  const auto order = RequireJson(orders_.Create(payload), 201);
  RequireContract(contracts::Order(order));
  EXPECT_EQ(order["items"][0]["name"], "Margherita");
  EXPECT_EQ(order["items"][0]["size"], "MEDIUM");
}

struct ZoneCase {
  std::string name_;
  std::string postcode_;
  std::string expected_zone_;
};
void PrintTo(const ZoneCase &value, std::ostream *output) {
  *output << value.name_;
}

class DeliveryZone : public ApiFixture, public ::testing::WithParamInterface<ZoneCase> {};
TEST_P(DeliveryZone, ResolvesZoneFromPostcode) {
  auto payload = data::CreateOrderPayload{};
  payload.address_.postcode_ = GetParam().postcode_;
  EXPECT_EQ(CreateOrder(payload).at("deliveryZone"), GetParam().expected_zone_);
}
INSTANTIATE_TEST_SUITE_P(Postcodes, DeliveryZone,
                         ::testing::Values(ZoneCase{"Prefix10", "1012", "CENTER"},
                                           ZoneCase{"Prefix11", "1100", "CENTER"},
                                           ZoneCase{"OtherPrefix", "2012", "OUTSKIRTS"},
                                           ZoneCase{"Trimmed", " 1012 ", "CENTER"}),
                         [](const auto &case_info) { return case_info.param.name_; });

class InvalidOrder : public ApiFixture,
                     public ::testing::WithParamInterface<data::InvalidOrderCase> {};
TEST_P(InvalidOrder, RejectsInvalidPayloadWithStructuredBadRequest) {
  ExpectError(orders_.Create(GetParam().payload_), 400, "/orders");
}
INSTANTIATE_TEST_SUITE_P(Validation, InvalidOrder, ::testing::ValuesIn(data::InvalidOrders()),
                         [](const auto &case_info) { return case_info.param.name_; });
}  // namespace
}  // namespace pizza::testing
