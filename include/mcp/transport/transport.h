#pragma once
#include <functional>
#include <memory>
#include <nlohmann/json.hpp>

namespace mcp::transport {

using MessageHandler = std::function<void(const nlohmann::json&)>;

class Transport {
public:
  virtual ~Transport() = default;
  virtual void start(MessageHandler on_message) = 0;
  virtual void send(const nlohmann::json& msg) = 0;
  virtual void stop() = 0;
};

using TransportPtr = std::unique_ptr<Transport>;

} // namespace mcp::transport
