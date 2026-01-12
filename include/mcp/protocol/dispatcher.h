#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>
#include "mcp/jsonrpc/message.h"
#include "mcp/types/errors.h"

namespace mcp::protocol {

using RequestHandler = std::function<nlohmann::json(const mcp::jsonrpc::Request&)>;
using NotificationHandler = std::function<void(const mcp::jsonrpc::Notification&)>;

class Dispatcher {
public:
  void on_request(const std::string& method, RequestHandler h);
  void on_notification(const std::string& method, NotificationHandler h);

  nlohmann::json dispatch_request(const mcp::jsonrpc::Request& r) const;
  void dispatch_notification(const mcp::jsonrpc::Notification& n) const;

private:
  std::unordered_map<std::string, RequestHandler> req_;
  std::unordered_map<std::string, NotificationHandler> notif_;
};

} // namespace mcp::protocol
