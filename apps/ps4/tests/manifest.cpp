#include "../src/native_transfer.hpp"
#include <cassert>
int main(){moobee::Stage s;std::string h(64,'a');assert(moobee::nativeManifest("MOOBEE-DL1\n128\n"+h+"\n","/tmp/test",s));assert(s.size==128&&s.hash==h);assert(!moobee::nativeManifest("MOOBEE-DL1\n-1\n"+h+"\n","/tmp",s));assert(!moobee::nativeManifest("MOOBEE-DL1\n0\n"+h+"\n","/tmp",s));assert(!moobee::nativeManifest("MOOBEE-DL1\n128\n"+h+"\nextra","/tmp",s));}
