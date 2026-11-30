#include "ack_outbox.hpp"
#include "jobs.hpp"
#include "protocol.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdio.h>
#include <errno.h>
namespace moobee {
namespace {
bool valid(const std::string& root,const std::string& id){struct stat s{};return validPackageId(id)&&lstat(root.c_str(),&s)==0&&S_ISDIR(s.st_mode)&&!(s.st_mode&077);}
bool syncdir(const std::string& root){int fd=open(root.c_str(),O_RDONLY|O_NOFOLLOW);if(fd<0)return false;bool ok=fsync(fd)==0;close(fd);return ok;}
std::string path(const std::string& root,const std::string& id){return root+"/"+id+".ack";}
}
bool saveAck(const std::string& root,const std::string& id,const PendingAck& a){if(!valid(root,id)||!hexToken(a.hash)||a.bytes>(uint64_t(1)<<50))return false;auto dest=path(root,id),tmp=dest+".new";struct stat stale{};if(lstat(tmp.c_str(),&stale)==0){if(!S_ISREG(stale.st_mode)||(stale.st_mode&077)||unlink(tmp.c_str())!=0)return false;}else if(errno!=ENOENT)return false;char tail[64];snprintf(tail,sizeof(tail),"\n%llu\n%d\n",static_cast<unsigned long long>(a.bytes),a.verified?1:0);std::string data=a.hash+tail;int fd=open(tmp.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);if(fd<0)return false;size_t i=0;bool ok=true;while(i<data.size()){auto n=write(fd,data.data()+i,data.size()-i);if(n<0&&errno==EINTR)continue;if(n<=0){ok=false;break;}i+=size_t(n);}ok=ok&&fsync(fd)==0;if(close(fd)!=0)ok=false;if(!ok||rename(tmp.c_str(),dest.c_str())!=0){unlink(tmp.c_str());return false;}return syncdir(root);}
bool loadAck(const std::string& root,const std::string& id,PendingAck& a){a=PendingAck{};if(!valid(root,id))return false;int fd=open(path(root,id).c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return false;struct stat s{};char buf[100];std::string data;bool ok=fstat(fd,&s)==0&&S_ISREG(s.st_mode)&&!(s.st_mode&077)&&s.st_size>0&&s.st_size<100;while(ok){auto n=read(fd,buf,sizeof(buf));if(n<0&&errno==EINTR)continue;if(n<0||data.size()+size_t(n)>=100){ok=false;break;}if(!n)break;data.append(buf,size_t(n));}close(fd);if(!ok||data.size()<69||data[64]!='\n'||!hexToken(data.substr(0,64)))return false;auto end=data.find('\n',65);if(end==std::string::npos||end==65||end-65>16||data.size()!=end+3||data.back()!='\n'||(data[end+1]!='0'&&data[end+1]!='1'))return false;uint64_t n=0;for(size_t i=65;i<end;i++){char c=data[i];if(c<'0'||c>'9')return false;n=n*10+uint64_t(c-'0');}if(n>(uint64_t(1)<<50))return false;a={data.substr(0,64),n,data[end+1]=='1'};return true;}
bool clearAck(const std::string& root,const std::string& id){if(!valid(root,id))return false;if(unlink(path(root,id).c_str())!=0&&errno!=ENOENT)return false;return syncdir(root);}
}
