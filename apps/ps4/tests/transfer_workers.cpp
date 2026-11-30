#include "../src/transfer_workers.hpp"
#include <cassert>
#include <cstdlib>
#include <unistd.h>
struct Fake {
 bool active=false,cancelled=false;moobee::Step step=moobee::Step::Progress;uint64_t bytes=0;
 bool busy()const{return active;}bool wasCancelled()const{return cancelled;}
 bool beginDownload(const moobee::Credentials&,const std::string&,const std::string&){active=true;cancelled=false;return true;}
 bool poll(){if(!active)return false;active=false;bytes+=256*1024;step=cancelled?moobee::Step::Paused:moobee::Step::Verified;return true;}
 void cancel(){cancelled=true;}void join(){active=false;}
};
int main(){char d[]="/tmp/moo-workers-XXXXXX";assert(mkdtemp(d));moobee::NativeJobs q(d,"https://example.test");assert(q.load());assert(q.add("00000000-0000-4000-8000-000000000001"));assert(q.add("00000000-0000-4000-8000-000000000002"));moobee::TransferWorkers<Fake,2> workers;bool ready=true;std::string status;moobee::Credentials c;workers.start();workers.tick(q,ready,c,d,1024,100,status);assert(workers.busy());assert(q.list()[0].state==moobee::JobState::Running&&q.list()[1].state==moobee::JobState::Running);workers.pause();workers.tick(q,ready,c,d,1024,101,status);assert(!workers.busy()&&q.list()[0].state==moobee::JobState::Paused&&q.list()[1].state==moobee::JobState::Paused);for(const auto& j:std::vector<moobee::NativeJob>(q.list()))assert(q.retry(j.id));workers.start();workers.tick(q,ready,c,d,1024,1000,status);workers.tick(q,ready,c,d,1024,1001,status);assert(!workers.running()&&q.list()[0].state==moobee::JobState::Verified&&q.list()[1].state==moobee::JobState::Verified);assert(unlink((std::string(d)+"/jobs").c_str())==0);assert(rmdir(d)==0);}
