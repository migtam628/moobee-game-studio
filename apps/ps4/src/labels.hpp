#pragma once
#include <stdint.h>
namespace moobee {
// Original 5x7 glyphs for the four navigation labels. No external font assets.
inline const uint8_t* glyph(char c){
 static const uint8_t blank[7]={0,0,0,0,0,0,0};
 static const uint8_t a[7]={14,17,17,31,17,17,17},b[7]={30,17,17,30,17,17,30},d[7]={30,17,17,17,17,17,30},e[7]={31,16,16,30,16,16,31},g[7]={14,17,16,23,17,17,14},h[7]={17,17,17,31,17,17,17},i[7]={31,4,4,4,4,4,31},l[7]={16,16,16,16,16,16,31},m[7]={17,27,21,21,17,17,17},n[7]={17,25,21,19,17,17,17},o[7]={14,17,17,17,17,17,14},r[7]={30,17,17,30,20,18,17},s[7]={15,16,16,14,1,1,30},t[7]={31,4,4,4,4,4,4},w[7]={17,17,17,21,21,27,17},y[7]={17,17,10,4,4,4,4};
 static const uint8_t c1[7]={14,17,16,16,16,17,14},f[7]={31,16,16,30,16,16,16},j[7]={7,2,2,2,18,18,12},k[7]={17,18,20,24,20,18,17},p[7]={30,17,17,30,16,16,16},q[7]={14,17,17,17,21,18,13},u[7]={17,17,17,17,17,17,14},v[7]={17,17,17,17,17,10,4},x[7]={17,17,10,4,10,17,17},z[7]={31,1,2,4,8,16,31};
 static const uint8_t digits[10][7]={{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14}};
 static const uint8_t dot[7]={0,0,0,0,0,12,12},dash[7]={0,0,0,31,0,0,0},slash[7]={1,2,2,4,8,8,16},colon[7]={0,12,12,0,12,12,0},star[7]={0,21,14,31,14,21,0},unknown[7]={14,17,1,2,4,0,4};
 if(c>='a'&&c<='z')c=char(c-32);
 if(c>='0'&&c<='9')return digits[c-'0'];
 switch(c){case 'C':return c1;case 'F':return f;case 'J':return j;case 'K':return k;case 'P':return p;case 'Q':return q;case 'U':return u;case 'V':return v;case 'X':return x;case 'Z':return z;case '.':return dot;case '-':return dash;case '/':return slash;case ':':return colon;case '*':return star;case '?':return unknown;case 'A':return a;case 'B':return b;case 'D':return d;case 'E':return e;case 'G':return g;case 'H':return h;case 'I':return i;case 'L':return l;case 'M':return m;case 'N':return n;case 'O':return o;case 'R':return r;case 'S':return s;case 'T':return t;case 'W':return w;case 'Y':return y;default:return blank;}
}
}
