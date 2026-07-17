#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace forgehttp {
enum class Mode { Epoll, ThreadPerConnection };
enum class LogLevel { Error, Info, Debug };
struct Config {
  std::string host{"0.0.0.0"}, root{"./public"};
  std::uint16_t port{8080}; std::size_t workers{4}, max_connections{10000};
  int idle_timeout_ms{5000}, header_timeout_ms{5000}, write_timeout_ms{10000}, shutdown_timeout_ms{5000};
  std::size_t max_header_bytes{32768}; Mode mode{Mode::Epoll}; LogLevel log_level{LogLevel::Info};
};
Config parse_config(int argc, char** argv);
std::string usage();
}
