#pragma once
#include <Kodeck.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#ifdef ARDUINO_ARCH_ESP32
#include <esp_heap_caps.h>
#endif
// COPY uses a staging buffer; FLIP alternates two externally owned sprites.
// The current draw buffer is never the pending DMA source.
namespace K3Present {
struct Stats {uint32_t wait=0,copy=0,submit=0;bool async=false,flip=false;};
class Presenter {
  Stats stats_{};
#ifdef ARDUINO_ARCH_ESP32
  static constexpr size_t Bytes=320u*240u*2u;
  uint16_t* staging=nullptr;
  uint16_t* flip[2]={nullptr,nullptr};bool flipAttempted=false;
  bool pending=false,attempted=false,swapped=false;
  uint32_t lastStart=0;bool paced=false;
  bool probeLayout(){
    auto& s=kodeck.screen;
    if(s.width()!=320||s.height()!=240||s.getRotation()!=0||s.bufferLength()!=Bytes||!s.getBuffer())return false;
    auto* p=static_cast<uint16_t*>(s.getBuffer());
    // Preserve the rendered pixels when determining native sprite byte order.
    const uint16_t a=p[0],b=p[1],c=p[320];
    s.fillRect(0,0,1,1,uint16_t(0x12a7));s.fillRect(1,0,1,1,uint16_t(0x39c2));s.fillRect(0,1,1,1,uint16_t(0xe4b5));
    bool native=p[0]==0x12a7&&p[1]==0x39c2&&p[320]==0xe4b5;
    swapped=p[0]==0xa712&&p[1]==0xc239&&p[320]==0xb5e4;
    p[0]=a;p[1]=b;p[320]=c;if(!native&&!swapped)return false;
    return true;
  }
  bool prepare(){
    if(staging)return true;
    if(attempted)return false;
    attempted=true;
    if(!probeLayout())return false;
    // 64-byte aligned memory; use internal DMA RAM only with a generous reserve;
    // otherwise preserve SRAM for Z-buffer, audio, Wi-Fi and RTOS. LovyanGFX handles DMA/bounce buffering as needed.
    const uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT;
    if(heap_caps_get_free_size(caps)>=Bytes+96u*1024u&&heap_caps_get_largest_free_block(caps)>=Bytes+64)
      staging=static_cast<uint16_t*>(heap_caps_aligned_alloc(64,Bytes,caps));
    if(!staging)staging=static_cast<uint16_t*>(heap_caps_aligned_alloc(64,Bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    return staging!=nullptr;
  }
  // External sprite buffer attachment does not allocate or own the pixels.
  // Allocate both before releasing the library's original buffer, retain both
  // until shutdown, and never attach a buffer still in flight.
  uint16_t* flipSource(){
    auto& s=kodeck.screen;
    if(!s.getBuffer()||s.width()!=320||s.height()!=240||s.getRotation()!=0||s.bufferLength()!=Bytes)return nullptr;
    auto* current=static_cast<uint16_t*>(s.getBuffer());
    if(flip[0]&&flip[1]&&(current==flip[0]||current==flip[1])){
      auto* next=current==flip[0]?flip[1]:flip[0];
      s.setBuffer(next,320,240);return current;
    }
    if(flipAttempted)return nullptr;
    flipAttempted=true;if(!probeLayout())return nullptr;
    for(int i=0;i<2;i++)flip[i]=static_cast<uint16_t*>(heap_caps_aligned_alloc(64,Bytes+64,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!flip[0]||!flip[1]){for(auto& p:flip){heap_caps_free(p);p=nullptr;}return nullptr;}
    uint32_t t=micros();memcpy(flip[0],current,Bytes);memcpy(flip[1],current,Bytes);stats_.copy=micros()-t;
    s.setBuffer(flip[1],320,240);return flip[0];
  }
  void submit(const uint16_t* source,int cap){
    // Pace launch times, not completion times. Never mutate the source
    // until waitDMA at the next submission. Rendering may overlap DMA.
    uint32_t interval=1000000u/uint32_t(cap>0?cap:60);
    if(paced){uint32_t elapsed=micros()-lastStart;if(elapsed<interval){uint32_t rest=interval-elapsed;if(rest>=1000)delay(rest/1000);while(uint32_t(micros()-lastStart)<interval){} }}
    lastStart=micros();paced=true;uint32_t t=lastStart;
    kodeck.lcd.startWrite();
    if(swapped)kodeck.lcd.pushImageDMA(0,0,320,240,reinterpret_cast<const lgfx::swap565_t*>(source));
    else kodeck.lcd.pushImageDMA(0,0,320,240,reinterpret_cast<const lgfx::rgb565_t*>(source));
    pending=true;stats_.submit=micros()-t;stats_.async=true;
    kodeck.update();
  }
  void drain(){if(pending){kodeck.lcd.waitDMA();kodeck.lcd.endWrite();pending=false;}}
#endif
public:
  Presenter()=default;
  Presenter(const Presenter&)=delete;Presenter& operator=(const Presenter&)=delete;
  ~Presenter(){
#ifdef ARDUINO_ARCH_ESP32
    drain();heap_caps_free(staging);
    if(flip[0]||flip[1]){auto* p=kodeck.screen.getBuffer();if(p==flip[0]||p==flip[1])kodeck.screen.deleteSprite();for(auto* f:flip)heap_caps_free(f); }
#endif
  }
  const Stats& stats()const{return stats_;}
  void show(int mode,int cap){
    stats_={};
#ifdef ARDUINO_ARCH_ESP32
    // No SD access is performed by the racing loop. If the library owns the
    // shared bus, fall back to its normal synchronized show path.
    uint32_t t=micros();drain();stats_.wait=micros()-t;
    if(mode==2&&!kodeck.card.busy()){
      if(auto* source=flipSource()){submit(source,cap);stats_.flip=true;return;}
    }
    if(mode&&!kodeck.card.busy()&&prepare()){
      auto& s=kodeck.screen;
      if(s.getBuffer()&&s.width()==320&&s.height()==240&&s.getRotation()==0&&s.bufferLength()==Bytes){
        t=micros();memcpy(staging,s.getBuffer(),Bytes);stats_.copy=micros()-t;
        submit(staging,cap);return;
      }
    }
    paced=false;
#else
    (void)mode;(void)cap;
#endif
    kodeck.show();
  }
};
}
