#include "session.hpp"
#include "transfer_workers.hpp"
#include "status_text.hpp"
#include "jobs.hpp"
#include "prefs.hpp"
#include "pacing.hpp"
#include "art_cache.hpp"
#include "editor.hpp"
#include "navigation.hpp"
#include "labels.hpp"
#include "utf8.hpp"
#include "unicode_font.hpp"
#include "protocol.hpp"
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <stdio.h>
#include <algorithm>
#include <sys/stat.h>
#ifndef MOOBEE_EXPERIMENTAL_CONCURRENT
#define MOOBEE_EXPERIMENTAL_CONCURRENT 0
#endif
#ifndef MOOBEE_EXPERIMENTAL_PAIRING
#define MOOBEE_EXPERIMENTAL_PAIRING 0
#endif
namespace {
moobee::UnicodeFont unicodeFont;
const char* tr(bool es,const char* en,const char* spanish){return es?spanish:en;}
void text(SDL_Renderer* r,const std::string& s,int x,int y,int scale=3,size_t cap=65){
 size_t pos=0;int cursor=x;const int limit=x+int(cap)*6*scale;while(pos<s.size()&&cursor+6*scale<=limit){uint32_t cp;if(!moobee::nextUtf8(s,pos,cp))break;const int cell=cursor;cursor+=6*scale;if(moobee::latinBase(cp)=='?'&&cp!='?'){if(const auto* g=unicodeFont.find(cp)){const int width=int(g->width)*scale/2,height=8*scale;if(cell+width+scale>limit)break;for(unsigned row=0;row<16;++row)for(unsigned col=0;col<g->width;++col)if(g->rows[row]&(1u<<(g->width-1-col))){SDL_Rect d{cell+int(col)*width/int(g->width),y+int(row)*height/16,((int(col)+1)*width/int(g->width))-int(col)*width/int(g->width),((int(row)+1)*height/16)-int(row)*height/16};if(d.w&&d.h)SDL_RenderFillRect(r,&d);}cursor=cell+width+scale;continue;}}auto rows=moobee::glyph(moobee::latinBase(cp));if(cp==0xd1||cp==0xf1){SDL_Rect a{cell+scale,y-scale,3*scale,scale};SDL_RenderFillRect(r,&a);}else if(cp==0xdc||cp==0xfc){SDL_Rect a{cell+scale,y-scale,scale,scale},b{cell+3*scale,y-scale,scale,scale};SDL_RenderFillRect(r,&a);SDL_RenderFillRect(r,&b);}else {auto a=moobee::accentRows(cp);for(int row=0;row<2;++row)for(int col=0;col<5;++col)if(a[row]&(1<<(4-col))){SDL_Rect dot{cell+col*scale,y+(row-2)*scale,scale,scale};SDL_RenderFillRect(r,&dot);}if(cp==0xc7||cp==0xe7){SDL_Rect dot{cell+2*scale,y+7*scale,2*scale,scale};SDL_RenderFillRect(r,&dot);}}for(int row=0;row<7;++row)for(int col=0;col<5;++col)if(rows[row]&(1<<(4-col))){SDL_Rect d{cell+col*scale,y+row*scale,scale,scale};SDL_RenderFillRect(r,&d);}}
}
}
int main(){
 int32_t user=-1;
 if(sceUserServiceInitialize(nullptr)<0||sceUserServiceGetInitialUser(&user)<0||scePadInit()<0)return 1;
 int32_t handle=scePadOpen(user,0,0,nullptr);if(handle<0)return 2;
 if(SDL_Init(SDL_INIT_VIDEO)<0){scePadClose(handle);return 3;}
 SDL_Window* win=SDL_CreateWindow("MooBee Game Studio",0,0,1280,720,SDL_WINDOW_SHOWN);
 SDL_Renderer* renderer=win?SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE):nullptr;
 if(!renderer){if(win)SDL_DestroyWindow(win);SDL_Quit();scePadClose(handle);return 4;}
 // Optional separately provisioned OFL-licensed Unifont HEX data, no bundled font.
 unicodeFont.loadFile("/data/moobee-game-studio/unifont.hex");
 if(!moobee::initializeNetworkOwner()){SDL_DestroyRenderer(renderer);SDL_DestroyWindow(win);SDL_Quit();scePadClose(handle);return 5;}
 if(!moobee::initializeTransferReservations()){moobee::shutdownNetworkOwner();SDL_DestroyRenderer(renderer);SDL_DestroyWindow(win);SDL_Quit();scePadClose(handle);return 6;}
 moobee::Navigation nav;moobee::Session session;moobee::Credentials creds;moobee::TransferWorkers<moobee::Session,MOOBEE_EXPERIMENTAL_CONCURRENT?2:1> workers;
 moobee::Editor origin("abcdefghijklmnopqrstuvwxyz0123456789.-:/",260),code("0123456789abcdef",64),query("abcdefghijklmnopqrstuvwxyz0123456789 -",64);
 origin.value="https://";bool spanish=false,editCode=false,search=false,detail=false;size_t selected=0;bool sortTitle=false,onlyFavorites=false;std::string category;std::vector<std::string> favorites;
 const std::string dir="/data/moobee-game-studio",path=dir+"/credentials",downloadRoot=dir+"/downloads";moobee::NativeJobs jobs(downloadRoot,"");bool queueReady=false;uint32_t rate=1024;size_t jobSelected=0;SDL_Texture* cover=nullptr;moobee::ArtCache cache;std::string artId;std::vector<std::string> missingArt;uint32_t nextArt=0;std::vector<std::pair<std::string,SDL_Texture*>> gridArt;std::string status="OFFLINE",confirmId,handoffPath;
 enum class Pending{None,Probe,Pair,Catalog,Artwork,GridArtwork,Handoff};Pending pending=Pending::None;
#if MOOBEE_EXPERIMENTAL_PAIRING
 mkdir(dir.c_str(),0700);mkdir(downloadRoot.c_str(),0700);if(moobee::loadCredentials(path,creds)){origin.value=creds.origin;jobs=moobee::NativeJobs(downloadRoot,creds.origin);queueReady=jobs.load();moobee::Preferences p;if(moobee::loadPreferences(dir,creds.origin,p)){spanish=p.spanish;rate=p.rate;favorites=p.favorites;}}
#endif
 auto clearGrid=[&](){for(auto& t:gridArt)SDL_DestroyTexture(t.second);gridArt.clear();missingArt.clear();};
 auto addGrid=[&](const std::string& id,const moobee::Artwork& a){for(auto& t:gridArt)if(t.first==id)return;auto tex=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ABGR8888,SDL_TEXTUREACCESS_STATIC,a.width,a.height);if(!tex)return;if(SDL_UpdateTexture(tex,nullptr,a.rgba.data(),a.width*4)!=0){SDL_DestroyTexture(tex);return;}if(gridArt.size()>=9){SDL_DestroyTexture(gridArt.front().second);gridArt.erase(gridArt.begin());}gridArt.push_back({id,tex});};
 auto savePrefs=[&](){if(!creds.token.empty()&&!moobee::savePreferences(dir,creds.origin,{spanish,rate,favorites}))status="PREFERENCES SAVE FAILED";};
 auto visible=[&](){return moobee::browseCatalog(session.items,query.value,sortTitle,favorites,onlyFavorites,category);};
 unsigned previous=0;
 while(nav.running){
  if(session.poll()){
   if(pending!=Pending::GridArtwork)status=session.ok?"OK":"FAILED";
   if(pending==Pending::GridArtwork){if(session.ok){cache.put(artId,session.artwork);addGrid(artId,session.artwork);}else if(!session.wasCancelled()&&missingArt.size()<500)missingArt.push_back(artId);nextArt=SDL_GetTicks()+750;}
   if(pending==Pending::Probe){status=session.ok?"TLS PROBE OK":"TLS PROBE FAILED";if(!session.ok){char err[96];snprintf(err,sizeof(err),"%s %d / %d",session.reply.stage,session.reply.platformError,session.reply.platformErrno);status=err;}}
   if(pending==Pending::Pair&&session.ok){cache.clear();clearGrid();favorites.clear();category.clear();onlyFavorites=false;session.items.clear();if(cover){SDL_DestroyTexture(cover);cover=nullptr;}if(!moobee::loadCredentials(path,creds))status="CREDENTIAL READ FAILED";else{jobs=moobee::NativeJobs(downloadRoot,creds.origin);queueReady=jobs.load();moobee::Preferences p;if(moobee::loadPreferences(dir,creds.origin,p)){spanish=p.spanish;rate=p.rate;favorites=p.favorites;}if(!queueReady)status="QUEUE LOAD FAILED";}}
   if(pending==Pending::Artwork){if(cover){SDL_DestroyTexture(cover);cover=nullptr;}if(session.ok){cache.put(artId,session.artwork);addGrid(artId,session.artwork);cover=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ABGR8888,SDL_TEXTUREACCESS_STATIC,session.artwork.width,session.artwork.height);if(cover&&SDL_UpdateTexture(cover,nullptr,session.artwork.rgba.data(),session.artwork.width*4)!=0){SDL_DestroyTexture(cover);cover=nullptr;}}}
   if(pending==Pending::Handoff){handoffPath=session.ok?session.handoffPath:"";status=session.ok?"VERIFIED MANUAL HANDOFF":"HANDOFF FAILED";}
   pending=Pending::None;
  }
  OrbisPadData data{};if(scePadReadState(handle,&data)<0)break;unsigned pressed=data.buttons&~previous;previous=data.buttons;
  if(pressed&ORBIS_PAD_BUTTON_OPTIONS){nav.running=false;workers.pause();session.cancel();}
  if(pressed&ORBIS_PAD_BUTTON_L2){workers.pause();if(pending==Pending::Probe||pending==Pending::Pair||pending==Pending::Artwork||pending==Pending::GridArtwork||pending==Pending::Catalog||pending==Pending::Handoff)session.cancel();}
  if(pending==Pending::GridArtwork&&pressed)session.cancel();
  if(!session.busy()){
   if(pressed&ORBIS_PAD_BUTTON_L1){confirmId.clear();handoffPath.clear();nav.previous();}
   if(pressed&ORBIS_PAD_BUTTON_R1){confirmId.clear();handoffPath.clear();nav.next();}
   if(nav.page==moobee::Page::Settings){
    auto& e=editCode?code:origin;
    if(pressed&ORBIS_PAD_BUTTON_LEFT)e.prev();
    if(pressed&ORBIS_PAD_BUTTON_RIGHT)e.next();
    if(pressed&ORBIS_PAD_BUTTON_CROSS)e.append();
    if(pressed&ORBIS_PAD_BUTTON_SQUARE)e.erase();
    if(pressed&ORBIS_PAD_BUTTON_TRIANGLE)editCode=!editCode;
    if(pressed&ORBIS_PAD_BUTTON_UP){spanish=!spanish;savePrefs();}
    if(pressed&ORBIS_PAD_BUTTON_L3){rate=rate==0?256:rate==256?1024:rate==1024?4096:0;savePrefs();}
#if MOOBEE_EXPERIMENTAL_PAIRING
    if((pressed&ORBIS_PAD_BUTTON_R2)&&!workers.running()&&!workers.busy()){creds.token.clear();queueReady=false;cache.clear();clearGrid();if(cover){SDL_DestroyTexture(cover);cover=nullptr;}code.value.clear();favorites.clear();category.clear();onlyFavorites=false;session.items.clear();status=moobee::forgetCredentials(path)?"CREDENTIALS REMOVED":"CREDENTIAL REMOVE FAILED";}
#endif
    if(pressed&ORBIS_PAD_BUTTON_DOWN){
     if(editCode){
#if MOOBEE_EXPERIMENTAL_PAIRING
      if(!workers.running()&&!workers.busy()&&moobee::validOrigin(origin.value)&&moobee::hexToken(code.value)&&session.beginPair(origin.value,code.value,path)){pending=Pending::Pair;code.value.clear();}else status="INVALID PAIRING INPUT";
#else
      status="PAIRING GATED";
#endif
     }else if(moobee::validOrigin(origin.value)&&session.beginProbe(origin.value))pending=Pending::Probe;else status="INVALID SERVER";
    }
   }else if(nav.page==moobee::Page::Library){
    if((pressed&ORBIS_PAD_BUTTON_TRIANGLE)&&(pressed&ORBIS_PAD_BUTTON_L2)){onlyFavorites=!onlyFavorites;selected=0;detail=false;}else if(pressed&ORBIS_PAD_BUTTON_TRIANGLE){search=!search;selected=0;if(cover){SDL_DestroyTexture(cover);cover=nullptr;}}
    if(search){if(pressed&ORBIS_PAD_BUTTON_LEFT)query.prev();if(pressed&ORBIS_PAD_BUTTON_RIGHT)query.next();if(pressed&ORBIS_PAD_BUTTON_CROSS){query.append();selected=0;}if(pressed&ORBIS_PAD_BUTTON_SQUARE){query.erase();selected=0;}}
    else {if(pressed&ORBIS_PAD_BUTTON_R3){sortTitle=!sortTitle;selected=0;detail=false;if(cover){SDL_DestroyTexture(cover);cover=nullptr;}}
     if(pressed&ORBIS_PAD_BUTTON_L3){auto v=visible();if(detail&&selected<v.size()){auto it=std::find(favorites.begin(),favorites.end(),v[selected].id);if(it==favorites.end())favorites.push_back(v[selected].id);else favorites.erase(it);savePrefs();}else{std::vector<std::string> cats{""};for(const auto& item:session.items)if(!item.category.empty()&&std::find(cats.begin(),cats.end(),item.category)==cats.end())cats.push_back(item.category);auto it=std::find(cats.begin(),cats.end(),category);category=it!=cats.end()&&it+1!=cats.end()?*(it+1):"";selected=0;}if(cover){SDL_DestroyTexture(cover);cover=nullptr;}}
     if(!detail&&(pressed&ORBIS_PAD_BUTTON_LEFT)&&selected>0)selected--;if(!detail&&(pressed&ORBIS_PAD_BUTTON_RIGHT))selected++;if(!detail&&(pressed&ORBIS_PAD_BUTTON_UP)&&selected>0){selected=selected>=3?selected-3:0;if(cover){SDL_DestroyTexture(cover);cover=nullptr;}}if(!detail&&(pressed&ORBIS_PAD_BUTTON_DOWN)){selected+=3;if(cover){SDL_DestroyTexture(cover);cover=nullptr;}}{auto matches=visible();if(matches.empty())selected=0;else if(selected>=matches.size())selected=matches.size()-1;}if((pressed&ORBIS_PAD_BUTTON_CROSS)&&!visible().empty()){detail=!detail;if(cover){SDL_DestroyTexture(cover);cover=nullptr;}}
#if MOOBEE_EXPERIMENTAL_PAIRING
     if(pressed&ORBIS_PAD_BUTTON_SQUARE&&!creds.token.empty()){auto matches=visible();if(detail&&selected<matches.size()){artId=matches[selected].id;moobee::Artwork cached;if(cache.get(artId,cached)){addGrid(artId,cached);if(cover)SDL_DestroyTexture(cover);cover=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ABGR8888,SDL_TEXTUREACCESS_STATIC,cached.width,cached.height);if(cover&&SDL_UpdateTexture(cover,nullptr,cached.rgba.data(),cached.width*4)!=0){SDL_DestroyTexture(cover);cover=nullptr;}}else if(session.beginArtwork(creds,artId))pending=Pending::Artwork;}else if(session.beginCatalog(creds)){cache.clear();clearGrid();if(cover){SDL_DestroyTexture(cover);cover=nullptr;}pending=Pending::Catalog;selected=0;}}
     if(pressed&ORBIS_PAD_BUTTON_R2&&!creds.token.empty()&&!session.busy()){auto matches=visible();if(selected<matches.size()){if(queueReady&&jobs.add(matches[selected].id))status="QUEUED";else status="QUEUE ADD FAILED";}}
#endif
    }
   }else if(nav.page==moobee::Page::Downloads){if(pressed&ORBIS_PAD_BUTTON_UP&&jobSelected>0){jobSelected--;confirmId.clear();handoffPath.clear();}if(pressed&ORBIS_PAD_BUTTON_DOWN&&jobSelected+1<jobs.list().size()){jobSelected++;confirmId.clear();handoffPath.clear();}if(queueReady&&!workers.running()&&!workers.busy()&&(pressed&ORBIS_PAD_BUTTON_CROSS)&&jobSelected<jobs.list().size()){auto j=jobs.list()[jobSelected];if(j.state==moobee::JobState::Verified){if(confirmId==j.id){confirmId.clear();if(session.beginHandoff(creds,j.id,downloadRoot))pending=Pending::Handoff;}else{confirmId=j.id;handoffPath.clear();status="PRESS X AGAIN FOR MANUAL HANDOFF";}}else{confirmId.clear();if(j.state==moobee::JobState::Paused||j.state==moobee::JobState::Failed||j.state==moobee::JobState::RemotePaused)jobs.retry(j.id,true);workers.start();}}if(queueReady&&!workers.running()&&!workers.busy()&&(pressed&ORBIS_PAD_BUTTON_R2)){workers.start();}
   }else{if(pressed&ORBIS_PAD_BUTTON_LEFT)nav.previous();if(pressed&ORBIS_PAD_BUTTON_RIGHT)nav.next();}
   if(pressed&ORBIS_PAD_BUTTON_CIRCLE){confirmId.clear();handoffPath.clear();detail=false;search=false;nav.back();}
  }
  if(nav.running)workers.tick(jobs,queueReady,creds,downloadRoot,rate,SDL_GetTicks(),status);
  #if MOOBEE_EXPERIMENTAL_PAIRING
  if(nav.running&&nav.page==moobee::Page::Library&&!search&&!detail&&!workers.running()&&!workers.busy()&&!session.busy()&&!creds.token.empty()&&!pressed&&int32_t(SDL_GetTicks()-nextArt)>=0){auto items=visible();size_t start=(selected/9)*9;for(size_t i=start;i<items.size()&&i<start+9;++i){const auto& id=items[i].id;bool cached=false;for(const auto& t:gridArt)if(t.first==id){cached=true;break;}if(cached||std::find(missingArt.begin(),missingArt.end(),id)!=missingArt.end())continue;moobee::Artwork image;if(cache.get(id,image)){addGrid(id,image);continue;}artId=id;if(session.beginArtwork(creds,id))pending=Pending::GridArtwork;nextArt=SDL_GetTicks()+750;break;}}
  #endif
  SDL_Event event;while(SDL_PollEvent(&event)){if(event.type==SDL_QUIT)nav.running=false;}
  SDL_SetRenderDrawColor(renderer,16,23,34,255);SDL_RenderClear(renderer);
  const char* en[]={"HOME","LIBRARY","DOWNLOADS","SETTINGS"};const char* es[]={"INICIO","BIBLIOTECA","DESCARGAS","AJUSTES"};
  for(int i=0;i<4;++i){SDL_Rect tile{20+i*315,24,300,70};bool active=i==static_cast<int>(nav.page);SDL_SetRenderDrawColor(renderer,active?245:42,active?191:58,active?67:76,255);SDL_RenderFillRect(renderer,&tile);SDL_SetRenderDrawColor(renderer,active?16:225,active?23:230,active?34:240,255);text(renderer,spanish?es[i]:en[i],tile.x+12,tile.y+22,3);}
  SDL_SetRenderDrawColor(renderer,225,230,240,255);
  if(nav.page==moobee::Page::Settings){text(renderer,spanish?"SERVIDOR HTTPS":"HTTPS SERVER",40,130);text(renderer,origin.value.substr(origin.value.size()>65?origin.value.size()-65:0),40,175);text(renderer,spanish?"CODIGO DE VINCULACION":"PAIRING CODE",40,230);text(renderer,std::string(code.value.size(),'*'),40,270);text(renderer,std::string(tr(spanish,"CHAR: ","LETRA: "))+(editCode?code.current():origin.current()),40,320);text(renderer,tr(spanish,"LEFT RIGHT: CHAR  X: ADD  SQUARE: DELETE","IZQ DER: LETRA  X: AGREGAR  CUADRADO: BORRAR"),40,390,2);text(renderer,tr(spanish,"TRIANGLE: FIELD  DOWN: SUBMIT  UP: EN/ES","TRIANGULO: CAMPO  ABAJO: ENVIAR  ARRIBA: EN/ES"),40,425,2);text(renderer,tr(spanish,"R2: FORGET CREDENTIALS","R2: BORRAR CREDENCIALES"),40,460,2);char limit[100];snprintf(limit,sizeof(limit),"L3: %u KIB/S (0 = %s)",rate,spanish?"SIN LIMITE":"UNLIMITED");text(renderer,limit,40,495,2);}
  else if(nav.page==moobee::Page::Library&&(!session.busy()||pending==Pending::GridArtwork)){auto items=visible();if(items.empty())selected=0;else if(selected>=items.size())selected=items.size()-1;text(renderer,std::string(spanish?"BUSCAR: ":"SEARCH: ")+query.value,40,130,2);if(search)text(renderer,std::string(tr(spanish,"CHAR: ","LETRA: "))+query.current(),40,165,2);if(detail&&!items.empty()){text(renderer,items[selected].title,40,230);text(renderer,items[selected].id,40,285,2);char size[64];snprintf(size,sizeof(size),"%llu MB",static_cast<unsigned long long>(items[selected].bytes/1000000));text(renderer,std::string(size)+" "+items[selected].category+" "+items[selected].version,40,320,2);text(renderer,std::string(tr(spanish,"TITLE ID: ","ID TITULO: "))+items[selected].titleId,40,385,2);text(renderer,std::string(tr(spanish,"SYSTEM VERSION (RAW): ","VERSION SISTEMA (DATO): "))+items[selected].systemVersion,40,420,2);text(renderer,tr(spanish,"L3: FAVORITE","L3: FAVORITO"),40,455,2);if(cover){SDL_Rect dst{850,200,256,256};SDL_RenderCopy(renderer,cover,nullptr,&dst);}else for(const auto& a:gridArt)if(a.first==items[selected].id){SDL_Rect dst{850,200,256,256};SDL_RenderCopy(renderer,a.second,nullptr,&dst);break;}text(renderer,tr(spanish,"SQUARE: ARTWORK  R2: DOWNLOAD  L2: PAUSE","CUADRADO: IMAGEN  R2: DESCARGAR  L2: PAUSAR"),40,345,2);}else{text(renderer,std::string(tr(spanish,"L3: CATEGORY  R3: SORT  L2+TRIANGLE: FAVORITES ","L3: CATEGORIA  R3: ORDEN  L2+TRIANGULO: FAVORITOS "))+category,40,195,2);size_t start=(selected/9)*9;for(size_t i=start;i<items.size()&&i<start+9;++i){int x=40+int((i-start)%3)*400,y=230+int((i-start)/3)*120;SDL_Rect tile{x,y,380,108};SDL_SetRenderDrawColor(renderer,i==selected?245:42,i==selected?191:58,i==selected?67:76,255);SDL_RenderFillRect(renderer,&tile);SDL_SetRenderDrawColor(renderer,i==selected?16:225,i==selected?23:230,i==selected?34:240,255);bool hasArt=false;for(const auto& a:gridArt)if(a.first==items[i].id){SDL_Rect dest{x+8,y+8,92,92};SDL_RenderCopy(renderer,a.second,nullptr,&dest);hasArt=true;break;}text(renderer,items[i].title,x+(hasArt?112:10),y+20,2,hasArt?21:29);text(renderer,items[i].category+" "+items[i].version,x+(hasArt?112:10),y+55,2,hasArt?21:29);if(std::find(favorites.begin(),favorites.end(),items[i].id)!=favorites.end())text(renderer,"*",x+350,y+5,2);}}}
  else if(nav.page==moobee::Page::Downloads){text(renderer,tr(spanish,"R2: RUN  X: RETRY/HANDOFF  L2: PAUSE","R2: INICIAR  X: REINTENTO/ENTREGA  L2: PAUSAR"),40,145,2);text(renderer,tr(spanish,"MANUAL HANDOFF ONLY - NO NATIVE INSTALLER","SOLO ENTREGA MANUAL - SIN INSTALADOR NATIVO"),40,120,2);text(renderer,MOOBEE_EXPERIMENTAL_CONCURRENT?tr(spanish,"EXPERIMENTAL: TWO WORKERS","EXPERIMENTAL: DOS TAREAS"):tr(spanish,"ONE WORKER","UNA TAREA"),40,170,2);if(!handoffPath.empty()){text(renderer,handoffPath.substr(0,90),40,560,2,90);text(renderer,handoffPath.substr(handoffPath.size()>90?90:handoffPath.size()),40,580,2,90);}const char* states[]={"QUEUED","RUNNING","PAUSED","VERIFIED","FAILED","REMOTE PAUSED"};const char* est[]={"EN COLA","ACTIVA","PAUSADA","VERIFICADA","FALLIDA","PAUSA REMOTA"};size_t start=jobSelected>6?jobSelected-6:0;for(size_t i=start;i<jobs.list().size()&&i<start+8;++i){const auto& j=jobs.list()[i];SDL_SetRenderDrawColor(renderer,i==jobSelected?245:225,i==jobSelected?191:230,i==jobSelected?67:240,255);char size[40];snprintf(size,sizeof(size)," %llu MB",static_cast<unsigned long long>(j.bytes/1000000));text(renderer,j.id+" "+(spanish?est[unsigned(j.state)]:states[unsigned(j.state)])+size,40,195+int(i-start)*42,2,95);}}
  SDL_SetRenderDrawColor(renderer,225,230,240,255);std::string localized=moobee::statusText(status,spanish);text(renderer,session.busy()?(spanish?"CONECTANDO":"CONNECTING"):localized,40,615,2);text(renderer,tr(spanish,"L1/R1: PAGE  OPTIONS: EXIT","L1/R1: PAGINA  OPTIONS: SALIR"),40,660,2);
  SDL_RenderPresent(renderer);SDL_Delay(16);
 }
 session.cancel();workers.join();session.join();moobee::shutdownTransferReservations();moobee::shutdownNetworkOwner();clearGrid();if(cover)SDL_DestroyTexture(cover);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(win);SDL_Quit();scePadClose(handle);return 0;
}
