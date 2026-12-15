#define K3D_STORY_TEST
#include "K3DGame.h"
#include <cassert>
#include <cstdio>
Kodeck kodeck;uint32_t clockMs=100;
bool failAlloc=false,skipDraw=false;
int zoomCount=0,spriteW=0,spriteH=0;

struct StoryTest {
  RacingGame g;
  void check(){
    using namespace K3Rivals;
    for(int tr=0;tr<5;tr++){
      kodeck.nvs={{"rtrack",tr},{"r18raster",3},{"rquality",2},{"rres",2}};
      g.begin();g.reset();g.world();
      assert(g.rivals.state[6]==Full);
      for(int i=2;i<6;i++)assert(g.rivals.state[i]==Race);
      assert(g.rivals.state[0]==Distant&&g.rivals.state[1]==Distant);
      auto grid=kodeck.screen.buf;g.world();assert(grid==kodeck.screen.buf);
      assert(g.opponentImage[6].valid);
      for(float z:{8.4f,8.6f,10.4f,11.9f,12.5f}){
        g.ai[6].z=z;g.world();assert(g.rivals.state[6]==Full);
      }
      g.ai[6].z=13.6f;g.world();assert(g.rivals.state[6]==Race);
      g.videoAction(1);g.reset();g.world();
      assert(g.rivals.state[6]==Race&&g.rivals.state[4]==Race);
      g.videoAction(0);g.adaptive=true;g.governor.level=1;g.world();
      assert(g.rivals.state[6]==Race);
      g.adaptive=false;g.networkRace=g.remoteDraw=true;
      auto& peer=g.ai[0];peer.z=10.4f;peer.x=2.1f;peer.type=2;
      g.net.remote.flags=0;peer.braking=false;g.world();
      assert(g.rivals.state[0]==Full);
      auto original=kodeck.screen.buf;
      g.net.remote.flags=6;g.net.remote.rims=0xde65;g.world();
      auto tuned=kodeck.screen.buf;assert(tuned!=original);
      peer.braking=true;g.world();assert(tuned!=kodeck.screen.buf);
      peer.braking=false;g.world();assert(tuned==kodeck.screen.buf);
      g.networkRace=g.remoteDraw=false;
    }
  }
};
static void passing(){
  using namespace K3D;
  LGFX_Sprite a,b;
  for(int mode:{1,3})for(int model=0;model<5;model++)for(int n=2;n<=4;n++){
    rasterMode()=mode;
    auto draw=[&](LGFX_Sprite& screen,float x,float z,bool rival,bool lite){
      screen.fillScreen(0x1082);
      car(screen,{x,-1.95f,z},.05f,0xf980,215.f,96,true,model,.55f,0,0,false,
          {0,false,false},lite,true,n,true,160.f,nullptr,rival);
    };
    for(float side:{-2.3f,2.3f})for(bool lite:{false,true}){
      for(float z:{1.8f,2.5f,2.9f,3.2f,3.5f,4.4f}){
        draw(a,side,z,true,lite);
        assert(std::count(a.buf.begin(),a.buf.end(),0x1082)<int(a.buf.size())-25);
      }
      for(float z:{5.f,8.4f,8.6f,10.4f,13.6f,21.6f,29.6f}){
        draw(a,side,z,true,lite);draw(b,side,z,false,lite);
        assert(a.buf==b.buf);
      }
    }
  }
}
int main(){
  StoryTest().check();passing();
  puts("Rivals: 5 grids, MAX/FAST/adaptive, duel trim/brakes, 720 passing poses, 840 culling comparisons OK");
}
