#include "navigation.hpp"
#include "labels.hpp"
#include <string.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <stdio.h>
#include <SDL2/SDL.h>
#include <unistd.h>
// Diagnostic-only native entry point; no package install or privileged calls.
int main(){
 int32_t user=-1;
 if(sceUserServiceInitialize(nullptr)<0 || sceUserServiceGetInitialUser(&user)<0 || scePadInit()<0)return 1;
 int32_t handle=scePadOpen(user,0,0,nullptr);
 if(handle<0)return 2;
 if(SDL_Init(SDL_INIT_VIDEO)<0){scePadClose(handle);return 3;}
 SDL_Window* win=SDL_CreateWindow("MooBee Game Studio",0,0,1280,720,SDL_WINDOW_SHOWN);
 SDL_Renderer* renderer=win?SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE):nullptr;
 if(!renderer){if(win)SDL_DestroyWindow(win);SDL_Quit();scePadClose(handle);return 4;}
 moobee::Navigation nav;
 unsigned previous=0;
 puts("MooBee native input probe; firmware 11.52 target");
 while(nav.running){
  OrbisPadData data{};
  if(scePadReadState(handle,&data)<0)break;
  unsigned pressed=data.buttons & ~previous;
  if(pressed & ORBIS_PAD_BUTTON_RIGHT)nav.next();
  if(pressed & ORBIS_PAD_BUTTON_LEFT)nav.previous();
  if(pressed & ORBIS_PAD_BUTTON_CIRCLE)nav.back();
  if(pressed & ORBIS_PAD_BUTTON_OPTIONS)nav.running=false;
  if(pressed)printf("page=%d\n",static_cast<int>(nav.page));
  previous=data.buttons;
  SDL_Event event;while(SDL_PollEvent(&event)){if(event.type==SDL_QUIT)nav.running=false;}
  SDL_SetRenderDrawColor(renderer,16,23,34,255);SDL_RenderClear(renderer);
  for(int i=0;i<4;++i){SDL_Rect tile{72+i*290,240,260,180};bool active=i==static_cast<int>(nav.page);SDL_SetRenderDrawColor(renderer,active?245:42,active?191:58,active?67:76,255);SDL_RenderFillRect(renderer,&tile);
   const char* labels[]={"HOME","LIBRARY","DOWNLOADS","SETTINGS"};const char* label=labels[i];int scale=4,x=tile.x+(tile.w-int(strlen(label))*6*scale)/2,y=tile.y+75;SDL_SetRenderDrawColor(renderer,active?16:225,active?23:230,active?34:240,255);for(size_t k=0;k<strlen(label);++k){auto rows=moobee::glyph(label[k]);for(int row=0;row<7;++row)for(int col=0;col<5;++col)if(rows[row]&(1<<(4-col))){SDL_Rect dot{x+int(k)*6*scale+col*scale,y+row*scale,scale,scale};SDL_RenderFillRect(renderer,&dot);}}}
  SDL_RenderPresent(renderer);
  SDL_Delay(16);
 }
 SDL_DestroyRenderer(renderer);SDL_DestroyWindow(win);SDL_Quit();
 scePadClose(handle);
 return 0;
}
