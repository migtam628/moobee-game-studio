#include "https.hpp"
#include "protocol.hpp"
#include <orbis/Net.h>
#include <orbis/Http.h>
#include <orbis/Ssl.h>
#include <orbis/Sysmodule.h>
#include <stdint.h>
#include <SDL2/SDL.h>
// OpenOrbis v0.5.4 declares these exports without arguments; use the
// independently documented ABI. See docs/SPRINT_004.md.
extern "C" int32_t redirectOption(int32_t,int32_t) __asm__("sceHttpSetAutoRedirect");
extern "C" int32_t receiveTimeout(int32_t,uint32_t) __asm__("sceHttpSetRecvTimeOut");
extern "C" int32_t sslTerminate(int32_t) __asm__("sceSslTerm");
namespace moobee {
namespace {
bool packageId(const std::string& id){if(id.size()!=36)return false;for(size_t i=0;i<36;i++){char c=id[i];if(i==8||i==13||i==18||i==23){if(c!='-')return false;}else if(!((c>='a'&&c<='f')||(c>='0'&&c<='9')))return false;}return true;}
bool extraPath(const std::string& path){const std::string transfer="/api/v1/native-transfer/",art="/api/v1/packages/";if(path.compare(0,art.size(),art)==0){auto rest=path.substr(art.size());return rest.size()==36+13&&packageId(rest.substr(0,36))&&rest.substr(36)=="/artwork/rgba";}if(path.compare(0,transfer.size(),transfer)!=0)return false;auto rest=path.substr(transfer.size());if(rest.size()<40||!packageId(rest.substr(0,36)))return false;auto tail=rest.substr(36);if(tail=="/manifest"||tail=="/ack"||tail=="/control")return true;if(tail.compare(0,7,"/chunk/")!=0)return false;auto slash=tail.find('/',7);if(slash==std::string::npos||slash==7||slash-7>16||!hexToken(tail.substr(slash+1)))return false;for(size_t i=7;i<slash;i++)if(tail[i]<'0'||tail[i]>'9')return false;return true;}
struct NetworkOwner {
 SDL_mutex* mutex=nullptr;unsigned users=0,modules=0;bool net=false;
 const OrbisSysModuleInternal ids[3]={ORBIS_SYSMODULE_INTERNAL_NET,ORBIS_SYSMODULE_INTERNAL_SSL,ORBIS_SYSMODULE_INTERNAL_HTTP};
 void cleanup(){if(net){sceNetTerm();net=false;}while(modules)sceSysmoduleUnloadModuleInternal(ids[--modules]);}
 bool acquire(int& error){if(!mutex||SDL_LockMutex(mutex)!=0)return false;
  if(users>=4){SDL_UnlockMutex(mutex);return false;}
  if(!users&&!net){for(auto id:ids){error=int32_t(sceSysmoduleLoadModuleInternal(id));if(error<0){cleanup();SDL_UnlockMutex(mutex);return false;}++modules;}error=sceNetInit();if(error<0){cleanup();SDL_UnlockMutex(mutex);return false;}net=true;}
  ++users;SDL_UnlockMutex(mutex);return true;
 }
 void release(){if(!mutex||SDL_LockMutex(mutex)!=0)return;if(users)--users;SDL_UnlockMutex(mutex);}
};
NetworkOwner sharedNetwork;
struct Context {
 int pool=-1,ssl=-1,http=-1,tpl=-1,conn=-1,req=-1;bool acquired=false;
 ~Context(){if(req>=0)sceHttpDeleteRequest(req);if(conn>=0)sceHttpDeleteConnection(conn);if(tpl>=0)sceHttpDeleteTemplate(tpl);if(http>=0)sceHttpTerm(http);if(ssl>=0)sslTerminate(ssl);if(pool>=0)sceNetPoolDestroy(pool);if(acquired)sharedNetwork.release();}
};
}
bool initializeNetworkOwner(){if(sharedNetwork.mutex)return false;sharedNetwork.mutex=SDL_CreateMutex();return sharedNetwork.mutex!=nullptr;}
void shutdownNetworkOwner(){auto m=sharedNetwork.mutex;if(!m)return;if(SDL_LockMutex(m)!=0)return;if(sharedNetwork.users){SDL_UnlockMutex(m);return;}sharedNetwork.cleanup();sharedNetwork.mutex=nullptr;SDL_UnlockMutex(m);SDL_DestroyMutex(m);}
bool httpsRequest(const std::string& origin,const std::string& path,const std::string& token,const std::string& post,Reply& reply,CancelCheck cancel,void* context){
 reply=Reply{};const uint32_t started=SDL_GetTicks();auto stopped=[&](){if(cancel&&cancel(context)){reply.stage="cancelled";reply.body.clear();return true;}if(uint32_t(SDL_GetTicks()-started)>=30000){reply.stage="request-deadline";reply.body.clear();return true;}return false;};if(stopped())return false;
 if(!validOrigin(origin)||(path!="/api/v1/devices/pair"&&path!="/api/v1/health"&&path!="/api/v1/catalog"&&path!="/api/v1/catalog/native"&&path!="/api/v1/catalog/native/v2"&&path!="/api/v1/catalog/native/v3"&&path!="/api/v1/catalog/native/v4"&&!extraPath(path))||(!token.empty()&&!hexToken(token))||post.size()>1024)return false;
 if(path=="/api/v1/health"&&(!post.empty()||!token.empty()))return false;
 const bool ack=path.compare(0,24,"/api/v1/native-transfer/")==0&&((path.size()==24+36+4&&path.substr(path.size()-4)=="/ack")||(path.size()==24+36+8&&path.substr(path.size()-8)=="/control"&&!post.empty()));
 if(ack&&(post.empty()||token.empty()))return false;
 if((path=="/api/v1/devices/pair"&&(post.empty()||!token.empty()))||(path!="/api/v1/devices/pair"&&path!="/api/v1/health"&&!ack&&(!post.empty()||token.empty())))return false;
 reply.stage="shared-network";Context c;if(!sharedNetwork.acquire(reply.platformError))return false;c.acquired=true;
 if(stopped())return false;reply.stage="network-pool";c.pool=sceNetPoolCreate("moobee",256*1024,0);if(c.pool<0){reply.platformError=c.pool;return false;}
 reply.stage="ssl-init";c.ssl=sceSslInit(256*1024);if(c.ssl<0){reply.platformError=c.ssl;return false;}
 reply.stage="http-init";c.http=sceHttpInit(c.pool,c.ssl,256*1024);if(c.http<0){reply.platformError=c.http;return false;}
 reply.stage="http-template";c.tpl=sceHttpCreateTemplate(c.http,"MooBee/0.1",2,0);if(c.tpl<0){reply.platformError=c.tpl;return false;}
 // Server verification, CN, both validity dates, known CA, SNI.
 constexpr uint32_t verify=0x01|0x04|0x08|0x10|0x20|0x80;
 reply.stage="verification-policy";reply.platformError=sceHttpsEnableOption(c.tpl,verify);if(reply.platformError<0)return false;reply.stage="request-options";if(redirectOption(c.tpl,0)<0||sceHttpSetConnectTimeOut(c.tpl,5000000)<0||sceHttpSetResolveTimeOut(c.tpl,5000000)<0||sceHttpSetSendTimeOut(c.tpl,5000000)<0||receiveTimeout(c.tpl,5000000)<0)return false;
 int redirect=1;if(sceHttpGetAutoRedirect(c.tpl,&redirect)<0||redirect!=0)return false;
 reply.stage="connection";c.conn=sceHttpCreateConnectionWithURL(c.tpl,origin.c_str(),false);if(c.conn<0){reply.platformError=c.conn;return false;}
 const std::string url=origin+path;
 if(stopped())return false;reply.stage="request";c.req=sceHttpCreateRequestWithURL2(c.conn,post.empty()?"GET":"POST",url.c_str(),post.size());if(c.req<0){reply.platformError=c.req;return false;}
 if(redirectOption(c.req,0)<0||sceHttpGetAutoRedirect(c.req,&redirect)<0||redirect!=0)return false;
 if(!token.empty()&&sceHttpAddRequestHeader(c.req,"Authorization",bearer(token).c_str(),0)<0)return false;
 if(!post.empty()&&sceHttpAddRequestHeader(c.req,"Content-Type","application/json",0)<0)return false;
 if(stopped())return false;reply.stage="send-or-tls";reply.platformError=sceHttpSendRequest(c.req,post.empty()?nullptr:post.data(),post.size());if(reply.platformError<0){int32_t detail=0;if(sceHttpGetLastErrno(c.req,&detail)>=0)reply.platformErrno=detail;return false;}reply.stage="http-status";if(sceHttpGetStatusCode(c.req,&reply.status)<0)return false;
 if(reply.status!=200&&reply.status!=201)return false;if(stopped()){sceHttpAbortRequest(c.req);return false;}
 reply.stage="response-body";char buf[4096];const size_t limit=path.find("/chunk/")!=std::string::npos?256*1024:(path=="/api/v1/health"||path=="/api/v1/devices/pair"||path.find("/manifest")!=std::string::npos||path.find("/control")!=std::string::npos||path.find("/ack")!=std::string::npos)?4096:512*1024;
 for(;;){if(stopped()){sceHttpAbortRequest(c.req);return false;}int n=sceHttpReadData(c.req,buf,sizeof(buf));if(n>0&&size_t(n)<=sizeof(buf))reply.receivedBytes+=uint64_t(n);if(stopped()){sceHttpAbortRequest(c.req);return false;}if(n<0)reply.platformError=n;if(n<0||size_t(n)>sizeof(buf)||reply.body.size()+size_t(n)>limit){reply.body.clear();return false;}if(n==0){reply.stage="complete";return true;}reply.body.append(buf,size_t(n));}
}
bool pairDevice(const std::string& origin,const std::string& code,std::string& token,CancelCheck cancel,void* context){
 token.clear();auto body=pairBody(code);if(body.empty())return false;Reply response;
 if(!httpsRequest(origin,"/api/v1/devices/pair","",body,response,cancel,context)||response.status!=201)return false;
 const std::string key="\"token\":\"";auto i=response.body.find(key);if(i==std::string::npos||response.body.find(key,i+key.size())!=std::string::npos)return false;i+=key.size();
 if(i+64>=response.body.size()||response.body[i+64]!='"')return false;
 auto value=response.body.substr(i,64);if((cancel&&cancel(context))||!hexToken(value))return false;token=value;return true;
}
bool catalogRequest(const std::string& origin,const std::string& token,Reply& reply){return httpsRequest(origin,"/api/v1/catalog",token,"",reply)&&reply.status==200;}
}
