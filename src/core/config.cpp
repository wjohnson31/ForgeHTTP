#include "core/config.hpp"
#include <algorithm>
#include <charconv>
#include <stdexcept>
#include <thread>
namespace forgehttp {
std::string usage(){return"forgehttp [--host IP] [--port N] [--root DIR] [--workers N] [--max-connections N] [--idle-timeout-ms N] [--max-header-bytes N] [--mode epoll|thread-per-connection] [--log-level error|info|debug]\n";}
template<class T> static T number(char const* s){unsigned long long v{};auto e=s+std::char_traits<char>::length(s);auto[p,ec]=std::from_chars(s,e,v);if(ec!=std::errc{}||p!=e)throw std::runtime_error("invalid numeric option");return static_cast<T>(v);}
Config parse_config(int argc,char**argv){Config c;c.workers=std::max(1u,std::thread::hardware_concurrency());for(int i=1;i<argc;++i){std::string a=argv[i];auto val=[&](){if(++i>=argc)throw std::runtime_error("missing value for "+a);return argv[i];};if(a=="--host")c.host=val();else if(a=="--port")c.port=number<std::uint16_t>(val());else if(a=="--root")c.root=val();else if(a=="--workers")c.workers=number<std::size_t>(val());else if(a=="--max-connections")c.max_connections=number<std::size_t>(val());else if(a=="--idle-timeout-ms")c.idle_timeout_ms=number<int>(val());else if(a=="--max-header-bytes")c.max_header_bytes=number<std::size_t>(val());else if(a=="--mode"){std::string v=val();if(v=="epoll")c.mode=Mode::Epoll;else if(v=="thread-per-connection")c.mode=Mode::ThreadPerConnection;else throw std::runtime_error("invalid mode");}else if(a=="--log-level"){std::string v=val();if(v=="error")c.log_level=LogLevel::Error;else if(v=="info")c.log_level=LogLevel::Info;else if(v=="debug")c.log_level=LogLevel::Debug;else throw std::runtime_error("invalid log level");}else if(a=="--help")throw std::runtime_error(usage());else throw std::runtime_error("unknown option: "+a);}if(!c.workers||!c.port)throw std::runtime_error("port and workers must be positive");return c;}
}
