#pragma once
#include "catalog.hpp"
#include "credentials.hpp"
#include "artwork.hpp"
#include "native_transfer.hpp"
#include <SDL2/SDL.h>
namespace moobee {
// One request at a time. UI reads results only after SDL_WaitThread joins.
class Session {
 SDL_Thread* thread=nullptr;SDL_atomic_t finished{},cancelled{};
 std::string origin,code,path,id;Credentials creds;
 enum class Task{Probe,Pair,Catalog,Artwork,Download,Handoff};Task task=Task::Probe;
 static int work(void* p);static bool shouldCancel(void* p);
public:
 Reply reply;std::string handoffPath;Artwork artwork;Step step=Step::Failed;uint64_t bytes=0,payloadBytes=0;std::vector<CatalogItem> items;bool ok=false;
 bool busy()const{return thread!=nullptr;}
 bool beginProbe(const std::string& server);
 bool beginPair(const std::string& server,const std::string& pairingCode,const std::string& privatePath);
 bool beginCatalog(const Credentials& credentials);
 bool beginArtwork(const Credentials& credentials,const std::string& packageId);
 bool beginDownload(const Credentials& credentials,const std::string& packageId,const std::string& root);
 bool beginHandoff(const Credentials& credentials,const std::string& packageId,const std::string& root);
 bool poll();void join();void cancel(){SDL_AtomicSet(&cancelled,1);}bool wasCancelled(){return SDL_AtomicGet(&cancelled)!=0;}~Session(){join();}
 Session()=default;Session(const Session&)=delete;Session& operator=(const Session&)=delete;
private:bool launch();
};
}
