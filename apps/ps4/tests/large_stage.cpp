#include "../src/staging.hpp"
#include <cassert>
#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
int main(){char root[]="/tmp/moo-large-stage-XXXXXX";assert(mkdtemp(root));const uint64_t offset=4294967296ULL+17;moobee::Stage j{root,std::string(64,'a'),offset+4};const std::string p=j.root+"/"+j.hash+".part";int fd=open(p.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);assert(fd>=0);assert(ftruncate(fd,static_cast<off_t>(offset))==0);assert(close(fd)==0);uint64_t n=0;assert(moobee::stageOffset(j,n)&&n==offset);assert(!moobee::appendStage(j,offset-1,"test"));assert(moobee::appendStage(j,offset,"test"));assert(moobee::stageOffset(j,n)&&n==offset+4);assert(unlink(p.c_str())==0);assert(mkfifo(p.c_str(),0600)==0);assert(!moobee::stageOffset(j,n));assert(!moobee::appendStage(j,0,"x"));assert(unlink(p.c_str())==0);assert(rmdir(root)==0);}
