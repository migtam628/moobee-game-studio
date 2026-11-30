#pragma once
#include "https.hpp"
#include <stdint.h>
namespace moobee {
// One writer per private directory. Job identity is the trusted manifest hash.
struct Stage {std::string root,hash;uint64_t size=0;};
bool stageOffset(const Stage& job,uint64_t& offset);
bool appendStage(const Stage& job,uint64_t offset,const std::string& bytes);
bool finalizeStage(const Stage& job,CancelCheck cancel=nullptr,void* context=nullptr);
// Check presence without reading contents; caller must verify before use.
bool finalStagePresent(const Stage& job,bool& present);
bool verifiedStage(const Stage& job,CancelCheck cancel=nullptr,void* context=nullptr);
}
