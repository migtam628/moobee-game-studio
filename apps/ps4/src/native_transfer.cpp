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
namespace {
Step failure(const Reply& r){return r.status==423?Step::Paused:(r.status==429||r.status==502||r.status==503||r.status==504)?Step::Retryable:Step::Failed;}
void report(const Credentials& c,const std::string& prefix,const Stage& job,uint64_t bytes,bool verified,CancelCheck cancel,void* context){char n[32];snprintf(n,sizeof(n),"%llu",static_cast<unsigned long long>(bytes));Reply reply;const std::string body="{\"sha256\":\""+job.hash+"\",\"bytes\":"+n+",\"verified\":"+(verified?"true":"false")+"}";httpsRequest(c.origin,prefix+"/ack",c.token,body,reply,cancel,context);}
}
Step nativeDownloadStep(const Credentials& creds,const std::string& id,const std::string& root,uint64_t& bytes,CancelCheck cancel,void* context){
 bytes=0;const std::string prefix="/api/v1/native-transfer/"+id;Reply reply;Stage job;
 if(!httpsRequest(creds.origin,prefix+"/manifest",creds.token,"",reply,cancel,context) )return failure(reply);if(!nativeManifest(reply.body,root,job))return Step::Failed;
 if(verifiedStage(job)){if(!finalizeStage(job))return Step::Failed;bytes=job.size;report(creds,prefix,job,bytes,true,cancel,context);return Step::Verified;}
 if(!stageOffset(job,bytes))return Step::Failed;
 if(bytes==job.size){if(!finalizeStage(job))return Step::Failed;report(creds,prefix,job,bytes,true,cancel,context);return Step::Verified;}
#if MOOBEE_STATVFS
 struct statvfs space{};if(statvfs(root.c_str(),&space)!=0||!space.f_frsize||uint64_t(space.f_bavail)>UINT64_MAX/uint64_t(space.f_frsize)||!enoughSpace(uint64_t(space.f_bavail)*uint64_t(space.f_frsize),job.size,bytes))return Step::Failed;
#else
 // No known capacity ABI: do not assume unlimited storage.
 return Step::Failed;
#endif
 char offset[32];snprintf(offset,sizeof(offset),"%llu",static_cast<unsigned long long>(bytes));if(!httpsRequest(creds.origin,prefix+"/chunk/"+offset+"/"+job.hash,creds.token,"",reply,cancel,context))return failure(reply);
 uint64_t expected=job.size-bytes;if(expected>256*1024)expected=256*1024;
 if((cancel&&cancel(context))||reply.body.size()!=expected||!appendStage(job,bytes,reply.body))return Step::Failed;
 bytes+=expected;if(bytes==job.size){if(!finalizeStage(job))return Step::Failed;report(creds,prefix,job,bytes,true,cancel,context);return Step::Verified;}report(creds,prefix,job,bytes,false,cancel,context);return Step::Progress;
}
}
