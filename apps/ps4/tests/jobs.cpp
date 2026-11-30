#include "../src/jobs.hpp"
#include <cassert>
#include <cstdlib>
#include <unistd.h>
int main(){char d[]="/tmp/moo-jobs-XXXXXX";assert(mkdtemp(d));std::string a="00000000-0000-4000-8000-000000000001",b="00000000-0000-4000-8000-000000000002";moobee::NativeJobs q(d,"https://example.test");assert(q.load());assert(q.add(a)&&q.add(b)&&!q.add(a)&&!q.add("../x"));assert(q.next()==a);assert(q.change(a,moobee::JobState::Running,256));moobee::NativeJobs recovered(d,"https://example.test");assert(recovered.load());assert(recovered.list()[0].state==moobee::JobState::Paused&&recovered.list()[0].bytes==256);assert(recovered.next()==b);assert(recovered.retry(a));moobee::NativeJobs wrong(d,"https://other.test");assert(!wrong.load());assert(unlink((std::string(d)+"/jobs").c_str())==0);assert(rmdir(d)==0);}
