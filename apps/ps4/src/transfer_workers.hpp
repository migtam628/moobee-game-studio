#pragma once
#include "jobs.hpp"
#include "native_transfer.hpp"
#include "pacing.hpp"
#include "reservations.hpp"
namespace moobee {
// All job persistence and dispatch occur on the UI thread. Worker results are
// read only after poll() joins; each worker owns its cancellation state.
template<class Worker,unsigned Count> class TransferWorkers {
 static_assert(Count>=1&&Count<=2,"bounded experimental workers");
 struct Slot {Worker worker;std::string id;uint64_t before=0;uint32_t started=0,due=0,rateAtStart=0;};
 Slot slots[Count];bool enabled=false;uint32_t remoteDue=0;size_t remoteCursor=0;
 bool update(NativeJobs& jobs,const std::string& id,JobState state,uint64_t bytes,bool& ready){if(jobs.change(id,state,bytes))return true;ready=false;pause();return false;}
public:
 bool running()const{return enabled;}
 bool busy()const{for(const auto& s:slots)if(s.worker.busy()||!s.id.empty())return true;return false;}
 void start(){enabled=true;}
 void pause(){enabled=false;for(auto& s:slots)if(s.worker.busy())s.worker.cancel();}
 void join(){pause();for(auto& s:slots)s.worker.join();}
 void tick(NativeJobs& jobs,bool& ready,const Credentials& c,const std::string& root,uint32_t rate,uint32_t now,std::string& status){
  if(!ready)pause();
  for(auto& s:slots){
   if(s.worker.poll()){
    auto result=s.worker.step;auto bytes=knownLocalBytes(s.worker.bytes,s.before);const uint32_t pace=pacingDelay(s.worker.payloadBytes,s.rateAtStart,now-s.started);s.due=now+pace;
    if(result==Step::Verified){update(jobs,s.id,JobState::Verified,bytes,ready);status="VERIFIED - MANUAL INSTALL ONLY";s.id.clear();}
    else if(!enabled||s.worker.wasCancelled()){update(jobs,s.id,JobState::Paused,bytes>=s.before?bytes:s.before,ready);status="PAUSED";s.id.clear();}
    else if(result==Step::Paused){update(jobs,s.id,JobState::RemotePaused,bytes>=s.before?bytes:s.before,ready);remoteDue=now+5000;status="REMOTE PAUSED";s.id.clear();}
    else if(result==Step::Contended){s.due=now+(pace>250?pace:250);status="WAITING FOR PACKAGE";}
    else if(result==Step::Progress){update(jobs,s.id,JobState::Running,bytes,ready);status="TRANSFERRING";s.due=now+pace;}
    else {if(update(jobs,s.id,JobState::Failed,bytes,ready)&&result==Step::Retryable){unsigned attempts=0;for(const auto& j:jobs.list())if(j.id==s.id)attempts=j.attempts;if(jobs.retry(s.id)&&update(jobs,s.id,JobState::Running,bytes,ready)){const uint32_t backoff=retryDelay(attempts);s.due=now+(backoff>pace?backoff:pace);status="RETRY WAIT";continue;}else status="TRANSFER FAILED";}else status="TRANSFER FAILED";s.id.clear();}
   }
   if(s.worker.busy())continue;
   if(!ready||!enabled){if(!s.id.empty()&&ready){uint64_t bytes=0;for(const auto& j:jobs.list())if(j.id==s.id)bytes=j.bytes;update(jobs,s.id,JobState::Paused,bytes,ready);}s.id.clear();continue;}
   if(int32_t(now-s.due)<0)continue;
   if(s.id.empty()){if(int32_t(now-remoteDue)>=0){const auto& list=jobs.list();for(size_t n=0;n<list.size();++n){size_t i=(remoteCursor+n)%list.size();if(list[i].state==JobState::RemotePaused){s.id=list[i].id;remoteCursor=i+1;remoteDue=now+5000;break;}}}if(s.id.empty())s.id=jobs.next();if(s.id.empty())continue;uint64_t bytes=0;for(const auto& j:jobs.list())if(j.id==s.id)bytes=j.bytes;if(!update(jobs,s.id,JobState::Running,bytes,ready)){s.id.clear();continue;}}
   s.before=0;for(const auto& j:jobs.list())if(j.id==s.id)s.before=j.bytes;s.started=now;s.rateAtStart=workerRate(rate,Count);
   if(!s.worker.beginDownload(c,s.id,root)){update(jobs,s.id,JobState::Failed,s.before,ready);s.id.clear();status="TRANSFER FAILED";}
  }
  if(enabled&&!busy()&&jobs.next().empty()){bool remote=false;for(const auto& j:jobs.list())if(j.state==JobState::RemotePaused)remote=true;if(!remote)enabled=false;}
 }
};
}
