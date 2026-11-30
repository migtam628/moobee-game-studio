#pragma once
#include "catalog.hpp"
#include "credentials.hpp"
#include <SDL2/SDL.h>
namespace moobee {
// One request at a time. UI reads results only after SDL_WaitThread joins.
class Session {
 SDL_Thread* thread=nullptr;SDL_atomic_t finished{};
 std::string origin,code,path;Credentials creds;
 enum class Task{Probe,Pair,Catalog};Task task=Task::Probe;
 static int work(void* p);
public:
 Reply reply;std::vector<CatalogItem> items;bool ok=false;
 bool busy()const{return thread!=nullptr;}
 bool beginProbe(const std::string& server);
 bool beginPair(const std::string& server,const std::string& pairingCode,const std::string& privatePath);
 bool beginCatalog(const Credentials& credentials);
 bool poll();void join();~Session(){join();}
 Session()=default;Session(const Session&)=delete;Session& operator=(const Session&)=delete;
private:bool launch();
};
}
