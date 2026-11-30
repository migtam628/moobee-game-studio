#pragma once
#include "https.hpp"
#include <stdint.h>
namespace moobee {
inline bool nextUtf8(const std::string& s,size_t& i,uint32_t& cp){
 if(i>=s.size())return false;
 uint8_t a=uint8_t(s[i++]);if(a<128){cp=a;return true;}
 unsigned n;uint32_t min;
 if(a>=0xc2&&a<=0xdf){n=1;cp=a&31;min=128;}else if(a>=0xe0&&a<=0xef){n=2;cp=a&15;min=2048;}else if(a>=0xf0&&a<=0xf4){n=3;cp=a&7;min=65536;}else return false;
 if(s.size()-i<n)return false;
 for(unsigned j=0;j<n;j++){uint8_t b=uint8_t(s[i++]);if((b&0xc0)!=0x80)return false;cp=(cp<<6)|(b&63);}
 return cp>=min&&cp<=0x10ffff&&!(cp>=0xd800&&cp<=0xdfff);
}
inline bool safeText(const std::string& s){size_t i=0;while(i<s.size()){uint32_t cp;if(!nextUtf8(s,i,cp)||cp<32||(cp>=127&&cp<=159)||cp==0x061c||cp==0x200e||cp==0x200f||(cp>=0x2028&&cp<=0x202e)||(cp>=0x2066&&cp<=0x2069))return false;}return true;}
inline char latinBase(uint32_t cp){switch(cp){case 0xc0:case 0xe0:case 0xc2:case 0xe2:case 0xc3:case 0xe3:case 0xc4:case 0xe4:case 0xc5:case 0xe5:case 0xc1:case 0xe1:return 'A';case 0xc8:case 0xe8:case 0xca:case 0xea:case 0xcb:case 0xeb:case 0xc9:case 0xe9:return 'E';case 0xcc:case 0xec:case 0xce:case 0xee:case 0xcf:case 0xef:case 0xcd:case 0xed:return 'I';case 0xd2:case 0xf2:case 0xd4:case 0xf4:case 0xd5:case 0xf5:case 0xd6:case 0xf6:case 0xd8:case 0xf8:case 0xd3:case 0xf3:return 'O';case 0xd9:case 0xf9:case 0xdb:case 0xfb:case 0xda:case 0xfa:case 0xdc:case 0xfc:return 'U';case 0xd1:case 0xf1:return 'N';case 0xc7:case 0xe7:return 'C';case 0xdd:case 0xfd:case 0xff:return 'Y';default:return cp>=32&&cp<=126?char(cp):'?';}}
inline std::string foldText(const std::string& s){std::string out;size_t i=0;while(i<s.size()){size_t start=i;uint32_t cp;if(!nextUtf8(s,i,cp))return "";char c=latinBase(cp);if(c=='?'&&cp!='?')out+=s.substr(start,i-start);else out+=c>='A'&&c<='Z'?char(c+32):c;}return out;}
}
