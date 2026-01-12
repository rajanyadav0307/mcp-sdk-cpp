#pragma once
#include <memory>
#include <mutex>
#include "mcp/transport/transport.h"
#include "mcp/protocol/dispatcher.h"
#include "mcp/protocol/session.h"
#include "mcp/protocol/server_options.h"
#include "mcp/protocol/rate_limiter.h"
#include "mcp/features/tools.h"
#include "mcp/features/resources.h"
#include "mcp/features/prompts.h"
#include "mcp/features/logging.h"

namespace mcp::protocol {

class Server {
public:
  explicit Server(ServerOptions opt = {});

  void set_tool_provider(mcp::features::ToolProviderPtr provider);
  void set_resource_provider(mcp::features::ResourceProviderPtr provider);
  void set_prompt_provider(mcp::features::PromptProviderPtr provider);
  void set_logger(mcp::features::LoggerPtr logger);

  void listen(mcp::transport::TransportPtr transport);
  void stop();

  void notify_tools_list_changed();
  void notify_resources_list_changed();
  void notify_prompts_list_changed();

private:
  void install_handlers_();
  void handle_incoming_(const nlohmann::json& msg);

  friend void install_lifecycle_handlers(Server&, Dispatcher&);
  friend void install_tools_handlers(Server&, Dispatcher&);
  friend void install_resources_handlers(Server&, Dispatcher&);
  friend void install_prompts_handlers(Server&, Dispatcher&);
  friend void install_logging_handlers(Server&, Dispatcher&);
  friend void install_cancellation_handlers(Server&, Dispatcher&);

  mutable std::mutex mu_;
  Session session_;
  ServerOptions opt_;
  RateLimiter limiter_;

  mcp::features::ToolProviderPtr tools_;
  mcp::features::ResourceProviderPtr resources_;
  mcp::features::PromptProviderPtr prompts_;
  mcp::features::LoggerPtr logger_;

  Dispatcher dispatcher_;
  mcp::transport::TransportPtr transport_;
};

} // namespace mcp::protocol
