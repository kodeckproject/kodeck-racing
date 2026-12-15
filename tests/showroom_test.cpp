#include "K3DGame.h"
#include <cassert>
#include <cstdio>
Kodeck kodeck;
uint32_t clockMs=100;
bool failAlloc=false,skipDraw=false;
int zoomCount=0,spriteW=0,spriteH=0;
static void tick(RacingGame& game,int button=-1){
  clockMs+=33;kodeck.pressBits=button<0?0:1<<button;game.tick();kodeck.pressBits=0;
}
static void tap(RacingGame& game,int x,int y){
  kodeck.touch.x=x;kodeck.touch.y=y;kodeck.touch.count=1;
  tick(game);kodeck.touch.count=0;tick(game);
}
static bool printed(const char* label){
  const auto& text=kodeck.screen.printed;
  return std::find(text.begin(),text.end(),label)!=text.end();
}
static void controls(){
  RacingGame game;game.begin();tick(game);tap(game,80,145);assert(printed("GARAGE"));
  auto before=kodeck.nvs;
  tick(game,BUTTON_X);assert(printed("VORTEX GT")&&printed("A: HIDE"));
  auto original=kodeck.screen.buf;
  tick(game);assert(original==kodeck.screen.buf);
  tick(game,BUTTON_L);assert(printed("PHANTOM RS")&&original!=kodeck.screen.buf);
  tick(game,BUTTON_R);assert(original==kodeck.screen.buf);
  tick(game,BUTTON_A);assert(!printed("A: HIDE"));
  tap(game,150,90);assert(original==kodeck.screen.buf);
  tap(game,100,215);assert(original!=kodeck.screen.buf);
  tap(game,210,215);assert(original==kodeck.screen.buf);
  for(int i=0;i<3;i++){tap(game,160,120);assert((original==kodeck.screen.buf)==(i==2));}
  tick(game,BUTTON_B);assert(printed("GARAGE"));
  tap(game,80,55);assert(printed("A: HIDE"));
  tap(game,275,14);assert(printed("GARAGE")&&before==kodeck.nvs);
}
static void poses(){
  using namespace K3D;
  LGFX_Sprite g;
  CarCache cache;
  for(int type=0;type<5;type++)for(int tuned=0;tuned<2;tuned++){
    Style trim{uint16_t(tuned?0xfd85:0),bool(tuned),bool(tuned)};
    for(int angle=0;angle<24;angle++)for(int h=0;h<3;h++){
      K3Studio::View v(type,trim,angle,h);
      DepthTile* t=nullptr;
      rasterMode()=FixedRaster;
      car(g,{0,-v.height,v.dist},v.yaw,0xf980,v.focal,v.cy,true,type,.65f,0,0,false,trim,false,true,8,true,v.cx,&t);
      assert(t&&t->x>=16&&t->x+t->w<=624&&t->y>=72&&t->y+t->h<=388);
      assert(!((t->x|t->y|t->w|t->h)&1));
      int covered=0;
      for(int p=0;p<t->h*t->w;p++)covered+=t->depth[p]!=0;
      assert(covered>30000);
    }
    for(int n=2;n<=4;n++)for(int mode=1;mode<=3;mode++)for(int brake=0;brake<2;brake++){
      rasterMode()=mode;
      PoseKey k{19,type,2,n,mode,0xf980,trim.rim,bool(brake),trim.wing,trim.kit,true,true,true};
      g.fillScreen(0x1082);DepthTile* t=nullptr;
      car(g,{0,-1.73f,7.53f},19.f/512,0xf980,292.f,115,true,type,.55f,0,0,brake,trim,false,true,n,true,160,&t);
      assert(t);auto fresh=g.buf;cache.store(k,*t,0);
      g.fillScreen(0x1082);assert(cache.restore(k,g)&&g.buf==fresh);
      g.fillScreen(0x79ff);assert(cache.restore(k,g));
      auto result=g.buf;g.fillScreen(0x79ff);
      car(g,{0,-1.73f,7.53f},19.f/512,0xf980,292.f,115,true,type,.55f,0,0,brake,trim,false,true,n,true);
      assert(g.buf==result);
      PoseKey other=k;other.paint=0x9ae3;assert(!cache.restore(other,g));
      other=k;other.angle++;assert(!cache.restore(other,g));
      other=k;other.kit=!k.kit;assert(!cache.restore(other,g));
      other=k;other.texture=false;assert(!cache.restore(other,g));
      other=k;other.track=3;assert(!cache.restore(other,g));
    }
  }
  depthTile().release();
}
int main(){
  controls();poses();
  puts("Studio controls and saves, 720 camera fits, 180 cached poses on two backgrounds OK");
}
