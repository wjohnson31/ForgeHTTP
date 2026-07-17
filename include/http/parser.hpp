#pragma once
#include "http/request.hpp"
#include <cstddef>
#include <string_view>

namespace forgehttp {
enum class ParseResult { Complete, Incomplete, Invalid, TooLarge, UriTooLong, VersionUnsupported, BodyUnsupported };
struct ParserLimits { std::size_t request_line{8192}, headers{32768}, count{100}, uri{4096}; };
ParseResult parse_request(std::string_view, HttpRequest&, std::size_t&, ParserLimits = {});
std::string url_decode(std::string_view, bool& ok);
}
