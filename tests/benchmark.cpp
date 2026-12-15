#include "K3DGame.h"
#include <chrono>
#include <iostream>
Kodeck kodeck;uint32_t clockMs=100;bool failAlloc=false,skipDraw=false;int zoomCount=0,spriteW=0,spriteH=0;
static void tick(RacingGame&g){clockMs+=33;g.tick();}
static void tap(RacingGame&g,int x,int y){kodeck.touch.x=x;kodeck.touch.y=y;kodeck.touch.count=1;tick(g);kodeck.touch.count=0;tick(g);}
int main(){using namespace std::chrono;for(int mode=0;mode<4;mode++){
 clockMs=100;kodeck.nvs.clear();kodeck.nvs["rquality"]=2;kodeck.nvs["rres"]=2;kodeck.nvs["r17smooth"]=1;kodeck.nvs["r17cartex"]=1;kodeck.nvs["r17roadtex"]=1;kodeck.nvs["r18raster"]=mode;
 RacingGame game;game.begin();tick(game);tap(game,150,72);for(int i=0;i<94;i++)tick(game);kodeck.heldBits=1<<BUTTON_A;for(int i=0;i<30;i++)tick(game);
 auto t=steady_clock::now();for(int i=0;i<150;i++)tick(game);auto e=steady_clock::now();kodeck.heldBits=0;
 std::cout<<K3D::rasterName(mode)<<" host mock ms/frame "<<duration<double,std::milli>(e-t).count()/150<<"\n";
}}
