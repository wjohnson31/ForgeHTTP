#include "http/response.hpp"
#include <filesystem>

namespace forgehttp {
std::string reason_phrase(int s) { switch(s){case 200:return"OK";case 400:return"Bad Request";case 403:return"Forbidden";case 404:return"Not Found";case 405:return"Method Not Allowed";case 408:return"Request Timeout";case 413:return"Payload Too Large";case 414:return"URI Too Long";case 429:return"Too Many Requests";case 431:return"Request Header Fields Too Large";case 500:return"Internal Server Error";case 505:return"HTTP Version Not Supported";default:return"Error";} }
std::string response_headers(int s,std::string_view type,std::size_t n,bool keep,std::string_view extra){ return "HTTP/1.1 "+std::to_string(s)+" "+reason_phrase(s)+"\r\nContent-Type: "+std::string(type)+"\r\nContent-Length: "+std::to_string(n)+"\r\nConnection: "+(keep?"keep-alive":"close")+"\r\n"+std::string(extra)+"\r\n"; }
std::string simple_response(int s,std::string_view body,bool keep,std::string_view type,bool head,std::string_view extra){ auto h=response_headers(s,type,body.size(),keep,extra); if(!head)h+=body; return h; }
std::string mime_type(std::string_view p){ auto e=std::filesystem::path(p).extension().string(); if(e==".html")return"text/html; charset=utf-8";if(e==".css")return"text/css";if(e==".js")return"application/javascript";if(e==".json")return"application/json";if(e==".txt")return"text/plain; charset=utf-8";if(e==".png")return"image/png";if(e==".jpg"||e==".jpeg")return"image/jpeg";if(e==".svg")return"image/svg+xml";return"application/octet-stream"; }
}
