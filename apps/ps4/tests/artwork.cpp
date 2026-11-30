#include "../src/artwork.hpp"
#include <cassert>
int main(){const char raw[]={0,0,0,1,0,0,0,1,10,20,30,char(255)};moobee::Artwork a;assert(moobee::parseArtwork(std::string(raw,sizeof(raw)),a));assert(a.width==1&&a.rgba.size()==4);assert(!moobee::parseArtwork(std::string(raw,11),a));assert(a.rgba.empty());}
