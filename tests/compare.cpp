// Compile this same source against each release with -DK3D_TEST_RAW and -O3.
// Time the whole game tick, including RGB565 drawing, excluding physical display I/O.
#include "K3DGame.h"
#include <chrono>
#include <cstdio>
Kodeck kodeck;
uint32_t clockMs=100;
bool failAlloc=false,skipDraw=false;
int zoomCount=0,spriteW=0,spriteH=0;
static void tick(RacingGame& g){clockMs+=33;g.tick();}
int main(int argc,char** argv){
  int mode=argc>1?atoi(argv[1]):3;
  bool fast=argc>2&&atoi(argv[2])!=0;
  bool steering=argc>3&&atoi(argv[3])!=0;
  using namespace std::chrono;
  for(int track=0;track<5;track++){
    clockMs=100;
    kodeck.nvs={{"rquality",2},{"rres",2},{"rtrack",track},{"r18raster",mode},
                {"r17smooth",1},{"r17cartex",1},{"r17roadtex",1},
                {"rowned",31},{"rcar",track}};
    RacingGame g;g.begin();tick(g);
    if(fast){
      auto tap=[&](int x,int y){
        kodeck.touch.x=x;kodeck.touch.y=y;kodeck.touch.count=1;tick(g);
        kodeck.touch.count=0;tick(g);
      };
      tap(150,185);tap(130,15);tap(120,45);tap(218,44);tap(280,14);tap(280,14);
      if(kodeck.nvs["rcap"]!=60||kodeck.nvs["rres"]!=2)return 2;
    }
    kodeck.touch.x=150;kodeck.touch.y=72;kodeck.touch.count=1;tick(g);
    kodeck.touch.count=0;
    for(int f=0;f<95;f++)tick(g);
    kodeck.heldBits=1<<BUTTON_A;
    for(int f=0;f<30;f++)tick(g);
    auto a=steady_clock::now();
    for(int f=0;f<240;f++){
      if(steering){
        int u=f%80;
        kodeck.stick.x=3*(u<=40?u-20:60-u);
        kodeck.heldBits=(1<<BUTTON_A)|((f%100<25)?1<<BUTTON_L:0);
      }
      tick(g);
    }
    kodeck.stick.x=0;
    double us=duration<double,std::micro>(steady_clock::now()-a).count()/240;
    kodeck.heldBits=0;
    printf("%d,%d,%.3f\n",mode,track,us);
  }
}
