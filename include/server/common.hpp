#pragma once
#include "core/config.hpp"
#include "core/metrics.hpp"
#include "http/request.hpp"
#include <chrono>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <atomic>

namespace forgehttp {
struct PreparedResponse { int status{500}; std::string headers, body; int file_fd{-1}; std::int64_t file_size{0}; bool head{false}; };
class TokenBucket {
 public: bool allow(std::string const& key);
 private: struct Bucket { double tokens{100}; std::chrono::steady_clock::time_point last{std::chrono::steady_clock::now()}; };
  std::unordered_map<std::string, Bucket> buckets_;
};
PreparedResponse prepare_response(HttpRequest const&, Config const&, Metrics&, bool rate_allowed);
void close_response_file(PreparedResponse&);
extern std::atomic_bool shutdown_requested;
int create_listener(Config const&);
bool send_all(int fd, std::string_view data);
}
