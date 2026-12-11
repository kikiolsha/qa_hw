#include "support/api_fixture.hpp"

#include <algorithm>
#include <format>

namespace pizza::testing {
namespace {
struct TransitionCase {
  std::string from_;
  std::string to_;
  bool allowed_;
};
void PrintTo(const TransitionCase &value, std::ostream *output) {
  *output << value.from_ + " -> " + value.to_;
}

std::vector<TransitionCase> transitions() {
  const std::vector<std::pair<std::string_view, std::string_view>> allowed{
      {"CREATED", "PAID"},
      {"CREATED", "CANCELLED"},
      {"PAID", "COOKING"},
      {"PAID", "CANCELLED"},
      {"COOKING", "OUT_FOR_DELIVERY"},
      {"COOKING", "CANCELLED"},
      {"OUT_FOR_DELIVERY", "DELIVERED"}};
  std::vector<TransitionCase> cases;
  for (const auto from : data::kOrderStatuses) {
    for (const auto to : data::kOrderStatuses) {
      cases.push_back(
          {std::string{from}, std::string{to}, std::ranges::any_of(allowed, [=](const auto &edge) {
             return edge.first == from && edge.second == to;
           })});
    }
  }
  return cases;
}

class StatusTransition : public ApiFixture, public ::testing::WithParamInterface<TransitionCase> {};
TEST_P(StatusTransition, AppliesOnlyAllowedTransitions) {
  const auto &test_case = GetParam();
  const auto before = CreateOrderInStatus(test_case.from_);
  const auto id = before.at("id").get<std::string>();
  const auto result = orders_.ChangeStatus(id, test_case.to_);
  if (!test_case.allowed_) {
    ExpectError(result, 409, std::format("/orders/{}/status", id));
    EXPECT_EQ(RequireJson(orders_.Get(id), 200), before);
    return;
  }
  const auto updated = RequireJson(result, 200);
  RequireContract(contracts::Order(updated));
  auto expected = before;
  expected["status"] = test_case.to_;
  EXPECT_EQ(updated, expected);
  EXPECT_EQ(RequireJson(orders_.Get(id), 200), updated);
}
INSTANTIATE_TEST_SUITE_P(AllStatusPairs, StatusTransition, ::testing::ValuesIn(transitions()),
                         [](const auto &case_info) {
                           return case_info.param.from_ + "_To_" + case_info.param.to_;
                         });

class ChangeStatus : public ApiFixture {};
TEST_F(ChangeStatus, RejectsUnknownStatusWithoutChangingOrder) {
  const auto order = CreateOrder();
  const auto id = order.at("id").get<std::string>();
  ExpectError(orders_.ChangeStatus(id, "UNKNOWN"), 400, std::format("/orders/{}/status", id));
  EXPECT_EQ(RequireJson(orders_.Get(id), 200), order);
}
TEST_F(ChangeStatus, NormalizesStatusText) {
  const auto id = CreateOrder().at("id").get<std::string>();
  EXPECT_EQ(RequireJson(orders_.ChangeStatus(id, " paid "), 200).at("status"), "PAID");
}
TEST_F(ChangeStatus, RejectsMissingOrder) {
  ExpectError(orders_.ChangeStatus(data::kMissingOrderId, "PAID"), 404,
              std::format("/orders/{}/status", data::kMissingOrderId));
}
TEST_F(ChangeStatus, RejectsInvalidUuid) {
  ExpectError(orders_.ChangeStatus("invalid", "PAID"), 400, "/orders/invalid/status");
}
}  // namespace
}  // namespace pizza::testing
