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
static void run(Clockface& clock, unsigned tickMs){
  constexpr unsigned minutes=30;
  const unsigned framesPerMinute=60000/tickMs;
  unsigned minutesWithDeath=0, captures=0, eaten[4]={}, completed[4]={};
  unsigned deathsInWindow=0,lastDeath=0,rounds=0;
  int previousSpawnX=-1,previousSpawnY=-1;
  int worstX=-1,worstY=-1;
  int lastX=-1,lastY=-1; unsigned streak=0,worstStreak=0,lastCapture=0;
  bool prev[4]={};
  for(unsigned i=0;i<minutes*framesPerMinute;++i){
    const bool wasFlashing=clock.roundFlash;
    virtual_ms+=tickMs;clock.update();
    if(wasFlashing&&!clock.roundFlash) ++rounds;
    if((lastDeath&&!clock.deathFrame)||(wasFlashing&&!clock.roundFlash)){
      const int x=pacman->getX(), y=pacman->getY();
      assert(x!=32||y!=2);
      assert(x!=previousSpawnX||y!=previousSpawnY);
      previousSpawnX=x; previousSpawnY=y;
    }
    assert(pacman->getX()>=0&&pacman->getX()<64);
    assert(pacman->getY()>=2&&pacman->getY()<=57);
    if(clock.deathFrame&&!lastDeath){
      ++captures;++deathsInWindow;
      const int x=pacman->getX()/5,y=pacman->getY()/5;
      streak=(x==lastX&&y==lastY&&i-lastCapture<400)?streak+1:1;
      if(streak>worstStreak){worstStreak=streak;worstX=x;worstY=y;}
      lastX=x;lastY=y;lastCapture=i;
    }
    lastDeath=clock.deathFrame;
    for(unsigned j=0;j<4;++j){
      const auto* g=clock.ghosts[j];
      assert(g->getX()>=0&&g->getX()<64&&g->getY()>=2&&g->getY()<=57);
      if(g->isReturning()&&!prev[j])++eaten[j];
      if(!g->isReturning()&&prev[j]&&g->_revived)++completed[j];
      prev[j]=g->isReturning();
    }
    if(i%framesPerMinute==framesPerMinute-1){
      minutesWithDeath+=(deathsInWindow>0);
      deathsInWindow=0;
    }
  }
  std::printf("minutes=%u captures=%u minutes_avec_capture=%u\n",minutes,captures,minutesWithDeath);
  for(unsigned j=0;j<4;++j)std::printf("fantome=%u mange=%u retour_termine=%u\n",j,eaten[j],completed[j]);
  assert(captures&&minutesWithDeath);
  std::printf("captures rapprochées sur une même case : %u (case %d,%d)\n",worstStreak,worstX,worstY);
  std::fflush(stdout);
  // A short streak of captures in a corridor can happen legitimately.
  // Detect persistent loops separately from the exact respawn assertions.
  assert(worstStreak<3);
  assert(rounds>0);
  std::printf("manches complètes observées : %u\n", rounds);
  assert(eaten[0]+eaten[1]+eaten[2]+eaten[3]>0);

}
static void verify(Clockface& clock,Adafruit_GFX& display){
  virtual_ms=6000;
  const int starts[][2]={{2,2},{57,57},{0,27},{63,27}};
  const Direction dir[]={RIGHT,LEFT,LEFT,RIGHT};
  for(Ghost* g:clock.ghosts)for(int start=0;start<4;++start){
    g->reset();g->_bornAt=0;g->_released=true;g->_direction=dir[start];
    g->_x=starts[start][0];g->_y=starts[start][1];
    g->eaten();
    assert(g->isReturning()&&!g->isReleased()&&!g->isEdible(true));
    assert(g->getX()==starts[start][0]&&g->getY()==starts[start][1]);
    unsigned ticks=0;
    for(;ticks<160&&g->isReturning();++ticks){virtual_ms+=75;g->update(32,2,RIGHT,32,2,false,clock._MAP);}
    assert(ticks>1&&ticks<160&&g->getX()==g->_homeX&&g->getY()==g->_homeY);
    assert(!g->isReleased()&&g->_revived);
    for(int k=0;k<34;++k){virtual_ms+=75;g->update(32,2,RIGHT,32,2,false,clock._MAP);}
    assert(g->isReleased());
  }
  clock.resetActors();
  pacman->_x=34;pacman->_y=2;pacman->turn(RIGHT);
  Ghost* culprit=clock.ghosts[0];
  culprit->_released=true;culprit->_bornAt=0;
  culprit->_x=38;culprit->_y=2;culprit->_direction=LEFT;
  virtual_ms+=75;clock.update();
  assert(clock.deathFrame==1);
  const int pacX=pacman->getX(),ghostX=culprit->getX();
  const auto initial=display.pixels[(pacman->getY()+1)*64+pacX];
  assert(initial==0xFE40);
  for(int i=1;i<=8;++i){
    virtual_ms+=75;clock.update();
    assert(clock.deathFrame==i+1&&pacman->getX()==pacX&&culprit->getX()==ghostX);
  }
  for(int i=0;i<5;++i)for(int j=0;j<5;++j)assert(display.pixels[(pacman->getY()+i)*64+pacX+j]==0);
  virtual_ms+=75;clock.update();
  assert(!clock.deathFrame);
  bool seen[12][12]={};
  unsigned distinct=0;
  int prevX=-1, prevY=-1;
  for(unsigned k=0;k<256;++k){
    pacman->_x=52; pacman->_y=2;
    clock.resetActors(true);
    int x=pacman->getX(), y=pacman->getY();
    assert((x-2)%5==0&&(y-2)%5==0&&x>=2&&x<=57&&y>=2&&y<=57);
    int r=(y-2)/5,c=(x-2)/5;
    assert(clock.isValid(r,c)&&clock._MAP_CONST[r][c]!=Clockface::GATE);
    assert(x!=32||y!=2);
    assert(x!=prevX||y!=prevY);
    assert(abs(x-52)+abs(y-2)>=20);
    assert(clock.nextBlock()!=Clockface::WALL&&clock.nextBlock()!=Clockface::CLOCK&&clock.nextBlock()!=Clockface::OUT_OF_MAP);
    prevX=x; prevY=y;
    if(!seen[r][c]){seen[r][c]=true;++distinct;}
  }
  std::printf("Réapparition : %u cases distinctes en 256 essais.\n",distinct);
  assert(distinct>=12);
  for(unsigned r=0;r<12;++r)for(unsigned c=0;c<12;++c)
    if(clock.isTarget(r,c)) clock._MAP[r][c]=Clockface::EMPTY;
  clock._MAP[0][0]=Clockface::FOOD;
  pacman->_x=2;pacman->_y=2;pacman->turn(RIGHT);
  virtual_ms+=75;clock.update();
  assert(clock.roundFlash&&display.pixels[0]==0x2969);
  assert(clock.countBlocks(Clockface::FOOD)==0);
  virtual_ms+=219;clock.update();
  assert(clock.roundFlash);
  virtual_ms+=1;clock.update();
  assert(!clock.roundFlash&&display.pixels[0]!=0x2969);
  assert(clock.countBlocks(Clockface::FOOD)>0&&clock.countBlocks(Clockface::SUPER_FOOD)==4);
  std::puts("Dernière pastille : contraste immédiat, 220 ms, puis manche relancée.");
  std::puts("16 retours forcés dont le tunnel; cage, sortie, invulnérabilité des yeux, 9 images du K.O. et redémarrage validés.");
}
int main(int argc,char** argv){
 Adafruit_GFX display;CWDateTime dt;Clockface clock(&display);
 clock.setup(&dt);
 if(argc==1)verify(clock,display);else { if(argc>3)rng=std::strtoul(argv[3],nullptr,10); run(clock,argc>2?std::strtoul(argv[2],nullptr,10):75); }
}
