#include "GhostPersonality.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace ghost_personality;
bool same(Tile a, Tile b) { return a.row == b.row && a.col == b.col; }
int main() {
  const Tile pac{5,5}, red{6,4};
  assert(same(target(Kind::Blinky, {4,4}, pac, Right, red), pac));
  assert(same(target(Kind::Pinky, {4,4}, pac, Right, red), {5,9}));
  assert(same(target(Kind::Pinky, {4,4}, pac, Up, red), {1,1}));
  assert(same(target(Kind::Inky, {4,4}, pac, Right, red), {4,10}));
  assert(same(target(Kind::Clyde, {5,6}, pac, Up, red), {12,-1}));
  assert(same(target(Kind::Clyde, {11,11}, pac, Up, red), pac));
  const int map[12][12] =
#include "map.inc"
  ;
  auto walk = [&](int r, int c) {
    return r >= 0 && c >= 0 && r < 12 && c < 12 && map[r][c] != 2 && map[r][c] != 5;
  };
  const int dr[]={0,0,-1,1}, dc[]={1,-1,0,0};
  const Step reverse[]={Left,Right,Down,Up};
  unsigned tested=0;
  bool distinct=false;
  for(int r=0;r<12;++r) for(int c=0;c<12;++c) if(walk(r,c))
    for(int pr=0;pr<12;++pr) for(int pc=0;pc<12;++pc) if(walk(pr,pc))
      for(int f=0;f<4;++f) for(int pf=0;pf<4;++pf) {
        const auto facing=static_cast<Step>(f);
        Step results[4]; int index=0;
        for(auto kind : {Kind::Blinky, Kind::Pinky, Kind::Inky, Kind::Clyde}) {
          const auto goal=target(kind,{r,c},{pr,pc},static_cast<Step>(pf),red);
          const auto next=choose({r,c},goal,facing,walk);
          int options=0;
          for(int i=0;i<4;++i) options+=walk(r+dr[i],maze_tunnel::connectColumn(r,c,c+dc[i]));
          assert((next==NoStep)==(options==0));
          if(next!=NoStep) {
            assert(walk(r+dr[next],maze_tunnel::connectColumn(r,c,c+dc[next])));
            assert(next!=reverse[f] || options==1);
          }
          results[index++]=next;
          ++tested;
        }
        distinct=distinct || results[0]!=results[1] || results[0]!=results[2] || results[0]!=results[3];
      }
  assert(distinct);
  std::printf("%u decisions de fantomes verifiees sur le labyrinthe reel.\n",tested);
}
