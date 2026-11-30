#pragma once
#include <stdint.h>
#include "https.hpp" // Shared OpenOrbis libc++ POSIX declaration compatibility.
#include <vector>
namespace moobee {
// Original bounded reader for the documented Unifont HEX format.
// No font data is embedded or distributed by this project.
struct UnicodeGlyph {uint32_t cp=0;unsigned width=0;uint16_t rows[16]{};};
inline int hexDigit(char c){return c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:c>='a'&&c<='f'?c-'a'+10:-1;}
inline bool fontHex(const std::string& line,size_t start,size_t count,uint32_t& n){n=0;for(size_t i=0;i<count;++i){int d=hexDigit(line[start+i]);if(d<0)return false;n=(n<<4)|unsigned(d);}return true;}
class UnicodeFont {
 std::vector<UnicodeGlyph> glyphs;
public:
 bool load(const std::string& data){glyphs.clear();if(data.empty()||data.size()>8*1024*1024)return false;std::vector<UnicodeGlyph> parsed;size_t pos=0;
 while(pos<data.size()){size_t end=data.find('\n',pos);if(end==std::string::npos)end=data.size();if(end-pos>72||parsed.size()>=100000)return false;std::string line=data.substr(pos,end-pos);pos=end+1;if(!line.empty()&&line.back()=='\r')line.pop_back();auto sep=line.find(':');if(sep<4||sep>6||sep==std::string::npos)return false;size_t digits=line.size()-sep-1;if(digits!=32&&digits!=64)return false;UnicodeGlyph g;if(!fontHex(line,0,sep,g.cp)||g.cp>0x10ffff||(g.cp>=0xd800&&g.cp<=0xdfff))return false;g.width=digits==32?8:16;for(unsigned row=0;row<16;++row){uint32_t v;if(!fontHex(line,sep+1+row*(g.width/4),g.width/4,v))return false;g.rows[row]=uint16_t(v);}if(!parsed.empty()&&parsed.back().cp>=g.cp)return false;parsed.push_back(g);}
 glyphs.swap(parsed);return !glyphs.empty();}
 const UnicodeGlyph* find(uint32_t cp)const{size_t a=0,b=glyphs.size();while(a<b){size_t m=a+(b-a)/2;if(glyphs[m].cp<cp)a=m+1;else b=m;}return a<glyphs.size()&&glyphs[a].cp==cp?&glyphs[a]:nullptr;}
 size_t count()const{return glyphs.size();}
 bool loadFile(const std::string& path);
};
}
