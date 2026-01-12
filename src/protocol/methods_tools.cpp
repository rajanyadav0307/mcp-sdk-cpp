#include "mcp/protocol/server.h"
#include "mcp/features/content.h"
#include "mcp/protocol/schema.h"
#include "mcp/types/errors.h"
#include <future>

namespace mcp::protocol {

static nlohmann::json tool_to_json(const mcp::features::Tool& t) {
  nlohmann::json jt;
  jt["name"] = t.name;
  if (!t.title.empty()) jt["title"] = t.title;
  jt["description"] = t.description;
  jt["inputSchema"] = t.inputSchema.is_null() ? nlohmann::json::object() : t.inputSchema;
  if (!t.outputSchema.is_null()) jt["outputSchema"] = t.outputSchema;
  if (!t.annotations.is_null()) jt["annotations"] = t.annotations;
  if (!t.icons.empty()) {
    nlohmann::json icons = nlohmann::json::array();
    for (auto& ic : t.icons) {
      nlohmann::json jic{{"src",ic.src},{"mimeType",ic.mimeType}};
      if (!ic.sizes.empty()) jic["sizes"] = ic.sizes;
      icons.push_back(std::move(jic));
    }
    jt["icons"] = std::move(icons);
  }
  return jt;
}

static std::string id_to_string(const nlohmann::json& id) {
  if (id.is_string()) return id.get<std::string>();
  if (id.is_number_integer()) return std::to_string(id.get<int>());
  return "";
}

void install_tools_handlers(Server& server, Dispatcher& d) {
  d.on_request("tools/list", [&server](const mcp::jsonrpc::Request& r) -> nlohmann::json {
    std::lock_guard<std::mutex> lk(server.mu_);
    if (!server.session_.initialized()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidRequest, "Not initialized");

    std::string cursor;
    if (r.params.is_object()) cursor = r.params.value("cursor", "");
    if (!server.tools_) return nlohmann::json{{"tools", nlohmann::json::array()}};

    auto [tools, next] = server.tools_->list_tools(cursor);
    nlohmann::json arr = nlohmann::json::array();
    for (auto& t : tools) arr.push_back(tool_to_json(t));
    nlohmann::json result{{"tools", std::move(arr)}};
    if (!next.empty()) result["nextCursor"] = next;
    return result;
  });

  d.on_request("tools/call", [&server](const mcp::jsonrpc::Request& r) -> nlohmann::json {
    mcp::features::ToolProviderPtr tools;
    ServerOptions opt;
    CancellationRegistry* cancels = nullptr;

    {
      std::lock_guard<std::mutex> lk(server.mu_);
      if (!server.session_.initialized()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidRequest, "Not initialized");
      if (!server.tools_) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::MethodNotFound, "No tools provider installed");
      if (!r.params.is_object()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, "tools/call.params must be object");
      if (!r.params.contains("name") || !r.params["name"].is_string()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, "Missing 'name'");

      tools = server.tools_;
      opt = server.opt_;
      cancels = &server.session_.cancels();
    }

    auto name = r.params["name"].get<std::string>();
    auto args = r.params.contains("arguments") ? r.params["arguments"] : nlohmann::json::object();
    const std::string req_id = id_to_string(r.id);

    if (!req_id.empty() && cancels && cancels->is_cancelled(req_id)) {
      return nlohmann::json{
        {"content", nlohmann::json::array({ mcp::features::text_content("Cancelled") })},
        {"isError", true}
      };
    }

    const bool strict = opt.strict_tool_schema || (bool)MCP_STRICT_SCHEMA_DEFAULT;
    if (strict) {
      auto maybe = tools->describe_tool(name);
      if (!maybe.has_value()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, "Unknown tool");
      try {
        validate_json_schema(maybe->inputSchema.is_null() ? nlohmann::json::object() : maybe->inputSchema, args);
      } catch (const std::exception& e) {
        throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, e.what());
      }
    }

    CancellationToken token([=]() {
      return (!req_id.empty() && cancels) ? cancels->is_cancelled(req_id) : false;
    });

    bool is_error = false;
    auto fut = std::async(std::launch::async, [&]() -> nlohmann::json {
      return tools->call_tool(name, args, is_error, token);
    });

    nlohmann::json structured = nullptr;
    if (opt.tool_timeout.count() > 0) {
      if (fut.wait_for(opt.tool_timeout) != std::future_status::ready) {
        if (!req_id.empty() && cancels) cancels->cancel(req_id);
        is_error = true;
        structured = nlohmann::json{{"error","timeout"},{"timeout_ms", opt.tool_timeout.count()}};
      } else {
        structured = fut.get();
      }
    } else {
      structured = fut.get();
    }

    nlohmann::json result;
    result["content"] = nlohmann::json::array();
    if (!structured.is_null()) {
      result["content"].push_back(mcp::features::structured_as_text(structured));
      result["structuredContent"] = structured;
    }
    result["isError"] = is_error;
    return result;
  });
}

} // namespace mcp::protocol
