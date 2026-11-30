#pragma once
#include "https.hpp"
namespace moobee {
struct Credentials {std::string origin,token;};
bool saveCredentials(const std::string& path,const Credentials& value);
bool loadCredentials(const std::string& path,Credentials& value);
bool forgetCredentials(const std::string& path);
bool pairAndSave(const std::string& path,const std::string& origin,const std::string& code,CancelCheck cancel=nullptr,void* context=nullptr);
}
