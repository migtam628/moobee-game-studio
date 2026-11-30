#include "../src/editor.hpp"
#include <cassert>
int main(){moobee::Editor e("012",2);e.prev();assert(e.current()=='2');e.append();e.next();e.append();e.append();assert(e.value=="20");e.erase();assert(e.value=="2");e.erase();e.erase();assert(e.value.empty());}
