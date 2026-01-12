#pragma once
#include <optional>
#include <string>
#include <nlohmann/json.hpp>

namespace mcp::jsonrpc {

// JSON-RPC id can be string|number|null. We'll accept integer, string, null.
using Id = nlohmann::json;

struct Request {
  Id id;
  std::string method;
  nlohmann::json params;
};

struct Notification {
  std::string method;
  nlohmann::json params;
};

struct Response {
  Id id;
  nlohmann::json result;
  struct Err {
    int code;
    std::string message;
    nlohmann::json data;
  };
  std::optional<Err> error;
};

} // namespace mcp::jsonrpc
