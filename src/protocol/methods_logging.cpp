#include "mcp/protocol/server.h"
#include "mcp/types/errors.h"

namespace mcp::protocol {

void install_logging_handlers(Server& server, Dispatcher& d) {
  d.on_request("logging/setLevel", [&server](const mcp::jsonrpc::Request& req) -> nlohmann::json {
    std::lock_guard<std::mutex> lk(server.mu_);
    if (!server.session_.initialized()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidRequest, "Not initialized");
    if (!req.params.is_object() || !req.params.contains("level") || !req.params["level"].is_string()) {
      throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, "logging/setLevel.params.level must be string");
    }
    if (server.logger_) {
      server.logger_->log(mcp::features::LogLevel::Info, nlohmann::json{
        {"type","logging/setLevel"},
        {"level", req.params["level"]}
      });
    }
    return nlohmann::json::object();
  });
}

} // namespace mcp::protocol
