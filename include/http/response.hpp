#pragma once
#include <string>
#include <string_view>

namespace forgehttp {
std::string reason_phrase(int status);
std::string response_headers(int status, std::string_view content_type, std::size_t length,
                             bool keep_alive, std::string_view extra = {});
std::string simple_response(int status, std::string_view body, bool keep_alive,
                            std::string_view content_type = "text/plain; charset=utf-8",
                            bool head = false, std::string_view extra = {});
std::string mime_type(std::string_view path);
}
