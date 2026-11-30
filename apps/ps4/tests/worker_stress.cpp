#include "../src/transfer_workers.hpp"
#include <atomic>
#include <thread>
#include <mutex>
#include <chrono>
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>
struct ThreadWorker {
 inline static std::mutex lock;inline static moobee::Reservations ledger;
 inline static std::atomic<unsigned> active{0},peak{0},contended{0};
 std::atomic<bool> done{false},cancelled{false};std::thread thread;
 moobee::Step step=moobee::Step::Failed;uint64_t bytes=0,payloadBytes=0;
 bool busy()const{return thread.joinable();}bool wasCancelled()const{return cancelled.load();}
 bool beginDownload(const moobee::Credentials&,const std::string& id,const std::string&){if(busy())return false;done=false;cancelled=false;thread=std::thread([this,id]{
  unsigned n=++active;unsigned old=peak.load();while(n>old&&!peak.compare_exchange_weak(old,n)){}
  // Simulate two catalog IDs for the same content hash.
  const std::string hash(64,(id.back()=='1'||id.back()=='2')?'a':'b');bool held;
  {std::lock_guard<std::mutex> guard(lock);held=ledger.reserve(hash,1024*1024,256*1024,0,0);}
  if(!held){++contended;step=moobee::Step::Contended;payloadBytes=0;}
  else{std::this_thread::sleep_for(std::chrono::milliseconds(8));step=cancelled?moobee::Step::Paused:moobee::Step::Verified;bytes=cancelled?0:256*1024;payloadBytes=bytes;{std::lock_guard<std::mutex> guard(lock);ledger.release(hash);}}
  --active;done=true;});return true;}
 bool poll(){if(!busy()||!done.load())return false;join();return true;}void cancel(){cancelled=true;}void join(){if(thread.joinable())thread.join();}~ThreadWorker(){join();}
};
int main(){char d[]="/tmp/moo-stress-XXXXXX";assert(mkdtemp(d));moobee::NativeJobs q(d,"https://example.test");assert(q.load());for(unsigned n=1;n<=24;n++){char id[40];snprintf(id,sizeof(id),"00000000-0000-4000-8000-%012u",n);assert(q.add(id));}moobee::TransferWorkers<ThreadWorker,2> w;bool ready=true;std::string status;moobee::Credentials c;w.start();
 for(uint32_t t=1;t<100000&&w.running();t+=10){w.tick(q,ready,c,d,0,t,status);std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 assert(ready&&!w.running()&&!w.busy());for(const auto& j:q.list())assert(j.state==moobee::JobState::Verified&&j.attempts==0);assert(ThreadWorker::peak==2&&ThreadWorker::contended>0&&ThreadWorker::active==0&&ThreadWorker::ledger.count()==0);assert(unlink((std::string(d)+"/jobs").c_str())==0);assert(rmdir(d)==0);}
