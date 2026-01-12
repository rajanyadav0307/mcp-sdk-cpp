#include <memory>
#include <chrono>
#include <thread>
#include "mcp/protocol/server.h"
#include "mcp/transport/stdio_transport.h"
#include <iostream>


using nlohmann::json;

namespace {

class DemoTools : public mcp::features::ToolProvider {
public:
  std::pair<std::vector<mcp::features::Tool>, std::string> list_tools(const std::string&) override {
    std::vector<mcp::features::Tool> out;

    mcp::features::Tool echo;
    echo.name = "echo";
    echo.title = "Echo";
    echo.description = "Echo back arguments";
    echo.inputSchema = json{{"type","object"}};
    out.push_back(echo);

    mcp::features::Tool add;
    add.name = "add";
    add.title = "Add";
    add.description = "Add integers a and b";
    add.inputSchema = json{
      {"type","object"},
      {"properties", {{"a", {{"type","integer"}}}, {"b", {{"type","integer"}}}}},
      {"required", {"a","b"}}
    };
    out.push_back(add);

    mcp::features::Tool slow;
    slow.name = "slow";
    slow.title = "Slow";
    slow.description = "Sleeps for N ms and checks cancellation";
    slow.inputSchema = json{{"type","object"},{"properties", {{"ms", {{"type","integer"}}}}}, {"required", {"ms"}}};
    out.push_back(slow);

    return {out, ""};
  }

  json call_tool(const std::string& name, const json& arguments, bool& is_error, const mcp::protocol::CancellationToken& token) override {
    is_error = false;
    if (name == "echo") return arguments;
    if (name == "add") {
      int a = arguments.value("a", 0);
      int b = arguments.value("b", 0);
      return json{{"sum", a + b}};
    }
    if (name == "slow") {
      int ms = arguments.value("ms", 1000);
      int step = 50;
      for (int i = 0; i < ms; i += step) {
        if (token.cancelled()) { is_error = true; return json{{"error","cancelled"}}; }
        std::this_thread::sleep_for(std::chrono::milliseconds(step));
      }
      return json{{"slept_ms", ms}};
    }
    is_error = true;
    return json{{"error", "unknown tool"}, {"name", name}};
  }
};

} // namespace

int main() {
  mcp::protocol::ServerOptions opt;
  opt.tool_timeout = std::chrono::milliseconds(3000);
  opt.strict_tool_schema = true;

  mcp::protocol::Server server(opt);
  server.set_tool_provider(std::make_shared<DemoTools>());

  mcp::transport::StdioTransport::Options topt;
  topt.max_line_bytes = 1024 * 1024;
  server.listen(std::make_unique<mcp::transport::StdioTransport>(topt));

  while (std::cin.good()) std::this_thread::sleep_for(std::chrono::milliseconds(250));
  server.stop();
  return 0;
}
