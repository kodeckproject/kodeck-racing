#pragma once
#include <cstdint>
#include <cstddef>
#include <cassert>
#include <array>
#include <vector>
namespace lgfx{struct rgb565_t{uint16_t v;};struct swap565_t{uint16_t v;};}
inline uint32_t micros(){static uint32_t t=0;return t+=100;}
inline void delay(uint32_t){}
struct MockScreen{std::array<uint16_t,76800> data{};bool swapped=false;uint16_t* external=nullptr;int width(){return 320;}int height(){return 240;}int getRotation(){return 0;}size_t bufferLength(){return data.size()*2;}void* getBuffer(){return external?external:data.data();}void setBuffer(void* p,int,int){external=static_cast<uint16_t*>(p);}void deleteSprite(){external=nullptr;}void fillRect(int x,int y,int,int,uint16_t c){static_cast<uint16_t*>(getBuffer())[y*320+x]=swapped?__builtin_bswap16(c):c;}};
struct MockLCD{bool open=false,pending=false,swap=false;const uint16_t* inFlight=nullptr;std::vector<uint16_t> displayed;int starts=0,waits=0;
 void startWrite(){assert(!open&&!pending);open=true;}
 template<class T> void submit(const T* p,bool s){assert(open&&!pending);pending=true;swap=s;inFlight=reinterpret_cast<const uint16_t*>(p);++starts;}
 void pushImageDMA(int,int,int,int,const lgfx::rgb565_t* p){submit(p,false);}void pushImageDMA(int,int,int,int,const lgfx::swap565_t* p){submit(p,true);}
 void waitDMA(){assert(open&&pending);displayed.assign(inFlight,inFlight+76800);pending=false;++waits;}
 void endWrite(){assert(open&&!pending);open=false;}
};
struct MockKodeck{MockScreen screen;MockLCD lcd;struct Card{bool active=false;bool busy(){return active;}}card;int shows=0,updates=0;void show(){assert(!lcd.pending&&!lcd.open);++shows;}void update(){++updates;}};
extern MockKodeck kodeck;
