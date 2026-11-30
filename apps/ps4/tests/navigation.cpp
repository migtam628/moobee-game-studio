#include "../src/navigation.hpp"
#include <cassert>
int main(){using namespace moobee; Navigation n; assert(n.page==Page::Home);n.previous();assert(n.page==Page::Settings);n.next();assert(n.page==Page::Home);n.next();assert(n.page==Page::Library);n.back();assert(n.page==Page::Home);}