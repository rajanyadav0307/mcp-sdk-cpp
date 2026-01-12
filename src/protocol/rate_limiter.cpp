#include "mcp/protocol/rate_limiter.h"
#include <algorithm>

namespace mcp::protocol {

RateLimiter::RateLimiter(double tokens_per_sec, double burst)
  : tokens_per_sec_(tokens_per_sec), burst_(burst), tokens_(burst), last_(std::chrono::steady_clock::now()) {}

bool RateLimiter::allow() {
  std::lock_guard<std::mutex> lk(mu_);
  auto now = std::chrono::steady_clock::now();
  std::chrono::duration<double> dt = now - last_;
  last_ = now;
  tokens_ = std::min(burst_, tokens_ + dt.count() * tokens_per_sec_);
  if (tokens_ >= 1.0) { tokens_ -= 1.0; return true; }
  return false;
}

} // namespace mcp::protocol
