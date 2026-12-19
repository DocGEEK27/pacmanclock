#include "PacmanFlee.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
int main() {
    using namespace pacman_flee;
    const int map[12][12] =
#include "map.inc"
    ;
    const auto walk = [&](int r,int c) { return map[r][c]!=2 && map[r][c]!=5; };
    const int dr[]={0,0,-1,1},dc[]={1,-1,0,0};
    const int never=999;
    int d[144][144];
    for(int a=0;a<144;++a)for(int b=0;b<144;++b){
        int ar=a/12, ac=a%12, br=b/12, bc=b%12;
        d[a][b]=a==b ? 0 : (walk(ar,ac)&&walk(br,bc)&&
            ((abs(ar-br)+abs(ac-bc)==1 || (ar==5 && br==5 && abs(ac-bc)==11))) ? 1:never);
    }
    for(int k=0;k<144;++k)for(int a=0;a<144;++a)for(int b=0;b<144;++b)
        d[a][b]=std::min(d[a][b],d[a][k]+d[k][b]);
    unsigned tested=0;
    for(int a=0;a<144;++a)for(int g=0;g<144;++g){
      const int ar=a/12,ac=a%12;
      if(!walk(ar,ac)||!walk(g/12,g%12))continue;
      for(unsigned count=1;count<=2;++count){
        const int h=143-g;
        const Cell ghosts[]={{g/12,g%12},{h/12,h%12}};
        const auto dist=[&](int at) {
            return count==2 && walk(h/12,h%12) ? std::min(d[at][g],d[at][h]) : d[at][g];
        };
        const auto s=choose({ar,ac},ghosts,count,Left,3,walk);
        if(dist(a)>3){assert(s==NoStep);++tested;continue;}
        int best=-1;
        for(int i=0;i<4;++i){
          int r=ar+dr[i],c=maze_tunnel::connectColumn(ar,ac,ac+dc[i]);
          if(r>=0&&r<12&&c>=0&&c<12&&walk(r,c))best=std::max(best,dist(r*12+c));
        }
        if(best<0){assert(s==NoStep);++tested;continue;}
        assert(s!=NoStep);
        int r=ar+dr[s],c=maze_tunnel::connectColumn(ar,ac,ac+dc[s]);
        assert(r>=0&&r<12&&c>=0&&c<12&&walk(r,c)&&dist(r*12+c)==best);
        ++tested;
      }
    }
    std::printf("%u combinaisons verifiees sur le labyrinthe reel.\n",tested);
}
