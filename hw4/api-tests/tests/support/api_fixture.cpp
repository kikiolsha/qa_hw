#include "support/api_fixture.hpp"

#include "reporting/allure_reporter.hpp"

#include <format>

namespace pizza::testing {

void RequireContract(Result<void> result) {
  if (!result)
    throw std::runtime_error(result.error().message_);
}

HttpResponse RequireResponse(HttpResult result, long expected_status,
                             std::source_location location) {
  auto response = RequireValue(std::move(result));
  if (response.status_code_ != expected_status) {
    throw std::runtime_error(std::format("{}:{}: expected HTTP {}, got {}. Body: {}",
                                         location.file_name(), location.line(), expected_status,
                                         response.status_code_, response.body_));
  }
  return response;
}

Json RequireJson(HttpResult result, long expected_status, std::source_location location) {
  const auto response = RequireResponse(std::move(result), expected_status, location);
  if (!response.Header("content-type").starts_with("application/json")) {
    throw std::runtime_error("Expected application/json Content-Type");
  }
  return RequireValue(response.ParseJson());
}

void ExpectError(HttpResult result, long expected_status, std::string_view path,
                 std::source_location location) {
  RequireContract(contracts::ApiError(RequireJson(std::move(result), expected_status, location),
                                      expected_status, path));
}

void ExpectNoContent(HttpResult result) {
  EXPECT_TRUE(RequireResponse(std::move(result), 204).body_.empty());
}

void ApiFixture::SetUp() {
  http_ = HttpClient{RequireValue(TestConfig::FromEnvironment()),
                     reporting::AllureReporter::RecordExchange};
}

Json ApiFixture::CreateOrder(const data::CreateOrderPayload &payload) const {
  auto order = RequireJson(orders_.Create(payload), 201);
  RequireContract(contracts::Order(order));
  return order;
}

Json ApiFixture::CreateOrderInStatus(std::string_view status) const {
  auto order = CreateOrder();
  const auto id = order.at("id").get<std::string>();
  if (status == "CREATED")
    return order;
  if (status == "CANCELLED") {
    ExpectNoContent(orders_.Cancel(id, "Fixture cancellation"));
    return RequireJson(orders_.Get(id), 200);
  }
  for (const auto next : {"PAID", "COOKING", "OUT_FOR_DELIVERY", "DELIVERED"}) {
    order = RequireJson(orders_.ChangeStatus(id, next), 200);
    if (next == status)
      return order;
  }
  throw std::invalid_argument(std::format("Unsupported fixture status: {}", status));
}

}  // namespace pizza::testing
