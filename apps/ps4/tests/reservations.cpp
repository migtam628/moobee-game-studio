#include "../src/reservations.hpp"
#include <cassert>
int main(){moobee::Reservations r;std::string a(64,'a'),b(64,'b');assert(r.reserve(a,100,60,20,10));assert(!r.reserve(a,100,10,0,10));assert(!r.reserve(b,100,60,0,10));assert(r.reserve(b,100,50,0,10));assert(r.count()==2);r.release(a);assert(r.count()==1);r.release(b);assert(r.reserve(a,UINT64_MAX,0,0,0));assert(r.reserve(b,UINT64_MAX,0,0,0));assert(r.allocate(a,100,70,20,10));assert(!r.allocate(b,100,50,0,10));assert(r.allocate(b,100,40,0,10));assert(moobee::workerRate(1024,2)==512);assert(moobee::workerRate(4096,3)*3<=4096);}
