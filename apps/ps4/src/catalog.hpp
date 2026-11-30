#pragma once
#include "https.hpp"
#include <vector>
#include <stdint.h>
namespace moobee {
struct CatalogItem {std::string id,title;std::string category="",version="",titleId="",systemVersion="";uint64_t bytes=0;};
bool parseCatalog(const std::string& body,std::vector<CatalogItem>& out);
std::vector<CatalogItem> searchCatalog(const std::vector<CatalogItem>& items,const std::string& query);
std::vector<CatalogItem> browseCatalog(const std::vector<CatalogItem>& items,const std::string& query,bool sortTitle,const std::vector<std::string>& favorites,bool onlyFavorites,const std::string& category="");
bool loadCatalog(const std::string& origin,const std::string& token,std::vector<CatalogItem>& out);
}
