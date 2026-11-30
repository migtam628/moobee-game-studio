#include "unicode_font.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
namespace moobee {
bool UnicodeFont::loadFile(const std::string& path){glyphs.clear();int fd=open(path.c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return false;struct stat st{};bool ok=fstat(fd,&st)==0&&S_ISREG(st.st_mode)&&!(st.st_mode&022)&&st.st_size>0&&st.st_size<=8*1024*1024;std::string data;char buf[4096];while(ok){auto n=read(fd,buf,sizeof(buf));if(n<0&&errno==EINTR)continue;if(n<0||data.size()+size_t(n)>8*1024*1024){ok=false;break;}if(!n)break;data.append(buf,size_t(n));}close(fd);return ok&&load(data);}
}
