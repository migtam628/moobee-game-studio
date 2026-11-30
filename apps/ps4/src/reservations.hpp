#pragma once
#include "https.hpp"
#include <vector>
#include <stdint.h>
namespace moobee {
// Caller serializes access (native runtime uses a shared mutex). The ledger
// deliberately rejects duplicate package hashes.
enum class Capacity {Available,Contended,Insufficient};
class Reservations {
 struct Entry {std::string hash;uint64_t remaining;};
 std::vector<Entry> entries;
public:
 bool reserve(const std::string& hash,uint64_t available,uint64_t size,uint64_t partial,uint64_t safety=16*1024*1024){
  if(hash.size()!=64||partial>size||available<safety||entries.size()>=4)return false;
  uint64_t budget=available-safety;
  for(const auto& e:entries){if(e.hash==hash||e.remaining>budget)return false;budget-=e.remaining;}
  if(size-partial>budget)return false;
  entries.push_back({hash,size-partial});return true;
 }
 Capacity capacity(const std::string& hash,uint64_t available,uint64_t size,uint64_t partial,uint64_t safety=16*1024*1024)const{if(partial>size||available<safety||size-partial>available-safety)return Capacity::Insufficient;uint64_t budget=available-safety;bool own=false;for(const auto& e:entries){if(e.hash==hash){own=true;continue;}if(e.remaining>budget)return Capacity::Contended;budget-=e.remaining;}return !own?Capacity::Insufficient:size-partial>budget?Capacity::Contended:Capacity::Available;}
 bool allocate(const std::string& hash,uint64_t available,uint64_t size,uint64_t partial,uint64_t safety=16*1024*1024){
  if(partial>size||available<safety)return false;
  uint64_t budget=available-safety;Entry* own=nullptr;
  for(auto& e:entries){if(e.hash==hash){own=&e;continue;}if(e.remaining>budget)return false;budget-=e.remaining;}
  if(!own||size-partial>budget)return false;
  own->remaining=size-partial;return true;
 }
 void release(const std::string& hash){for(auto it=entries.begin();it!=entries.end();++it)if(it->hash==hash){entries.erase(it);return;}}
 size_t count()const{return entries.size();}
};
inline uint32_t workerRate(uint32_t aggregate,unsigned workers){if(!aggregate)return 0;if(!workers||workers>4||aggregate<workers)return 0;return aggregate/workers;}
}
