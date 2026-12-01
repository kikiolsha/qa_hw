#include "support/api_fixture.hpp"

#include <algorithm>

namespace pizza::testing {
namespace {
class RemovalByStatus : public ApiFixture,
                        public ::testing::WithParamInterface<std::string_view> {};
TEST_P(RemovalByStatus, EnforcesRemovalWindow) {
  const auto before = CreateOrderInStatus(GetParam());
  const auto id = before.at("id").get<std::string>();
  const bool allowed = GetParam() == "CREATED" || GetParam() == "PAID" || GetParam() == "COOKING";
  const auto result = orders_.Remove(id, "Mistake");
  if (!allowed) {
    ExpectError(result, 409, "/orders/" + id + "/remove");
    EXPECT_EQ(RequireJson(orders_.Get(id), 200), before);
    return;
  }
  ExpectNoContent(result);
  ExpectError(orders_.Get(id), 404, "/orders/" + id);
  const auto list = RequireJson(orders_.List(), 200);
  RequireContract(contracts::OrderList(list));
  EXPECT_TRUE(std::ranges::none_of(list, [&](const Json &order) { return order.at("id") == id; }));
  ExpectError(orders_.Remove(id, "Mistake"), 404, "/orders/" + id + "/remove");
}
INSTANTIATE_TEST_SUITE_P(AllStatuses, RemovalByStatus, ::testing::ValuesIn(data::kOrderStatuses),
                         [](const auto &case_info) { return std::string{case_info.param}; });

class RemoveOrder : public ApiFixture {};
TEST_F(RemoveOrder, RemovesCancelledOrderOnlyWithOriginalReason) {
  const auto id = CreateOrder().at("id").get<std::string>();
  ExpectNoContent(orders_.Cancel(id, "Mistake"));
  ExpectError(orders_.Remove(id, "Other"), 409, "/orders/" + id + "/remove");
  EXPECT_EQ(RequireJson(orders_.Get(id), 200).at("cancellationReason"), "Mistake");
  ExpectNoContent(orders_.Remove(id, "  Mistake  "));
  ExpectError(orders_.Get(id), 404, "/orders/" + id);
}
TEST_F(RemoveOrder, RejectsInvalidReasonsWithoutDeletingOrder) {
  const auto before = CreateOrder();
  const auto id = before.at("id").get<std::string>();
  ExpectError(orders_.Remove(id, std::nullopt), 400, "/orders/" + id + "/remove");
  for (const auto &reason : {std::string{}, std::string{"  "}, std::string(1001, 'x')}) {
    ExpectError(orders_.Remove(id, reason), 400, "/orders/" + id + "/remove");
  }
  EXPECT_EQ(RequireJson(orders_.Get(id), 200), before);
}
TEST_F(RemoveOrder, AcceptsMaximumReasonLength) {
  const auto id = CreateOrder().at("id").get<std::string>();
  ExpectNoContent(orders_.Remove(id, std::string(1000, 'x')));
  ExpectError(orders_.Get(id), 404, "/orders/" + id);
}
TEST_F(RemoveOrder, UnknownOrderReturnsNotFound) {
  ExpectError(orders_.Remove(data::kMissingOrderId, "Mistake"), 404,
              "/orders/" + std::string{data::kMissingOrderId} + "/remove");
}
TEST_F(RemoveOrder, InvalidUuidReturnsBadRequest) {
  ExpectError(orders_.Remove("invalid", "Mistake"), 400, "/orders/invalid/remove");
}
}  // namespace
}  // namespace pizza::testing
