// Optional full campaign run from the project root:
// c++ -std=c++11 -O2 -DK3D_TEST_RAW -Itests -IKodeckRacing tests/story_run.cpp KodeckRacing/K3DMeshes.cpp -o story_run
// ./story_run
// Use a low-cost mock display and a 100 ms clock. Each race starts on the
// actual grid. The driver can observe state but changes only button/stick input.
#define K3D_STORY_TEST
#include "K3DGame.h"
#include <cassert>
#include <cstdio>
Kodeck kodeck;
uint32_t clockMs=100;
bool failAlloc=false,skipDraw=true;
int zoomCount=0,spriteW=0,spriteH=0;

struct StoryTest {
  RacingGame game;
  void tick(int button=-1){
    clockMs+=100;
    kodeck.pressBits=button<0?0:1<<button;
    game.tick();
    kodeck.pressBits=0;
    kodeck.screen.printed.clear();
  }
  void tap(int x,int y){
    kodeck.touch.x=x;kodeck.touch.y=y;kodeck.touch.count=1;
    tick();kodeck.touch.count=0;tick();
  }
  void drive(K3Story::Goal goal){
    const auto& g=game;
    float target=goal==K3Story::Slalom?(g.storyAttempt.left()?-2.f:2.f):0.f;
    kodeck.stick.x=int(fmaxf(-100,fminf((target-g.lateral)*75,100)));
    kodeck.heldBits=1<<BUTTON_A;
    if(goal==K3Story::Radar){
      float dist=g.storyAttempt.nextGate()-g.distance;
      if(dist>0&&dist<90)kodeck.heldBits|=1<<BUTTON_R;
    }
    if(goal==K3Story::Drift&&g.elapsed>15&&g.elapsed<24&&g.drive.driftSeconds<2.8f){
      kodeck.stick.x=(int(g.elapsed*1.25f)%2)?100:-100;
      kodeck.heldBits|=1<<BUTTON_L;
    }
    tick();
  }
  void run(bool tuned){
    auto& g=game;
    kodeck.nvs.clear();kodeck.save("rquality",0);kodeck.save("rres",0);
    kodeck.save("r17smooth",0);kodeck.save("r17cartex",0);kodeck.save("r17roadtex",0);
    if(tuned)for(int i=0;i<7;i++){char k[12];g.upgradeKey(k,0,i);kodeck.save(k,5);}
    g.begin();tick();tick(BUTTON_Y);assert(g.scene==RacingGame::STORY);
    int total=0;
    for(int id=0;id<K3Story::Count;id++){
      const auto& episode=K3Story::chapter(id);
      tap(18+38*id,40);assert(g.storyId==id);
      tap(105,215);assert(g.scene==RacingGame::RACE);
      for(int f=0;f<2500&&g.scene==RacingGame::RACE;f++)drive(episode.goal);
      kodeck.heldBits=0;kodeck.stick.x=0;tick();
      printf("%s %d  pos %d time %.2f lap %.2f drift %.2f gates %d pass %d gold %d credits %d\n",
        tuned?"Tuned":"Stock",id+1,g.field.position,g.elapsed,g.field.bestLap,
        g.drive.driftSeconds,g.storyAttempt.hits,g.storyScore.passed,g.storyScore.gold,g.credits);
      assert(g.scene==RacingGame::STORYRESULT&&g.storyScore.passed);
      assert(!tuned||g.storyScore.gold);
      total+=episode.bonus+(g.storyScore.gold?episode.bonus/2:0);
      assert(g.credits==total&&kodeck.load("rcredits")==total);
      tick(BUTTON_B);
    }
    K3Story::Progress saved;saved.load(kodeck.load(K3Story::SaveKey));
    assert(saved.cleared==(1<<K3Story::Count)-1&&(!tuned||saved.gold==saved.cleared));
  }
};
int main(){
  StoryTest().run(false);
  StoryTest().run(true);
}
