#pragma once
#include <stdint.h>

namespace K3Music {
enum Theme : uint8_t { Menu, Coast, Desert, Night, Alpine, Redwood, Victory };
inline Theme trackTheme(int track) {
  return track>=0 && track<5 ? Theme(Coast+track) : Coast;
}

// Original eighth-note scores. Zero marks a rest.
struct Score { uint16_t step; uint16_t hz[32]; };
inline const Score& score(Theme theme) {
  static const Score songs[]={
    {125,{262,392,523,392,294,440,587,440,330,494,659,494,349,523,440,294,
          262,330,392,523,294,349,440,587,330,392,494,659,349,440,392,294}},
    {180,{392,494,587,0,740,659,587,494,440,0,587,740,659,0,494,440,
          392,494,587,784,740,0,587,494,523,659,587,440,494,0,440,0}},
    {192,{330,349,415,0,494,415,349,330,523,0,494,415,349,0,294,0,
          330,349,415,494,659,0,523,494,415,349,330,0,294,349,330,0}},
    {160,{277,0,554,494,415,0,330,370,277,415,0,554,659,494,415,0,
          330,0,659,554,494,0,415,370,330,415,494,0,554,0,415,311}},
    {210,{587,740,880,0,740,587,494,0,392,494,587,784,740,0,659,0,
          587,740,880,988,880,0,740,587,659,494,440,0,494,554,587,0}},
    {174,{440,523,0,659,587,523,440,392,349,0,440,523,659,0,587,523,
          440,523,0,659,784,659,587,0,523,392,440,0,330,392,415,0}},
    {145,{523,659,784,1047,0,784,880,988,1047,0,988,880,784,0,659,0,
          698,880,1047,0,880,784,659,523,587,740,784,988,1047,0,0,0}}
  };
  return songs[theme<=Victory ? theme : Menu];
}

struct Sequencer {
  uint32_t next=0;
  unsigned index=0;
  bool playing=false, finished=false, mixed=false;
  Theme current=Menu;
  void reset(){playing=finished=mixed=false;index=0;}
  static bool fxActive(uint32_t now,uint32_t until){
    return until!=0 && int32_t(now-until)<0;
  }
  bool engineAllowed(uint32_t now,uint32_t fxUntil) const {
    return !fxActive(now,fxUntil);
  }
  template<class Sound> void tick(Sound& sound,uint32_t now,bool enabled,
                                  uint32_t fxUntil,Theme theme=Menu,bool mixEngine=false){
    const bool fx=fxActive(now,fxUntil);
    if(!enabled){
      // KodeckSound::stop clears all four voices, including engine and FX.
      if(playing && !mixed && !fx && !finished)sound.stop();
      reset();
      return;
    }
    if(fx)return;
    if(!playing || theme!=current){
      current=theme; playing=true; finished=false; index=0; next=now;
    }
    mixed=mixEngine;
    if(finished || int32_t(now-next)<0)return;
    const Score& song=score(theme);
    // Keep tempo across late frames without playing a backlog of notes.
    const uint32_t skipped=(now-next)/song.step;
    if(theme==Victory && index+skipped>=32){finished=true;return;}
    const unsigned step=(index+skipped)%32;
    index=(step+1)%32;
    if(theme==Victory && step==31)finished=true;
    next+=(skipped+1)*song.step;
    // The I2S task mixes a bass pulse every two beats under the lead.
    if((theme==Menu || theme==Victory) && step%4==0){
      static const uint8_t bass[2][8]={
        {131,147,165,175,131,147,165,196},
        {131,196,131,165,175,131,196,131}
      };
      sound.beep(bass[theme==Victory][step/4],song.step*2,.085f);
    }
    const uint16_t hz=song.hz[step];
    if(hz)sound.beep(hz,song.step-30,mixEngine ? .15f : .16f);
  }
};
}
