#include "../src/install_policy.hpp"
#include "../src/sha256.hpp"
#include <cassert>
#include <cstdlib>
#include <unistd.h>
int main(){char d[]="/tmp/moo-install-XXXXXX";assert(mkdtemp(d));moobee::Sha256 h;h.update("abc",3);char hex[65];h.hex(hex);moobee::Stage s{d,hex,3};using E=moobee::InstallEligibility;assert(moobee::installationEligibility(s,false,true)==E::Unsupported);assert(moobee::installationEligibility(s,true,true)==E::Unverified);assert(moobee::appendStage(s,0,"abc")&&moobee::finalizeStage(s));assert(moobee::installationEligibility(s,true,false)==E::ConfirmationRequired);assert(moobee::installationEligibility(s,true,true)==E::ManualReady);assert(unlink((s.root+"/"+s.hash+".pkg").c_str())==0);assert(rmdir(d)==0);}
