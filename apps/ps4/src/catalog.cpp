#include "catalog.hpp"
namespace moobee {
namespace {
bool idValid(const std::string& s){if(s.size()!=36)return false;for(size_t i=0;i<s.size();i++){char c=s[i];if(i==8||i==13||i==18||i==23){if(c!='-')return false;}else if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;}return true;}
std::string lower(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c=char(c+32);return s;}
}
bool parseCatalog(const std::string& body,std::vector<CatalogItem>& out){out.clear();if(body.size()>512*1024||body.compare(0,8,"MOOBEE1\n")!=0)return false;std::vector<CatalogItem> parsed;size_t pos=8;while(pos<body.size()){auto end=body.find('\n',pos);if(end==std::string::npos||end-pos>197||parsed.size()>=500)return false;auto tab=body.find('\t',pos);if(tab==std::string::npos||tab>=end)return false;auto id=body.substr(pos,tab-pos),title=body.substr(tab+1,end-tab-1);if(!idValid(id)||title.empty()||title.size()>160)return false;for(char c:title)if(c<32||c>126)return false;for(const auto& item:parsed)if(item.id==id)return false;parsed.push_back({id,title});pos=end+1;}out=parsed;return true;}
std::vector<CatalogItem> searchCatalog(const std::vector<CatalogItem>& items,const std::string& query){std::vector<CatalogItem> result;auto q=lower(query);for(const auto& item:items)if(lower(item.title).find(q)!=std::string::npos)result.push_back(item);return result;}
}
