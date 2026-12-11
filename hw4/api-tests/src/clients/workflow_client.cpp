#include "clients/workflow_client.hpp"

#include <format>
#include <utility>

namespace pizza::testing {
namespace {
std::string_view Endpoint(WorkflowAction action) {
  switch (action) {
  case WorkflowAction::kReceivePayment:
    return "payment-received";
  case WorkflowAction::kStartCooking:
    return "start-cooking";
  case WorkflowAction::kAssignCourier:
    return "assign-courier";
  case WorkflowAction::kDeliver:
    return "deliver";
  }
  std::unreachable();
}
}  // namespace

HttpResult WorkflowClient::Execute(std::string_view id, WorkflowAction action) const {
  return http_.Send(
      {HttpMethod::kPost,
       std::format("/seminar/workflow/orders/{}/{}", EncodeUrlComponent(id), Endpoint(action)),
       std::nullopt});
}
HttpResult WorkflowClient::Board(std::string_view id) const {
  return http_.Send({HttpMethod::kGet,
                     std::format("/seminar/workflow/orders/{}/board", EncodeUrlComponent(id)),
                     std::nullopt});
}

}  // namespace pizza::testing
