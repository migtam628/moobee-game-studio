#include "../src/art_cache.hpp"
#include <cassert>
int main(){moobee::ArtCache c;moobee::Artwork a{1,1,"abcd"},out;for(int i=0;i<5;i++)c.put(std::string(1,char('a'+i)),a);assert(!c.get("a",out));assert(c.get("e",out)&&out.rgba=="abcd");c.put("bad",{256,256,"x"});assert(!c.get("bad",out));c.clear();assert(!c.get("e",out));}
