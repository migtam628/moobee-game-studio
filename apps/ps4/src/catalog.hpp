#pragma once
#include "https.hpp"
#include <vector>
namespace moobee {
struct CatalogItem {std::string id,title;};
bool parseCatalog(const std::string& body,std::vector<CatalogItem>& out);
std::vector<CatalogItem> searchCatalog(const std::vector<CatalogItem>& items,const std::string& query);
bool loadCatalog(const std::string& origin,const std::string& token,std::vector<CatalogItem>& out);
}
