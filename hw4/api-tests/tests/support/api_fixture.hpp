#pragma once

#include "clients/orders_client.hpp"
#include "clients/workflow_client.hpp"
#include "contracts/response_contracts.hpp"
#include "data/order_data.hpp"

#include <gtest/gtest.h>
#include <source_location>
#include <stdexcept>
#include <utility>

namespace pizza::testing {

template <typename Value> [[nodiscard]] Value RequireValue(Result<Value> result) {
  if (!result)
    throw std::runtime_error(result.error().message_);
  return std::move(*result);
}

void RequireContract(Result<void> result);
[[nodiscard]] HttpResponse
RequireResponse(HttpResult result, long expected_status,
                std::source_location location = std::source_location::current());
[[nodiscard]] Json RequireJson(HttpResult result, long expected_status,
                               std::source_location location = std::source_location::current());
void ExpectError(HttpResult result, long expected_status, std::string_view path,
                 std::source_location location = std::source_location::current());
void ExpectNoContent(HttpResult result);

class ApiFixture : public ::testing::Test {
protected:
  void SetUp() override;
  [[nodiscard]] Json CreateOrder(const data::CreateOrderPayload &payload = {}) const;
  [[nodiscard]] Json CreateOrderInStatus(std::string_view status) const;

  HttpClient http_{TestConfig{}};
  OrdersClient orders_{http_};
  WorkflowClient workflow_{http_};
};

}  // namespace pizza::testing
