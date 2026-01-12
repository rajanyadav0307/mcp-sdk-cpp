#include "mcp/transport/stdio_transport.h"
#include <iostream>
#include <string>
#include <algorithm>

namespace mcp::transport {

// Delegating default constructor
StdioTransport::StdioTransport()
  : StdioTransport(Options{}) {}

StdioTransport::StdioTransport(Options opt)
  : opt_(opt) {}

StdioTransport::~StdioTransport() {
  stop();
}

void StdioTransport::start(MessageHandler on_message) {
  handler_ = std::move(on_message);
  running_.store(true);

  reader_ = std::thread([this]() {
    std::string line;
    while (running_.load()) {
      if (!std::getline(std::cin, line)) break;
      if (line.empty()) continue;
      if (line.size() > opt_.max_line_bytes) continue;

      try {
        auto j = nlohmann::json::parse(line);
        if (handler_) handler_(j);
      } catch (...) {
        // ignore malformed input
      }
    }
    running_.store(false);
  });
}

void StdioTransport::send(const nlohmann::json& msg) {
  auto s = msg.dump();
  s.erase(std::remove(s.begin(), s.end(), '\n'), s.end());
  if (s.size() > opt_.max_line_bytes) return;

  std::lock_guard<std::mutex> lk(write_mu_);
  std::cout << s << "\n";
  std::cout.flush();
}

void StdioTransport::stop() {
  if (!running_.exchange(false)) return;
  if (reader_.joinable()) reader_.join();
}

} // namespace mcp::transport
