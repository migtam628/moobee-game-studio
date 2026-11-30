#include "session.hpp"
#include "handoff.hpp"
namespace moobee {
bool Session::launch(){ok=false;reply=Reply{};SDL_AtomicSet(&finished,0);SDL_AtomicSet(&cancelled,0);thread=SDL_CreateThread(work,"moobee-network",this);return thread!=nullptr;}
bool Session::beginProbe(const std::string& server){if(busy())return false;origin=server;task=Task::Probe;return launch();}
bool Session::beginPair(const std::string& server,const std::string& pairingCode,const std::string& privatePath){if(busy())return false;origin=server;code=pairingCode;path=privatePath;task=Task::Pair;return launch();}
bool Session::beginCatalog(const Credentials& credentials){if(busy())return false;creds=credentials;task=Task::Catalog;return launch();}
bool Session::beginArtwork(const Credentials& credentials,const std::string& packageId){if(busy())return false;creds=credentials;id=packageId;task=Task::Artwork;return launch();}
bool Session::beginDownload(const Credentials& credentials,const std::string& packageId,const std::string& root){if(busy())return false;creds=credentials;id=packageId;path=root;task=Task::Download;return launch();}
bool Session::beginHandoff(const Credentials& credentials,const std::string& packageId,const std::string& root){if(busy())return false;creds=credentials;id=packageId;path=root;task=Task::Handoff;handoffPath.clear();return launch();}
bool Session::shouldCancel(void* p){return static_cast<Session*>(p)->wasCancelled();}
int Session::work(void* p){auto& s=*static_cast<Session*>(p);switch(s.task){
 case Task::Probe:s.ok=httpsRequest(s.origin,"/api/v1/health","","",s.reply,shouldCancel,&s);break;
 case Task::Pair:s.ok=pairAndSave(s.path,s.origin,s.code,shouldCancel,&s);s.code.clear();break;
 case Task::Catalog:s.items.clear();s.ok=httpsRequest(s.creds.origin,"/api/v1/catalog/native/v4",s.creds.token,"",s.reply,shouldCancel,&s)&&parseCatalog(s.reply.body,s.items);s.creds.token.clear();break;
 case Task::Artwork:s.artwork=Artwork{};s.ok=httpsRequest(s.creds.origin,"/api/v1/packages/"+s.id+"/artwork/rgba",s.creds.token,"",s.reply,shouldCancel,&s)&&parseArtwork(s.reply.body,s.artwork);s.creds.token.clear();break;
 case Task::Handoff:{Stage stage;s.ok=httpsRequest(s.creds.origin,"/api/v1/native-transfer/"+s.id+"/manifest",s.creds.token,"",s.reply,shouldCancel,&s)&&nativeManifest(s.reply.body,s.path,stage)&&!s.wasCancelled()&&manualHandoff(stage,true,s.handoffPath,shouldCancel,&s);s.creds.token.clear();break;}
 case Task::Download:s.step=nativeDownloadStep(s.creds,s.id,s.path,s.bytes,shouldCancel,&s,&s.payloadBytes);s.ok=s.step==Step::Progress||s.step==Step::Verified;s.creds.token.clear();break;
 }SDL_AtomicSet(&s.finished,1);return 0;}
bool Session::poll(){if(!thread||!SDL_AtomicGet(&finished))return false;join();return true;}
void Session::join(){if(thread){SDL_WaitThread(thread,nullptr);thread=nullptr;}}
}
