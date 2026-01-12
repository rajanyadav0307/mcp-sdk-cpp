#include <catch2/catch_test_macros.hpp>
#include "mcp/jsonrpc/codec.h"

using nlohmann::json;

TEST_CASE("JSON-RPC request parse") {
  json j = {{"jsonrpc","2.0"},{"id",1},{"method","ping"},{"params", {{"x",1}}}};
  auto msg = mcp::jsonrpc::Codec::parse(j);
  REQUIRE(std::holds_alternative<mcp::jsonrpc::Request>(msg));
}

TEST_CASE("JSON-RPC notification parse") {
  json j = {{"jsonrpc","2.0"},{"method","notifications/initialized"}};
  auto msg = mcp::jsonrpc::Codec::parse(j);
  REQUIRE(std::holds_alternative<mcp::jsonrpc::Notification>(msg));
}
