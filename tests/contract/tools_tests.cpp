#include <catch2/catch_test_macros.hpp>
#include "mcp/protocol/server.h"
#include "tests/contract/test_transport.h"

using nlohmann::json;

namespace {
class DemoTools : public mcp::features::ToolProvider {
public:
  std::pair<std::vector<mcp::features::Tool>, std::string> list_tools(const std::string&) override {
    mcp::features::Tool t;
    t.name = "x";
    t.description = "y";
    t.inputSchema = json{{"type","object"}};
    return {{t}, ""};
  }
  json call_tool(const std::string&, const json&, bool& is_error, const mcp::protocol::CancellationToken&) override {
    is_error = false;
    return json{{"ok",true}};
  }
};
}

static void init(mcp::protocol::Server& s, test::TestTransport* p) {
  json req = {{"jsonrpc","2.0"},{"id",1},{"method","initialize"},{"params",{
    {"protocolVersion","2025-11-25"},
    {"capabilities", {{"tools", {{"listChanged", true}}}}},
    {"clientInfo", {{"name","t"},{"version","0"}}}
  }}};
  p->inject(req);
  (void)p->drain();
}

TEST_CASE("tools/list works") {
  mcp::protocol::ServerOptions opt;
  opt.strict_tool_schema = false;
  mcp::protocol::Server s(opt);

  s.set_tool_provider(std::make_shared<DemoTools>());
  auto tt = std::make_unique<test::TestTransport>();
  auto* p = tt.get();
  s.listen(std::move(tt));
  init(s,p);

  p->inject({{"jsonrpc","2.0"},{"id",2},{"method","tools/list"},{"params", {}}});
  auto out = p->drain();
  REQUIRE(out.size() == 1);
  REQUIRE(out[0]["result"]["tools"].is_array());
}

TEST_CASE("tools/call returns content array and structuredContent") {
  mcp::protocol::ServerOptions opt;
  opt.strict_tool_schema = false;
  mcp::protocol::Server s(opt);

  s.set_tool_provider(std::make_shared<DemoTools>());
  auto tt = std::make_unique<test::TestTransport>();
  auto* p = tt.get();
  s.listen(std::move(tt));
  init(s,p);

  p->inject({{"jsonrpc","2.0"},{"id",3},{"method","tools/call"},{"params", {{"name","x"},{"arguments", {}}}}});
  auto out = p->drain();
  REQUIRE(out.size() == 1);
  REQUIRE(out[0]["result"]["content"].is_array());
  REQUIRE(out[0]["result"]["structuredContent"]["ok"] == true);
  REQUIRE(out[0]["result"]["isError"] == false);
}
