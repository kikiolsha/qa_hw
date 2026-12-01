#include "contracts/response_contracts.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <ranges>

namespace pizza::testing::contracts {
namespace {
constexpr std::array kStatuses{"CREATED",          "PAID",      "COOKING",
                               "OUT_FOR_DELIVERY", "DELIVERED", "CANCELLED"};
constexpr std::array kSizes{"SMALL", "MEDIUM", "LARGE"};

template <typename Range> bool Contains(const Range &values, const Json &value) {
  return value.is_string() &&
         std::ranges::any_of(values, [&](const auto &candidate) { return value == candidate; });
}

class Contract {
public:
  explicit Contract(const Json &body) : body_(body) {}

  template <std::predicate<const Json &> Predicate>
  void Field(std::string_view pointer, Predicate predicate, std::string_view description) {
    if (!result_)
      return;
    const Json::json_pointer path{std::string{pointer}};
    if (!body_.contains(path) || !predicate(body_.at(path))) {
      result_ = std::unexpected(Error{ErrorKind::kUnexpectedResponse,
                                      std::format("{}: expected {}", pointer, description)});
    }
  }

  [[nodiscard]] Result<void> Check() const {
    return result_;
  }

private:
  const Json &body_;
  Result<void> result_{};
};

constexpr auto kNullableText = [](const Json &value) {
  return value.is_null() || value.is_string();
};
constexpr auto kNonemptyText = [](const Json &value) {
  return value.is_string() && !value.get_ref<const std::string &>().empty();
};
constexpr auto kUuid = [](const Json &value) {
  return value.is_string() && IsUuid(value.get_ref<const std::string &>());
};

void SummaryFields(Contract &contract) {
  contract.Field("/id", kUuid, "UUID string");
  contract.Field(
      "/totalAmount", [](const Json &v) { return v.is_number() && v >= 0; }, "nonnegative number");
  contract.Field("/currency", [](const Json &v) { return v == "EUR"; }, "EUR");
  contract.Field(
      "/deliveryZone", [](const Json &v) { return v == "CENTER" || v == "OUTSKIRTS"; },
      "delivery zone");
}
}  // namespace

bool IsUuid(std::string_view value) {
  if (value.size() != 36)
    return false;
  return std::ranges::all_of(std::views::iota(std::size_t{0}, value.size()), [&](auto index) {
    if (index == 8 || index == 13 || index == 18 || index == 23)
      return value[index] == '-';
    const char c = value[index];
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
  });
}

Result<void> Order(const Json &body) {
  Contract contract{body};
  SummaryFields(contract);
  contract.Field("/status", [](const Json &v) { return Contains(kStatuses, v); }, "order status");
  for (const auto field : {"city", "street", "house", "postcode"}) {
    contract.Field(std::format("/address/{}", field), kNonemptyText, "nonempty string");
  }
  contract.Field("/address/apartment", kNullableText, "string or null");
  contract.Field("/cancellationReason", kNullableText, "string or null");
  contract.Field(
      "/items", [](const Json &v) { return v.is_array() && !v.empty(); }, "nonempty array");
  if (!contract.Check())
    return contract.Check();
  for (const auto index : std::views::iota(std::size_t{0}, body.at("items").size())) {
    const auto prefix = std::format("/items/{}", index);
    contract.Field(prefix + "/name", kNonemptyText, "nonempty string");
    contract.Field(
        prefix + "/size", [](const Json &v) { return Contains(kSizes, v); }, "pizza size");
    contract.Field(
        prefix + "/qty", [](const Json &v) { return v.is_number_integer() && v > 0; },
        "positive integer");
  }
  return contract.Check();
}

Result<void> OrderList(const Json &body) {
  if (!body.is_array())
    return std::unexpected(Error{ErrorKind::kUnexpectedResponse, "Expected an orders array"});
  for (const auto &item : body) {
    Contract contract{item};
    SummaryFields(contract);
    contract.Field("/status", [](const Json &v) { return Contains(kStatuses, v); }, "order status");
    if (!contract.Check())
      return contract.Check();
  }
  return {};
}

Result<void> ApiError(const Json &body, long expected_status, std::string_view path) {
  Contract contract{body};
  contract.Field(
      "/timestamp",
      [](const Json &v) { return v.is_string() && v.get_ref<const std::string &>().contains('T'); },
      "timestamp string");
  contract.Field(
      "/status", [=](const Json &v) { return v.is_number_integer() && v == expected_status; },
      "matching HTTP status");
  contract.Field("/error", kNonemptyText, "error name");
  contract.Field("/message", kNonemptyText, "error message");
  contract.Field("/path", [=](const Json &v) { return v == path; }, "matching request path");
  return contract.Check();
}

Result<void> Board(const Json &body) {
  Contract contract{body};
  SummaryFields(contract);
  contract.Field(
      "/currentStatus", [](const Json &v) { return Contains(kStatuses, v); }, "order status");
  for (const auto field : {"paymentReceived", "cookingStarted", "courierAssigned", "delivered"}) {
    contract.Field(
        std::format("/{}", field), [](const Json &v) { return v.is_boolean(); }, "boolean");
  }
  contract.Field("/nextSuggestedCommand", kNonemptyText, "next command");
  return contract.Check();
}

Result<void> WorkflowStep(const Json &body) {
  Contract contract{body};
  contract.Field("/orderId", kUuid, "UUID string");
  contract.Field(
      "/currentStatus", [](const Json &v) { return Contains(kStatuses, v); }, "order status");
  for (const auto field :
       {"executedCommand", "emittedEvent", "policyName", "suggestedNextCommand", "explanation"}) {
    contract.Field(std::format("/{}", field), kNonemptyText, "nonempty string");
  }
  contract.Field("/board", [](const Json &v) { return v.is_object(); }, "board object");
  return contract.Check().and_then([&] { return Board(body.at("board")); });
}

}  // namespace pizza::testing::contracts
