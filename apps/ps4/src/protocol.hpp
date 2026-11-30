#pragma once
#include <string>
namespace moobee {
// Transport-independent request construction. No network I/O or TLS claims.
inline bool hexToken(const std::string& s){if(s.size()!=64)return false;for(char c:s)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;return true;}
inline bool validOrigin(const std::string& s){
 if(s.size()<9||s.size()>260||s.compare(0,8,"https://")!=0)return false;
 for(size_t i=8;i<s.size();++i){char c=s[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'||c==':'))return false;}
 return s[8]!=':'&&s.back()!=':';
}
inline std::string pairBody(const std::string& code){return hexToken(code)?std::string("{\"code\":\"")+code+"\",\"name\":\"MooBee PS4\"}":"";}
inline std::string bearer(const std::string& token){return hexToken(token)?std::string("Bearer ")+token:"";}
}
