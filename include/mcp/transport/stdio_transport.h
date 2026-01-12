#pragma once
#include "mcp/transport/transport.h"
#include <atomic>
#include <mutex>
#include <thread>
#include <cstddef>

namespace mcp::transport {

class StdioTransport final : public Transport {
public:
  struct Options {
    std::size_t max_line_bytes = 1024 * 1024;
  };

  // NOTE: no default argument — avoids Clang default-init bug
  StdioTransport();
  explicit StdioTransport(Options opt);
  ~StdioTransport() override;

  void start(MessageHandler on_message) override;
  void send(const nlohmann::json& msg) override;
  void stop() override;

private:
  Options opt_;
  std::atomic<bool> running_{false};
  std::thread reader_;
  std::mutex write_mu_;
  MessageHandler handler_;
};

} // namespace mcp::transport
