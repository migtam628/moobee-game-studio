#pragma once
#include <time.h>
// OpenOrbis bundled libc++ references this POSIX declaration in its headers.
#if defined(__FreeBSD__)
extern "C" int nanosleep(const struct timespec*, struct timespec*);
#endif
#include <string>
#include <stdint.h>
namespace moobee {
using CancelCheck=bool(*)(void*);
struct Reply {int status=0;int platformError=0;int platformErrno=0;const char* stage="input";std::string body;uint64_t receivedBytes=0;};
// Experimental native transport. Platform certificate semantics must be validated on hardware.
// Initialize before worker creation; shutdown only after all workers join.
bool initializeNetworkOwner();
void shutdownNetworkOwner();
bool httpsRequest(const std::string& origin,const std::string& path,const std::string& token,const std::string& post,Reply& reply,CancelCheck cancel=nullptr,void* context=nullptr);
bool pairDevice(const std::string& origin,const std::string& code,std::string& token,CancelCheck cancel=nullptr,void* context=nullptr);
bool catalogRequest(const std::string& origin,const std::string& token,Reply& reply);
}
