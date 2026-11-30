#include "catalog.hpp"
namespace moobee {
bool loadCatalog(const std::string& origin,const std::string& token,std::vector<CatalogItem>& out){out.clear();Reply reply;return httpsRequest(origin,"/api/v1/catalog/native/v4",token,"",reply)&&reply.status==200&&parseCatalog(reply.body,out);}
}
