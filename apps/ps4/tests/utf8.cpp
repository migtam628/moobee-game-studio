#include "../src/utf8.hpp"
#include "../src/labels.hpp"
#include <cassert>
int main(){assert(moobee::accentRows(0xc1)[0]!=0);assert(moobee::accentRows(0xe0)[0]!=moobee::accentRows(0xe1)[0]);assert(moobee::accentRows(0xd6)[0]!=0);assert(moobee::accentRows(0x65)[0]==0);assert(moobee::safeText("Música y pingüino"));assert(moobee::foldText("MÚSICA NIÑO")=="musica nino");assert(!moobee::safeText("\xc0\xaf"));assert(!moobee::safeText("\xed\xa0\x80"));assert(!moobee::safeText("\xe2\x80\xae"));assert(moobee::safeText("日本語"));assert(moobee::foldText("À bientôt, São Paulo, ÇA")== "a bientot, sao paulo, ca");}
