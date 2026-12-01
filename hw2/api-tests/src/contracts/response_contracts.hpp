#pragma once

#include "http/http_client.hpp"

namespace pizza::testing::contracts {

[[nodiscard]] bool IsUuid(std::string_view value);
[[nodiscard]] Result<void> Order(const Json &body);
[[nodiscard]] Result<void> OrderList(const Json &body);
[[nodiscard]] Result<void> ApiError(const Json &body, long expected_status, std::string_view path);
[[nodiscard]] Result<void> Board(const Json &body);
[[nodiscard]] Result<void> WorkflowStep(const Json &body);

}  // namespace pizza::testing::contracts
