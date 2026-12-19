#include "Arduino.h"
#include <cstdio>
#include <cassert>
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
int main(){
 using namespace maze_tunnel;
 Adafruit_GFX screen; CWDateTime dt; Clockface clock(&screen);
 clock.setup(&dt);
 virtual_ms=6000;
 for(int y=Y;y<Y+5;++y) for(int x : {0,1,62,63}) assert(screen.pixels[y*64+x]==0);
 assert(screen.pixels[(Y-1)*64]==0x0016 && screen.pixels[(Y+5)*64+63]==0x0016);
 for(bool left : {true,false}){
   const int x=left?0:63,to=left?63:0;
   const Direction heading=left?LEFT:RIGHT;
   Pacman actor(x,Y);actor.turn(heading);actor.update();
   assert(actor.getX()==to && actor.getY()==Y);
   for(auto* g : clock.ghosts){
     g->_x=x;g->_y=Y;g->_released=true;g->_direction=heading;g->_frame=3;
     g->update(32,27,RIGHT,32,27,false,clock._MAP);
     assert(g->getX()==x);
     g->update(32,27,RIGHT,32,27,false,clock._MAP);
     assert(g->getX()==to && g->touches(x,Y) && !g->touches(x,Y+5));
   }
 }
 for(auto& row : clock._MAP) for(auto& b : row)
   if(b==Clockface::FOOD || b==Clockface::SUPER_FOOD)b=Clockface::EMPTY;
 Direction dir=RIGHT;
 clock._MAP[Row][11]=Clockface::FOOD;
 assert(clock.findShortestPath(Row,0,dir) && dir==LEFT);
 clock._MAP[Row][11]=Clockface::EMPTY;
 clock._MAP[Row][0]=Clockface::FOOD;
 assert(clock.findShortestPath(Row,11,dir) && dir==RIGHT);
 clock.resetActors();
 clock.resetMap();

 unsigned crosses[5][2]={};
 auto isW=[](int from,int to,int y,int yy,int d){
   return y==Y && yy==Y && ((d==0&&from==0&&to==63)||(d==1&&from==63&&to==0));
 };
 for(int tick=0;tick<20000;++tick){
  int xs[5]={pacman->getX()},ys[5]={pacman->getY()};
  for(int i=1;i<5;++i){xs[i]=clock.ghosts[i-1]->getX();ys[i]=clock.ghosts[i-1]->getY();}
  virtual_ms+=75;clock.update();
  assert(pacman->getX()>=0&&pacman->getX()<Panel&&pacman->getY()>=2&&pacman->getY()<=57);
  assert(centeredX(pacman->getX())||pacman->getY()==Y);
  for(int d=0;d<2;++d) {
   crosses[0][d]+=isW(xs[0],pacman->getX(),ys[0],pacman->getY(),d);
   for(int i=1;i<5;++i){auto* g=clock.ghosts[i-1];crosses[i][d]+=isW(xs[i],g->getX(),ys[i],g->getY(),d);}
  }
 }
 for(int i=0;i<5;++i){
   std::printf("Acteur %d : %u reprises a droite, %u reprises a gauche\n",i,crosses[i][0],crosses[i][1]);
   assert(crosses[i][0]+crosses[i][1]>0);
 }
 std::puts("20 000 cycles Clockface::update ; tunnel dans les deux sens et pour les cinq acteurs.");
}
