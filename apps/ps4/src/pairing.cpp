#include "credentials.hpp"
namespace moobee {
bool pairAndSave(const std::string& path,const std::string& origin,const std::string& code,CancelCheck cancel,void* context){std::string token;if(!pairDevice(origin,code,token,cancel,context))return false;if(cancel&&cancel(context))return false;return saveCredentials(path,{origin,token});}
}
