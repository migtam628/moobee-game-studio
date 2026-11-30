#pragma once
#include "install_policy.hpp"
namespace moobee {
// Returns the path of an already verified local file only; no installer invocation.
inline bool manualHandoff(const Stage& job,bool confirmed,std::string& out){out.clear();if(installationEligibility(job,true,confirmed)!=InstallEligibility::ManualReady)return false;out=job.root+"/"+job.hash+".pkg";return true;}
}
