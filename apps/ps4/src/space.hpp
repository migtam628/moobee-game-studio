#pragma once
#include <stdint.h>
namespace moobee {
inline bool enoughSpace(uint64_t available,uint64_t size,uint64_t partial,uint64_t reserve=16*1024*1024){return partial<=size&&available>=reserve&&available-reserve>=size-partial;}
}
