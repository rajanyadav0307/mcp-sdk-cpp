#pragma once
#include <stdexcept>
#include <string>
#include <nlohmann/json.hpp>

namespace mcp::jsonrpc {

enum class ErrorCode : int {
  ParseError = -32700,
  InvalidRequest = -32600,
  MethodNotFound = -32601,
  InvalidParams = -32602,
  InternalError = -32603
};

struct RpcError final : public std::runtime_error {
  int code;
  nlohmann::json data;
  RpcError(int c, std::string msg, nlohmann::json d = nullptr)
    : std::runtime_error(std::move(msg)), code(c), data(std::move(d)) {}
};

} // namespace mcp::jsonrpc
