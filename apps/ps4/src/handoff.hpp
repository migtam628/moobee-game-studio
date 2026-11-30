#pragma once
#include "install_policy.hpp"
namespace moobee {
// Returns the path of an already verified local file only; no installer invocation.
inline bool manualHandoff(const Stage& job,bool confirmed,std::string& out,CancelCheck cancel=nullptr,void* context=nullptr){out.clear();if(installationEligibility(job,true,confirmed,cancel,context)!=InstallEligibility::ManualReady)return false;out=job.root+"/"+job.hash+".pkg";return true;}
}
