#include "../src/utf8.hpp"
#include <cassert>
int main(){assert(moobee::safeText("Música y pingüino"));assert(moobee::foldText("MÚSICA NIÑO")=="musica nino");assert(!moobee::safeText("\xc0\xaf"));assert(!moobee::safeText("\xed\xa0\x80"));assert(!moobee::safeText("\xe2\x80\xae"));assert(moobee::safeText("日本語"));assert(moobee::foldText("À bientôt, São Paulo, ÇA")== "a bientot, sao paulo, ca");}
