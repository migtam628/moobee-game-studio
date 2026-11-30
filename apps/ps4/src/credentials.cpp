#include "credentials.hpp"
#include "protocol.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdio.h>
namespace moobee {
namespace {
bool privateParent(const std::string& path,std::string& dir){auto p=path.rfind('/');if(p==std::string::npos||p==0)return false;dir=path.substr(0,p);struct stat st{};return lstat(dir.c_str(),&st)==0&&S_ISDIR(st.st_mode)&&(st.st_mode&077)==0;}
bool syncDir(const std::string& dir){int fd=open(dir.c_str(),O_RDONLY|O_NOFOLLOW);if(fd<0)return false;bool ok=fsync(fd)==0;close(fd);return ok;}
bool writeAll(int fd,const std::string& s){size_t n=0;while(n<s.size()){auto w=write(fd,s.data()+n,s.size()-n);if(w<0&&errno==EINTR)continue;if(w<=0)return false;n+=size_t(w);}return true;}
}
bool saveCredentials(const std::string& path,const Credentials& value){
 std::string dir;if(!validOrigin(value.origin)||!hexToken(value.token)||!privateParent(path,dir))return false;
 const std::string temp=path+".new",data=value.origin+"\n"+value.token+"\n";
 int fd=open(temp.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);if(fd<0)return false;
 bool ok=writeAll(fd,data)&&fsync(fd)==0;int result=close(fd);if(!ok||result!=0){unlink(temp.c_str());return false;}
 if(rename(temp.c_str(),path.c_str())!=0){unlink(temp.c_str());return false;}return syncDir(dir);
}
bool loadCredentials(const std::string& path,Credentials& value){
 value=Credentials{};std::string dir;if(!privateParent(path,dir))return false;
 int fd=open(path.c_str(),O_RDONLY|O_NOFOLLOW);if(fd<0)return false;struct stat st{};char buf[400];bool ok=fstat(fd,&st)==0&&S_ISREG(st.st_mode)&&(st.st_mode&077)==0;size_t n=0;while(ok&&n<sizeof(buf)){auto got=read(fd,buf+n,sizeof(buf)-n);if(got<0&&errno==EINTR)continue;if(got<0){ok=false;break;}if(!got)break;n+=size_t(got);}close(fd);if(!ok||n==sizeof(buf))return false;std::string data(buf,n);auto p=data.find('\n');if(p==std::string::npos||data.size()!=p+66||data.back()!='\n')return false;Credentials candidate{data.substr(0,p),data.substr(p+1,64)};if(!validOrigin(candidate.origin)||!hexToken(candidate.token))return false;value=candidate;return true;
}
bool forgetCredentials(const std::string& path){std::string dir;if(!privateParent(path,dir))return false;if(unlink(path.c_str())!=0&&errno!=ENOENT)return false;return syncDir(dir);}
}
