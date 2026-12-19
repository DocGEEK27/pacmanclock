#include "ghost.h"
#include "MazeTunnel.h"

Ghost::Ghost(int x, int y, uint16_t color, unsigned long releaseDelay,
             ghost_personality::Kind personality)
    : _homeX(x), _homeY(y), _lastX(x), _lastY(y), _color(color), _personality(personality),
      _releaseDelay(releaseDelay), _bornAt(millis()) {
  _x = x;
  _y = y;
  _exitX = x < 32 ? 27 : 32;
}

void Ghost::reset() {
  maze_tunnel::clearSprite(Locator::getDisplay(),_x,_y);
  _x = _homeX;
  _y = _homeY;
  _lastX = _x;
  _lastY = _y;
  _bornAt = millis();
  _released = false;
  _returning = false;
  _insideReturnDoor = false;
  _revived = false;
}

void Ghost::draw(bool frightened) {
  const uint16_t body = frightened ? 0x001F : _color;
  const uint16_t eye = 0xFFFF;
  auto* d=Locator::getDisplay();
  const auto drawAt=[&](int x){
    if (_returning) {
      const int pupil = _direction == Direction::LEFT ? 0 : _direction == Direction::RIGHT ? 1 : 0;
      const int eyeY = _y + (_direction == Direction::DOWN ? 2 : 1);
      for (int i=0;i<2;++i) {
        const int base = x+i*3;
        d->fillRect(base,eyeY,2,2,eye);
        d->drawPixel(base+pupil,eyeY+(_direction==Direction::UP?0:1),0x041F);
      }
      return;
    }
    d->fillRect(x + 1, _y, 3, 1, body);
    d->fillRect(x, _y + 1, 5, 3, body);
    d->drawPixel(x, _y + 4, body);
    d->drawPixel(x + 2 + (_frame & 1), _y + 4, body);
    d->drawPixel(x + 4, _y + 4, body);
    d->drawPixel(x + 1, _y + 1, eye);
    d->drawPixel(x + 3, _y + 1, eye);
  };
  drawAt(_x);
  if(maze_tunnel::crossesScreenEdge(_x,_y)) drawAt(_x-maze_tunnel::Panel);
}

bool Ghost::isWalkable(const byte map[12][12], int row, int col) const {
  if (row < 0 || row >= 12 || col < 0 || col >= 12) return false;
  // WALL=2 and CLOCK=5.  Everything else is a real corridor.
  return map[row][col] != 2 && map[row][col] != 5;
}

void Ghost::update(int pacmanX, int pacmanY, Direction pacmanDirection,
                   int blinkyX, int blinkyY, bool frightened,
                   const byte map[12][12]) {
  maze_tunnel::clearSprite(Locator::getDisplay(),_x,_y);

  if (_returning) {
    for (int i=0;i<2 && _returning;++i) returnStep(map);
    draw(false);
    ++_frame;
    return;
  }
  if (_released) _revived = false;
  const bool afraid = frightened && (!_revived || _released);

  // Each ghost first reaches one of the two central door lanes, then leaves
  // vertically.  This prevents four unrelated holes through the clock wall.
  if (!_released && millis() - _bornAt < (_revived ? 675UL : _releaseDelay)) {
    _y = _homeY + ((millis() / 300 + _releaseDelay / 800) & 1);
  } else if (!_released) {
    if (_x < _exitX) _x++;
    else if (_x > _exitX) _x--;
    else if (_y > 27) _y--;
    else {
      _released = true;
      _direction = _exitX < 32 ? Direction::LEFT : Direction::RIGHT;
    }
  } else {
    // The arcade tunnel gives Pac-Man an edge: ghosts slow at the mouths.
    if ((afraid || maze_tunnel::atMouth(_x,_y)) && (_frame & 1)) {
      draw(afraid);
      ++_frame;
      return;
    }
    const bool aligned = maze_tunnel::centeredX(_x) && ((_x - 2) % 5 == 0) && ((_y - 2) % 5 == 0);
    if (aligned) {
      const int row = (_y - 2) / 5;
      const int col = (_x - 2) / 5;
      const int targetRow = (pacmanY - 2) / 5;
      const int targetCol = maze_tunnel::centeredX(pacmanX) ? (pacmanX-2)/5 : maze_tunnel::cellColumn(pacmanX);
      if (!afraid) {
        using namespace ghost_personality;
        static_assert(static_cast<int>(Direction::RIGHT) == static_cast<int>(Right) &&
                      static_cast<int>(Direction::LEFT) == static_cast<int>(Left) &&
                      static_cast<int>(Direction::UP) == static_cast<int>(Up) &&
                      static_cast<int>(Direction::DOWN) == static_cast<int>(Down),
                      "Ghost grid direction order must match the game engine");
        const Tile self{row, col};
        const Tile goal = target(_personality, self, {targetRow, targetCol},
                                 static_cast<Step>(pacmanDirection),
                                 {(blinkyY - 2) / 5, maze_tunnel::centeredX(blinkyX) ? (blinkyX-2)/5 : maze_tunnel::cellColumn(blinkyX)});
        const Step next = choose(self, goal, static_cast<Step>(_direction),
                                 [&](int r, int c) { return isWalkable(map, r, c); });
        if (next == NoStep) { draw(false); return; }
        _direction = static_cast<Direction>(next);
      } else {
        const int dr[4] = {0, 0, -1, 1};
        const int dc[4] = {1, -1, 0, 0};
        int distance[12][12];
        distanceField(map,targetRow,targetCol,distance);
        int bestScore = -32767;
        bool found = false;
        for (int i=0;i<4;i++) {
          int nr=row+dr[i], nc=maze_tunnel::connectColumn(row,col,col+dc[i]);
          if(!isWalkable(map,nr,nc) || distance[nr][nc]<0) continue;
          int score=distance[nr][nc];
          if(score>bestScore) {
            bestScore=score; _direction=static_cast<Direction>(i); found=true;
          }
        }
        if(!found) { draw(afraid); return; }
      }
    }

    moveOnePixel();
  }

  draw(afraid);
  _frame++;
}

void Ghost::moveOnePixel() {
  if (_direction == Direction::RIGHT) _x=maze_tunnel::advanceX(_x,_y,1);
  else if (_direction == Direction::LEFT) _x=maze_tunnel::advanceX(_x,_y,-1);
  else if (_direction == Direction::UP) --_y;
  else if (_direction == Direction::DOWN) ++_y;
}

void Ghost::eaten() {
  if (!isReleased()) return;
  _returning = true;
  _insideReturnDoor = false;
  maze_tunnel::clearSprite(Locator::getDisplay(),_x,_y);
  draw(false);
}

void Ghost::distanceField(const byte map[12][12],int row,int col,int distance[12][12]) const {
  for(int r=0;r<12;++r) for(int c=0;c<12;++c) distance[r][c]=-1;
  if (!isWalkable(map,row,col)) return;
  const int dr[]={0,0,-1,1}, dc[]={1,-1,0,0};
  uint8_t queue[144];
  unsigned head=0,tail=0;
  queue[tail++]=row*12+col;
  distance[row][col]=0;
  while(head<tail){
    const int at=queue[head++], r=at/12, c=at%12;
    for(int dir=0;dir<4;++dir){
      const int nr=r+dr[dir], nc=maze_tunnel::connectColumn(r,c,c+dc[dir]);
      if(!isWalkable(map,nr,nc)||distance[nr][nc]>=0)continue;
      distance[nr][nc]=distance[r][c]+1;
      queue[tail++]=nr*12+nc;
    }
  }
}

void Ghost::returnStep(const byte map[12][12]) {
  if (_x==_exitX && _y==maze_tunnel::Y) _insideReturnDoor=true;
  if (_insideReturnDoor) {
    if (_y<_homeY) { _direction=Direction::DOWN; ++_y; }
    else if (_x!=_homeX) {
      _direction=_x<_homeX ? Direction::RIGHT : Direction::LEFT;
      moveOnePixel();
    }
    if (_x==_homeX && _y==_homeY) { reset(); _revived=true; }
    return;
  }

  if (maze_tunnel::centeredX(_x) && (_x-2)%5==0 && (_y-2)%5==0) {
    const int row=(_y-2)/5,col=(_x-2)/5;
    int distance[12][12];
    distanceField(map,maze_tunnel::Row,(_exitX-2)/5,distance);
    if (!isWalkable(map,row,col)||distance[row][col]<=0) return;
    const int dr[]={0,0,-1,1},dc[]={1,-1,0,0};
    for (int i=0;i<4;++i) {
      const int nr=row+dr[i],nc=maze_tunnel::connectColumn(row,col,col+dc[i]);
      if (!isWalkable(map,nr,nc)||distance[nr][nc]!=distance[row][col]-1) continue;
      _direction=static_cast<Direction>(i);
      moveOnePixel();
      return;
    }
    return;
  }
  moveOnePixel();
}

bool Ghost::touches(int x, int y) const {
  return maze_tunnel::collisionDistance(_x,_y,x,y) <= 3 && abs((_y + 2) - (y + 2)) <= 3;
}

const char* Ghost::name() {
  return "GHOST";
}
