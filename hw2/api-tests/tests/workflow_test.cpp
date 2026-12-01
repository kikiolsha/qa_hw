#include "support/api_fixture.hpp"

#include <format>

namespace pizza::testing {
namespace {
class Workflow : public ApiFixture {};

TEST_F(Workflow, CompletesDeliveryWithEventsAndConsistentBoard) {
  auto step = RequireJson(workflow_.Create(data::MixedOrder()), 200);
  RequireContract(contracts::WorkflowStep(step));
  const auto id = step.at("orderId").get<std::string>();
  EXPECT_EQ(step.at("executedCommand"), "CreateOrder");
  EXPECT_EQ(step.at("emittedEvent"), "OrderCreated");
  EXPECT_EQ(step.at("currentStatus"), "CREATED");
  EXPECT_EQ(step.at("suggestedNextCommand"), "ReceivePayment");
  EXPECT_EQ(step.at("board").at("totalAmount"), 32.0);
  EXPECT_EQ(RequireJson(workflow_.Board(id), 200), step.at("board"));
  struct ExpectedStep {
    WorkflowAction action_;
    std::string_view command_;
    std::string_view event_;
    std::string_view status_;
    std::string_view policy_;
    std::string_view next_;
    std::array<bool, 4> flags_;
  };
  const std::array steps{ExpectedStep{WorkflowAction::kReceivePayment,
                                      "ReceivePayment",
                                      "PaymentReceived",
                                      "PAID",
                                      "KitchenStartPolicy",
                                      "StartCooking",
                                      {true, false, false, false}},
                         ExpectedStep{WorkflowAction::kStartCooking,
                                      "StartCooking",
                                      "CookingStarted",
                                      "COOKING",
                                      "CourierAssignmentPolicy",
                                      "AssignCourier",
                                      {true, true, false, false}},
                         ExpectedStep{WorkflowAction::kAssignCourier,
                                      "AssignCourier",
                                      "CourierAssigned",
                                      "OUT_FOR_DELIVERY",
                                      "DeliveryCompletionPolicy",
                                      "DeliverOrder",
                                      {true, true, true, false}},
                         ExpectedStep{WorkflowAction::kDeliver,
                                      "DeliverOrder",
                                      "OrderDelivered",
                                      "DELIVERED",
                                      "WorkflowCompleted",
                                      "None",
                                      {true, true, true, true}}};
  for (const auto &expected : steps) {
    SCOPED_TRACE(expected.command_);
    step = RequireJson(workflow_.Execute(id, expected.action_), 200);
    RequireContract(contracts::WorkflowStep(step));
    EXPECT_EQ(step.at("orderId"), id);
    EXPECT_EQ(step.at("executedCommand"), expected.command_);
    EXPECT_EQ(step.at("emittedEvent"), expected.event_);
    EXPECT_EQ(step.at("currentStatus"), expected.status_);
    EXPECT_EQ(step.at("policyName"), expected.policy_);
    EXPECT_EQ(step.at("suggestedNextCommand"), expected.next_);
    const auto board = RequireJson(workflow_.Board(id), 200);
    RequireContract(contracts::Board(board));
    EXPECT_EQ(board, step.at("board"));
    EXPECT_EQ(board.at("id"), id);
    EXPECT_EQ(board.at("currentStatus"), expected.status_);
    EXPECT_EQ(board.at("nextSuggestedCommand"), expected.next_);
    EXPECT_EQ(board.at("totalAmount"), 32.0);
    constexpr std::array kFlags{"paymentReceived", "cookingStarted", "courierAssigned",
                                "delivered"};
    for (std::size_t index = 0; index < kFlags.size(); ++index) {
      EXPECT_EQ(board.at(kFlags[index]), expected.flags_[index]) << kFlags[index];
    }
    const auto order = RequireJson(orders_.Get(id), 200);
    RequireContract(contracts::Order(order));
    EXPECT_EQ(order.at("status"), expected.status_);
  }
}

TEST_F(Workflow, BoardReflectsCancellationThroughRegularApi) {
  const auto id = CreateOrderInStatus("CANCELLED").at("id").get<std::string>();
  const auto board = RequireJson(workflow_.Board(id), 200);
  RequireContract(contracts::Board(board));
  EXPECT_EQ(board.at("currentStatus"), "CANCELLED");
  EXPECT_EQ(board.at("nextSuggestedCommand"), "None");
  for (const auto field : {"paymentReceived", "cookingStarted", "courierAssigned", "delivered"}) {
    EXPECT_EQ(board.at(field), false);
  }
}

TEST_F(Workflow, UnknownBoardReturnsNotFound) {
  ExpectError(workflow_.Board(data::kMissingOrderId), 404,
              std::format("/seminar/workflow/orders/{}/board", data::kMissingOrderId));
}
TEST_F(Workflow, InvalidBoardUuidReturnsBadRequest) {
  ExpectError(workflow_.Board("invalid"), 400, "/seminar/workflow/orders/invalid/board");
}
TEST_F(Workflow, EmptyItemsReturnBadRequest) {
  Json payload = data::CreateOrderPayload{};
  payload["items"] = Json::array();
  ExpectError(workflow_.Create(payload), 400, "/seminar/workflow/orders");
}

struct MissingStepCase {
  std::string name_;
  WorkflowAction action_;
  std::string endpoint_;
};
void PrintTo(const MissingStepCase &value, std::ostream *output) {
  *output << value.name_;
}

class MissingWorkflowOrder : public ApiFixture,
                             public ::testing::WithParamInterface<MissingStepCase> {};
TEST_P(MissingWorkflowOrder, CommandReturnsNotFound) {
  ExpectError(
      workflow_.Execute(data::kMissingOrderId, GetParam().action_), 404,
      std::format("/seminar/workflow/orders/{}/{}", data::kMissingOrderId, GetParam().endpoint_));
}
INSTANTIATE_TEST_SUITE_P(
    Commands, MissingWorkflowOrder,
    ::testing::Values(MissingStepCase{"Payment", WorkflowAction::kReceivePayment,
                                      "payment-received"},
                      MissingStepCase{"Cooking", WorkflowAction::kStartCooking, "start-cooking"},
                      MissingStepCase{"Courier", WorkflowAction::kAssignCourier, "assign-courier"},
                      MissingStepCase{"Delivery", WorkflowAction::kDeliver, "deliver"}),
    [](const auto &case_info) { return case_info.param.name_; });
}  // namespace
}  // namespace pizza::testing
