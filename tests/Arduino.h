#include <atomic>
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
using std::min;using std::max;
extern uint32_t clockMs;
inline uint32_t millis(){return clockMs;}
inline uint32_t micros(){static std::atomic<uint32_t> t{0};return t.fetch_add(100)+100;}
inline void delay(int d){clockMs+=d;}
inline long random(long a,long b){return a+rand()%(b-a);}
inline bool psramFound(){return true;}
