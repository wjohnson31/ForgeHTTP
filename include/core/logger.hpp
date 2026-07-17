#pragma once
#include "core/config.hpp"
#include <mutex>
#include <string_view>

namespace forgehttp {
class Logger {
 public: explicit Logger(LogLevel l): level_(l) {} void log(LogLevel, std::string_view);
 private: LogLevel level_; std::mutex mutex_;
};
}
