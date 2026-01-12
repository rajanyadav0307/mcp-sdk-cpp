#pragma once
#include <memory>
#include <nlohmann/json.hpp>

namespace mcp::features {

enum class LogLevel { Debug, Info, Warning, Error };

class Logger {
public:
  virtual ~Logger() = default;
  virtual void log(LogLevel lvl, const nlohmann::json& event) = 0;
};

using LoggerPtr = std::shared_ptr<Logger>;

} // namespace mcp::features
