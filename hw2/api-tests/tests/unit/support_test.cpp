#include "config/test_config.hpp"
#include "contracts/response_contracts.hpp"
#include "data/order_data.hpp"

#include <gtest/gtest.h>

namespace pizza::testing {
namespace {
TEST(Configuration, RejectsInvalidAndUnboundedTimeouts) {
  for (const auto value : {"", "0", "-1", "500ms", " 500", "300001", "99999999999999999999999"}) {
    EXPECT_FALSE(TestConfig::ParseTimeout(value)) << value;
  }
  ASSERT_TRUE(TestConfig::ParseTimeout("5000"));
  EXPECT_EQ(TestConfig::ParseTimeout("5000")->count(), 5000);
}
TEST(Configuration, RejectsInvalidUrlAndTimeoutOrdering) {
  for (const auto url : {"", "localhost:8080", "ftp://localhost", "http://", "http:///orders",
                         "http://localhost?x=1"}) {
    auto config = TestConfig{};
    config.base_url_ = url;
    EXPECT_FALSE(config.Validate()) << url;
  }
  auto config = TestConfig{};
  config.connect_timeout_ = std::chrono::milliseconds{6000};
  EXPECT_FALSE(config.Validate());
  EXPECT_TRUE(TestConfig{}.Validate());
}
TEST(UrlEncoding, EscapesQueryDelimitersAndUtf8Bytes) {
  EXPECT_EQ(EncodeUrlComponent("a &b?=/#"), "a%20%26b%3F%3D%2F%23");
  EXPECT_EQ(EncodeUrlComponent("Ошибка"), "%D0%9E%D1%88%D0%B8%D0%B1%D0%BA%D0%B0");
  EXPECT_EQ(EncodeUrlComponent("a-Z_1.~"), "a-Z_1.~");
}
TEST(JsonResponse, DistinguishesValidJsonFromEmptyOrMalformedBody) {
  EXPECT_FALSE((HttpResponse{.status_code_ = 0, .headers_ = {}, .body_ = ""}.ParseJson()));
  EXPECT_FALSE((HttpResponse{.status_code_ = 0, .headers_ = {}, .body_ = "{broken"}.ParseJson()));
  const auto response =
      HttpResponse{.status_code_ = 0, .headers_ = {}, .body_ = R"({"status":"CREATED"})"}
          .ParseJson();
  ASSERT_TRUE(response);
  EXPECT_EQ(response->at("status"), "CREATED");
}
TEST(OrderContract, RejectsMalformedNestedDataAndWrongTypes) {
  Json body = {{"id", data::kMissingOrderId},
               {"address", data::Address{}},
               {"items", Json(data::CreateOrderPayload{}.items_)},
               {"status", "CREATED"},
               {"totalAmount", 10.0},
               {"currency", "EUR"},
               {"deliveryZone", "CENTER"},
               {"cancellationReason", nullptr}};
  ASSERT_TRUE(contracts::Order(body));
  for (const auto &[pointer, value] :
       std::vector<std::pair<std::string, Json>>{{"/id", "invalid"},
                                                 {"/totalAmount", "10"},
                                                 {"/items/0/qty", 1.5},
                                                 {"/items/0/size", "HUGE"},
                                                 {"/address/city", nullptr},
                                                 {"/status", "UNKNOWN"}}) {
    auto invalid = body;
    invalid[Json::json_pointer{pointer}] = value;
    const auto result = contracts::Order(invalid);
    ASSERT_FALSE(result) << pointer;
    EXPECT_TRUE(result.error().message_.contains(pointer));
  }
  body.erase("items");
  EXPECT_FALSE(contracts::Order(body));
  EXPECT_FALSE(contracts::Order(Json::array()));
}
TEST(OrderListContract, AllowsEmptyListButRejectsInvalidEntries) {
  EXPECT_TRUE(contracts::OrderList(Json::array()));
  EXPECT_FALSE(contracts::OrderList(Json::object()));
  EXPECT_FALSE(contracts::OrderList(Json::array({{{"id", "invalid"}}})));
}
TEST(WorkflowContract, RejectsMissingBoardWithoutThrowing) {
  EXPECT_FALSE(contracts::WorkflowStep(Json::object()));
  EXPECT_FALSE(contracts::Board(Json::array()));
}
TEST(ErrorContract, RequiresMatchingStatusAndPath) {
  const Json body{{"timestamp", "2026-12-01T12:00:00Z"},
                  {"status", 404},
                  {"error", "Not Found"},
                  {"message", "Order not found"},
                  {"path", "/orders/id"}};
  EXPECT_TRUE(contracts::ApiError(body, 404, "/orders/id"));
  EXPECT_FALSE(contracts::ApiError(body, 400, "/orders/id"));
  EXPECT_FALSE(contracts::ApiError(body, 404, "/other"));
}
}  // namespace
}  // namespace pizza::testing
