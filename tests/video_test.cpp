#include "K3DGame.h"
#include <cassert>
#include <cstdio>

Kodeck kodeck;
uint32_t clockMs=100;
bool failAlloc=false,skipDraw=false;
int zoomCount=0,spriteW=0,spriteH=0;

static void frame(RacingGame& game,int button=-1){
  clockMs+=33;
  kodeck.pressBits=button<0?0:1<<button;
  game.tick();
  kodeck.pressBits=0;
}
static void touch(RacingGame& game,int x,int y){
  kodeck.touch.x=x;kodeck.touch.y=y;kodeck.touch.count=1;
  frame(game);kodeck.touch.count=0;frame(game);
}
static bool printed(const char* label){
  const auto& text=kodeck.screen.printed;
  return std::find(text.begin(),text.end(),label)!=text.end();
}
static void governor(){
  K3Pace::Governor g;
  for(int cap: {20,30,45,60}){
    g.reset();
    const uint32_t budget=1000000u/cap;
    for(int i=0;i<80;i++)g.sample(budget/5,budget*2,cap);
    assert(!g.level); // LCD wait alone cannot justify cutting scene detail.
    for(int i=0;i<15;i++)g.sample(budget*2,0,cap);
    assert(!g.level);
    g.sample(budget*2,0,cap);
    assert(g.level==1);
    for(int i=0;i<64;i++)g.sample(budget*2,0,cap);
    assert(g.level==3);
    for(int i=0;i<79;i++)g.sample(budget/2,budget/2,cap);
    assert(g.level==3);
    g.sample(budget/2,budget/2,cap);
    assert(g.level==2);
    for(int i=0;i<160;i++)g.sample(budget/2,budget/2,cap);
    assert(!g.level);
  }
  g.sample(0,0,60);g.sample(1,1,0);assert(!g.count);
  K3Diag::Window history;
  assert(!history.p95());
  for(int i=60;i>0;i--)history.add({unsigned(i),100});
  assert(history.p95()==157&&history.worst()==160);
  for(int i=0;i<3;i++)history.add({10,10});
  assert(history.p95()==154&&history.worst()==157);
}
static void staticScreens(){
  RacingGame game;game.begin();frame(game);
  assert(printed("START RACE"));
  auto home=kodeck.screen.buf;
  kodeck.screen.printed.clear();frame(game);
  assert(kodeck.screen.printed.empty()&&kodeck.screen.buf==home);
  touch(game,100,103);
  assert(printed("SELECT TRACK"));
  auto tracks=kodeck.screen.buf;
  kodeck.screen.printed.clear();frame(game);
  assert(kodeck.screen.printed.empty()&&kodeck.screen.buf==tracks);
  kodeck.stick.y=80;frame(game);kodeck.stick.y=0;frame(game);
  assert(kodeck.screen.buf!=tracks);
  frame(game,BUTTON_A);
  assert(printed("START RACE")&&kodeck.screen.buf!=home&&kodeck.nvs.at("rtrack")==1);
  touch(game,110,70);
  assert(K3D::renderStages().skyHit==1000);
  frame(game,BUTTON_Y);touch(game,120,168);
  assert(printed("START RACE"));
}
static void presets(){
  kodeck.nvs.clear();kodeck.nvs["r18raster"]=K3D::FloatRaster;
  kodeck.nvs["rres"]=0;kodeck.nvs["rquality"]=0;kodeck.nvs["rcap"]=20;
  RacingGame game;game.begin();frame(game);
  touch(game,100,182);frame(game,BUTTON_R);
  assert(printed("RACE SETUP"));
  touch(game,245,40);assert(game.fpsCap()==60);
  touch(game,240,217); // Race music stays independent of both quality presets.
  frame(game,BUTTON_B);frame(game,BUTTON_B);frame(game);
  assert(kodeck.nvs.at("rquality")==2&&kodeck.nvs.at("rres")==2);
  assert(kodeck.nvs.at("r17smooth")==1&&kodeck.nvs.at("r17cartex")==0);
  assert(kodeck.nvs.at("r17roadtex")==1&&kodeck.nvs.at("r32video")==37);
  assert(kodeck.nvs.at("r18raster")!=K3D::FloatRaster);
  RacingGame loaded;loaded.begin();frame(loaded);
  assert(loaded.fpsCap()==60&&printed("START RACE"));
  touch(loaded,100,70);frame(loaded,BUTTON_Y);
  touch(loaded,120,128);touch(loaded,131,12);touch(loaded,126,42);
  assert(printed("RACE SETUP"));
  frame(loaded,BUTTON_A);frame(loaded,BUTTON_B);frame(loaded,BUTTON_B);
  assert(kodeck.nvs.at("r32video")==239&&kodeck.nvs.at("r17cartex")==1);
  assert(kodeck.nvs.at("r17smooth")==1&&kodeck.nvs.at("r17roadtex")==1);
  frame(loaded);assert(printed("PAUSED"));frame(loaded,BUTTON_B);frame(loaded);
  assert(K3D::renderStages().raw==1000);
  frame(loaded,BUTTON_Y);touch(loaded,120,128);frame(loaded,BUTTON_R);
  for(int i=0;i<8;i++)touch(loaded,235,70+i*21);
  frame(loaded,BUTTON_B);frame(loaded,BUTTON_B);
  assert(kodeck.nvs.at("r32video")==16);
}
static void minimap(){
  K3Map::Lap map;
  LGFX_Sprite g;
  K3Race::Rival car{};car.z=K3Race::PlayerZ+1200;
  for(int tr=0;tr<5;tr++){
    map.setTrack(tr);
    auto start=map.locate(0).p;
    for(float z:{-1.f,0.f,2400.f,4800.f,7200.f,7201.f}){
      auto p=map.locate(z).p;assert(p.x==start.x&&p.y==start.y);
    }
    for(int m=0;m<7200;m++){
      auto p=map.locate(float(m)).p;
      assert(p.x>=8&&p.x<=78&&p.y>=140&&p.y<=208);
    }
    for(bool duel:{false,true}){
      g.fillScreen(0);map.draw(g,tr,600,&car,1,duel);
      auto player=map.locate(600).p,other=map.locate(1200).p;
      assert(g.buf[player.y*320+player.x+2]==K3UI::sun);
      assert(g.buf[other.y*320+other.x]==(duel?0x2dff:K3UI::coral));
      for(int y=0;y<240;y++)for(int x=0;x<320;x++)
        if(x>84||y<135||y>=216)assert(g.buf[y*320+x]==0);
    }
  }
  puts("Minimap: 5 routes, lap boundaries, 36000 positions, AI and duel markers, HUD clearance OK");
}
int main(){
  minimap();
  governor();staticScreens();presets();
  puts("Adaptive thresholds and recovery, P95, menu and sky caches, FAST/MAX and pause settings OK");
}
