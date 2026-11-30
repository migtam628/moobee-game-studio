#pragma once
#include "install_policy.hpp"
namespace moobee {
struct HandoffCapabilities {bool manual;bool nativeInstaller;};
// Only declared manual handoff exists in this build. No undocumented API probe.
inline HandoffCapabilities installationCapabilities(const Stage& job){bool present=false;return {finalStagePresent(job,present)&&present,false};}
// Returns the path of an already verified local file only; no installer invocation.
inline bool manualHandoff(const Stage& job,bool confirmed,std::string& out,CancelCheck cancel=nullptr,void* context=nullptr){out.clear();if(installationEligibility(job,installationCapabilities(job).manual,confirmed,cancel,context)!=InstallEligibility::ManualReady)return false;out=job.root+"/"+job.hash+".pkg";return true;}
}
