#include "server/epoll_server.hpp"
#include "server/common.hpp"
#include "http/parser.hpp"
#include "http/response.hpp"
#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <mutex>
#include <queue>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/sendfile.h>
#include <sys/socket.h>
#include <thread>
#include <unordered_map>
#include <unistd.h>
#include <vector>
namespace forgehttp {
enum class State { ReadingRequest, WritingHeaders, WritingBody, SendingFile, Closing };
struct Pending { int fd; std::string ip; };
struct Conn { int fd;std::string ip,input,output;std::size_t out_off{0},served{0};PreparedResponse response;State state{State::ReadingRequest};bool keep{true};std::chrono::steady_clock::time_point activity{std::chrono::steady_clock::now()},request_start{}; };
struct Worker {
  Config const& config;Metrics& metrics;int ep{-1},notify{-1};std::mutex mutex;std::queue<Pending> pending;std::unordered_map<int,Conn> conns;TokenBucket limiter;std::jthread thread;
  Worker(Config const&c,Metrics&m):config(c),metrics(m){ep=epoll_create1(EPOLL_CLOEXEC);notify=eventfd(0,EFD_NONBLOCK|EFD_CLOEXEC);epoll_event e{EPOLLIN,{}};e.data.fd=notify;epoll_ctl(ep,EPOLL_CTL_ADD,notify,&e);}
  ~Worker(){if(thread.joinable())thread.join();if(notify>=0)close(notify);if(ep>=0)close(ep);}
  void start(){thread=std::jthread([this]{run();});}
  void enqueue(Pending p){{std::lock_guard l(mutex);pending.push(std::move(p));}std::uint64_t one=1;write(notify,&one,sizeof(one));}
  void interest(int fd,std::uint32_t events){epoll_event e{events|EPOLLRDHUP,{}};e.data.fd=fd;epoll_ctl(ep,EPOLL_CTL_MOD,fd,&e);}
  void close_conn(int fd){auto it=conns.find(fd);if(it==conns.end())return;close_response_file(it->second.response);epoll_ctl(ep,EPOLL_CTL_DEL,fd,nullptr);close(fd);conns.erase(it);--metrics.active;}
  void register_pending(){std::uint64_t v;while(read(notify,&v,sizeof(v))>0){}std::queue<Pending> local;{std::lock_guard l(mutex);std::swap(local,pending);}while(!local.empty()){auto p=std::move(local.front());local.pop();epoll_event e{EPOLLIN|EPOLLRDHUP,{}};e.data.fd=p.fd;if(epoll_ctl(ep,EPOLL_CTL_ADD,p.fd,&e)<0){close(p.fd);--metrics.active;continue;}Conn c;c.fd=p.fd;c.ip=std::move(p.ip);conns.emplace(p.fd,std::move(c));}}
  void prepare(Conn&c,HttpRequest&req){++metrics.requests;++c.served;if(c.served>=100)req.keep_alive=false;c.keep=req.keep_alive;c.response=prepare_response(req,config,metrics,limiter.allow(c.ip));metrics.record_status(c.response.status);c.output=c.response.headers;c.out_off=0;c.state=State::WritingHeaders;interest(c.fd,EPOLLOUT);}
  void readable(Conn&c){char b[16384];for(;;){auto n=recv(c.fd,b,sizeof(b),0);if(n>0){c.input.append(b,n);metrics.bytes_received+=n;c.activity=std::chrono::steady_clock::now();if(c.input.size()>config.max_header_bytes){++metrics.parse_errors;c.output=simple_response(431,"Request Header Fields Too Large\n",false);c.keep=false;c.state=State::WritingHeaders;interest(c.fd,EPOLLOUT);return;}continue;}if(n==0){c.state=State::Closing;return;}if(errno==EINTR)continue;if(errno==EAGAIN||errno==EWOULDBLOCK)break;c.state=State::Closing;return;}
    HttpRequest req;std::size_t used=0;c.request_start=std::chrono::steady_clock::now();auto result=parse_request(c.input,req,used,ParserLimits{8192,config.max_header_bytes,100,4096});if(result==ParseResult::Incomplete)return;if(result!=ParseResult::Complete){++metrics.parse_errors;int s=result==ParseResult::UriTooLong?414:result==ParseResult::TooLarge?431:result==ParseResult::VersionUnsupported?505:result==ParseResult::BodyUnsupported?413:400;c.output=simple_response(s,reason_phrase(s)+"\n",false);c.keep=false;c.state=State::WritingHeaders;metrics.record_status(s);interest(c.fd,EPOLLOUT);return;}c.input.erase(0,used);prepare(c,req);}
  bool send_string(Conn&c){while(c.out_off<c.output.size()){auto n=send(c.fd,c.output.data()+c.out_off,c.output.size()-c.out_off,MSG_NOSIGNAL);if(n>0){c.out_off+=n;metrics.bytes_sent+=n;c.activity=std::chrono::steady_clock::now();continue;}if(n<0&&errno==EINTR)continue;if(n<0&&(errno==EAGAIN||errno==EWOULDBLOCK))return false;c.state=State::Closing;return false;}return true;}
  void finish(Conn&c){close_response_file(c.response);metrics.record_duration(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-c.request_start).count());if(!c.keep){c.state=State::Closing;return;}c.response={};c.output.clear();c.out_off=0;c.state=State::ReadingRequest;interest(c.fd,EPOLLIN);if(!c.input.empty())readable(c);}
  void writable(Conn&c){if(c.state==State::WritingHeaders){if(!send_string(c))return;if(!c.response.body.empty()){c.output=std::move(c.response.body);c.out_off=0;c.state=State::WritingBody;}else if(c.response.file_fd>=0&&!c.response.head)c.state=State::SendingFile;else{finish(c);return;}}if(c.state==State::WritingBody){if(!send_string(c))return;finish(c);return;}if(c.state==State::SendingFile){while(c.response.file_size>0){off_t off=lseek(c.response.file_fd,0,SEEK_CUR);auto n=sendfile(c.fd,c.response.file_fd,&off,c.response.file_size);if(n>0){lseek(c.response.file_fd,off,SEEK_SET);c.response.file_size-=n;metrics.bytes_sent+=n;c.activity=std::chrono::steady_clock::now();continue;}if(n<0&&errno==EINTR)continue;if(n<0&&(errno==EAGAIN||errno==EWOULDBLOCK))return;c.state=State::Closing;return;}finish(c);}}
  void expire(){auto now=std::chrono::steady_clock::now();std::vector<int> dead;for(auto const&[fd,c]:conns)if(std::chrono::duration_cast<std::chrono::milliseconds>(now-c.activity).count()>config.idle_timeout_ms)dead.push_back(fd);for(int fd:dead){++metrics.timed_out;close_conn(fd);}}
  void run(){epoll_event events[256];while(!shutdown_requested||!conns.empty()){int n=epoll_wait(ep,events,256,100);if(n<0&&errno==EINTR)continue;for(int i=0;i<n;++i){int fd=events[i].data.fd;if(fd==notify){register_pending();continue;}auto it=conns.find(fd);if(it==conns.end())continue;auto flags=events[i].events;if(flags&(EPOLLERR|EPOLLHUP|EPOLLRDHUP))it->second.state=State::Closing;else{if((flags&EPOLLIN)&&it->second.state==State::ReadingRequest)readable(it->second);if((flags&EPOLLOUT)&&it->second.state!=State::ReadingRequest)writable(it->second);}if(it!=conns.end()&&it->second.state==State::Closing)close_conn(fd);}expire();if(shutdown_requested){std::lock_guard l(mutex);while(!pending.empty()){close(pending.front().fd);pending.pop();--metrics.active;}}}}
};
int EpollServer::run(){int listener=create_listener(config_);if(listener<0){logger_.log(LogLevel::Error,"listen failed");return 1;}int flags=fcntl(listener,F_GETFL);fcntl(listener,F_SETFL,flags|O_NONBLOCK);std::vector<std::unique_ptr<Worker>> workers;for(std::size_t i=0;i<config_.workers;++i){workers.push_back(std::make_unique<Worker>(config_,metrics_));workers.back()->start();}logger_.log(LogLevel::Info,"epoll server started");std::size_t next=0;while(!shutdown_requested){sockaddr_in a{};socklen_t len=sizeof(a);int fd=accept4(listener,reinterpret_cast<sockaddr*>(&a),&len,SOCK_NONBLOCK|SOCK_CLOEXEC);if(fd<0){if(errno==EINTR)continue;if(errno==EAGAIN||errno==EWOULDBLOCK){std::this_thread::sleep_for(std::chrono::milliseconds(20));continue;}break;}if(metrics_.active>=config_.max_connections){close(fd);continue;}++metrics_.accepted;++metrics_.active;char ip[INET_ADDRSTRLEN]{};inet_ntop(AF_INET,&a.sin_addr,ip,sizeof(ip));workers[next++%workers.size()]->enqueue({fd,ip});}close(listener);for(auto&w:workers){std::uint64_t one=1;write(w->notify,&one,sizeof(one));}workers.clear();logger_.log(LogLevel::Info,"shutdown complete");return 0;}
}
