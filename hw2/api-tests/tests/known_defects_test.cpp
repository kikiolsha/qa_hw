#include "support/api_fixture.hpp"

namespace pizza::testing {
namespace {
class KnownDefects : public ApiFixture {};

TEST_F(KnownDefects, MalformedJsonShouldReturnBadRequest) {
  RecordProperty("knownBug", "BUG-001: malformed JSON is handled as an internal error");
  ExpectError(orders_.CreateRaw("{broken"), 400, "/orders");
}
TEST_F(KnownDefects, MissingStatusShouldReturnBadRequest) {
  RecordProperty("knownBug", "BUG-002: missing status causes NullPointerException");
  const auto id = CreateOrder().at("id").get<std::string>();
  ExpectError(orders_.ChangeStatusBody(id, Json::object()), 400, "/orders/" + id + "/status");
}
TEST_F(KnownDefects, IllegalWorkflowTransitionShouldReturnConflict) {
  RecordProperty("knownBug", "BUG-003: workflow does not translate IllegalStateException");
  const auto step = RequireJson(workflow_.Create(data::CreateOrderPayload{}), 200);
  const auto id = step.at("orderId").get<std::string>();
  ExpectError(workflow_.Execute(id, WorkflowAction::kDeliver), 409,
              "/seminar/workflow/orders/" + id + "/deliver");
}
}  // namespace
}  // namespace pizza::testing
