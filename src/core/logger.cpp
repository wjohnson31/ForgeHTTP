#include "core/logger.hpp"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
namespace forgehttp { void Logger::log(LogLevel l,std::string_view m){if(static_cast<int>(l)>static_cast<int>(level_))return;std::lock_guard lock(mutex_);auto now=std::chrono::system_clock::now();auto t=std::chrono::system_clock::to_time_t(now);std::tm tm{};gmtime_r(&t,&tm);std::cerr<<std::put_time(&tm,"%FT%TZ")<<' '<<m<<'\n';} }
