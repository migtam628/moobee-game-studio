#pragma once
#include <string>
namespace moobee {
// Transport-independent request construction. No network I/O or TLS claims.
inline bool hexToken(const std::string& s){if(s.size()!=64)return false;for(char c:s)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;return true;}
inline bool validOrigin(const std::string& s){
 if(s.size()<9||s.size()>260||s.compare(0,8,"https://")!=0)return false;
 auto colon=s.find(':',8);size_t end=colon==std::string::npos?s.size():colon;
 if(end==8||end-8>253)return false;
 size_t label=0;
 for(size_t i=8;i<end;++i){char c=s[i];bool alpha=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9');
  if(c=='.'){if(label==0||s[i-1]=='-')return false;label=0;continue;}
  if(!alpha&&c!='-')return false;
  if(label==0&&c=='-')return false;
  if(++label>63)return false;}
 if(label==0||s[end-1]=='-')return false;
 if(colon!=std::string::npos){if(colon+1==s.size()||s.size()-colon-1>5)return false;unsigned port=0;for(size_t i=colon+1;i<s.size();++i){if(s[i]<'0'||s[i]>'9')return false;port=port*10+unsigned(s[i]-'0');}if(port==0||port>65535)return false;}
 return true;
}
inline std::string pairBody(const std::string& code){return hexToken(code)?std::string("{\"code\":\"")+code+"\",\"name\":\"MooBee PS4\"}":"";}
inline std::string bearer(const std::string& token){return hexToken(token)?std::string("Bearer ")+token:"";}
}
