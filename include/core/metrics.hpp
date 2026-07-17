#pragma once
#include <atomic>
#include <cstdint>
#include <string>

namespace forgehttp {
struct Metrics {
  std::atomic<std::uint64_t> accepted{0}, active{0}, requests{0}, bytes_received{0}, bytes_sent{0};
  std::atomic<std::uint64_t> parse_errors{0}, rate_limited{0}, timed_out{0}, duration_sum_us{0}, duration_max_us{0};
  std::atomic<std::uint64_t> status_2xx{0}, status_4xx{0}, status_5xx{0};
  void record_status(int); void record_duration(std::uint64_t); std::string render() const;
};
}
