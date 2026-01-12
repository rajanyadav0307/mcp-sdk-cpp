#include "mcp/protocol/server.h"
#include "mcp/types/errors.h"

namespace mcp::protocol {

static nlohmann::json prompt_to_json(const mcp::features::Prompt& p) {
  nlohmann::json j;
  j["name"] = p.name;
  if (!p.title.empty()) j["title"] = p.title;
  if (!p.description.empty()) j["description"] = p.description;
  if (!p.arguments.empty()) {
    nlohmann::json args = nlohmann::json::array();
    for (auto& a : p.arguments) {
      nlohmann::json ja{{"name",a.name},{"required",a.required}};
      if (!a.description.empty()) ja["description"] = a.description;
      args.push_back(std::move(ja));
    }
    j["arguments"] = std::move(args);
  }
  return j;
}

void install_prompts_handlers(Server& server, Dispatcher& d) {
  d.on_request("prompts/list", [&server](const mcp::jsonrpc::Request& req) -> nlohmann::json {
    std::lock_guard<std::mutex> lk(server.mu_);
    if (!server.session_.initialized()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidRequest, "Not initialized");
    std::string cursor;
    if (req.params.is_object()) cursor = req.params.value("cursor", "");
    if (!server.prompts_) return nlohmann::json{{"prompts", nlohmann::json::array()}};

    auto [items, next] = server.prompts_->list_prompts(cursor);
    nlohmann::json arr = nlohmann::json::array();
    for (auto& it : items) arr.push_back(prompt_to_json(it));
    nlohmann::json result{{"prompts", std::move(arr)}};
    if (!next.empty()) result["nextCursor"] = next;
    return result;
  });

  d.on_request("prompts/get", [&server](const mcp::jsonrpc::Request& req) -> nlohmann::json {
    std::lock_guard<std::mutex> lk(server.mu_);
    if (!server.session_.initialized()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidRequest, "Not initialized");
    if (!server.prompts_) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::MethodNotFound, "No prompts provider installed");
    if (!req.params.is_object() || !req.params.contains("name") || !req.params["name"].is_string()) {
      throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, "prompts/get.params.name must be string");
    }
    auto name = req.params["name"].get<std::string>();
    auto args = req.params.contains("arguments") ? req.params["arguments"] : nlohmann::json::object();
    auto out = server.prompts_->get_prompt(name, args);

    nlohmann::json result;
    if (!out.description.empty()) result["description"] = out.description;
    nlohmann::json msgs = nlohmann::json::array();
    for (auto& m : out.messages) msgs.push_back(m.message);
    result["messages"] = std::move(msgs);
    return result;
  });
}

} // namespace mcp::protocol
