#include "mcp/jsonrpc/codec.h"

namespace mcp::jsonrpc {

static void require_object(const nlohmann::json& j) {
  if (!j.is_object()) throw RpcError((int)ErrorCode::InvalidRequest, "JSON-RPC message must be an object");
}
static void require_jsonrpc_2(const nlohmann::json& j) {
  if (!j.contains("jsonrpc") || !j["jsonrpc"].is_string() || j["jsonrpc"] != "2.0") {
    throw RpcError((int)ErrorCode::InvalidRequest, "Missing or invalid 'jsonrpc' version");
  }
}
static void validate_id(const nlohmann::json& id) {
  if (id.is_null() || id.is_string() || id.is_number_integer()) return;
  throw RpcError((int)ErrorCode::InvalidRequest, "Invalid id type (expected string|integer|null)");
}

Incoming Codec::parse(const nlohmann::json& j) {
  require_object(j);
  require_jsonrpc_2(j);

  const bool has_method = j.contains("method");
  const bool has_id = j.contains("id");
  const bool has_result = j.contains("result");
  const bool has_error = j.contains("error");

  if (has_method) {
    if (!j["method"].is_string()) throw RpcError((int)ErrorCode::InvalidRequest, "'method' must be a string");
    auto method = j["method"].get<std::string>();
    auto params = j.contains("params") ? j["params"] : nlohmann::json::object();

    if (has_id) {
      validate_id(j["id"]);
      return Request{ j["id"], std::move(method), std::move(params) };
    }
    return Notification{ std::move(method), std::move(params) };
  }

  if (has_id && (has_result || has_error)) {
    validate_id(j["id"]);
    Response r;
    r.id = j["id"];
    r.result = has_result ? j["result"] : nullptr;
    if (has_error) {
      if (!j["error"].is_object()) throw RpcError((int)ErrorCode::InvalidRequest, "'error' must be an object");
      auto& e = j["error"];
      if (!e.contains("code") || !e["code"].is_number_integer()) throw RpcError((int)ErrorCode::InvalidRequest, "error.code must be integer");
      if (!e.contains("message") || !e["message"].is_string()) throw RpcError((int)ErrorCode::InvalidRequest, "error.message must be string");
      Response::Err err;
      err.code = e["code"].get<int>();
      err.message = e["message"].get<std::string>();
      err.data = e.contains("data") ? e["data"] : nullptr;
      r.error = std::move(err);
    }
    return r;
  }

  throw RpcError((int)ErrorCode::InvalidRequest, "Unrecognized JSON-RPC message shape");
}

nlohmann::json Codec::to_json(const Request& r) {
  nlohmann::json j;
  j["jsonrpc"] = "2.0";
  j["id"] = r.id;
  j["method"] = r.method;
  j["params"] = r.params.is_null() ? nlohmann::json::object() : r.params;
  return j;
}

nlohmann::json Codec::to_json(const Notification& n) {
  nlohmann::json j;
  j["jsonrpc"] = "2.0";
  j["method"] = n.method;
  if (!n.params.is_null()) j["params"] = n.params;
  return j;
}

nlohmann::json Codec::to_json(const Response& r) {
  nlohmann::json j;
  j["jsonrpc"] = "2.0";
  j["id"] = r.id;
  if (r.error.has_value()) {
    nlohmann::json e;
    e["code"] = r.error->code;
    e["message"] = r.error->message;
    if (!r.error->data.is_null()) e["data"] = r.error->data;
    j["error"] = std::move(e);
  } else {
    j["result"] = r.result.is_null() ? nlohmann::json::object() : r.result;
  }
  return j;
}

Response Codec::make_error_response(const Id& id, int code, std::string message, nlohmann::json data) {
  Response r;
  r.id = id;
  Response::Err e{code, std::move(message), std::move(data)};
  r.error = std::move(e);
  r.result = nullptr;
  return r;
}

} // namespace mcp::jsonrpc
