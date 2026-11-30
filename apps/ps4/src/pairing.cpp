#include "credentials.hpp"
namespace moobee {
bool pairAndSave(const std::string& path,const std::string& origin,const std::string& code){std::string token;if(!pairDevice(origin,code,token))return false;return saveCredentials(path,{origin,token});}
}
