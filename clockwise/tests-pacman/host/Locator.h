#pragma once
#include <cstdint>
struct TestDisplay {
  void fillRect(int, int, int, int, uint16_t) {}
  void drawPixel(int, int, uint16_t) {}
};
class Locator {
public:
  static TestDisplay* getDisplay() { static TestDisplay d; return &d; }
};
class Sprite {
public:
  virtual const char* name() = 0;
protected:
  int _x = 0, _y = 0;
};
