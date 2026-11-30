#include "../src/pacing.hpp"
#include <cassert>
int main(){assert(moobee::pacingDelay(262144,1024,100)==150);assert(moobee::pacingDelay(262144,256,0)==1000);assert(moobee::pacingDelay(262144,0,0)==0);assert(moobee::pacingDelay(262144,1024,500)==0);assert(moobee::retryDelay(1)==1000&&moobee::retryDelay(3)==4000&&moobee::retryDelay(4)==0);}
