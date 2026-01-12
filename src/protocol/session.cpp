#include "mcp/protocol/session.h"

namespace mcp::protocol {

void CancellationRegistry::cancel(const std::string& request_id) {
  std::lock_guard<std::mutex> lk(mu_);
  cancelled_[request_id] = true;
}

bool CancellationRegistry::is_cancelled(const std::string& request_id) const {
  std::lock_guard<std::mutex> lk(mu_);
  auto it = cancelled_.find(request_id);
  return it != cancelled_.end() && it->second;
}

} // namespace mcp::protocol
