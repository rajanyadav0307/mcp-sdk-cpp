#pragma once
#include "mcp/transport/transport.h"
#include <vector>
#include <mutex>

namespace test {

class TestTransport final : public mcp::transport::Transport {
public:
  void start(mcp::transport::MessageHandler on_message) override { handler_ = std::move(on_message); }
  void send(const nlohmann::json& msg) override { std::lock_guard<std::mutex> lk(mu_); out_.push_back(msg); }
  void stop() override {}

  void inject(const nlohmann::json& msg) { if (handler_) handler_(msg); }
  std::vector<nlohmann::json> drain() { std::lock_guard<std::mutex> lk(mu_); auto t = out_; out_.clear(); return t; }

private:
  mcp::transport::MessageHandler handler_;
  std::mutex mu_;
  std::vector<nlohmann::json> out_;
};

} // namespace test
