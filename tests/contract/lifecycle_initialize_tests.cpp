#include <catch2/catch_test_macros.hpp>
#include "mcp/protocol/server.h"
#include "mcp/jsonrpc/codec.h"
#include "tests/contract/test_transport.h"

using nlohmann::json;

TEST_CASE("initialize returns protocolVersion and capabilities") {
  mcp::protocol::Server s;
  auto tt = std::make_unique<test::TestTransport>();
  auto* p = tt.get();
  s.listen(std::move(tt));

  json req = {{"jsonrpc","2.0"},{"id",1},{"method","initialize"},{"params",{
    {"protocolVersion","2025-11-25"},
    {"capabilities", {{"tools", {{"listChanged", true}}}}},
    {"clientInfo", {{"name","t"},{"version","0"}}}
  }}};

  p->inject(req);
  auto out = p->drain();
  REQUIRE(out.size() == 1);
  REQUIRE(out[0]["id"] == 1);
  REQUIRE(out[0]["result"]["protocolVersion"] == "2025-11-25");
}
