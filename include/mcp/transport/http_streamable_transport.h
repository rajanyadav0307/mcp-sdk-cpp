#pragma once
#include "mcp/transport/transport.h"
#include <atomic>
#include <memory>
#include <string>
#include <mutex>
#include <cstddef>

namespace mcp::transport {

class HttpStreamableTransport final : public Transport {
public:
  struct Options {
    std::string bind_host = "127.0.0.1";
    int port = 8080;
    std::string path = "/mcp";
    std::string allowed_origin = "";
    std::string bearer_token = "";
    std::size_t max_body_bytes = 1024 * 1024;
  };

  explicit HttpStreamableTransport(Options opt);
  ~HttpStreamableTransport() override;

  void start(MessageHandler on_message) override;
  void send(const nlohmann::json& msg) override;
  void stop() override;

private:
  Options opt_;
  std::atomic<bool> running_{false};
  MessageHandler handler_;

  std::mutex resp_mu_;
  nlohmann::json pending_response_;
  bool has_pending_{false};

  struct Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace mcp::transport
