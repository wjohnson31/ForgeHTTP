#include "http/parser.hpp"
#include "http/response.hpp"
#include "server/common.hpp"
#include <cstdlib>
#include <iostream>
using namespace forgehttp;
static int failures=0;
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": "#x"\n";++failures;}}while(0)
static ParseResult parse(std::string_view s,HttpRequest&r){std::size_t n=0;return parse_request(s,r,n);}
int main(){
  HttpRequest r;CHECK(parse("GET / HTTP/1.1\r\nHost: localhost\r\n\r\n",r)==ParseResult::Complete);CHECK(r.method=="GET"&&r.keep_alive);
  CHECK(parse("HEAD /a HTTP/1.1\r\nhOsT: x\r\nConnection: close\r\n\r\n",r)==ParseResult::Complete);CHECK(!r.keep_alive);
  CHECK(parse("GET / HTTP/1.1\r\nHost: x\r\n",r)==ParseResult::Incomplete);
  CHECK(parse("BROKEN\r\n\r\n",r)==ParseResult::Invalid);
  CHECK(parse("GET / HTTP/1.0\r\nHost: x\r\n\r\n",r)==ParseResult::VersionUnsupported);
  CHECK(parse("GET / HTTP/1.1\r\nHost: x\r\nContent-Length: 1\r\n\r\n",r)==ParseResult::BodyUnsupported);
  std::string huge(4097,'a');CHECK(parse("GET /"+huge+" HTTP/1.1\r\nHost: x\r\n\r\n",r)==ParseResult::UriTooLong);
  bool ok=false;CHECK(url_decode("/%2e%2e/x",ok)=="/../x"&&ok);url_decode("/%zz",ok);CHECK(!ok);
  CHECK(mime_type("x.html").starts_with("text/html"));CHECK(mime_type("x.bin")=="application/octet-stream");
  CHECK(simple_response(404,"Not Found\n",true).find("Content-Length: 10")!=std::string::npos);
  TokenBucket bucket;for(int i=0;i<100;++i)CHECK(bucket.allow("ip"));CHECK(!bucket.allow("ip"));
  return failures?EXIT_FAILURE:EXIT_SUCCESS;
}
