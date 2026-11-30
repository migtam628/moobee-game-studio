#pragma once
#include "https.hpp"
#include <stdint.h>
namespace moobee {
struct Artwork {uint32_t width=0,height=0;std::string rgba;};
inline bool parseArtwork(const std::string& b,Artwork& out){
 out=Artwork{};if(b.size()<8)return false;
 auto u=[&](size_t i){return (uint32_t(uint8_t(b[i]))<<24)|(uint32_t(uint8_t(b[i+1]))<<16)|(uint32_t(uint8_t(b[i+2]))<<8)|uint32_t(uint8_t(b[i+3]));};
 auto w=u(0),h=u(4);if(!w||!h||w>256||h>256||b.size()!=8+size_t(w)*h*4)return false;
 out.width=w;out.height=h;out.rgba=b.substr(8);return true;
}
}
