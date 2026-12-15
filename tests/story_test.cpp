#define K3D_STORY_TEST
#include "K3DGame.h"
#include <cassert>
#include <cstdio>
Kodeck kodeck;
uint32_t clockMs=100;
bool failAlloc=false,skipDraw=true;
int zoomCount=0,spriteW=0,spriteH=0;
using namespace K3Story;
struct StoryTest {
  RacingGame g;
  void tick(int key=-1){
    clockMs+=33;
    kodeck.pressBits=key<0?0:1<<key;
    g.tick();
    kodeck.pressBits=0;
  }
  void tap(int x,int y){
    kodeck.touch.x=x;kodeck.touch.y=y;kodeck.touch.count=1;
    tick();kodeck.touch.count=0;tick();
  }
  void finish(int id){
    assert(g.scene==g.RACE&&g.storyRace&&g.storyId==id);
    assert(g.cfg.track==chapter(id).track&&!g.careerRace&&!g.networkRace);
    g.field.countdown=0;g.field.laps=2;g.field.lapStart=74;
    g.elapsed=111;g.distance=K3Race::Total-.5f;g.speed=60;
    g.storyAttempt.hits=3;g.drive.driftSeconds=3;
    tick();tick();
    assert(g.scene==g.STORYRESULT&&g.storyScore.passed&&g.storyScore.gold);
  }
  void run(){
    kodeck.save("rtrack",4);
    g.begin();
    const int cup=g.career.pack();
    tick(BUTTON_Y);assert(g.scene==g.STORY&&g.storyId==0);
    tap(100,45);assert(g.storyId==0);
    tap(120,215);tick(BUTTON_Y);assert(g.scene==g.PAUSE);
    tap(80,167);assert(g.scene==g.MENU&&!g.storyRace&&g.cfg.track==4);
    tap(160,40);tick(BUTTON_A);
    g.field.countdown=0;g.field.laps=2;g.field.lapStart=120;
    g.elapsed=180;g.distance=K3Race::Total-.5f;g.speed=60;
    for(auto& car:g.ai){car.finish=175;car.z=K3Race::Total+100;}
    tick();tick();
    assert(g.scene==g.STORYRESULT&&!g.storyScore.passed);
    assert(!g.credits&&!kodeck.load(SaveKey));
    tap(160,220);finish(0);
    assert(g.credits==300);
    tick(BUTTON_X);assert(!g.storyAttempt.hits);finish(0);
    assert(!g.earned&&g.credits==300);
    tap(180,220);assert(g.scene==g.STORY&&g.storyId==1);
    tap(270,218);assert(g.storyId==2);
    int expected=300;
    for(int i:{2,3,5,6,7,1,4}){
      tap(19+i*38,41);tick(BUTTON_A);
      if(i==3)assert(g.ai[0].type==pilot(Dex).car);
      finish(i);
      expected+=chapter(i).bonus*3/2;
      assert(g.credits==expected);
      tick(BUTTON_A);
    }
    tick(BUTTON_B);assert(g.scene==g.MENU&&g.cfg.track==4);
    assert(g.career.pack()==cup&&kodeck.load("rtrack")==4);
    g.story={};tick(BUTTON_Y);
    assert(g.story.cleared==255&&g.story.gold==255&&g.story.dexFirst);
    tick(BUTTON_B);tick(BUTTON_A);
    assert(g.scene==g.RACE&&!g.storyRace&&g.cfg.track==4);
  }
};
int main(){
  Progress p;
  p.load(-1);assert(!p.cleared);
  p.load(0x0700ff80);assert(!p.cleared&&!p.gold);
  assert(!p.finish(7,{true,true}).bonus);
  assert(!p.finish(0,{false,false}).bonus);
  assert(p.finish(0,{true,false}).bonus==200);
  assert(p.finish(0,{true,true}).bonus==100);
  assert(p.finish(0,{true,true}).bonus==0);
  Attempt a;
  a.sample(Radar,20,1199,1201,60,65,0,0,4.8f);
  assert(a.gates==1&&a.hits==1);
  a.sample(Radar,60,3599,3601,59,65,0,0,4.8f);
  assert(a.gates==2&&a.hits==1);
  a={};
  for(int i=0;i<3;i++){
    float z=a.nextGate(),x=i==1?1:-1;
    a.sample(Slalom,20+40*i,z-2,z+2,60,60,x,x,4.8f);
  }
  assert(a.hits==3&&!a.correctLane(5,4.8f));
  for(int i=0;i<Count;i++){
    Attempt empty;
    assert(!empty.score(chapter(i).goal,8,190,55,0,false,-1).passed);
  }
  StoryTest t;t.run();
  puts("Bay Seven story tests passed");
}
