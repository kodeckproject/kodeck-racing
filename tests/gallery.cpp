// Repeatable, full-quality frames from the public input and rendering path.
#include "K3DGame.h"
#include <cassert>
Kodeck kodeck;
uint32_t clockMs=100;
bool failAlloc=false,skipDraw=false;
int zoomCount=0,spriteW=0,spriteH=0;
static void tick(RacingGame& g,int key=-1){
  clockMs+=33;
  kodeck.pressBits=key<0?0:1<<key;
  g.tick();
  kodeck.pressBits=0;
}
static void tap(RacingGame& g,int x,int y){
  kodeck.touch.x=x;kodeck.touch.y=y;kodeck.touch.count=1;
  tick(g);kodeck.touch.count=0;tick(g);
}
static void save(const char* screen,int i){
  char name[64];snprintf(name,sizeof(name),"%s%d.ppm",screen,i);
  FILE *fp=fopen(name,"wb");assert(fp);
  fprintf(fp,"P6\n320 240\n255\n");
  for(auto c:kodeck.screen.buf){
    fputc((c>>11)*255/31,fp);
    fputc(((c>>5)&63)*255/63,fp);
    fputc((c&31)*255/31,fp);
  }
  fclose(fp);
}
int main(int argc,char** argv){
  for(int i=0;i<5;i++){
    clockMs=300;
    kodeck.nvs={{"rquality",2},{"rres",2},{"rtrack",i},{"r18raster",3},{"r17smooth",1},
                {"r17cartex",1},{"r17roadtex",1},{"rowned",31},{"rcar",i},{"rcredits",4750}};
    RacingGame g;g.begin();tick(g);save("menu",i);
    tap(g,150,110);save("select",i);tick(g,BUTTON_B);tick(g);
    tap(g,150,145);clockMs=915;tick(g);save("garage",i);
    tick(g,BUTTON_X);save("photo",i);
    if(argc>1&&strcmp(argv[1],"studio")==0){
      tick(g,BUTTON_A);
      for(int row=0;row<3;row++){
        for(int angle=0;angle<24;angle++){
          save("orbit",i*72+((row+1)%3)*24+(angle+9)%24);
          kodeck.stick.x=90;tick(g);kodeck.stick.x=0;tick(g);
        }
        kodeck.stick.y=90;tick(g);kodeck.stick.y=0;tick(g);
      }
      continue;
    }
    for(int f=0;f<3;f++)tap(g,95,215);
    save("side",i);
    for(int f=0;f<3;f++)tap(g,95,215);
    save("back",i);
    for(int f=0;f<3;f++)tap(g,95,215);
    save("rear",i);tick(g,BUTTON_B);
    clockMs=948;
    tap(g,150,226);save("tuning",i);tick(g,BUTTON_B);tick(g);tick(g,BUTTON_B);tick(g);
    tap(g,150,185);save("settings",i);tap(g,130,15);save("gfx",i);
    tap(g,120,45);if(argc>1)tap(g,217,44);save("video",i);tick(g,BUTTON_B);tick(g,BUTTON_B);tick(g);
    tap(g,173,47);save("story",i);tick(g,BUTTON_B);tick(g);
    tap(g,250,47);save("lobby",i);tick(g,BUTTON_B);tick(g);
    clockMs=2200;
    tap(g,150,72);save("grid",i);
    for(int f=0;f<94;f++)tick(g);
    kodeck.heldBits=1<<BUTTON_A;
    for(int f=0;f<53;f++)tick(g);
    save("drive",i);
    for(int f=0;f<64;f++)tick(g);
    kodeck.heldBits=0;save("speed",i);
    tick(g,BUTTON_Y);tick(g);save("pause",i);
    tick(g,BUTTON_Y);tick(g);
    kodeck.heldBits=1<<BUTTON_A;
    for(int f=0;f<670;f++)tick(g);
    save("map",i);kodeck.heldBits=0;
  }
}
