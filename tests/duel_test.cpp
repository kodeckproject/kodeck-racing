#define K3D_STORY_TEST
#include "K3DGame.h"
#include <cassert>
Kodeck kodeck;uint32_t clockMs=100;bool failAlloc=false,skipDraw=true;int zoomCount=0,spriteW=0,spriteH=0;
using namespace K3Net;
struct StoryTest {
  RacingGame game;
  void tick(int key=-1,unsigned ms=33){
    clockMs+=ms;kodeck.pressBits=key<0?0:1<<key;
    game.tick();kodeck.pressBits=0;
  }
  void tap(int x,int y){
    kodeck.touch.x=x;kodeck.touch.y=y;kodeck.touch.count=1;
    tick();kodeck.touch.count=0;tick();
  }
  bool label(const char* s){const auto& a=kodeck.screen.printed;return std::find(a.begin(),a.end(),s)!=a.end();}
  uint32_t seq=0;
  void packet(Kind k,bool vote=false){
    auto& s=game.net;Packet p={};
    p.room=s.token;p.target=s.self;p.magic=Magic;p.seq=++seq;p.kind=k;p.track=s.track;
    if(k==State){p.progress=7200000;p.finish=123000;p.remaining=Session::ReplayCap|(vote?1:0);}
    s.receive(p,77,clockMs);
  }
  void begin(){
    auto& g=game;tick(BUTTON_X);assert(g.scene==g.NETMENU&&g.net.mode==Browse);
    tick(BUTTON_A);assert(g.net.mode==Hosting);
    packet(Join);packet(Ready);tick(BUTTON_A);assert(g.net.mode==Countdown);
    go();
  }
  void go(){
    auto& g=game;
    for(int i=0;i<42&&g.scene==g.NETMENU;i++){packet(Ack);tick(-1,100);}
    assert(g.scene==g.RACE&&g.net.mode==Running&&g.networkRace&&g.field.position==1);
    assert(g.distance==0&&g.netFinish<0);
  }
  void finalFrame(){
    auto& g=game;g.net.deadline=clockMs-120000;g.elapsed=120;g.distance=7199.5f;g.speed=60;g.field.laps=2;g.field.lapStart=80;
    tick();assert(g.scene==g.NETRESULT&&g.netFinish>119);
    tick();assert(label("WAITING FOR RIVAL"));
    packet(State);tick();assert(label("VICTORY")&&label("A: REMATCH"));
    assert(kodeck.nvs["rcredits"]==540&&g.net.canReplay());
  }
  void checkMenu(){
    auto& g=game;tick();assert(g.scene==g.MENU&&!g.networkRace&&g.net.mode==Idle&&label("START RACE"));
    assert(kodeck.nvs["rcredits"]==540&&g.cfg.track==3);
  }
  void run(){
    auto& g=game;kodeck.save("rcredits",540);kodeck.save("rtrack",3);g.begin();tick();
    tick(BUTTON_X);tick(BUTTON_A);packet(Join);packet(Leave);tick();assert(g.net.mode==Lost);
    tick(BUTTON_A);assert(g.net.mode==Browse&&label("CREATE ROOM"));tick(BUTTON_B);checkMenu();
    begin();tick(BUTTON_Y);checkMenu();
    begin();tap(151,38);checkMenu();
    begin();tick(-1,4010);assert(g.scene==g.NETRESULT&&g.net.mode==Lost&&label("DISCONNECTED"));
    tick(BUTTON_A);assert(g.scene==g.NETRESULT);tick(BUTTON_B);checkMenu();
    begin();finalFrame();tick(BUTTON_A);assert(g.net.again&&label("VOTE SENT"));
    packet(State,true);tick();assert(g.scene==g.NETMENU&&g.net.mode==Countdown&&g.net.rounds==1);go();
    finalFrame();packet(State,true);tick();assert(label("ACCEPT REMATCH"));
    tap(100,155);assert(g.scene==g.NETMENU&&g.net.mode==Countdown&&g.net.rounds==2);go();
    finalFrame();packet(Leave);tick();assert(g.net.mode==Lost&&!g.net.canReplay()&&label("SESSION ENDED"));
    tap(100,210);checkMenu();
    puts("Duel UI: Lost and search, Y/touch leave, disconnection, results, A/touch rematches, peer departure, credit preservation OK");
  }
};
int main(){StoryTest().run();}
