#include "mcp/protocol/dispatcher.h"

namespace mcp::protocol {

void Dispatcher::on_request(const std::string& method, RequestHandler h) { req_[method] = std::move(h); }
void Dispatcher::on_notification(const std::string& method, NotificationHandler h) { notif_[method] = std::move(h); }

nlohmann::json Dispatcher::dispatch_request(const mcp::jsonrpc::Request& r) const {
  auto it = req_.find(r.method);
  if (it == req_.end()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::MethodNotFound, "Method not found: " + r.method);
  return it->second(r);
}

void Dispatcher::dispatch_notification(const mcp::jsonrpc::Notification& n) const {
  auto it = notif_.find(n.method);
  if (it == notif_.end()) return; // ignore unknown notifications
  it->second(n);
}

} // namespace mcp::protocol
