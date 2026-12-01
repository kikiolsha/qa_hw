#include "support/api_fixture.hpp"

#include <format>

namespace pizza::testing {
namespace {
class CancellationByStatus : public ApiFixture,
                             public ::testing::WithParamInterface<std::string_view> {};
TEST_P(CancellationByStatus, EnforcesCancellationWindow) {
  const auto before = CreateOrderInStatus(GetParam());
  const auto id = before.at("id").get<std::string>();
  const bool allowed = GetParam() == "CREATED" || GetParam() == "PAID" || GetParam() == "COOKING";
  const auto result = orders_.Cancel(id, "User requested cancellation");
  if (!allowed) {
    ExpectError(result, 409, "/orders/" + id);
    EXPECT_EQ(RequireJson(orders_.Get(id), 200), before);
    return;
  }
  ExpectNoContent(result);
  const auto after = RequireJson(orders_.Get(id), 200);
  RequireContract(contracts::Order(after));
  auto expected = before;
  expected["status"] = "CANCELLED";
  expected["cancellationReason"] = "User requested cancellation";
  EXPECT_EQ(after, expected);
}
INSTANTIATE_TEST_SUITE_P(AllStatuses, CancellationByStatus,
                         ::testing::ValuesIn(data::kOrderStatuses),
                         [](const auto &case_info) { return std::string{case_info.param}; });

class CancelOrder : public ApiFixture {};
TEST_F(CancelOrder, RepeatedCancellationPreservesOriginalReason) {
  const auto id = CreateOrder().at("id").get<std::string>();
  ExpectNoContent(orders_.Cancel(id, "  Ошибка заказа & адреса?  "));
  ExpectNoContent(orders_.Cancel(id, "Ошибка заказа & адреса?"));
  ExpectError(orders_.Cancel(id, "Another reason"), 409, "/orders/" + id);
  EXPECT_EQ(RequireJson(orders_.Get(id), 200).at("cancellationReason"), "Ошибка заказа & адреса?");
}
TEST_F(CancelOrder, AcceptsMaximumReasonLength) {
  const auto id = CreateOrder().at("id").get<std::string>();
  const std::string reason(1000, 'x');
  ExpectNoContent(orders_.Cancel(id, reason));
  EXPECT_EQ(RequireJson(orders_.Get(id), 200).at("cancellationReason"), reason);
}
TEST_F(CancelOrder, UnknownOrderReturnsNotFound) {
  ExpectError(orders_.Cancel(data::kMissingOrderId, "Mistake"), 404,
              "/orders/" + std::string{data::kMissingOrderId});
}
TEST_F(CancelOrder, InvalidUuidReturnsBadRequest) {
  ExpectError(orders_.Cancel("invalid", "Mistake"), 400, "/orders/invalid");
}

struct ReasonCase {
  std::string name_;
  std::optional<std::string> reason_;
};
void PrintTo(const ReasonCase &value, std::ostream *output) {
  *output << value.name_;
}

class InvalidCancellationReason : public ApiFixture,
                                  public ::testing::WithParamInterface<ReasonCase> {};
TEST_P(InvalidCancellationReason, RejectsReasonAndPreservesOrder) {
  const auto before = CreateOrder();
  const auto id = before.at("id").get<std::string>();
  const auto &reason = GetParam().reason_;
  const auto view = reason ? std::optional<std::string_view>{*reason} : std::nullopt;
  ExpectError(orders_.Cancel(id, view), 400, "/orders/" + id);
  EXPECT_EQ(RequireJson(orders_.Get(id), 200), before);
}
INSTANTIATE_TEST_SUITE_P(Validation, InvalidCancellationReason,
                         ::testing::Values(ReasonCase{"Missing", std::nullopt},
                                           ReasonCase{"Empty", ""}, ReasonCase{"Blank", " \t\n "},
                                           ReasonCase{"TooLong", std::string(1001, 'x')}),
                         [](const auto &case_info) { return case_info.param.name_; });
}  // namespace
}  // namespace pizza::testing
