#pragma once
#include "https.hpp"
#include <vector>
#include <stdint.h>
namespace moobee {
enum class JobState {Queued,Running,Paused,Verified,Failed,RemotePaused};
struct NativeJob {std::string id;JobState state=JobState::Queued;unsigned attempts=0;uint64_t bytes=0;};
bool validPackageId(const std::string& id);
class NativeJobs {
 std::string root,origin;std::vector<NativeJob> jobs;
 bool persist(const std::vector<NativeJob>& next);
public:
 NativeJobs(const std::string& directory,const std::string& server):root(directory),origin(server){}
 bool load();bool add(const std::string& id);bool change(const std::string& id,JobState state,uint64_t bytes);
 bool retry(const std::string& id,bool resetAttempts=false);const std::vector<NativeJob>& list()const{return jobs;}
 std::string next()const;
};
}
