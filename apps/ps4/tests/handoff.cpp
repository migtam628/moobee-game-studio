#include "../src/handoff.hpp"
#include "../src/sha256.hpp"
#include <cassert>
#include <cstdlib>
#include <unistd.h>
int main(){char d[]="/tmp/moo-handoff-XXXXXX";assert(mkdtemp(d));moobee::Sha256 h;h.update("abc",3);char hex[65];h.hex(hex);moobee::Stage s{d,hex,3};std::string out;assert(!moobee::installationCapabilities(s).manual&&!moobee::installationCapabilities(s).nativeInstaller);assert(!moobee::manualHandoff(s,true,out));assert(moobee::appendStage(s,0,"abc")&&moobee::finalizeStage(s));assert(moobee::installationCapabilities(s).manual&&!moobee::installationCapabilities(s).nativeInstaller);assert(!moobee::manualHandoff(s,false,out));assert(moobee::manualHandoff(s,true,out));assert(out==s.root+"/"+s.hash+".pkg");assert(unlink(out.c_str())==0);assert(!moobee::manualHandoff(s,true,out));assert(rmdir(d)==0);}
