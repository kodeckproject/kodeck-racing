#pragma once
#include <stdint.h>
namespace K3Pace {
// Visual tiers only, never touch resolution, physics or persisted preferences.
// Presentation includes the frame limiter, so use CPU load plus actual deadline
// misses. A slow LCD on an otherwise idle CPU cannot be fixed by reducing detail.
struct Governor {
  uint8_t level=0,count=0,late=0,spare=0,cool=0;
  void reset(){*this=Governor{};}
  void sample(uint32_t cpu,uint32_t present,int cap){
    if(cap<=0||cpu==0)return;
    const uint32_t budget=1000000u/uint32_t(cap);
    if(cpu>budget*9/10&&cpu+present>budget+budget/16)late++;
    if(cpu<budget*7/10&&cpu+present<=budget+budget/16)spare++;
    if(++count<16)return;
    if(late>=10){
      if(level<3)++level;
      cool=0;
    }else if(spare>=14&&level>0){
      if(++cool>=5){--level;cool=0;}
    }else cool=0;
    count=late=spare=0;
  }
};
}

