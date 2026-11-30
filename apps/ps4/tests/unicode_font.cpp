#include "../src/unicode_font.hpp"
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <unistd.h>
int main(){moobee::UnicodeFont f;const std::string row="0041:"+std::string(32,'F')+"\n",wide="65E5:"+std::string(64,'A')+"\n",high="1F600:"+std::string(64,'0')+"\n";assert(f.load(row+wide+high));assert(f.count()==3&&f.find(0x41)->width==8&&f.find(0x41)->rows[15]==255&&f.find(0x65e5)->width==16&&f.find(0x65e5)->rows[0]==0xaaaa&&f.find(0x1f600));assert(!f.find(1));assert(!f.load(wide+row));assert(!f.load(row+row)&&f.count()==0);assert(!f.load("D800:"+std::string(32,'0')));assert(!f.load("110000:"+std::string(32,'0')));assert(!f.load("0041:"+std::string(32,'G')));assert(!f.load(std::string(8*1024*1024+1,'x')));char dir[]="/tmp/moo-font-XXXXXX";assert(mkdtemp(dir));auto path=std::string(dir)+"/font.hex";{std::ofstream o(path);o<<row;}assert(f.loadFile(path));assert(unlink(path.c_str())==0);assert(symlink("/dev/null",path.c_str())==0);assert(!f.loadFile(path));assert(unlink(path.c_str())==0);assert(rmdir(dir)==0);}
