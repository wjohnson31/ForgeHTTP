#include "server/common.hpp"
#include "http/response.hpp"
#include "http/parser.hpp"
#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace forgehttp {
std::atomic_bool shutdown_requested{false};
bool TokenBucket::allow(std::string const& key){auto now=std::chrono::steady_clock::now();auto& b=buckets_[key];double elapsed=std::chrono::duration<double>(now-b.last).count();b.tokens=std::min(100.0,b.tokens+elapsed*50.0);b.last=now;if(b.tokens<1)return false;b.tokens-=1;return true;}
static PreparedResponse text(int status,std::string body,bool keep,bool head=false,std::string_view extra={}){PreparedResponse r;r.status=status;r.head=head;auto len=body.size();r.body=head?"":std::move(body);r.headers=response_headers(status,"text/plain; charset=utf-8",len,keep,extra);return r;}
static int secure_open(std::string const& root,std::string_view raw,std::int64_t& size,int& status,std::string& logical){
  auto q=raw.find('?');raw=raw.substr(0,q);bool ok=false;auto decoded=url_decode(raw,ok);if(!ok){status=400;return-1;}if(decoded=="/")decoded="/index.html";if(decoded.empty()||decoded[0]!='/'){status=403;return-1;}
  int dir=::open(root.c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(dir<0){status=500;return-1;}std::size_t pos=1;std::vector<std::string> parts;while(pos<=decoded.size()){auto slash=decoded.find('/',pos);auto part=decoded.substr(pos,slash-pos);if(part==".."||part=="."||part.empty()){if(part==".."||part=="."){::close(dir);status=403;return-1;}}else parts.push_back(part);if(slash==std::string::npos)break;pos=slash+1;}if(parts.empty()){::close(dir);status=403;return-1;}
  for(std::size_t i=0;i+1<parts.size();++i){int next=::openat(dir,parts[i].c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);::close(dir);if(next<0){status=(errno==EACCES||errno==ELOOP)?403:404;return-1;}dir=next;}
  int fd=::openat(dir,parts.back().c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC);::close(dir);if(fd<0){status=(errno==EACCES||errno==ELOOP)?403:404;return-1;}struct stat st{};if(::fstat(fd,&st)<0){::close(fd);status=500;return-1;}if(!S_ISREG(st.st_mode)){::close(fd);status=403;return-1;}size=st.st_size;logical=decoded;status=200;return fd;
}
PreparedResponse prepare_response(HttpRequest const& req,Config const& config,Metrics& metrics,bool allowed){bool head=req.method=="HEAD";if(req.method!="GET"&&!head)return text(405,"Method Not Allowed\n",req.keep_alive,head,"Allow: GET, HEAD\r\n");if(!allowed){++metrics.rate_limited;return text(429,"Too Many Requests\n",req.keep_alive,head,"Retry-After: 1\r\n");}auto target=req.target.substr(0,req.target.find('?'));if(target=="/health"){std::string body="{\"status\":\"ok\"}\n";PreparedResponse r;r.status=200;r.head=head;r.body=head?"":body;r.headers=response_headers(200,"application/json",body.size(),req.keep_alive);return r;}if(target=="/metrics"){auto body=metrics.render();PreparedResponse r;r.status=200;r.head=head;r.body=head?"":body;r.headers=response_headers(200,"text/plain; version=0.0.4",body.size(),req.keep_alive);return r;}PreparedResponse r;r.head=head;std::string logical;r.file_fd=secure_open(config.root,req.target,r.file_size,r.status,logical);if(r.file_fd<0)return text(r.status,reason_phrase(r.status)+"\n",req.keep_alive,head);r.headers=response_headers(200,mime_type(logical),r.file_size,req.keep_alive);return r;}
void close_response_file(PreparedResponse&r){if(r.file_fd>=0){::close(r.file_fd);r.file_fd=-1;}}
int create_listener(Config const& c){int fd=::socket(AF_INET,SOCK_STREAM,0);if(fd<0)return-1;fcntl(fd,F_SETFD,FD_CLOEXEC);int one=1;setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,&one,sizeof(one));sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(c.port);if(inet_pton(AF_INET,c.host.c_str(),&a.sin_addr)!=1||bind(fd,reinterpret_cast<sockaddr*>(&a),sizeof(a))<0||listen(fd,512)<0){::close(fd);return-1;}return fd;}
bool send_all(int fd,std::string_view d){while(!d.empty()){auto n=::send(fd,d.data(),d.size(),MSG_NOSIGNAL);if(n>0)d.remove_prefix(n);else if(n<0&&errno==EINTR)continue;else return false;}return true;}
}
