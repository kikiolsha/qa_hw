#pragma once

#include <expected>
#include <string>

namespace pizza::testing {

enum class ErrorKind { kConfiguration, kTransport, kInvalidJson, kUnexpectedResponse, kReporting };

struct Error {
  ErrorKind kind_;
  std::string message_;
};

template <typename Value> using Result = std::expected<Value, Error>;

}  // namespace pizza::testing
