#include "server/threaded_server.hpp"
#include "server/common.hpp"
#include "http/parser.hpp"
#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <sys/sendfile.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>
namespace forgehttp {
static void client_loop(int fd,std::string ip,Config const& c,Metrics& m){++m.active;thread_local TokenBucket limiter;timeval tv{c.idle_timeout_ms/1000,(c.idle_timeout_ms%1000)*1000};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof(tv));std::string input;input.reserve(4096);std::size_t served=0;while(!shutdown_requested&&served<100){char buf[8192];auto n=recv(fd,buf,sizeof(buf),0);if(n==0)break;if(n<0){if(errno==EINTR)continue;if(errno==EAGAIN||errno==EWOULDBLOCK)++m.timed_out;break;}m.bytes_received+=n;input.append(buf,n);for(;;){HttpRequest req;std::size_t used=0;auto start=std::chrono::steady_clock::now();auto pr=parse_request(input,req,used,ParserLimits{8192,c.max_header_bytes,100,4096});if(pr==ParseResult::Incomplete)break;if(pr!=ParseResult::Complete){++m.parse_errors;int status=pr==ParseResult::UriTooLong?414:pr==ParseResult::TooLarge?431:pr==ParseResult::VersionUnsupported?505:pr==ParseResult::BodyUnsupported?413:400;auto out=simple_response(status,reason_phrase(status)+"\n",false);send_all(fd,out);m.bytes_sent+=out.size();m.record_status(status);goto done;}input.erase(0,used);++m.requests;++served;if(served>=100)req.keep_alive=false;auto r=prepare_response(req,c,m,limiter.allow(ip));bool ok=send_all(fd,r.headers);m.bytes_sent+=r.headers.size();if(ok&&!r.body.empty()){ok=send_all(fd,r.body);m.bytes_sent+=r.body.size();}if(ok&&r.file_fd>=0&&!r.head){off_t off=0;while(off<r.file_size){auto x=sendfile(fd,r.file_fd,&off,r.file_size-off);if(x>0)m.bytes_sent+=x;else if(x<0&&errno==EINTR)continue;else{ok=false;break;}}}close_response_file(r);m.record_status(r.status);m.record_duration(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count());if(!ok||!req.keep_alive)goto done;if(input.empty())break;}}
done: close(fd);--m.active;}
int ThreadedServer::run(){int listener=create_listener(config_);if(listener<0){logger_.log(LogLevel::Error,"listen failed");return 1;}int flags=fcntl(listener,F_GETFL);fcntl(listener,F_SETFL,flags|O_NONBLOCK);logger_.log(LogLevel::Info,"thread-per-connection server started");std::vector<std::jthread> threads;while(!shutdown_requested){sockaddr_in a{};socklen_t n=sizeof(a);int fd=accept4(listener,reinterpret_cast<sockaddr*>(&a),&n,SOCK_CLOEXEC);if(fd<0){if(errno==EINTR)continue;if(errno==EAGAIN||errno==EWOULDBLOCK){std::this_thread::sleep_for(std::chrono::milliseconds(20));continue;}break;}if(metrics_.active>=config_.max_connections){close(fd);continue;}++metrics_.accepted;char ip[INET_ADDRSTRLEN]{};inet_ntop(AF_INET,&a.sin_addr,ip,sizeof(ip));threads.emplace_back(client_loop,fd,std::string(ip),std::cref(config_),std::ref(metrics_));}close(listener);logger_.log(LogLevel::Info,"shutdown complete");return 0;}
}
