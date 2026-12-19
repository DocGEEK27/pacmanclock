#pragma once

#include <Arduino.h>
#include <Game.h>
#include <Locator.h>
#include "GhostPersonality.h"

class Ghost: public Sprite {
 public:
  Ghost(int x, int y, uint16_t color, unsigned long releaseDelay,
        ghost_personality::Kind personality);
  void update(int pacmanX, int pacmanY, Direction pacmanDirection,
              int blinkyX, int blinkyY, bool frightened,
              const byte map[12][12]);
  void reset();
  void eaten();
  bool isReturning() const { return _returning; }
  bool isEdible(bool frightened) const { return isReleased() && frightened; }
  bool touches(int x, int y) const;
  const char* name() override;
  int getX() const { return _x; }
  int getY() const { return _y; }
  bool isReleased() const { return _released && !_returning; }

 private:
  int _homeX;
  int _homeY;
  int _lastX;
  int _lastY;
  uint16_t _color;
  ghost_personality::Kind _personality;
  unsigned long _releaseDelay;
  unsigned long _bornAt;
  byte _frame = 0;
  int _exitX;
  bool _released = false;
  bool _returning = false;
  bool _insideReturnDoor = false;
  bool _revived = false;
  Direction _direction = Direction::LEFT;

  void draw(bool frightened);
  void moveOnePixel();
  void returnStep(const byte map[12][12]);
  void distanceField(const byte map[12][12], int row, int col, int distance[12][12]) const;
  bool isWalkable(const byte map[12][12], int row, int col) const;
};
