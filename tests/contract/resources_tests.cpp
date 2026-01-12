#include <catch2/catch_test_macros.hpp>
#include "mcp/protocol/server.h"
#include "tests/contract/test_transport.h"

using nlohmann::json;

namespace {
class DemoResources : public mcp::features::ResourceProvider {
public:
  std::pair<std::vector<mcp::features::Resource>, std::string> list_resources(const std::string&) override {
    return {{ mcp::features::Resource{"demo://a","a","","text/plain",nullptr} }, ""};
  }
  mcp::features::ResourceContents read_resource(const std::string& uri) override {
    mcp::features::ResourceContents rc;
    rc.uri = uri;
    rc.mimeType = "text/plain";
    rc.contents = json{{"text","hi"}};
    return rc;
  }
};
}

static void init(mcp::protocol::Server& s, test::TestTransport* p) {
  json req = {{"jsonrpc","2.0"},{"id",1},{"method","initialize"},{"params",{
    {"protocolVersion","2025-11-25"},
    {"capabilities", {{"resources", {{"listChanged", true}}}}},
    {"clientInfo", {{"name","t"},{"version","0"}}}
  }}};
  p->inject(req);
  (void)p->drain();
}

TEST_CASE("resources/list and resources/read") {
  mcp::protocol::Server s;
  s.set_resource_provider(std::make_shared<DemoResources>());
  auto tt = std::make_unique<test::TestTransport>();
  auto* p = tt.get();
  s.listen(std::move(tt));
  init(s,p);

  p->inject({{"jsonrpc","2.0"},{"id",2},{"method","resources/list"},{"params", {}}});
  auto out = p->drain();
  REQUIRE(out[0]["result"]["resources"].is_array());

  p->inject({{"jsonrpc","2.0"},{"id",3},{"method","resources/read"},{"params", {{"uri","demo://a"}}}});
  out = p->drain();
  REQUIRE(out[0]["result"]["contents"].is_array());
}
