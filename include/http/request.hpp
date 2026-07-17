#pragma once
#include <string>
#include <unordered_map>

namespace forgehttp {
struct HttpRequest {
  std::string method, target, version;
  std::unordered_map<std::string, std::string> headers;
  bool keep_alive{true};
};
}
