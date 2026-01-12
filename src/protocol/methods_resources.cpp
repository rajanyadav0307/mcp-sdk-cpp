#include "mcp/protocol/server.h"
#include "mcp/types/errors.h"

namespace mcp::protocol {

static nlohmann::json res_to_json(const mcp::features::Resource& r) {
  nlohmann::json j;
  j["uri"] = r.uri;
  if (!r.name.empty()) j["name"] = r.name;
  if (!r.description.empty()) j["description"] = r.description;
  if (!r.mimeType.empty()) j["mimeType"] = r.mimeType;
  if (!r.annotations.is_null()) j["annotations"] = r.annotations;
  return j;
}

void install_resources_handlers(Server& server, Dispatcher& d) {
  d.on_request("resources/list", [&server](const mcp::jsonrpc::Request& req) -> nlohmann::json {
    std::lock_guard<std::mutex> lk(server.mu_);
    if (!server.session_.initialized()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidRequest, "Not initialized");
    std::string cursor;
    if (req.params.is_object()) cursor = req.params.value("cursor", "");
    if (!server.resources_) return nlohmann::json{{"resources", nlohmann::json::array()}};

    auto [items, next] = server.resources_->list_resources(cursor);
    nlohmann::json arr = nlohmann::json::array();
    for (auto& it : items) arr.push_back(res_to_json(it));
    nlohmann::json result{{"resources", std::move(arr)}};
    if (!next.empty()) result["nextCursor"] = next;
    return result;
  });

  d.on_request("resources/read", [&server](const mcp::jsonrpc::Request& req) -> nlohmann::json {
    std::lock_guard<std::mutex> lk(server.mu_);
    if (!server.session_.initialized()) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidRequest, "Not initialized");
    if (!server.resources_) throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::MethodNotFound, "No resources provider installed");
    if (!req.params.is_object() || !req.params.contains("uri") || !req.params["uri"].is_string()) {
      throw mcp::jsonrpc::RpcError((int)mcp::jsonrpc::ErrorCode::InvalidParams, "resources/read.params.uri must be string");
    }
    auto uri = req.params["uri"].get<std::string>();
    auto out = server.resources_->read_resource(uri);

    // Spec response includes `contents` array.
    nlohmann::json content_item = out.contents;
    content_item["uri"] = out.uri;
    if (!out.mimeType.empty()) content_item["mimeType"] = out.mimeType;

    return nlohmann::json{{"contents", nlohmann::json::array({content_item})}};
  });
}

} // namespace mcp::protocol
