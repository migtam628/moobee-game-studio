#pragma once
#include "jobs.hpp"
namespace moobee {
struct Preferences {bool spanish=false;uint32_t rate=1024;std::vector<std::string> favorites;};
bool loadPreferences(const std::string& root,const std::string& origin,Preferences& out);
bool savePreferences(const std::string& root,const std::string& origin,const Preferences& prefs);
}
