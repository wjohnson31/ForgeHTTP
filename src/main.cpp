#include "core/config.hpp"
#include "core/logger.hpp"
#include "core/metrics.hpp"
#include "server/common.hpp"
#include "server/epoll_server.hpp"
#include "server/threaded_server.hpp"
#include <csignal>
#include <iostream>
#include <memory>
using namespace forgehttp;
static void stop(int){shutdown_requested.store(true);}
int main(int argc,char**argv){try{auto c=parse_config(argc,argv);std::signal(SIGPIPE,SIG_IGN);std::signal(SIGINT,stop);std::signal(SIGTERM,stop);Metrics m;Logger l(c.log_level);std::unique_ptr<Server>s;if(c.mode==Mode::Epoll)s=std::make_unique<EpollServer>(c,m,l);else s=std::make_unique<ThreadedServer>(c,m,l);return s->run();}catch(std::exception const&e){std::cerr<<e.what()<<'\n'<<usage();return 2;}}
