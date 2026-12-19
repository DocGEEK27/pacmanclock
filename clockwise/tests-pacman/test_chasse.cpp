#include "PacmanHunt.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace pacman_hunt;
 auto corridor=[](int r,int c){return r==5&&c>=0&&c<12;};
 const Tile west{5,0},east{5,11},dead{4,5};
 assert(choose(west,&east,1,1,corridor)==Left);
 assert(choose(east,&west,1,1,corridor)==Right);
 assert(choose(west,&east,1,0,corridor)==None);
 assert(choose(west,&dead,1,18,corridor)==None);
 const Tile pair[]={{5,7},{5,2}};
 assert(choose({5,1},pair,2,18,corridor)==Right);
 assert(choose({5,1},pair,1,2,corridor)==None);
 const Tile above{4,11};
 const auto separate=[](int r,int c){return r==4&&c>=0&&c<12;};
 assert(choose({4,0},&above,1,1,separate)==None);
 std::puts("Chasse : proximité, détour, tunnel et limite de temps vérifiés.");
}
