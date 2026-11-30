#include "native_transfer.hpp"
#include "protocol.hpp"
namespace moobee {
bool nativeManifest(const std::string& b,const std::string& root,Stage& result){
 result=Stage{};const std::string prefix="MOOBEE-DL1\n";if(b.size()>100||b.compare(0,prefix.size(),prefix)!=0)return false;
 auto end=b.find('\n',prefix.size());if(end==std::string::npos||end==prefix.size()||end-prefix.size()>16||b.size()!=end+66||b.back()!='\n')return false;uint64_t size=0;for(size_t i=prefix.size();i<end;i++){if(b[i]<'0'||b[i]>'9')return false;size=size*10+uint64_t(b[i]-'0');}auto hash=b.substr(end+1,64);if(!size||size>(uint64_t(1)<<50)||!hexToken(hash))return false;result={root,hash,size};return true;
}
}
