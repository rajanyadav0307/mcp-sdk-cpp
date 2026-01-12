#pragma once
#include <string>
#include <vector>
#include <memory>
#include <nlohmann/json.hpp>

namespace mcp::features {

struct PromptArgument {
  std::string name;
  std::string description; // optional
  bool required{false};
};

struct Prompt {
  std::string name;
  std::string title;       // optional
  std::string description; // optional
  std::vector<PromptArgument> arguments;
};

struct PromptMessage {
  // Matches spec message objects in prompts/get result (role + content blocks).
  nlohmann::json message;
};

struct PromptGetResult {
  std::string description; // optional
  std::vector<PromptMessage> messages;
};

class PromptProvider {
public:
  virtual ~PromptProvider() = default;
  virtual std::pair<std::vector<Prompt>, std::string> list_prompts(const std::string& cursor) = 0;
  virtual PromptGetResult get_prompt(const std::string& name, const nlohmann::json& arguments) = 0;
};

using PromptProviderPtr = std::shared_ptr<PromptProvider>;

} // namespace mcp::features
