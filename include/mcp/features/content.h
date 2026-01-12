#pragma once
#include <string>
#include <nlohmann/json.hpp>

namespace mcp::features {

// Content blocks per spec: text/image/audio/resource_link/resource/...
inline nlohmann::json text_content(std::string text) {
  return nlohmann::json{{"type","text"},{"text",std::move(text)}};
}

inline nlohmann::json structured_as_text(const nlohmann::json& structured) {
  return text_content(structured.dump());
}

} // namespace mcp::features
