#include "native_transfer.hpp"
#include <stdio.h>
#include "space.hpp"
#if __has_include(<sys/statvfs.h>)
#include <sys/statvfs.h>
#define MOOBEE_STATVFS 1
#else
#define MOOBEE_STATVFS 0
#endif
namespace moobee {
Step nativeDownloadStep(const Credentials& creds,const std::string& id,const std::string& root,uint64_t& bytes,CancelCheck cancel,void* context){
 bytes=0;const std::string prefix="/api/v1/native-transfer/"+id;Reply reply;Stage job;
 if(!httpsRequest(creds.origin,prefix+"/manifest",creds.token,"",reply,cancel,context)||!nativeManifest(reply.body,root,job))return Step::Failed;
 if(verifiedStage(job)){bytes=job.size;return Step::Verified;}
 if(!stageOffset(job,bytes))return Step::Failed;
 if(bytes==job.size)return finalizeStage(job)?Step::Verified:Step::Failed;
#if MOOBEE_STATVFS
 struct statvfs space{};if(statvfs(root.c_str(),&space)!=0||!space.f_frsize||uint64_t(space.f_bavail)>UINT64_MAX/uint64_t(space.f_frsize)||!enoughSpace(uint64_t(space.f_bavail)*uint64_t(space.f_frsize),job.size,bytes))return Step::Failed;
#else
 // No known capacity ABI: do not assume unlimited storage.
 return Step::Failed;
#endif
 char offset[32];snprintf(offset,sizeof(offset),"%llu",static_cast<unsigned long long>(bytes));if(!httpsRequest(creds.origin,prefix+"/chunk/"+offset+"/"+job.hash,creds.token,"",reply,cancel,context))return Step::Failed;
 uint64_t expected=job.size-bytes;if(expected>256*1024)expected=256*1024;
 if((cancel&&cancel(context))||reply.body.size()!=expected||!appendStage(job,bytes,reply.body))return Step::Failed;
 bytes+=expected;if(bytes==job.size)return finalizeStage(job)?Step::Verified:Step::Failed;return Step::Progress;
}
}
