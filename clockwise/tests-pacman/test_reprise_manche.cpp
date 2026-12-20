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
int main(){
 Adafruit_GFX screen;CWDateTime dt;Clockface c(&screen);c.setup(&dt);
 const unsigned full=pellets(c);assert(full>40);
 // In the real draw path, a passing ghost clears a still-unconsumed pellet.
 auto* g=c.ghosts[0]; g->_released=true;g->_x=12;g->_y=12;g->_direction=RIGHT;
 const int px=14,py=14;assert(c._MAP[2][2]==Clockface::FOOD);
 assert(screen.pixels[py*64+px]==0xB58C);
 tick(c);assert(screen.pixels[py*64+px]!=0xB58C);
 for(int i=0;i<40 && screen.pixels[py*64+px]!=0xB58C;++i)tick(c);
 assert(c._MAP[2][2]==Clockface::FOOD && screen.pixels[py*64+px]==0xB58C);
 // Repeat an actual overlap with a released ghost, not a synthetic reset call.
 int lastX=-1,lastY=-1;
 for(int i=0;i<40;++i){
  empty(c);
  c._MAP[0][0]=Clockface::SUPER_FOOD;
  c._MAP[11][3]=Clockface::FOOD;
  c._MAP[11][4]=Clockface::FOOD;
  byte remaining[12][12];std::memcpy(remaining,c._MAP,sizeof(remaining));
  pacman->_x=17;pacman->_y=2;pacman->turn(RIGHT);
  g->_x=17;g->_y=2;g->_released=true;g->_direction=RIGHT;
  tick(c);assert(c.deathFrame>0);
  for(int j=0;j<9 && c.deathFrame;++j)tick(c);
  assert(!c.deathFrame && !c.roundFlash && pellets(c)==3);
  assert(std::memcmp(remaining,c._MAP,sizeof(remaining))==0);
  assert(screen.pixels[59*64+19]==0xB58C); // Remaining pellet stays visible.
  assert(screen.pixels[4*64+9]==0);      // Eaten pellet does not reappear.
  assert(pacman->getX()!=lastX || pacman->getY()!=lastY);
  assert(!(pacman->getX()==32&&pacman->getY()==2));
  lastX=pacman->getX();lastY=pacman->getY();
 }
 for(auto last : {Clockface::FOOD,Clockface::SUPER_FOOD,Clockface::EMPTY}){
  empty(c);c._MAP[0][3]=last;
  pacman->_x=17;pacman->_y=2;pacman->turn(RIGHT);
  tick(c);assert(c.roundFlash && !pellets(c));
  tick(c,219);assert(c.roundFlash);
  tick(c,1);assert(!c.roundFlash && pellets(c)==full);
 }
 // Verify that time and the date continue through a capture animation.
 virtual_ms=59930;c.deathFrame=1;tick(c);
 assert(c.lastClockFields[1]==20 && c.lastClockFields[2]==19 && c.deathFrame>=2);
 puts("Pastille redessinée, 40 captures réelles avec manche préservée, dernière pastille normale/grosse et récupération d’une manche déjà vide : OK.");
}
