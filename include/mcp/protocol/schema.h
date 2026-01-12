#pragma once
#include <nlohmann/json.hpp>

namespace mcp::protocol {
void validate_json_schema(const nlohmann::json& schema, const nlohmann::json& instance);
} // namespace mcp::protocol
