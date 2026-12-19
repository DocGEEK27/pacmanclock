#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <climits>
#include <cmath>
#include <algorithm>
using byte=uint8_t;
using boolean=bool;
#define PROGMEM
extern unsigned long virtual_ms;
inline unsigned long millis(){ return virtual_ms; }
extern uint32_t rng;
inline void randomSeed(unsigned long s){ if(s) rng=static_cast<uint32_t>(s); }
inline long random(long limit){
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return limit>0? rng % static_cast<unsigned long>(limit):0;
}
struct SerialType{template<class T> void print(T){} template<class T> void println(T){}};
extern SerialType Serial;
