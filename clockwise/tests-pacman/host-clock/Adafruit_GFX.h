#pragma once
#include "Arduino.h"
#include <gfxfont.h>
struct Adafruit_GFX {
 uint16_t pixels[4096]={};
 int cx=0,cy=0;
 uint16_t ink=0xffff;
 const GFXfont *font=nullptr;
 void drawPixel(int x,int y,uint16_t c){if(x>=0&&x<64&&y>=0&&y<64)pixels[y*64+x]=c;}
 void fillRect(int x,int y,int w,int h,uint16_t c){for(int j=0;j<h;++j)for(int i=0;i<w;++i)drawPixel(x+i,y+j,c);}
 void drawFastHLine(int x,int y,int w,uint16_t c){fillRect(x,y,w,1,c);}
 void drawRect(int x,int y,int w,int h,uint16_t c){
   fillRect(x,y,w,1,c);fillRect(x,y+h-1,w,1,c);fillRect(x,y,1,h,c);fillRect(x+w-1,y,1,h,c);
 }
 void drawRGBBitmap(int x,int y,const uint16_t *p,int w,int h){
   for(int j=0;j<h;++j) for(int i=0;i<w;++i)drawPixel(x+i,y+j,p[j*w+i]);
 }
 void setFont(const GFXfont *f){font=f;}
 void setTextColor(uint16_t c){ink=c;}
 void setCursor(int x,int y){cx=x;cy=y;}
 void print(const char* s){
   for (; *s; ++s) {
     unsigned ch=static_cast<unsigned char>(*s);
     if(!font||ch<font->first||ch>font->last) continue;
     const GFXglyph &g=font->glyph[ch-font->first];
     for(int y=0;y<g.height;++y)for(int x=0;x<g.width;++x){
       unsigned bit=y*g.width+x;
       if(font->bitmap[g.bitmapOffset+bit/8]&(0x80>>(bit%8)))drawPixel(cx+g.xOffset+x,cy+g.yOffset+y,ink);
     }
     cx+=g.xAdvance;
   }
 }
};
