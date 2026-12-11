#include "support/api_fixture.hpp"

#include <algorithm>

namespace pizza::testing {
namespace {
class GetOrders : public ApiFixture {};

TEST_F(GetOrders, ReturnsCreatedOrderWithSameData) {
  const auto order = CreateOrder();
  const auto saved = RequireJson(orders_.Get(order.at("id").get<std::string>()), 200);
  RequireContract(contracts::Order(saved));
  EXPECT_EQ(saved, order);
}

TEST_F(GetOrders, ListContainsOwnOrderAsSummary) {
  const auto created = CreateOrder();
  const auto list = RequireJson(orders_.List(), 200);
  RequireContract(contracts::OrderList(list));
  const auto found = std::ranges::find_if(
      list, [&](const Json &entry) { return entry.at("id") == created.at("id"); });
  ASSERT_NE(found, list.end());
  for (const auto field : {"id", "status", "totalAmount", "currency", "deliveryZone"}) {
    EXPECT_EQ(found->at(field), created.at(field)) << field;
  }
}

TEST_F(GetOrders, UnknownIdReturnsNotFound) {
  ExpectError(orders_.Get(data::kMissingOrderId), 404,
              "/orders/" + std::string{data::kMissingOrderId});
}

TEST_F(GetOrders, InvalidUuidReturnsBadRequest) {
  ExpectError(orders_.Get("not-a-uuid"), 400, "/orders/not-a-uuid");
}
}  // namespace
}  // namespace pizza::testing
