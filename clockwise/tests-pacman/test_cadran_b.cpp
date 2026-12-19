#include "ClockArtwork.h"
#include <cassert>
#include <cstdio>
struct Display {
 unsigned short pix[64][64]={};
 void drawPixel(int x,int y,unsigned short c) {
  assert(x>=0 && x<64 && y>=0 && y<64);
  pix[y][x]=c;
 }
 void drawFastHLine(int x,int y,int w,unsigned short c) { for(int i=0;i<w;++i)drawPixel(x+i,y,c); }
 void fillRect(int x,int y,int w,int h,unsigned short c) {for(int i=0;i<h;++i)drawFastHLine(x,y+i,w,c);}
};
int main(){
 Display d; int f[5]={22,55,19,12,2026};
 clock_art::draw(d,f);
 clock_art::colon(d,true);
 assert(d.pix[20][31]==clock_art::yellow && d.pix[23][32]==clock_art::yellow);
 clock_art::colon(d,false);
 assert(d.pix[20][31]==clock_art::wall && d.pix[23][32]==clock_art::wall);
 for(int day=1;day<=31;++day)for(int mo=1;mo<=12;++mo) {
  f[2]=day; f[3]=mo;
  clock_art::draw(d,f);
  for(int y=43;y<57;++y)for(int x=0;x<64;++x)
   if(d.pix[y][x]==clock_art::pale)assert(x>=23 && x<=40 && ((y>=45&&y<=48)||(y>=50&&y<=54)));
 }
 f[4]=2027; clock_art::draw(d,f);
 assert(d.pix[50][36]==clock_art::pale && d.pix[51][36]==clock_art::wall);
 f[4]=1970; clock_art::draw(d,f);
 assert(d.pix[50][36]==clock_art::wall && d.pix[45][23]==clock_art::wall);
 std::puts("Cadran B : 372 combinaisons jour/mois, changement d'année, masquage avant synchronisation, clignotement et centrage validés.");
}
