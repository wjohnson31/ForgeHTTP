#pragma once
#include "server/server.hpp"
#include "core/config.hpp"
#include "core/logger.hpp"
#include "core/metrics.hpp"
namespace forgehttp { class EpollServer final: public Server { public: EpollServer(Config c, Metrics& m, Logger& l): config_(std::move(c)), metrics_(m), logger_(l) {} int run() override; private: Config config_; Metrics& metrics_; Logger& logger_; }; }
