#include "http/parser.hpp"
#include <algorithm>
#include <charconv>
#include <cctype>

namespace forgehttp {
static std::string lower(std::string_view s) { std::string r(s); std::transform(r.begin(),r.end(),r.begin(),[](unsigned char c){return std::tolower(c);}); return r; }
static std::string_view trim(std::string_view s) { while(!s.empty()&&(s.front()==' '||s.front()=='\t')) s.remove_prefix(1); while(!s.empty()&&(s.back()==' '||s.back()=='\t')) s.remove_suffix(1); return s; }

std::string url_decode(std::string_view s, bool& ok) {
  ok=true; std::string out; out.reserve(s.size());
  auto hex=[](char c)->int { if(c>='0'&&c<='9')return c-'0'; if(c>='a'&&c<='f')return c-'a'+10; if(c>='A'&&c<='F')return c-'A'+10; return -1; };
  for(std::size_t i=0;i<s.size();++i) { if(s[i]!='%') { out.push_back(s[i]); continue; } if(i+2>=s.size()){ok=false;return{};} int a=hex(s[i+1]),b=hex(s[i+2]); if(a<0||b<0){ok=false;return{};} char c=static_cast<char>((a<<4)|b); if(c=='\0'||c=='\r'||c=='\n'){ok=false;return{};} out.push_back(c); i+=2; }
  return out;
}

ParseResult parse_request(std::string_view b, HttpRequest& req, std::size_t& consumed, ParserLimits lim) {
  consumed=0; req={};
  auto line_end=b.find("\r\n");
  if(line_end==std::string_view::npos) return b.size()>lim.request_line?ParseResult::TooLarge:ParseResult::Incomplete;
  if(line_end>lim.request_line) return ParseResult::TooLarge;
  auto line=b.substr(0,line_end); auto p1=line.find(' '); auto p2=p1==line.npos?line.npos:line.find(' ',p1+1);
  if(p1==line.npos||p2==line.npos||p1==0||p2==p1+1||line.find(' ',p2+1)!=line.npos) return ParseResult::Invalid;
  req.method=std::string(line.substr(0,p1)); req.target=std::string(line.substr(p1+1,p2-p1-1)); req.version=std::string(line.substr(p2+1));
  if(req.target.size()>lim.uri) return ParseResult::UriTooLong;
  if(req.target.empty()||req.target.front()!='/') return ParseResult::Invalid;
  if(req.version!="HTTP/1.1") return ParseResult::VersionUnsupported;
  auto end=b.find("\r\n\r\n");
  if(end==b.npos) return b.size()>lim.headers?ParseResult::TooLarge:ParseResult::Incomplete;
  consumed=end+4; if(consumed>lim.headers) return ParseResult::TooLarge;
  std::size_t pos=line_end+2,count=0;
  while(pos<end) { auto e=b.find("\r\n",pos); if(e==b.npos||e>end) return ParseResult::Invalid; auto h=b.substr(pos,e-pos); if(h.empty()||h.front()==' '||h.front()=='\t') return ParseResult::Invalid; auto colon=h.find(':'); if(colon==h.npos||colon==0) return ParseResult::Invalid; if(++count>lim.count)return ParseResult::TooLarge; auto name=lower(h.substr(0,colon)); for(unsigned char c:name) if(!std::isalnum(c)&&c!='-')return ParseResult::Invalid; req.headers[name]=std::string(trim(h.substr(colon+1))); pos=e+2; }
  if(!req.headers.contains("host")||req.headers["host"].empty()) return ParseResult::Invalid;
  if(auto it=req.headers.find("content-length");it!=req.headers.end()) { std::size_t n=0; auto [ptr,ec]=std::from_chars(it->second.data(),it->second.data()+it->second.size(),n); if(ec!=std::errc{}||ptr!=it->second.data()+it->second.size())return ParseResult::Invalid; if(n>0)return ParseResult::BodyUnsupported; }
  if(auto it=req.headers.find("transfer-encoding");it!=req.headers.end()) return ParseResult::BodyUnsupported;
  if(auto it=req.headers.find("connection");it!=req.headers.end()&&lower(it->second)=="close") req.keep_alive=false;
  return ParseResult::Complete;
}
}
