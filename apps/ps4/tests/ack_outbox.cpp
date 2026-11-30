#include "../src/ack_outbox.hpp"
#include <cassert>
#include <cstdlib>
#include <unistd.h>
int main(){char d[]="/tmp/moo-ack-XXXXXX";assert(mkdtemp(d));std::string id="00000000-0000-4000-8000-000000000001";moobee::PendingAck a{std::string(64,'a'),4294967297ULL,false},b;assert(moobee::saveAck(d,id,a));assert(moobee::loadAck(d,id,b)&&b.hash==a.hash&&b.bytes==a.bytes&&!b.verified);assert(!moobee::saveAck(d,"../bad",a));a.verified=true;assert(moobee::saveAck(d,id,a)&&moobee::loadAck(d,id,b)&&b.verified);assert(moobee::clearAck(d,id)&&!moobee::loadAck(d,id,b));assert(rmdir(d)==0);}
