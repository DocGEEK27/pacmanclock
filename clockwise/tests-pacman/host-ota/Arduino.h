#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
extern uint32_t nowMs;
inline uint32_t millis(){return nowMs;}
inline void delay(unsigned d){nowMs+=d;}
