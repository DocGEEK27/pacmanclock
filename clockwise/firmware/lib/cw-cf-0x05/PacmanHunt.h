#pragma once
#include "MazeTunnel.h"
#include <cstdint>

namespace pacman_hunt {
struct Tile { int row,col; };
enum Step : uint8_t { Right,Left,Up,Down,None };

template<class Walkable>
Step choose(Tile from,const Tile* targets,unsigned count,unsigned limit,Walkable walk) {
  constexpr int N=maze_tunnel::Size;
  const auto valid=[&](int r,int c){return r>=0&&r<N&&c>=0&&c<N&&walk(r,c);};
  if(!count||!limit||!valid(from.row,from.col))return None;
  const int dr[]={0,0,-1,1},dc[]={1,-1,0,0};
  uint8_t depth[N*N],first[N*N],queue[N*N];
  for(auto& d:depth) d=255;
  unsigned head=0,tail=0;
  const int origin=from.row*N+from.col;
  depth[origin]=0;first[origin]=None;queue[tail++]=origin;
  while(head<tail){
    const int v=queue[head++],r=v/N,c=v%N;
    if(v!=origin)for(unsigned j=0;j<count;++j)
      if(targets[j].row==r&&targets[j].col==c)return static_cast<Step>(first[v]);
    if(depth[v]>=limit)continue;
    for(int dir=0;dir<4;++dir){
      const int nr=r+dr[dir],nc=maze_tunnel::connectColumn(r,c,c+dc[dir]);
      if(!valid(nr,nc))continue;
      const int next=nr*N+nc;
      if(depth[next]!=255)continue;
      depth[next]=depth[v]+1;
      first[next]=v==origin?dir:first[v];
      queue[tail++]=next;
    }
  }
  return None;
}
}
