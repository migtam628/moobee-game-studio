#include "native_transfer.hpp"
#include <stdio.h>
#include "space.hpp"
#include "ack_outbox.hpp"
#include "reservations.hpp"
#include <SDL2/SDL.h>
#if __has_include(<sys/statvfs.h>)
#include <sys/statvfs.h>
#define MOOBEE_STATVFS 1
#else
#define MOOBEE_STATVFS 0
#endif
namespace moobee {
namespace {
SDL_mutex* reservationMutex=nullptr;
Reservations ledger;
struct ReservationScope {
 std::string hash;bool held=false;
 bool claim(const std::string& h){if(!reservationMutex||SDL_LockMutex(reservationMutex)!=0)return false;held=ledger.reserve(h,UINT64_MAX,0,0,0);if(held)hash=h;SDL_UnlockMutex(reservationMutex);return held;}
 Capacity capacity(const Stage& job,uint64_t bytes){
#if MOOBEE_STATVFS
  if(!held||SDL_LockMutex(reservationMutex)!=0)return Capacity::Insufficient;struct statvfs space{};
  Capacity result=Capacity::Insufficient;if(statvfs(job.root.c_str(),&space)==0&&space.f_frsize&&uint64_t(space.f_bavail)<=UINT64_MAX/uint64_t(space.f_frsize)){const auto available=uint64_t(space.f_bavail)*uint64_t(space.f_frsize);result=ledger.capacity(hash,available,job.size,bytes);if(result==Capacity::Available&&!ledger.allocate(hash,available,job.size,bytes))result=Capacity::Insufficient;}
  SDL_UnlockMutex(reservationMutex);return result;
#else
  (void)job;(void)bytes;return Capacity::Insufficient;
#endif
 }
 ~ReservationScope(){if(held&&SDL_LockMutex(reservationMutex)==0){ledger.release(hash);SDL_UnlockMutex(reservationMutex);}}
};
Step failure(const Reply& r){return r.status==423?Step::Paused:retryableReply(r)?Step::Retryable:Step::Failed;}
Step report(const Credentials& c,const std::string& prefix,const Stage& job,uint64_t bytes,bool verified,CancelCheck cancel,void* context){const auto id=prefix.substr(prefix.rfind('/')+1);if(!saveAck(job.root,id,{job.hash,bytes,verified}))return Step::Failed;char n[32];snprintf(n,sizeof(n),"%llu",static_cast<unsigned long long>(bytes));Reply reply;const std::string body="{\"sha256\":\""+job.hash+"\",\"bytes\":"+n+",\"verified\":"+(verified?"true":"false")+"}";if(!httpsRequest(c.origin,prefix+"/ack",c.token,body,reply,cancel,context))return failure(reply);if(!clearAck(job.root,id))return Step::Failed;return verified?Step::Verified:Step::Progress;}
}
bool initializeTransferReservations(){if(reservationMutex)return false;reservationMutex=SDL_CreateMutex();return reservationMutex!=nullptr;}
void shutdownTransferReservations(){if(reservationMutex){SDL_DestroyMutex(reservationMutex);reservationMutex=nullptr;}}
Step nativeDownloadStep(const Credentials& creds,const std::string& id,const std::string& root,uint64_t& bytes,CancelCheck cancel,void* context,uint64_t* payloadBytes){
 bytes=UnknownLocalBytes;if(payloadBytes)*payloadBytes=0;const std::string prefix="/api/v1/native-transfer/"+id;Reply reply;Stage job;
 if(!httpsRequest(creds.origin,prefix+"/manifest",creds.token,"",reply,cancel,context) )return failure(reply);if(!nativeManifest(reply.body,root,job))return Step::Failed;ReservationScope reservation;if(!reservation.claim(job.hash))return Step::Contended;
 if(!httpsRequest(creds.origin,prefix+"/control",creds.token,"",reply,cancel,context))return failure(reply);
 const auto& control=reply.body;if(control.compare(0,6,"MOOC1\n")!=0)return Step::Failed;auto end=control.find('\n',6);if(end==std::string::npos||end==6||end-6>15||control.size()!=end+3||control.back()!='\n'||(control[end+1]!='0'&&control[end+1]!='1'))return Step::Failed;auto revision=control.substr(6,end-6);for(char c:revision)if(c<'0'||c>'9')return Step::Failed;const bool paused=control[end+1]=='1';Reply seen;if(!httpsRequest(creds.origin,prefix+"/control",creds.token,"{\"revision\":"+revision+"}",seen,cancel,context)){if(seen.status==409)return Step::Retryable;return failure(seen);}
 // Reconcile durable local state even while remotely paused; never dispatch a new chunk.
 bool finalPresent=false;if(!finalStagePresent(job,finalPresent))return Step::Failed;if(finalPresent){if(!finalizeStage(job,cancel,context))return Step::Failed;bytes=job.size;return report(creds,prefix,job,bytes,true,cancel,context);}
 uint64_t offsetBytes=0;if((cancel&&cancel(context))||!stageOffset(job,offsetBytes))return Step::Failed;bytes=offsetBytes;
 PendingAck pending;bool reconciled=false;if(loadAck(root,id,pending)&&pending.hash==job.hash&&!pending.verified&&pending.bytes<=bytes){auto result=report(creds,prefix,job,bytes,false,cancel,context);if(result!=Step::Progress)return result;reconciled=true;}
 if(bytes==job.size){if(!finalizeStage(job,cancel,context))return Step::Failed;return report(creds,prefix,job,bytes,true,cancel,context);}
 if(paused){if(bytes>0&&!reconciled){const auto result=report(creds,prefix,job,bytes,false,cancel,context);if(result!=Step::Progress)return result;}return Step::Paused;}
const auto capacity=reservation.capacity(job,bytes);if(capacity==Capacity::Contended)return Step::Contended;if(capacity!=Capacity::Available)return Step::Failed;
 char offset[32];snprintf(offset,sizeof(offset),"%llu",static_cast<unsigned long long>(bytes));if(!httpsRequest(creds.origin,prefix+"/chunk/"+offset+"/"+job.hash,creds.token,"",reply,cancel,context)){if(payloadBytes)*payloadBytes=reply.receivedBytes;return failure(reply);}
 if(payloadBytes)*payloadBytes=reply.receivedBytes;uint64_t expected=job.size-bytes;if(expected>256*1024)expected=256*1024;
 if((cancel&&cancel(context))||reply.body.size()!=expected||!appendStage(job,bytes,reply.body))return Step::Failed;
 bytes+=expected;if(bytes==job.size){if(!finalizeStage(job,cancel,context))return Step::Failed;return report(creds,prefix,job,bytes,true,cancel,context);}return report(creds,prefix,job,bytes,false,cancel,context);
}
}
