#include "Arduino.h"
#include <cassert>
#include <cstdio>
#define private public
#define protected public
#include "Clockface.h"
#undef protected
#undef private
unsigned long virtual_ms=0;
uint32_t rng=123;
SerialType Serial;
extern Pacman* pacman;
const char* Sprite::name(){return "Sprite";}
static void tick(Clockface& c, int time=75){virtual_ms+=time;c.update();}
static unsigned pellets(Clockface& c){return c.countBlocks(Clockface::FOOD)+c.countBlocks(Clockface::SUPER_FOOD);}
static void empty(Clockface& c){
 for(auto& row : c._MAP)for(auto& cell:row)
  if(cell==Clockface::FOOD||cell==Clockface::SUPER_FOOD)cell=Clockface::EMPTY;
}
int main(int argc,char** argv){
 Adafruit_GFX screen;CWDateTime dt;Clockface c(&screen);c.setup(&dt);
 if(argc>1) rng=static_cast<uint32_t>(std::strtoul(argv[1],nullptr,10));
 const unsigned full=pellets(c);assert(full>40);
 unsigned caps=0, wins=0,lastDeath=0,emptyTime=0;
 for(unsigned i=0;i<96000;++i) {
  const byte death=c.deathFrame;const bool flash=c.roundFlash;
  byte before[12][12]; if(death)std::memcpy(before,c._MAP,sizeof(before));
  tick(c);wins+=c.roundFlash&&!flash;
  if(c.deathFrame&&!death){++caps;lastDeath=i;}
  if(!pellets(c)){++emptyTime;assert(emptyTime<=4);}else emptyTime=0;
  if(death)assert(std::memcmp(before,c._MAP,sizeof(before))==0);
  if(flash&&!c.roundFlash)assert(pellets(c)==full);
 }
 printf("2 h virtuelles, %u captures, %u fins de manche naturelles.\n",caps,wins);
 assert(caps>0 && wins>0 && lastDeath>0);
}
