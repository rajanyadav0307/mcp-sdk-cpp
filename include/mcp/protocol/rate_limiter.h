#pragma once
#include <chrono>
#include <mutex>

namespace mcp::protocol {

class RateLimiter {
public:
  RateLimiter(double tokens_per_sec = 50.0, double burst = 100.0);
  bool allow();
private:
  mutable std::mutex mu_;
  double tokens_per_sec_;
  double burst_;
  double tokens_;
  std::chrono::steady_clock::time_point last_;
};

} // namespace mcp::protocol
