#include "../src/credentials.hpp"
#include <cassert>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>
int main(){char dir[]="/tmp/moobee-creds-XXXXXX";assert(mkdtemp(dir));std::string path=std::string(dir)+"/pair";moobee::Credentials c{"https://library.example",std::string(64,'a')},out;assert(moobee::saveCredentials(path,c));assert(moobee::loadCredentials(path,out));assert(out.token==c.token&&out.origin==c.origin);assert(chmod(path.c_str(),0644)==0);assert(!moobee::loadCredentials(path,out));assert(moobee::forgetCredentials(path));assert(symlink("/etc/passwd",path.c_str())==0);assert(!moobee::loadCredentials(path,out));assert(moobee::forgetCredentials(path));assert(rmdir(dir)==0);}
