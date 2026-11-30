#include "staging.hpp"
#include "sha256.hpp"
#include "protocol.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
namespace moobee {
namespace {
bool valid(const Stage& j){struct stat s{};return hexToken(j.hash)&&j.size>0&&j.size<=uint64_t(1)<<50&&lstat(j.root.c_str(),&s)==0&&S_ISDIR(s.st_mode)&&(s.st_mode&077)==0;}
std::string name(const Stage& j,bool done){return j.root+"/"+j.hash+(done?".pkg":".part");}
bool regular(int fd,uint64_t& n){struct stat st{};if(fstat(fd,&st)||!S_ISREG(st.st_mode)||(st.st_mode&077)!=0||st.st_size<0)return false;n=uint64_t(st.st_size);return true;}
bool check(const Stage& j,bool done,CancelCheck cancel,void* context){if(!valid(j))return false;int fd=open(name(j,done).c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return false;uint64_t n=0;bool ok=regular(fd,n)&&n==j.size;Sha256 hash;char b[65536];uint64_t total=0;while(ok){if(cancel&&cancel(context)){ok=false;break;}auto r=read(fd,b,sizeof(b));if(r<0&&errno==EINTR)continue;if(r<0){ok=false;break;}if(!r)break;if(uint64_t(r)>j.size-total){ok=false;break;}total+=uint64_t(r);hash.update(b,size_t(r));}uint64_t after=0;ok=ok&&total==j.size&&regular(fd,after)&&after==j.size&&!(cancel&&cancel(context));close(fd);char hex[65];hash.hex(hex);return ok&&j.hash==hex;}
bool syncdir(const std::string& p){int fd=open(p.c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return false;bool ok=fsync(fd)==0;close(fd);return ok;}
}
bool stageOffset(const Stage& j,uint64_t& offset){offset=0;if(!valid(j))return false;int fd=open(name(j,false).c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return errno==ENOENT;bool ok=regular(fd,offset)&&offset<=j.size;close(fd);return ok;}
bool appendStage(const Stage& j,uint64_t offset,const std::string& bytes){if(!valid(j)||bytes.empty()||bytes.size()>256*1024||offset>j.size||bytes.size()>j.size-offset)return false;int fd=open(name(j,false).c_str(),O_WRONLY|O_CREAT|O_APPEND|O_NOFOLLOW|O_NONBLOCK,0600);if(fd<0)return false;uint64_t n=0;bool ok=regular(fd,n)&&n==offset;size_t i=0;while(ok&&i<bytes.size()){auto w=write(fd,bytes.data()+i,bytes.size()-i);if(w<0&&errno==EINTR)continue;if(w<=0){ok=false;break;}i+=size_t(w);}if(ok)ok=fsync(fd)==0;close(fd);return ok&&syncdir(j.root);}
bool finalStagePresent(const Stage& j,bool& present){present=false;if(!valid(j))return false;struct stat st{};if(lstat(name(j,true).c_str(),&st)!=0)return errno==ENOENT;present=true;return S_ISREG(st.st_mode)&&!(st.st_mode&077)&&st.st_size>=0&&uint64_t(st.st_size)==j.size;}
bool verifiedStage(const Stage& j,CancelCheck cancel,void* context){return check(j,true,cancel,context);}
bool finalizeStage(const Stage& j,CancelCheck cancel,void* context){bool present=false;if(!finalStagePresent(j,present))return false;if(present){if(!verifiedStage(j,cancel,context))return false;const auto part=name(j,false),done=name(j,true);struct stat a{},b{};if(lstat(part.c_str(),&a)!=0)return errno==ENOENT;if(lstat(done.c_str(),&b)!=0)return false;if(!S_ISREG(a.st_mode)||!S_ISREG(b.st_mode)||a.st_dev!=b.st_dev||a.st_ino!=b.st_ino)return true;if(!syncdir(j.root)||unlink(part.c_str())!=0)return false;return syncdir(j.root);}if(!check(j,false,cancel,context)||(cancel&&cancel(context)))return false;const auto from=name(j,false),to=name(j,true);if(link(from.c_str(),to.c_str())!=0)return false;if(!syncdir(j.root))return false;if(unlink(from.c_str())!=0)return false;return syncdir(j.root);}
}
