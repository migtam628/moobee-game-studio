#pragma once
#include <string>
namespace moobee {
struct Reply {int status=0;std::string body;};
// Experimental native transport. Platform certificate semantics must be validated on hardware.
bool httpsRequest(const std::string& origin,const std::string& path,const std::string& token,const std::string& post,Reply& reply);
bool pairDevice(const std::string& origin,const std::string& code,std::string& token);
bool catalogRequest(const std::string& origin,const std::string& token,Reply& reply);
}
