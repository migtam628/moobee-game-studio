#include "native_transfer.hpp"
#include <stdio.h>
namespace moobee {
Step nativeDownloadStep(const Credentials& creds,const std::string& id,const std::string& root,uint64_t& bytes){
 bytes=0;const std::string prefix="/api/v1/native-transfer/"+id;Reply reply;Stage job;
 if(!httpsRequest(creds.origin,prefix+"/manifest",creds.token,"",reply)||!nativeManifest(reply.body,root,job))return Step::Failed;
 if(verifiedStage(job)){bytes=job.size;return Step::Verified;}
 if(!stageOffset(job,bytes))return Step::Failed;
 if(bytes==job.size)return finalizeStage(job)?Step::Verified:Step::Failed;
 char offset[32];snprintf(offset,sizeof(offset),"%llu",static_cast<unsigned long long>(bytes));if(!httpsRequest(creds.origin,prefix+"/chunk/"+offset+"/"+job.hash,creds.token,"",reply))return Step::Failed;
 uint64_t expected=job.size-bytes;if(expected>256*1024)expected=256*1024;
 if(reply.body.size()!=expected||!appendStage(job,bytes,reply.body))return Step::Failed;
 bytes+=expected;if(bytes==job.size)return finalizeStage(job)?Step::Verified:Step::Failed;return Step::Progress;
}
}
