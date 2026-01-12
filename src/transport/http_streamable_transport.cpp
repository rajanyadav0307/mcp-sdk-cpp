#include "mcp/transport/http_streamable_transport.h"
#include <httplib.h>

namespace mcp::transport {

struct HttpStreamableTransport::Impl {
  std::unique_ptr<httplib::Server> server;
  std::thread th;
};

HttpStreamableTransport::HttpStreamableTransport(Options opt) : opt_(std::move(opt)), impl_(new Impl()) {}
HttpStreamableTransport::~HttpStreamableTransport() { stop(); }

void HttpStreamableTransport::start(MessageHandler on_message) {
  handler_ = std::move(on_message);
  running_.store(true);

  impl_->server = std::make_unique<httplib::Server>();

  impl_->server->Post(opt_.path.c_str(), [this](const httplib::Request& req, httplib::Response& res) {
    if (req.body.size() > opt_.max_body_bytes) { res.status = 413; return; }

    if (!opt_.allowed_origin.empty()) {
      auto origin = req.get_header_value("Origin");
      if (!origin.empty() && origin != opt_.allowed_origin) { res.status = 403; return; }
    }

    if (!opt_.bearer_token.empty()) {
      auto auth = req.get_header_value("Authorization");
      std::string expected = "Bearer " + opt_.bearer_token;
      if (auth != expected) { res.status = 401; res.set_header("WWW-Authenticate", "Bearer"); return; }
    }

    try {
      auto j = nlohmann::json::parse(req.body);

      { std::lock_guard<std::mutex> lk(resp_mu_); has_pending_ = false; pending_response_ = nullptr; }

      if (handler_) handler_(j);

      std::lock_guard<std::mutex> lk(resp_mu_);
      if (!has_pending_) { res.status = 202; return; }

      res.status = 200;
      res.set_header("Content-Type", "application/json; charset=utf-8");
      res.body = pending_response_.dump();
      has_pending_ = false;
    } catch (...) {
      res.status = 400;
    }
  });

  impl_->server->Get(opt_.path.c_str(), [](const httplib::Request&, httplib::Response& res) { res.status = 405; });

  impl_->th = std::thread([this]() { impl_->server->listen(opt_.bind_host.c_str(), opt_.port); });
}

void HttpStreamableTransport::send(const nlohmann::json& msg) {
  std::lock_guard<std::mutex> lk(resp_mu_);
  pending_response_ = msg;
  has_pending_ = true;
}

void HttpStreamableTransport::stop() {
  if (!running_.exchange(false)) return;
  if (impl_ && impl_->server) impl_->server->stop();
  if (impl_ && impl_->th.joinable()) impl_->th.join();
}

} // namespace mcp::transport
