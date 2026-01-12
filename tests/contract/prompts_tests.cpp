#include <catch2/catch_test_macros.hpp>
#include "mcp/protocol/server.h"
#include "tests/contract/test_transport.h"
#include "mcp/features/content.h"

using nlohmann::json;

namespace {
class DemoPrompts : public mcp::features::PromptProvider {
public:
  std::pair<std::vector<mcp::features::Prompt>, std::string> list_prompts(const std::string&) override {
    mcp::features::Prompt p;
    p.name = "p";
    p.description = "d";
    return {{p}, ""};
  }
  mcp::features::PromptGetResult get_prompt(const std::string&, const json&) override {
    mcp::features::PromptGetResult r;
    r.description = "desc";
    r.messages.push_back({json{{"role","user"},{"content", json::array({mcp::features::text_content("hi")})}}});
    return r;
  }
};
}

static void init(mcp::protocol::Server& s, test::TestTransport* p) {
  json req = {{"jsonrpc","2.0"},{"id",1},{"method","initialize"},{"params",{
    {"protocolVersion","2025-11-25"},
    {"capabilities", {{"prompts", {{"listChanged", true}}}}},
    {"clientInfo", {{"name","t"},{"version","0"}}}
  }}};
  p->inject(req);
  (void)p->drain();
}

TEST_CASE("prompts/list and prompts/get") {
  mcp::protocol::Server s;
  s.set_prompt_provider(std::make_shared<DemoPrompts>());
  auto tt = std::make_unique<test::TestTransport>();
  auto* p = tt.get();
  s.listen(std::move(tt));
  init(s,p);

  p->inject({{"jsonrpc","2.0"},{"id",2},{"method","prompts/list"},{"params", {}}});
  auto out = p->drain();
  REQUIRE(out[0]["result"]["prompts"].is_array());

  p->inject({{"jsonrpc","2.0"},{"id",3},{"method","prompts/get"},{"params", {{"name","p"},{"arguments", {}}}}});
  out = p->drain();
  REQUIRE(out[0]["result"]["messages"].is_array());
}
