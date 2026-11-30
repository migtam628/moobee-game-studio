#pragma once
#include "https.hpp"
namespace moobee {
struct Editor {
 std::string value,alphabet; size_t selected=0,limit=0;
 Editor(const std::string& chars,size_t max):alphabet(chars),limit(max){}
 void next(){if(!alphabet.empty())selected=(selected+1)%alphabet.size();}
 void prev(){if(!alphabet.empty())selected=(selected+alphabet.size()-1)%alphabet.size();}
 void append(){if(value.size()<limit&&!alphabet.empty())value+=alphabet[selected];}
 void erase(){if(!value.empty())value.pop_back();}
 char current()const{return alphabet.empty()?' ':alphabet[selected];}
};
}
