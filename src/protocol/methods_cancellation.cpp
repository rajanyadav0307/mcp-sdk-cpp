#include "mcp/protocol/server.h"

namespace mcp::protocol {

// Spec refers to CancelledNotification in Streamable HTTP section.
// We'll expose a notification that allows clients to cancel an in-flight request by id.
// Method name used here: notifications/cancelled (commonly used in MCP schema).
void install_cancellation_handlers(Server& server, Dispatcher& d) {
  d.on_notification("notifications/cancelled", [&server](const mcp::jsonrpc::Notification& n) {
    std::lock_guard<std::mutex> lk(server.mu_);
    if (!n.params.is_object()) return;
    // params: { requestId: string }
    if (n.params.contains("requestId") && n.params["requestId"].is_string()) {
      server.session_.cancels().cancel(n.params["requestId"].get<std::string>());
    }
  });
}

} // namespace mcp::protocol
