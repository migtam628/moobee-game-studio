#include "../src/staging.hpp"
#include "../src/sha256.hpp"
#include <cassert>
#include <cstdlib>
#include <unistd.h>
bool cancelled(void*){return true;}
int main(){moobee::Sha256 h;h.update("abc",3);char hex[65];h.hex(hex);assert(std::string(hex)=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");char d[]="/tmp/moobee-stage-XXXXXX";assert(mkdtemp(d));moobee::Stage s{d,hex,3};uint64_t off=0;assert(moobee::stageOffset(s,off)&&off==0);assert(moobee::appendStage(s,0,"a"));assert(moobee::stageOffset(s,off)&&off==1);assert(!moobee::appendStage(s,0,"b"));assert(!moobee::finalizeStage(s));assert(moobee::appendStage(s,1,"bc"));assert(!moobee::finalizeStage(s,cancelled));assert(access((s.root+"/"+s.hash+".pkg").c_str(),F_OK)!=0);assert(moobee::finalizeStage(s));assert(!moobee::verifiedStage(s,cancelled));assert(moobee::verifiedStage(s));assert(moobee::finalizeStage(s));assert(link((s.root+"/"+s.hash+".pkg").c_str(),(s.root+"/"+s.hash+".part").c_str())==0);assert(moobee::finalizeStage(s));assert(access((s.root+"/"+s.hash+".part").c_str(),F_OK)!=0);assert(unlink((s.root+"/"+s.hash+".pkg").c_str())==0);assert(rmdir(d)==0);}
