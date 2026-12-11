#pragma once

#include "http/http_client.hpp"

namespace pizza::testing {

enum class WorkflowAction { kReceivePayment, kStartCooking, kAssignCourier, kDeliver };

class WorkflowClient {
public:
  explicit WorkflowClient(const HttpClient &http) : http_(http) {}

  template <JsonSerializable Payload>
  [[nodiscard]] HttpResult Create(const Payload &payload) const {
    return http_.SendJson(HttpMethod::kPost, "/seminar/workflow/orders", payload);
  }

  [[nodiscard]] HttpResult Execute(std::string_view id, WorkflowAction action) const;
  [[nodiscard]] HttpResult Board(std::string_view id) const;

private:
  const HttpClient &http_;
};

}  // namespace pizza::testing
