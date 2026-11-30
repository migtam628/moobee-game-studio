#include "../src/prefs.hpp"
#include <cassert>
#include <cstdlib>
#include <unistd.h>
int main(){char d[]="/tmp/moo-prefs-XXXXXX";assert(mkdtemp(d));moobee::Preferences p,q;p.spanish=true;p.rate=4096;p.favorites={"00000000-0000-4000-8000-000000000001"};assert(moobee::savePreferences(d,"https://example.test",p));assert(moobee::loadPreferences(d,"https://example.test",q)&&q.spanish&&q.rate==4096&&q.favorites==p.favorites);assert(!moobee::loadPreferences(d,"https://other.test",q)&&q.favorites.empty());p.favorites.push_back(p.favorites[0]);assert(!moobee::savePreferences(d,"https://example.test",p));assert(unlink((std::string(d)+"/prefs").c_str())==0);assert(rmdir(d)==0);}
