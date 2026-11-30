#pragma once
#include <stdint.h>
namespace moobee {
// Original 5x7 glyphs for the four navigation labels. No external font assets.
inline const uint8_t* glyph(char c){
 static const uint8_t blank[7]={0,0,0,0,0,0,0};
 static const uint8_t a[7]={14,17,17,31,17,17,17},b[7]={30,17,17,30,17,17,30},d[7]={30,17,17,17,17,17,30},e[7]={31,16,16,30,16,16,31},g[7]={14,17,16,23,17,17,14},h[7]={17,17,17,31,17,17,17},i[7]={31,4,4,4,4,4,31},l[7]={16,16,16,16,16,16,31},m[7]={17,27,21,21,17,17,17},n[7]={17,25,21,19,17,17,17},o[7]={14,17,17,17,17,17,14},r[7]={30,17,17,30,20,18,17},s[7]={15,16,16,14,1,1,30},t[7]={31,4,4,4,4,4,4},w[7]={17,17,17,21,21,27,17},y[7]={17,17,10,4,4,4,4};
 switch(c){case 'A':return a;case 'B':return b;case 'D':return d;case 'E':return e;case 'G':return g;case 'H':return h;case 'I':return i;case 'L':return l;case 'M':return m;case 'N':return n;case 'O':return o;case 'R':return r;case 'S':return s;case 'T':return t;case 'W':return w;case 'Y':return y;default:return blank;}
}
}
