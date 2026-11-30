#include "jobs.hpp"
#include "protocol.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdio.h>
#include <errno.h>
namespace moobee {
bool validPackageId(const std::string& id){if(id.size()!=36)return false;for(size_t i=0;i<36;i++){char c=id[i];if(i==8||i==13||i==18||i==23){if(c!='-')return false;}else if(!((c>='a'&&c<='f')||(c>='0'&&c<='9')))return false;}return true;}
namespace {
bool priv(const std::string& p){struct stat s{};return lstat(p.c_str(),&s)==0&&S_ISDIR(s.st_mode)&&(s.st_mode&077)==0;}
bool syncdir(const std::string& p){int fd=open(p.c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return false;bool ok=fsync(fd)==0;close(fd);return ok;}
bool writeall(int fd,const std::string& s){size_t i=0;while(i<s.size()){auto n=write(fd,s.data()+i,s.size()-i);if(n<0&&errno==EINTR)continue;if(n<=0)return false;i+=size_t(n);}return true;}
bool number(const std::string& s,uint64_t& n){n=0;if(s.empty()||s.size()>16)return false;for(char c:s){if(c<'0'||c>'9')return false;n=n*10+uint64_t(c-'0');}return true;}
}
bool NativeJobs::persist(const std::vector<NativeJob>& next){if(!priv(root)||!validOrigin(origin)||next.size()>128)return false;std::string data="MOOQ1\n"+origin+"\n";for(const auto& j:next){char fields[80];snprintf(fields,sizeof(fields)," %u %u %llu\n",unsigned(j.state),j.attempts,static_cast<unsigned long long>(j.bytes));data+=j.id+fields;}const auto tmp=root+"/jobs.new",dest=root+"/jobs";int fd=open(tmp.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);if(fd<0)return false;bool ok=writeall(fd,data)&&fsync(fd)==0;if(close(fd)!=0)ok=false;if(!ok||rename(tmp.c_str(),dest.c_str())!=0){unlink(tmp.c_str());return false;}jobs=next;return syncdir(root);}
bool NativeJobs::load(){if(!priv(root)||!validOrigin(origin))return false;const auto path=root+"/jobs";const auto tmp=root+"/jobs.new";struct stat stale{};if(lstat(tmp.c_str(),&stale)==0){if(!S_ISREG(stale.st_mode)||(stale.st_mode&077)||unlink(tmp.c_str())!=0||!syncdir(root))return false;}else if(errno!=ENOENT)return false;int fd=open(path.c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK);if(fd<0)return errno==ENOENT;struct stat s{};if(fstat(fd,&s)||!S_ISREG(s.st_mode)||(s.st_mode&077)||s.st_size<0||s.st_size>16384){close(fd);return false;}std::string data;char buf[1024];for(;;){auto n=read(fd,buf,sizeof(buf));if(n<0&&errno==EINTR)continue;if(n<0||data.size()+size_t(n)>16384){close(fd);return false;}if(!n)break;data.append(buf,size_t(n));}close(fd);std::string prefix="MOOQ1\n"+origin+"\n";if(data.compare(0,prefix.size(),prefix)!=0)return false;std::vector<NativeJob> next;size_t at=prefix.size();while(at<data.size()){auto e=data.find('\n',at);if(e==std::string::npos||next.size()>=128)return false;auto line=data.substr(at,e-at);auto a=line.find(' '),b=a==std::string::npos?a:line.find(' ',a+1),c=b==std::string::npos?b:line.find(' ',b+1);if(a!=36||b==std::string::npos||c==std::string::npos)return false;NativeJob j;j.id=line.substr(0,a);uint64_t state=0,tries=0;if(!validPackageId(j.id)||!number(line.substr(a+1,b-a-1),state)||state>5||!number(line.substr(b+1,c-b-1),tries)||tries>3||!number(line.substr(c+1),j.bytes)||j.bytes>(uint64_t(1)<<50))return false;for(const auto& x:next)if(x.id==j.id)return false;j.state=state==1?JobState::Paused:static_cast<JobState>(state);j.attempts=unsigned(tries);next.push_back(j);at=e+1;}jobs=next;return true;}
bool NativeJobs::add(const std::string& id){if(!validPackageId(id)||jobs.size()>=128)return false;for(const auto& j:jobs)if(j.id==id)return false;auto n=jobs;n.push_back({id,JobState::Queued,0,0});return persist(n);}
bool NativeJobs::change(const std::string& id,JobState state,uint64_t bytes){if(bytes>(uint64_t(1)<<50))return false;auto n=jobs;for(auto& j:n)if(j.id==id){j.state=state;j.bytes=bytes;if(state==JobState::Failed&&j.attempts<3)j.attempts++;return persist(n);}return false;}
bool NativeJobs::retry(const std::string& id,bool resetAttempts){auto n=jobs;for(auto& j:n)if(j.id==id&&(j.state==JobState::Failed||j.state==JobState::Paused||j.state==JobState::RemotePaused)){if(resetAttempts)j.attempts=0;if(j.attempts>=3)return false;j.state=JobState::Queued;return persist(n);}return false;}
std::string NativeJobs::next()const{for(const auto& j:jobs)if(j.state==JobState::Queued)return j.id;return "";}
}
