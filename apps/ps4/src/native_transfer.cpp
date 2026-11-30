#include "native_transfer.hpp"
#include <stdio.h>
#include "space.hpp"
#include "ack_outbox.hpp"
#if __has_include(<sys/statvfs.h>)
#include <sys/statvfs.h>
#define MOOBEE_STATVFS 1
#else
#define MOOBEE_STATVFS 0
#endif
namespace moobee {
namespace {
Step failure(const Reply& r){return r.status==423?Step::Paused:(r.status==429||r.status==502||r.status==503||r.status==504)?Step::Retryable:Step::Failed;}
bool report(const Credentials& c,const std::string& prefix,const Stage& job,uint64_t bytes,bool verified,CancelCheck cancel,void* context){const auto id=prefix.substr(prefix.rfind('/')+1);if(!saveAck(job.root,id,{job.hash,bytes,verified}))return false;char n[32];snprintf(n,sizeof(n),"%llu",static_cast<unsigned long long>(bytes));Reply reply;const std::string body="{\"sha256\":\""+job.hash+"\",\"bytes\":"+n+",\"verified\":"+(verified?"true":"false")+"}";return httpsRequest(c.origin,prefix+"/ack",c.token,body,reply,cancel,context)&&clearAck(job.root,id);}
}
Step nativeDownloadStep(const Credentials& creds,const std::string& id,const std::string& root,uint64_t& bytes,CancelCheck cancel,void* context){
 bytes=0;const std::string prefix="/api/v1/native-transfer/"+id;Reply reply;Stage job;
 if(!httpsRequest(creds.origin,prefix+"/manifest",creds.token,"",reply,cancel,context) )return failure(reply);if(!nativeManifest(reply.body,root,job))return Step::Failed;
 if(!httpsRequest(creds.origin,prefix+"/control",creds.token,"",reply,cancel,context))return failure(reply);
 const auto& control=reply.body;if(control.compare(0,6,"MOOC1\n")!=0)return Step::Failed;auto end=control.find('\n',6);if(end==std::string::npos||end==6||end-6>15||control.size()!=end+3||control.back()!='\n'||(control[end+1]!='0'&&control[end+1]!='1'))return Step::Failed;auto revision=control.substr(6,end-6);for(char c:revision)if(c<'0'||c>'9')return Step::Failed;const bool paused=control[end+1]=='1';Reply seen;httpsRequest(creds.origin,prefix+"/control",creds.token,"{\"revision\":"+revision+"}",seen,cancel,context);if(paused)return Step::Paused;
 if(verifiedStage(job)){if(!finalizeStage(job))return Step::Failed;bytes=job.size;return report(creds,prefix,job,bytes,true,cancel,context)?Step::Verified:Step::Retryable;}
 if(!stageOffset(job,bytes))return Step::Failed;
 PendingAck pending;if(loadAck(root,id,pending)&&pending.hash==job.hash&&!pending.verified&&pending.bytes<=bytes){if(!report(creds,prefix,job,bytes,false,cancel,context))return Step::Retryable;}
 if(bytes==job.size){if(!finalizeStage(job))return Step::Failed;return report(creds,prefix,job,bytes,true,cancel,context)?Step::Verified:Step::Retryable;}
#if MOOBEE_STATVFS
 struct statvfs space{};if(statvfs(root.c_str(),&space)!=0||!space.f_frsize||uint64_t(space.f_bavail)>UINT64_MAX/uint64_t(space.f_frsize)||!enoughSpace(uint64_t(space.f_bavail)*uint64_t(space.f_frsize),job.size,bytes))return Step::Failed;
#else
 // No known capacity ABI: do not assume unlimited storage.
 return Step::Failed;
#endif
 char offset[32];snprintf(offset,sizeof(offset),"%llu",static_cast<unsigned long long>(bytes));if(!httpsRequest(creds.origin,prefix+"/chunk/"+offset+"/"+job.hash,creds.token,"",reply,cancel,context))return failure(reply);
 uint64_t expected=job.size-bytes;if(expected>256*1024)expected=256*1024;
 if((cancel&&cancel(context))||reply.body.size()!=expected||!appendStage(job,bytes,reply.body))return Step::Failed;
 bytes+=expected;if(bytes==job.size){if(!finalizeStage(job))return Step::Failed;return report(creds,prefix,job,bytes,true,cancel,context)?Step::Verified:Step::Retryable;}return report(creds,prefix,job,bytes,false,cancel,context)?Step::Progress:Step::Retryable;
}
}
