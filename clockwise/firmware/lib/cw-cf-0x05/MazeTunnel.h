#pragma once

// The two exits form one tunnel under the clock, at the edges of the panel.
namespace maze_tunnel {
constexpr int Size=12, Row=5, Panel=64, SpriteSize=5;
constexpr int Y=2+5*Row, FirstX=2, LastX=2+5*(Size-1);
inline int connectColumn(int row,int col,int nextCol) {
  if(row==Row && col==0 && nextCol==-1) return Size-1;
  if(row==Row && col==Size-1 && nextCol==Size) return 0;
  return nextCol;
}
inline int advanceX(int x,int y,int dx) {
  const int next=x+dx;
  return y==Y ? (next+Panel)%Panel : next;
}
inline bool centeredX(int x) { return x>=FirstX && x<=LastX; }
inline bool atMouth(int x,int y) { return y==Y && (x<=FirstX || x>=LastX); }
inline int cellColumn(int x) { return x/5 >= Size ? Size-1 : x/5; }
inline bool crossesScreenEdge(int x,int y) { return y==Y && x+SpriteSize>Panel; }
inline int collisionDistance(int x,int y,int otherX,int otherY) {
  const int distance=x>otherX ? x-otherX : otherX-x;
  return y==Y && otherY==Y && distance>Panel/2 ? Panel-distance : distance;
}
template<class Display>
void clearSprite(Display* d,int x,int y) {
  d->fillRect(x,y,SpriteSize,SpriteSize,0);
  if(crossesScreenEdge(x,y)) d->fillRect(x-Panel,y,SpriteSize,SpriteSize,0);
}
template<class Display>
void paintSprite(Display* d,int x,int y,const unsigned short* data) {
  d->drawRGBBitmap(x,y,data,SpriteSize,SpriteSize);
  if(crossesScreenEdge(x,y)) d->drawRGBBitmap(x-Panel,y,data,SpriteSize,SpriteSize);
}
}
