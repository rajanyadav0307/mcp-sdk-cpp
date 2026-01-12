#include <iostream>
#include <memory>
#include "mcp/protocol/server.h"
#include "mcp/transport/http_streamable_transport.h"

using nlohmann::json;

namespace {
class DemoTools : public mcp::features::ToolProvider {
public:
  std::pair<std::vector<mcp::features::Tool>, std::string> list_tools(const std::string&) override {
    mcp::features::Tool t;
    t.name = "ping";
    t.title = "Ping";
    t.description = "Returns {ok:true}";
    t.inputSchema = json{{"type","object"},{"additionalProperties",false}};
    return {{t}, ""};
  }

  json call_tool(const std::string& name, const json&, bool& is_error, const mcp::protocol::CancellationToken&) override {
    is_error = false;
    if (name == "ping") return json{{"ok", true}};
    is_error = true;
    return json{{"error", "unknown tool"}};
  }
};
}

int main(int argc, char** argv) {
  int port = 8080;
  std::string path = "/mcp";
  std::string token;

  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    if (a == "--port" && i + 1 < argc) port = std::stoi(argv[++i]);
    else if (a == "--path" && i + 1 < argc) path = argv[++i];
    else if (a == "--token" && i + 1 < argc) token = argv[++i];
  }

  mcp::protocol::ServerOptions opt;
  opt.tool_timeout = std::chrono::milliseconds(5000);

  mcp::protocol::Server server(opt);
  server.set_tool_provider(std::make_shared<DemoTools>());

  mcp::transport::HttpStreamableTransport::Options topt;
  topt.port = port;
  topt.path = path;
  topt.bearer_token = token;
  server.listen(std::make_unique<mcp::transport::HttpStreamableTransport>(topt));

  std::cerr << "MCP HTTP server on http://127.0.0.1:" << port << path << "\n";
  std::string line;
  std::getline(std::cin, line);
  server.stop();
  return 0;
}
