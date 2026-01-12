#pragma once
#include <chrono>
#include <cstddef>

namespace mcp::protocol {

struct ServerOptions {
  std::chrono::milliseconds tool_timeout{5000}; // 0 disables
  double rate_tokens_per_sec{50.0};
  double rate_burst{100.0};
  std::size_t max_message_bytes{1024 * 1024};
  bool strict_tool_schema{false};
};

} // namespace mcp::protocol
