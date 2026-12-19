#include "PacmanFlee.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace pacman_flee;
    const auto open = [](int,int) { return true; };
    Cell ghosts[] = {{5,6},{5,4}};
    assert(choose({5,5}, ghosts, 0, Right, 3, open)==NoStep);
    assert(choose({5,1}, ghosts, 1, Right, 3, open)==NoStep);
    assert(choose({5,5}, ghosts, 1, Right, 3, open)==Left);
    assert(choose({5,5}, ghosts, 2, Up, 3, open)==Up);
    assert(choose({5,5}, ghosts, 2, Down, 3, open)==Down);
    const auto wall = [](int r,int c) { return r!=4 && c!=6; };
    assert(choose({5,5}, ghosts, 1, Right, 3, wall)==NoStep);
    const auto detour = [](int r,int c) { return !(r==5 && c==6); };
    const Cell across = {5,7};
    assert(choose({5,5}, &across, 1, Right, 3, detour)==NoStep);
    const auto blockLeft = [](int r,int c) { return !(r==5 && c==4); };
    assert(choose({5,5}, ghosts, 1, Up, 3, blockLeft)==Up);
    assert(choose({-1,5}, ghosts, 1, Right, 3, open)==NoStep);
    const Cell duplicate[] = {{5,6},{5,6}};
    assert(choose({5,5}, duplicate, 2, Right, 3, open)==Left);
    const auto tunnel = [](int r,int c) { return r==5 && c>=0 && c<12; };
    const Cell nearRight = {5,10}, nearLeft = {5,1};
    assert(choose({5,0}, &nearRight, 1, Right, 3, tunnel)==Right);
    assert(choose({5,11}, &nearLeft, 1, Left, 3, tunnel)==Left);
    assert(choose({5,0}, &nearLeft, 1, Left, 3, tunnel)==Left);
    assert(choose({5,11}, &nearRight, 1, Right, 3, tunnel)==Right);
    assert(maze_tunnel::connectColumn(4,0,-1)==-1);
    assert(maze_tunnel::connectColumn(6,11,12)==12);
    std::puts("16 tests de navigation reussis, dont le tunnel bidirectionnel");
}
