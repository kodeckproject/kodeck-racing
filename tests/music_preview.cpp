// Host-only WAV export. Sample the sequencer every ms. Match Kodeck square
// waveform and linear decay at a fixed listening level without an engine.
#include "K3DMusic.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <algorithm>
static const unsigned rate=24000;
struct Audio {
  std::vector<float> samples;
  unsigned now;
  explicit Audio(unsigned ms):samples((ms+250)*24,0.f),now(0){}
  void stop(){}
  void beep(float hz,int duration,float gain){
    unsigned phase=0,inc=unsigned(hz*(4294967296.0/rate));
    for(unsigned i=0,n=duration*24;i<n&&now*24+i<samples.size();i++){
      phase+=inc;
      samples[now*24+i]+=(phase&0x80000000u?-gain:gain)*(1.f-float(i)/n);
    }
  }
  void write(const char* path){
    FILE* f=fopen(path,"wb");assert(f);
    auto word=[&](unsigned v,int bytes=4){for(int i=0;i<bytes;i++)fputc((v>>(i*8))&255,f);};
    unsigned bytes=samples.size()*2;
    fputs("RIFF",f);word(bytes+36);fputs("WAVEfmt ",f);word(16);
    word(1,2);word(1,2);word(rate);word(rate*2);word(2,2);word(16,2);fputs("data",f);word(bytes);
    for(float sample:samples)word(int(std::max(-1.f,std::min(1.f,sample))*32767),2);
    fclose(f);
  }
};
int main(){
  using namespace K3Music;
  for(int id=Menu;id<=Victory;id++){
    auto theme=Theme(id);unsigned ms=score(theme).step*32;
    Sequencer music;Audio s(ms);
    for(;s.now<ms;s.now++)music.tick(s,s.now,true,0,theme);
    const char* names[]={"Menu","Coastline","DesertRun","NightCity","AlpinePass","RedwoodRun","Victory"};
    char path[40];snprintf(path,sizeof(path),"%d-%s.wav",id,names[id]);s.write(path);
  }
}
