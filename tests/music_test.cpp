#include "K3DMusic.h"
#include <cassert>
#include <cstdio>

struct Sound {
  int bass=0, calls=0, stops=0, hz=0, gate=0;
  void beep(float pitch,int duration,float gain){
    assert(pitch>0 && duration>0 && gain>0 && gain<=1);
    if(pitch<220){
      assert(pitch>=131 && (duration==250 || duration==290) && gain<.1f);
      ++bass;
      return;
    }
    ++calls; hz=int(pitch); gate=duration;
  }
  void stop(){++stops;}
};

int main(){
  using namespace K3Music;
  Sequencer seq;
  Sound sound;
  seq.tick(sound,100,true,0);
  assert(sound.hz==262 && sound.gate==95 && sound.bass==1);
  seq.tick(sound,150,true,0);
  seq.tick(sound,230,true,300);
  assert(sound.calls==1 && !seq.engineAllowed(250,300));
  seq.tick(sound,310,true,300);
  assert(sound.calls==2 && sound.hz==392);
  seq.tick(sound,320,false,0);
  seq.tick(sound,330,false,0);
  assert(sound.stops==1);
  assert(trackTheme(-1)==Coast && trackTheme(5)==Coast);
  for(int n=0;n<5;++n)assert(trackTheme(n)==Coast+n);
  uint32_t now=500;
  for(int i=Menu;i<=Victory;++i){
    const Theme theme=Theme(i);
    const Score& song=score(theme);
    for(int earlier=0;earlier<i;++earlier)
      assert(score(Theme(earlier)).hz[0]!=song.hz[0]);
    for(int step=0;step<=32;++step){
      int before=sound.calls;
      int low=sound.bass;
      bool race=theme!=Menu && theme!=Victory;
      seq.tick(sound,now,true,0,theme,race);
      if(theme==Victory && step==32){
        assert(sound.calls==before && sound.bass==low && seq.finished);
        break;
      }
      assert(sound.bass==low+(!race && step%4==0));
      int hz=song.hz[step%32];
      assert(sound.calls==before+(hz!=0));
      if(hz){
        assert(sound.hz==hz && sound.gate==song.step-30);
        assert(seq.engineAllowed(now+sound.gate-1,0));
        assert(seq.engineAllowed(now+sound.gate,0));
      }else assert(seq.engineAllowed(now,0));
      if(step!=32)now+=song.step;
    }
    ++now; // switch themes mid-note
  }
  seq.tick(sound,now+50000,true,0,Victory);
  assert(seq.finished);
  seq.tick(sound,now+50001,true,0,Menu);
  assert(!seq.finished && sound.hz==262);
  now+=50002;
  seq.tick(sound,now,false,now+100);
  assert(sound.stops==1); // FX preserved
  seq.tick(sound,now+150,true,0,Coast,true);
  seq.tick(sound,now+151,false,0);
  assert(sound.stops==1); // engine preserved
  now=0xfffffff0u;
  seq.tick(sound,now,true,0);
  assert(sound.hz==262 && seq.engineAllowed(now,0));
  int before=sound.calls;
  seq.tick(sound,now+50,true,0);
  seq.tick(sound,now+130,true,now+140);
  assert(sound.calls==before);
  seq.tick(sound,now+140,true,now+140);
  assert(sound.calls==before+1 && sound.hz==392);
  seq.tick(sound,now+125*34,true,0);
  assert(sound.calls==before+2 && sound.hz==523);
  puts("Seven themes, timing, rollover, FX and bass, one-shot victory and concurrent engine OK");
}
