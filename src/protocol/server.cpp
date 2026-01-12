#include "mcp/protocol/server.h"
#include "mcp/jsonrpc/codec.h"
#include <chrono>
#include <iostream>

namespace mcp::protocol {

namespace {
class StderrStructuredLogger : public mcp::features::Logger {
public:
  void log(mcp::features::LogLevel, const nlohmann::json& event) override {
    std::cerr << event.dump() << std::endl;
  }
};

static std::string id_to_string(const nlohmann::json& id) {
  if (id.is_string()) return id.get<std::string>();
  if (id.is_number_integer()) return std::to_string(id.get<int>());
  return "";
}
} // namespace

Server::Server(ServerOptions opt)
  : opt_(opt),
    limiter_(opt.rate_tokens_per_sec, opt.rate_burst) {
  logger_ = std::make_shared<StderrStructuredLogger>();
  install_handlers_();
}

void Server::set_tool_provider(mcp::features::ToolProviderPtr provider) { std::lock_guard<std::mutex> lk(mu_); tools_ = std::move(provider); }
void Server::set_resource_provider(mcp::features::ResourceProviderPtr provider) { std::lock_guard<std::mutex> lk(mu_); resources_ = std::move(provider); }
void Server::set_prompt_provider(mcp::features::PromptProviderPtr provider) { std::lock_guard<std::mutex> lk(mu_); prompts_ = std::move(provider); }
void Server::set_logger(mcp::features::LoggerPtr logger) { std::lock_guard<std::mutex> lk(mu_); logger_ = std::move(logger); }

void Server::listen(mcp::transport::TransportPtr transport) {
  { std::lock_guard<std::mutex> lk(mu_); transport_ = std::move(transport); }
  transport_->start([this](const nlohmann::json& msg) { handle_incoming_(msg); });
}

void Server::stop() {
  std::lock_guard<std::mutex> lk(mu_);
  if (transport_) transport_->stop();
}

void Server::notify_tools_list_changed() {
  std::lock_guard<std::mutex> lk(mu_);
  if (!transport_ || !session_.caps().tools_list_changed) return;
  mcp::jsonrpc::Notification n{"notifications/tools/list_changed", nlohmann::json::object()};
  transport_->send(mcp::jsonrpc::Codec::to_json(n));
}

void Server::notify_resources_list_changed() {
  std::lock_guard<std::mutex> lk(mu_);
  if (!transport_ || !session_.caps().resources_list_changed) return;
  mcp::jsonrpc::Notification n{"notifications/resources/list_changed", nlohmann::json::object()};
  transport_->send(mcp::jsonrpc::Codec::to_json(n));
}

void Server::notify_prompts_list_changed() {
  std::lock_guard<std::mutex> lk(mu_);
  if (!transport_ || !session_.caps().prompts_list_changed) return;
  mcp::jsonrpc::Notification n{"notifications/prompts/list_changed", nlohmann::json::object()};
  transport_->send(mcp::jsonrpc::Codec::to_json(n));
}

void Server::install_handlers_() {
  extern void install_lifecycle_handlers(Server&, Dispatcher&);
  extern void install_tools_handlers(Server&, Dispatcher&);
  extern void install_resources_handlers(Server&, Dispatcher&);
  extern void install_prompts_handlers(Server&, Dispatcher&);
  extern void install_logging_handlers(Server&, Dispatcher&);
  extern void install_cancellation_handlers(Server&, Dispatcher&);

  install_lifecycle_handlers(*this, dispatcher_);
  install_tools_handlers(*this, dispatcher_);
  install_resources_handlers(*this, dispatcher_);
  install_prompts_handlers(*this, dispatcher_);
  install_logging_handlers(*this, dispatcher_);
  install_cancellation_handlers(*this, dispatcher_);
}

void Server::handle_incoming_(const nlohmann::json& msg) {
  const auto start = std::chrono::steady_clock::now();

  // Size (protocol layer)
  if (msg.dump().size() > opt_.max_message_bytes) return;

  // Rate limit
  if (opt_.rate_tokens_per_sec > 0 && !limiter_.allow()) {
    try {
      auto incoming = mcp::jsonrpc::Codec::parse(msg);
      if (std::holds_alternative<mcp::jsonrpc::Request>(incoming)) {
        auto r = std::get<mcp::jsonrpc::Request>(incoming);
        auto resp = mcp::jsonrpc::Codec::make_error_response(r.id, (int)mcp::jsonrpc::ErrorCode::InternalError, "Rate limited");
        transport_->send(mcp::jsonrpc::Codec::to_json(resp));
      }
    } catch (...) {}
    return;
  }

  try {
    auto incoming = mcp::jsonrpc::Codec::parse(msg);

    if (std::holds_alternative<mcp::jsonrpc::Request>(incoming)) {
      auto r = std::get<mcp::jsonrpc::Request>(incoming);
      const std::string req_id = id_to_string(r.id);

      nlohmann::json log_event{{"type","request"},{"id",req_id},{"method",r.method}};
      try {
        auto result = dispatcher_.dispatch_request(r);
        mcp::jsonrpc::Response resp{r.id, std::move(result), std::nullopt};
        transport_->send(mcp::jsonrpc::Codec::to_json(resp));
        log_event["ok"] = true;
      } catch (const mcp::jsonrpc::RpcError& e) {
        auto resp = mcp::jsonrpc::Codec::make_error_response(r.id, e.code, e.what(), e.data);
        transport_->send(mcp::jsonrpc::Codec::to_json(resp));
        log_event["ok"] = false;
        log_event["error"] = {{"code", e.code}, {"message", std::string(e.what())}};
      } catch (const std::exception& e) {
        auto resp = mcp::jsonrpc::Codec::make_error_response(r.id, (int)mcp::jsonrpc::ErrorCode::InternalError, e.what());
        transport_->send(mcp::jsonrpc::Codec::to_json(resp));
        log_event["ok"] = false;
        log_event["error"] = {{"code", (int)mcp::jsonrpc::ErrorCode::InternalError}, {"message", std::string(e.what())}};
      }
      const auto end = std::chrono::steady_clock::now();
      log_event["duration_ms"] = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
      if (logger_) logger_->log(mcp::features::LogLevel::Info, log_event);
      return;
    }

    if (std::holds_alternative<mcp::jsonrpc::Notification>(incoming)) {
      dispatcher_.dispatch_notification(std::get<mcp::jsonrpc::Notification>(incoming));
      return;
    }
  } catch (...) {}
}

} // namespace mcp::protocol
