#pragma once
#include <atomic>
#include <string>
#include <unordered_map>
#include <mutex>

namespace mcp::protocol {

struct Capabilities {
  bool tools_list_changed{false};
  bool resources_list_changed{false};
  bool prompts_list_changed{false};
  bool logging{false};
};

class CancellationRegistry {
public:
  void cancel(const std::string& request_id);
  bool is_cancelled(const std::string& request_id) const;

private:
  mutable std::mutex mu_;
  std::unordered_map<std::string, bool> cancelled_;
};

class Session {
public:
  bool initialized() const { return initialized_; }
  void set_initialized(bool v) { initialized_ = v; }

  const std::string& negotiated_protocol_version() const { return protocol_version_; }
  void set_protocol_version(std::string v) { protocol_version_ = std::move(v); }

  Capabilities& caps() { return caps_; }
  const Capabilities& caps() const { return caps_; }

  CancellationRegistry& cancels() { return cancels_; }

private:
  bool initialized_{false};
  std::string protocol_version_{"2025-11-25"};
  Capabilities caps_;
  CancellationRegistry cancels_;
};

} // namespace mcp::protocol
