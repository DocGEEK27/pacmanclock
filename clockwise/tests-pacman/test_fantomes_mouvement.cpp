#include "ghost.h"
#include <cassert>
#include <cstdio>

static unsigned long now;
unsigned long millis() { return now; }
int main() {
  using ghost_personality::Kind;
  const byte map[12][12] =
#include "map.inc"
  ;
  Ghost ghosts[] = {
    {22,37,0xF800,0,Kind::Blinky}, {27,37,0xFB56,1600,Kind::Pinky},
    {32,37,0x07FF,3200,Kind::Inky}, {37,37,0xFD20,4800,Kind::Clyde}
  };
  bool releaseSeen[4] = {};
  unsigned moved[4] = {};
  for (int tick=0;tick<8000;++tick,now+=75) {
    const int blinkyX=ghosts[0].getX(), blinkyY=ghosts[0].getY();
    const int pacX=2+(tick/30%12)*5;
    const bool frightened=tick%300>=220;
    const auto direction=(tick/360%2==0) ? RIGHT : LEFT;
    for (int i=0;i<4;++i) {
      auto& g=ghosts[i];
      if (tick%1000==0) {
        g.reset();
        assert(!g.isReleased() && g.getX()==22+5*i && g.getY()==37);
      }
      const int x=g.getX(), y=g.getY();
      g.update(pacX,2,direction,blinkyX,blinkyY,frightened,map);
      if (!g.isReleased()) continue;
      releaseSeen[i]=true;
      const int px=g.getX(), py=g.getY();
      assert(px>=0 && px<=63 && py>=2 && py<=57);
      if(!maze_tunnel::centeredX(px)) assert(py==maze_tunnel::Y);
      assert(maze_tunnel::collisionDistance(x,y,px,py)+std::abs(y-py)<=1);
      if (maze_tunnel::centeredX(px) && (px-2)%5==0 && (py-2)%5==0) {
        const byte tile=map[(py-2)/5][(px-2)/5];
        assert(tile!=2 && tile!=5);
      }
      moved[i]+=(x!=px || y!=py);
    }
  }
  for (int i=0;i<4;++i) assert(releaseSeen[i] && moved[i]>1000);
  std::puts("8000 cycles du vrai Ghost::update : sorties, murs, limites et resets verifies.");
}
