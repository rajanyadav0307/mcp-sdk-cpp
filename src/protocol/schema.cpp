#include "mcp/protocol/schema.h"
#include <nlohmann/json-schema.hpp>
#include <stdexcept>

namespace mcp::protocol {

void validate_json_schema(const nlohmann::json& schema, const nlohmann::json& instance) {
  try {
    nlohmann::json_schema::json_validator validator(nullptr, nlohmann::json_schema::default_string_format_check);
    validator.set_root_schema(schema);
    validator.validate(instance);
  } catch (const std::exception& e) {
    throw std::runtime_error(std::string("Schema validation failed: ") + e.what());
  }
}

} // namespace mcp::protocol
