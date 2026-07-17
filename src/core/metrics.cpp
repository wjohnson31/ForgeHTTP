#include "core/metrics.hpp"
namespace forgehttp {
void Metrics::record_status(int s){if(s>=200&&s<300)++status_2xx;else if(s>=400&&s<500)++status_4xx;else if(s>=500)++status_5xx;}
void Metrics::record_duration(std::uint64_t v){duration_sum_us+=v;auto old=duration_max_us.load();while(v>old&&!duration_max_us.compare_exchange_weak(old,v)){} }
std::string Metrics::render()const{
#define M(n,v) "forgehttp_" n " " + std::to_string((v).load()) + "\n"
 return M("connections_accepted_total",accepted)+M("active_connections",active)+M("requests_total",requests)+M("bytes_received_total",bytes_received)+M("bytes_sent_total",bytes_sent)+M("parse_errors_total",parse_errors)+M("rate_limited_total",rate_limited)+M("connections_timed_out_total",timed_out)+M("responses_2xx_total",status_2xx)+M("responses_4xx_total",status_4xx)+M("responses_5xx_total",status_5xx)+M("request_duration_microseconds_sum",duration_sum_us)+M("request_duration_microseconds_max",duration_max_us);
#undef M
}
}
