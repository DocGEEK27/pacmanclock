#pragma once
#include "MazeTunnel.h"

// Arcade-inspired chase targets adapted to the 12x12 clockface.
// Rendering, ghost house, frightened mode and movement cadence stay separate.
namespace ghost_personality {
enum class Kind { Blinky, Pinky, Inky, Clyde };
enum Step { Right, Left, Up, Down, NoStep };
struct Tile { int row, col; };

inline Tile ahead(Tile pac, Step facing, int distance) {
  switch (facing) {
    case Right: pac.col += distance; break;
    case Left: pac.col -= distance; break;
    case Up: pac.row -= distance; pac.col -= distance; break; // Arcade overflow quirk
    case Down: pac.row += distance; break;
    default: break;
  }
  return pac;
}

inline int squaredDistance(Tile a, Tile b) {
  const int dy = a.row - b.row, dx = a.col - b.col;
  return dy * dy + dx * dx;
}

inline Tile target(Kind kind, Tile self, Tile pac, Step facing, Tile blinky) {
  switch (kind) {
    case Kind::Blinky: return pac;
    case Kind::Pinky: return ahead(pac, facing, 4);
    case Kind::Inky: {
      const Tile pivot = ahead(pac, facing, 2);
      return {2 * pivot.row - blinky.row, 2 * pivot.col - blinky.col};
    }
    case Kind::Clyde: return squaredDistance(self, pac) >= 64 ? pac : Tile{12, -1};
  }
  return pac;
}

template<class Walkable>
Step choose(Tile self, Tile goal, Step facing, Walkable walkable) {
  const int dr[] = {0, 0, -1, 1};
  const int dc[] = {1, -1, 0, 0};
  const Step order[] = {Up, Left, Down, Right};
  const Step opposite[] = {Left, Right, Down, Up, NoStep};
  Step best = NoStep, backup = NoStep;
  int score = 32767;
  for (const Step step : order) {
    Tile next{self.row + dr[step], maze_tunnel::connectColumn(self.row,self.col,self.col+dc[step])};
    if (!walkable(next.row, next.col)) continue;
    if (step == opposite[facing]) { backup = step; continue; }
    int d = squaredDistance(next, goal);
    // Compare paths through either opening only near the tunnel itself.
    if (next.row == maze_tunnel::Row && goal.col >= 0 && goal.col < maze_tunnel::Size) {
      const int aroundLeft = squaredDistance({next.row,next.col-maze_tunnel::Size},goal);
      const int aroundRight = squaredDistance({next.row,next.col+maze_tunnel::Size},goal);
      if (aroundLeft<d) d=aroundLeft;
      if (aroundRight<d) d=aroundRight;
    }
    if (d < score) { score = d; best = step; }
  }
  return best == NoStep ? backup : best;
}
}
