#pragma once
#include <variant>
#include <nlohmann/json.hpp>
#include "mcp/jsonrpc/message.h"
#include "mcp/types/errors.h"

namespace mcp::jsonrpc {

using Incoming = std::variant<Request, Notification, Response>;

class Codec {
public:
  static Incoming parse(const nlohmann::json& j);

  static nlohmann::json to_json(const Request& r);
  static nlohmann::json to_json(const Notification& n);
  static nlohmann::json to_json(const Response& r);

  static Response make_error_response(const Id& id, int code, std::string message, nlohmann::json data = nullptr);
};

} // namespace mcp::jsonrpc
