#include "../src/space.hpp"
#include <cassert>
int main(){using moobee::enoughSpace;assert(enoughSpace(100,80,40,20));assert(!enoughSpace(59,80,40,20));assert(!enoughSpace(100,80,81,0));assert(!enoughSpace(1,1,0,2));assert(enoughSpace(UINT64_MAX,UINT64_MAX,0,0));}
