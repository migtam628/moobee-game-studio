#include "catalog.hpp"
#include "utf8.hpp"
#include <algorithm>
namespace moobee {
namespace {
bool idValid(const std::string& s){if(s.size()!=36)return false;for(size_t i=0;i<s.size();i++){char c=s[i];if(i==8||i==13||i==18||i==23){if(c!='-')return false;}else if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;}return true;}
std::string lower(const std::string& s){return foldText(s);}
}
bool parseCatalog(const std::string& body,std::vector<CatalogItem>& out){
 out.clear();bool v4=body.compare(0,8,"MOOBEE4\n")==0;bool v3=v4||body.compare(0,8,"MOOBEE3\n")==0;bool v2=v3||body.compare(0,8,"MOOBEE2\n")==0;if(body.size()>512*1024||(!v2&&body.compare(0,8,"MOOBEE1\n")!=0))return false;
 std::vector<CatalogItem> parsed;size_t pos=8;while(pos<body.size()){auto end=body.find('\n',pos);if(end==std::string::npos||end-pos>300||parsed.size()>=500)return false;
 std::vector<std::string> fields;size_t at=pos;while(at<=end){auto tab=body.find('\t',at);if(tab==std::string::npos||tab>end)tab=end;fields.push_back(body.substr(at,tab-at));if(tab==end)break;at=tab+1;}
 if(fields.size()!=(v4?7u:v2?5u:2u)||!idValid(fields[0])||fields[1].empty()||fields[1].size()>160)return false;
 for(const auto& f:fields){if(v3){if(!safeText(f))return false;}else for(char c:f)if(c<32||c>126)return false;}
 for(const auto& item:parsed)if(item.id==fields[0])return false;
 CatalogItem item{fields[0],fields[1]};if(v2){if(fields[2].empty()||fields[2].size()>16||fields[3].size()>24||fields[4].size()>24)return false;for(char c:fields[2]){if(c<'0'||c>'9')return false;item.bytes=item.bytes*10+uint64_t(c-'0');}if(!item.bytes||item.bytes>(uint64_t(1)<<50))return false;item.category=fields[3];item.version=fields[4];if(v4){if(fields[5].size()>24||fields[6].size()>24)return false;item.titleId=fields[5];item.systemVersion=fields[6];}}parsed.push_back(item);pos=end+1;}out=parsed;return true;}
std::vector<CatalogItem> searchCatalog(const std::vector<CatalogItem>& items,const std::string& query){std::vector<CatalogItem> result;if(!safeText(query))return result;auto q=lower(query);for(const auto& item:items)if(lower(item.title).find(q)!=std::string::npos||lower(item.titleId).find(q)!=std::string::npos||lower(item.category).find(q)!=std::string::npos)result.push_back(item);return result;}
std::vector<CatalogItem> browseCatalog(const std::vector<CatalogItem>& items,const std::string& query,bool sortTitle,const std::vector<std::string>& favorites,bool onlyFavorites,const std::string& category){auto result=searchCatalog(items,query);result.erase(std::remove_if(result.begin(),result.end(),[&](const CatalogItem& i){return (onlyFavorites&&std::find(favorites.begin(),favorites.end(),i.id)==favorites.end())||(!category.empty()&&i.category!=category);}),result.end());if(sortTitle)std::sort(result.begin(),result.end(),[](const CatalogItem& a,const CatalogItem& b){auto x=lower(a.title),y=lower(b.title);return x==y?a.id<b.id:x<y;});return result;}
}
