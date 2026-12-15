#include "K3DNet.h"
#include <cassert>
#include <deque>
#include <iostream>
using namespace K3Net;
struct Wire {struct Message{Packet p;uint32_t from;};std::deque<Message> q[3];int sent=0;bool drop=false;};
struct Radio {Wire& w;uint32_t id;bool send(const Packet&p){++w.sent;if(!w.drop||w.sent%3!=0)for(uint32_t i=1;i<=2;i++)if(i!=id)w.q[i].push_back({p,id});return true;}bool receive(Packet&p,uint32_t*from){auto&q=w.q[id];if(q.empty())return false;p=q.front().p;*from=q.front().from;q.pop_front();return true;}};
int main(){
  Wire w;Radio a{w,1},b{w,2};Session h,g;uint32_t t=1000;h.create(1,0x1234,4,t);g.browse(2);w.drop=true;
  auto tick=[&](int n){for(int i=0;i<n;i++){t+=20;h.poll(a,t);g.poll(b,t);}};
  tick(30);assert(g.roomCount(t)==1);auto r=g.roomAt(0,t);assert(r.id==1&&r.track==4&&r.token==0x1234);g.join(r,t);tick(50);assert(h.ready&&h.peer==2&&g.mode==Guest);
  h.local.car=3;h.local.color=0x5E5D;h.local.rims=0xDE65;h.local.flags=6;g.local.car=1;g.local.x=2.1;h.local.x=-2.1;
  assert(h.start(t));tick(50);assert(h.mode==Countdown&&g.mode==Countdown&&h.acked);assert(abs(int32_t(h.deadline-g.deadline))<100);tick(190);assert(h.mode==Running&&g.mode==Running&&h.haveRemote&&g.haveRemote);assert(g.remote.car==3&&g.remote.flags==6&&g.remote.rims==0xDE65);
  h.local.z=1000;h.local.speed=42;h.local.yaw=.35;g.local.z=950;tick(30);assert(fabsf(g.remote.z-1000)<.01f&&fabsf(h.remote.z-950)<.01f&&fabsf(g.remote.yaw-.35f)<.002f&&h.place(h.local.z,-1)==1&&g.place(g.local.z,-1)==2);
  Packet bad{};bad.magic=Magic;bad.room=h.token;bad.target=h.self;bad.track=h.track;bad.kind=State;bad.seq=h.remoteSeq+100;bad.car=99;bad.progress=7000000;h.receive(bad,2,t);assert(fabsf(h.remote.z-950)<.01f);bad.car=0;h.receive(bad,3,t);assert(fabsf(h.remote.z-950)<.01f);bad.seq=h.remoteSeq-1;h.receive(bad,2,t);assert(fabsf(h.remote.z-950)<.01f);
  h.local.z=7200;h.local.finish=131.20;g.local.z=7200;g.local.finish=132.10;tick(30);assert(h.place(7200,h.local.finish)==1&&g.place(7200,g.local.finish)==2);assert(h.place(7200,132.09)==0);
  // Compare two actual wire packets. Fractional milliseconds previously
  // gave one driver a draw and the other a loss near the 80 ms boundary.
  for(int gap:{-81,-80,-79,0,79,80,81}){
    Wire link;Radio first{link,1},second{link,2};
    Session x=h,y=g;x.haveRemote=y.haveRemote=false;
    x.local.finish=120.000099f;
    y.local.finish=120.000200f+gap*.001f;
    x.emit(first,State,t);y.emit(second,State,t);
    x.poll(first,t);y.poll(second,t);
    assert(x.finished()&&y.finished());
    assert(x.place(7200,x.local.finish)==(gap>=80?1:gap<=-80?2:0));
    assert(y.place(7200,y.local.finish)==(gap>=80?2:gap<=-80?1:0));
  }
  // Final state is retransmitted until leaving, old/un-finished packets cannot undo it.
  bad.car=1;bad.seq=h.remoteSeq+1;bad.progress=7000000;h.receive(bad,2,t);assert(h.remote.finish>132);
  // Both drivers must agree. Keep the 40-byte legacy layout. Replay votes
  // travel in the otherwise unused countdown field of final State packets.
  assert(h.canReplay()&&g.canReplay());
  bad.seq=h.remoteSeq+1;bad.progress=7200000;bad.finish=130000;
  h.receive(bad,2,t);assert(h.remote.finish>132);
  for(int round=1;round<=8;++round){
    if(round>1){
      h.local.z=g.local.z=7200;h.local.finish=100.f+round;g.local.finish=115;
      tick(30);assert(h.canReplay()&&g.canReplay());
    }
    assert((round&1?g:h).vote());tick(26);assert(h.mode==Running&&g.mode==Running);
    uint32_t previous=h.remoteSeq;
    assert((round&1?h:g).vote());tick(42);
    assert(h.mode==Countdown&&g.mode==Countdown&&h.acked);
    tick(210);
    assert(h.mode==Running&&g.mode==Running&&h.rounds==unsigned(round)&&g.rounds==unsigned(round));
    assert(h.haveRemote&&g.haveRemote&&!h.again&&!g.again&&h.remote.finish<0&&g.remote.finish<0);
    assert(h.local.car==3&&g.remote.car==3&&g.remote.rims==0xDE65);
    bad.seq=previous;bad.finish=132100;h.receive(bad,2,t);
    assert(h.remote.finish<0&&!h.canReplay());
  }
  Session legacy=h;bad.seq=legacy.remoteSeq+1;bad.remaining=0;bad.finish=132100;
  legacy.receive(bad,2,t);legacy.local.finish=100;
  assert(legacy.finished()&&!legacy.canReplay()&&!legacy.vote());
  g.leave(b,t);tick(10);assert(h.mode==Lost&&g.mode==Idle);
  assert(!h.vote()&&!g.vote()&&!h.canReplay());
  h.leave(a,t);assert(h.mode==Idle&&!h.peer&&!h.rounds);
  h.create(1,0x4567,0,t);g.browse(2);tick(30);g.join(g.roomAt(0,t),t);tick(50);assert(h.ready&&h.start(t)); // no acknowledgement: host must not start
  for(int i=0;i<220;i++){t+=20;h.poll(a,t);}assert(h.mode==Lost);
  // Running link timeout when no messages arrive.
  h.clear();h.mode=Running;h.peer=2;h.lastPeer=t;h.poll(a,t+4001);assert(h.mode==Lost);
  h.browse(1);assert(h.mode==Browse&&!h.peer&&!h.haveRemote&&!h.again&&!h.peerAgain);
  std::cout<<"Network: discovery, join, countdown, packet loss, tuning, rank, symmetric draws, finality, 8 rematches, legacy peer, leave, timeout OK\n";
}
