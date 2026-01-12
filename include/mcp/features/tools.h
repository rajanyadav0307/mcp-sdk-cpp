#pragma once
#include <string>
#include <vector>
#include <memory>
#include <optional>
#include <nlohmann/json.hpp>
#include "mcp/protocol/cancellation_token.h"

namespace mcp::features {

struct Icon { std::string src; std::string mimeType; std::vector<std::string> sizes; };

struct Tool {
  std::string name;
  std::string title;
  std::string description;
  std::vector<Icon> icons;
  nlohmann::json inputSchema = nlohmann::json::object();
  nlohmann::json outputSchema = nullptr;
  nlohmann::json annotations = nullptr;
};

class ToolProvider {
public:
  virtual ~ToolProvider() = default;
  virtual std::pair<std::vector<Tool>, std::string> list_tools(const std::string& cursor) = 0;

  virtual std::optional<Tool> describe_tool(const std::string& name) {
    auto [tools, _] = list_tools("");
    for (auto& t : tools) if (t.name == name) return t;
    return std::nullopt;
  }

  virtual nlohmann::json call_tool(const std::string& name,
                                   const nlohmann::json& arguments,
                                   bool& is_error,
                                   const mcp::protocol::CancellationToken& token) = 0;
};

using ToolProviderPtr = std::shared_ptr<ToolProvider>;

} // namespace mcp::features
