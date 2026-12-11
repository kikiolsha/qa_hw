#pragma once

#include "core/result.hpp"

#include <chrono>
#include <concepts>
#include <format>
#include <functional>
#include <string_view>
#include <thread>

namespace qa::web {

template <typename Condition>
concept WaitCondition = requires(Condition condition) {
  { std::invoke(condition) } -> std::same_as<Result<bool>>;
};

template <WaitCondition Condition>
[[nodiscard]] Result<void> WaitUntil(Condition condition, std::chrono::milliseconds timeout,
                                     std::chrono::milliseconds interval,
                                     std::string_view description) {
  const auto deadline = std::chrono::steady_clock::now() + timeout;
  while (true) {
    auto ready = std::invoke(condition);
    if (!ready)
      return std::unexpected(ready.error());
    if (*ready)
      return {};
    if (std::chrono::steady_clock::now() >= deadline)
      break;
    std::this_thread::sleep_for(interval);
  }
  return std::unexpected(
      Error{ErrorKind::kTimeout, std::format("Timed out waiting for {}", description)});
}

}  // namespace qa::web
