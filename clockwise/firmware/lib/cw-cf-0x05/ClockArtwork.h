#pragma once
#include <stdint.h>
namespace clock_art {
constexpr uint16_t wall=0x0016, yellow=0xFE40, pale=0xC7BF;
constexpr uint8_t hours[10][8]={
 {30,63,51,51,51,51,63,30}, {12,28,12,12,12,12,63,63},
 {30,63,3,15,30,48,63,63}, {62,63,3,15,15,3,63,62},
 {6,14,30,54,63,63,6,6}, {63,63,48,62,15,3,63,30},
 {30,63,48,62,63,51,63,30}, {63,63,3,6,12,12,24,24},
 {30,63,51,30,30,51,63,30}, {30,63,51,63,31,3,63,30}
};
constexpr uint8_t dateDigits[10][4]={
 {7,5,5,7},{2,6,2,7},{7,1,6,7},{7,3,1,7},{5,5,7,1},
 {7,6,1,7},{3,4,7,7},{7,1,2,2},{7,5,7,7},{7,5,7,1}
};
constexpr uint8_t years[10][5]={
 {7,5,5,5,7},{2,6,2,2,7},{6,1,2,4,7},{6,1,2,1,6},{5,5,7,1,1},
 {7,4,6,1,6},{6,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,3}
};
constexpr uint8_t slash[4]={1,1,2,2};

template<class D> void digits(D& d, int x, int y, const uint8_t* bits, int w, int h, uint16_t color) {
 for (int row=0; row<h; ++row)
  for (int col=0; col<w; ++col)
   if (bits[row] & (1u << (w-1-col))) d.drawPixel(x+col,y+row,color);
}
template<class D> void colon(D& d, bool on) {
 d.drawFastHLine(31,20,2,on ? yellow : wall);
 d.drawFastHLine(31,23,2,on ? yellow : wall);
}
template<class D> void draw(D& d, const int (&f)[5], bool monthFirst=false, int period=-1) {
 // The existing upper blue stem (x27..36, y7..16) can hold a 7×4 badge.
 d.fillRect(28,12,8,4,wall);
 if (period >= 0) {
  constexpr uint8_t A[4]={2,5,7,5}, P[4]={6,5,6,4}, M[4]={5,7,5,5};
  digits(d,28,12,period ? P : A,3,4,yellow);
  digits(d,32,12,M,3,4,yellow);
 }
 d.fillRect(15,18,34,8,wall);
 digits(d,15,18,hours[f[0]/10],6,8,yellow);
 digits(d,23,18,hours[f[0]%10],6,8,yellow);
 digits(d,35,18,hours[f[1]/10],6,8,yellow);
 digits(d,43,18,hours[f[1]%10],6,8,yellow);
 d.fillRect(23,45,18,4,wall);
 d.fillRect(23,50,18,5,wall);
 if(f[2]<1 || f[2]>31 || f[3]<1 || f[3]>12 || f[4]<2000 || f[4]>9999) return;
 const int first = monthFirst ? f[3] : f[2];
 const int second = monthFirst ? f[2] : f[3];
 digits(d,23,45,dateDigits[first/10],3,4,pale);
 digits(d,27,45,dateDigits[first%10],3,4,pale);
 digits(d,31,45,slash,2,4,pale);
 digits(d,34,45,dateDigits[second/10],3,4,pale);
 digits(d,38,45,dateDigits[second%10],3,4,pale);
 const int y=f[4];
 digits(d,24,50,years[y/1000],3,5,pale);
 digits(d,28,50,years[y/100%10],3,5,pale);
 digits(d,32,50,years[y/10%10],3,5,pale);
 digits(d,36,50,years[y%10],3,5,pale);
}
}
