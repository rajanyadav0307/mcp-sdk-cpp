#pragma once
#include <functional>

namespace mcp::protocol {

class CancellationToken {
public:
  CancellationToken() = default;
  explicit CancellationToken(std::function<bool()> is_cancelled) : is_cancelled_(std::move(is_cancelled)) {}
  bool cancelled() const { return is_cancelled_ ? is_cancelled_() : false; }
private:
  std::function<bool()> is_cancelled_;
};

} // namespace mcp::protocol
