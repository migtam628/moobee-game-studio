#pragma once
#include "staging.hpp"
namespace moobee {
struct PendingAck{std::string hash;uint64_t bytes=0;bool verified=false;};
bool saveAck(const std::string& root,const std::string& id,const PendingAck& ack);
bool loadAck(const std::string& root,const std::string& id,PendingAck& ack);
bool clearAck(const std::string& root,const std::string& id);
}
