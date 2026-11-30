#include "navigation.hpp"
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <stdio.h>
#include <unistd.h>
// Diagnostic-only native entry point; no package install or privileged calls.
int main(){
 int32_t user=-1;
 if(sceUserServiceInitialize(nullptr)<0 || sceUserServiceGetInitialUser(&user)<0 || scePadInit()<0)return 1;
 int32_t handle=scePadOpen(user,0,0,nullptr);
 if(handle<0)return 2;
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
  usleep(16000);
 }
 scePadClose(handle);
 return 0;
}
