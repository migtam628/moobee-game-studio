#include "prefs.hpp"
#include "protocol.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdio.h>
namespace moobee {
namespace {
bool priv(const std::string& p){struct stat s{};return lstat(p.c_str(),&s)==0&&S_ISDIR(s.st_mode)&&(s.st_mode&077)==0;}
bool rateOk(uint32_t v){return v==0||v==256||v==1024||v==4096;}
bool syncdir(const std::string& p){int fd=open(p.c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return false;bool ok=fsync(fd)==0;close(fd);return ok;}
bool ids(const std::vector<std::string>& v){if(v.size()>500)return false;for(size_t i=0;i<v.size();i++){if(!validPackageId(v[i]))return false;for(size_t j=0;j<i;j++)if(v[i]==v[j])return false;}return true;}
}
bool savePreferences(const std::string& root,const std::string& origin,const Preferences& p){if(!priv(root)||!validOrigin(origin)||!rateOk(p.rate)||!ids(p.favorites))return false;char rate[16];snprintf(rate,sizeof(rate),"%u",p.rate);std::string data="MOOPREF1\n"+origin+"\n"+(p.spanish?"es":"en")+"\n"+rate+"\n";for(const auto& id:p.favorites)data+=id+"\n";const auto temp=root+"/prefs.new",dest=root+"/prefs";int fd=open(temp.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);if(fd<0)return false;bool ok=true;size_t n=0;while(n<data.size()){auto w=write(fd,data.data()+n,data.size()-n);if(w<0&&errno==EINTR)continue;if(w<=0){ok=false;break;}n+=size_t(w);}ok=ok&&fsync(fd)==0;if(close(fd)!=0)ok=false;if(!ok||rename(temp.c_str(),dest.c_str())!=0){unlink(temp.c_str());return false;}return syncdir(root);}
bool loadPreferences(const std::string& root,const std::string& origin,Preferences& out){out=Preferences{};if(!priv(root)||!validOrigin(origin))return false;const auto temp=root+"/prefs.new";struct stat stale{};if(lstat(temp.c_str(),&stale)==0){if(!S_ISREG(stale.st_mode)||(stale.st_mode&077)||unlink(temp.c_str())!=0||!syncdir(root))return false;}else if(errno!=ENOENT)return false;int fd=open((root+"/prefs").c_str(),O_RDONLY|O_NOFOLLOW);if(fd<0)return errno==ENOENT;struct stat st{};if(fstat(fd,&st)||!S_ISREG(st.st_mode)||(st.st_mode&077)||st.st_size<0||st.st_size>20000){close(fd);return false;}std::string data;char buf[1024];for(;;){auto n=read(fd,buf,sizeof(buf));if(n<0&&errno==EINTR)continue;if(n<0||data.size()+size_t(n)>20000){close(fd);return false;}if(!n)break;data.append(buf,size_t(n));}close(fd);std::string prefix="MOOPREF1\n"+origin+"\n";if(data.compare(0,prefix.size(),prefix)!=0)return false;size_t pos=prefix.size();auto line=[&](std::string& s){auto e=data.find('\n',pos);if(e==std::string::npos)return false;s=data.substr(pos,e-pos);pos=e+1;return true;};std::string lang,rate;Preferences p;if(!line(lang)||!(lang=="en"||lang=="es")||!line(rate))return false;p.spanish=lang=="es";if(rate=="0")p.rate=0;else if(rate=="256")p.rate=256;else if(rate=="1024")p.rate=1024;else if(rate=="4096")p.rate=4096;else return false;while(pos<data.size()){std::string id;if(!line(id)||p.favorites.size()>=500)return false;p.favorites.push_back(id);}if(!ids(p.favorites))return false;out=p;return true;}
}
