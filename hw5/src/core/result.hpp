#pragma once

#include <expected>
#include <string>

namespace qa::web {

enum class ErrorKind { kConfiguration, kTransport, kProtocol, kNoSuchElement, kTimeout };

struct Error {
  ErrorKind kind_;
  std::string message_;
};

template <typename Value> using Result = std::expected<Value, Error>;

}  // namespace qa::web
