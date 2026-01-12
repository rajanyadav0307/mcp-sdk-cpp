#include "mcp/protocol/server.h"
#include "mcp/version.h"
#include "mcp/types/errors.h"

namespace mcp::protocol {

static bool is_supported_protocol(const std::string& v) {
  // For this SDK, support latest only (extend as needed).
  return v == MCP_CPP_PROTOCOL_VERSION;
}

void install_lifecycle_handlers(Server& server, Dispatcher& d) {
  d.on_request("initialize", [&server](const mcp::jsonrpc::Request& r) -> nlohmann::json {
    std::lock_guard<std::mutex> lk(server.mu_);

    if (!r.params.is_object()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, "initialize.params must be object");
    if (!r.params.contains("protocolVersion") || !r.params["protocolVersion"].is_string()) {
      throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, "initialize.params.protocolVersion must be string");
    }
    const auto pv = r.params["protocolVersion"].get<std::string>();
    if (!is_supported_protocol(pv)) {
      throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, "Unsupported protocolVersion", nlohmann::json{{"supported", MCP_CPP_PROTOCOL_VERSION}});
    }

    if (!r.params.contains("capabilities") || !r.params["capabilities"].is_object()) {
      throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, "initialize.params.capabilities must be object");
    }
    if (!r.params.contains("clientInfo") || !r.params["clientInfo"].is_object()) {
      throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, "initialize.params.clientInfo must be object");
    }

    server.session_.set_protocol_version(pv);
    server.session_.set_initialized(true);

    // Negotiate listChanged capabilities (client declares which it supports; server declares which it will emit).
    // For now, server can emit list_changed notifications when enabled.
    const auto& caps = r.params["capabilities"];
    if (caps.contains("tools") && caps["tools"].is_object() && caps["tools"].value("listChanged", false)) {
      server.session_.caps().tools_list_changed = true;
    }
    if (caps.contains("resources") && caps["resources"].is_object() && caps["resources"].value("listChanged", false)) {
      server.session_.caps().resources_list_changed = true;
    }
    if (caps.contains("prompts") && caps["prompts"].is_object() && caps["prompts"].value("listChanged", false)) {
      server.session_.caps().prompts_list_changed = true;
    }
    if (caps.contains("logging")) {
      server.session_.caps().logging = true;
    }

    nlohmann::json result;
    result["protocolVersion"] = MCP_CPP_PROTOCOL_VERSION;

    // Server capability declaration
    result["capabilities"] = nlohmann::json::object();
    result["capabilities"]["logging"] = nlohmann::json::object();
    result["capabilities"]["tools"] = nlohmann::json{{"listChanged", true}};
    result["capabilities"]["resources"] = nlohmann::json{{"listChanged", true}};
    result["capabilities"]["prompts"] = nlohmann::json{{"listChanged", true}};

    result["serverInfo"] = nlohmann::json{{"name","mcp-cpp"},{"version","0.2.0"}};
    return result;
  });

  d.on_notification("notifications/initialized", [&server](const mcp::jsonrpc::Notification&) {
    std::lock_guard<std::mutex> lk(server.mu_);
    // no-op; hook for clients that send this after initialize.
  });
}

} // namespace mcp::protocol
