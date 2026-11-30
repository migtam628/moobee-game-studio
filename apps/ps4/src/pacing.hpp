#pragma once
#include <stdint.h>
namespace moobee {
inline uint32_t pacingDelay(uint64_t bytes,uint32_t kibPerSecond,uint32_t elapsedMs){if(!kibPerSecond)return 0;if(bytes>260*1024)bytes=260*1024;uint64_t rate=uint64_t(kibPerSecond)*1024,ms=(bytes*1000+rate-1)/rate;return ms>elapsedMs?uint32_t(ms-elapsedMs):0;}
inline uint32_t retryDelay(unsigned failures){return failures>=1&&failures<=3?1000u<<(failures-1):0;}
}
