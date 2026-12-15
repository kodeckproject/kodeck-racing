#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "K3DTracks.h"
// Two-console peer-to-peer duel. No heap, no raw float on wire.
namespace K3Net {
enum Kind:uint8_t { Offer=1, Join, Accept, Ready, Start, Ack, State, Leave };
enum Mode:uint8_t { Idle, Browse, Hosting, Joining, Guest, Countdown, Running, Lost };
struct Packet {
  uint32_t magic, room, target, seq, progress, finish;
  uint16_t speed, color, rims, remaining;
  int16_t lateral, yaw;
  uint8_t kind, track, car, flags;
};
static_assert(sizeof(Packet)==40,"network ABI");
constexpr uint32_t Magic=0x4B523130u; // KR10
struct Snapshot {float z=0,x=0,speed=0,yaw=0,finish=-1;uint16_t color=0,rims=0;uint8_t car=0,flags=0;};
struct Room {uint32_t id=0,token=0,seen=0;uint8_t track=0;};
inline bool newer(uint32_t a,uint32_t b){return int32_t(a-b)>0;}
inline bool due(uint32_t now,uint32_t t){return int32_t(now-t)>=0;}
inline uint32_t finishMs(float seconds){
  return seconds<0?0:uint32_t(fmaxf(1.f,seconds*1000.f));
}
inline bool validState(const Packet&p){return p.car<5&&p.progress<=7300000u&&p.speed<=12000u&&p.lateral>=-900&&p.lateral<=900&&p.yaw>=-2000&&p.yaw<=2000&&p.finish<=3600000u&&(p.finish==0||p.progress>=7200000u)&&(p.flags&~7u)==0;}
struct Session {
  Mode mode=Idle; bool host=false,ready=false,acked=false,haveRemote=false;
  // State.remaining was zero before 3.2. Older peers still see a normal
  // finish packet and will never be offered a rematch they cannot accept.
  static constexpr uint16_t ReplayCap=0x3200;
  bool replayCap=false,again=false,peerAgain=false,haveFence=false;
  uint32_t fence=0,rounds=0;
  bool finished()const{return local.finish>=0&&haveRemote&&remote.finish>=0;}
  bool canReplay()const{return mode==Running&&finished()&&replayCap;}
  bool vote(){if(!canReplay())return false;again=true;return true;}
  void nextRound(uint32_t now){
    ++rounds;mode=Countdown;deadline=now+4000;lastSend=now-100;
    acked=again=peerAgain=haveRemote=replayCap=false;
    fence=remoteSeq;haveFence=true;remote=Snapshot{};
    local.z=local.speed=local.yaw=0;local.x=host?-2.1f:2.1f;local.finish=-1;
    local.flags&=6;
  }
  uint32_t self=0,peer=0,token=0,lastPeer=0,lastSend=0,deadline=0,seq=0,remoteSeq=0,startSeq=0;
  uint8_t track=0; Room rooms[4]; Snapshot local,remote;
  void clear(){*this=Session{};}
  void browse(uint32_t id){clear();self=id;mode=Browse;}
  void create(uint32_t id,uint32_t room,uint8_t tr,uint32_t now){clear();self=id;token=room?room:1;track=tr;host=true;mode=Hosting;lastSend=now-100;}
  void join(const Room&r,uint32_t now){peer=r.id;token=r.token;track=r.track;mode=Joining;host=false;lastPeer=now;lastSend=now-100;}
  int roomCount(uint32_t now) const {int n=0;for(auto&r:rooms)if(r.id&&now-r.seen<2500)n++;return n;}
  Room roomAt(int idx,uint32_t now) const {for(auto&r:rooms)if(r.id&&now-r.seen<2500){if(idx--==0)return r;}return Room{};}
  bool start(uint32_t now){if(mode!=Hosting||!peer||!ready||now-lastPeer>2500)return false;mode=Countdown;deadline=now+4000;acked=false;lastSend=now-100;return true;}
  float remaining(uint32_t now)const{return due(now,deadline)?0.f:(deadline-now)*.001f;}
  template<class R> void emit(R&r,Kind k,uint32_t now){Packet p{};p.magic=Magic;p.room=token;p.target=k==Offer?0:peer;p.seq=++seq;p.kind=k;p.track=track;
    if(k==Start)p.remaining=uint16_t(fminf(4000,remaining(now)*1000.f));
    if(k==State){p.progress=uint32_t(fmaxf(0,fminf(7300,local.z))*1000.f+.5f);p.finish=finishMs(local.finish);p.speed=uint16_t(fmaxf(0,fminf(120,local.speed))*100.f);p.lateral=int16_t(local.x*100.f);p.yaw=int16_t(local.yaw*1000.f);p.car=local.car;p.flags=local.flags;p.color=local.color;p.rims=local.rims;}
    if(k==State)p.remaining=ReplayCap|(again?1u:0u);
    r.send(p);lastSend=now;
  }
  template<class R> void leave(R&r,uint32_t now){if(peer&&mode!=Idle)for(int i=0;i<3;i++)emit(r,Leave,now);clear();}
  void receive(const Packet&p,uint32_t from,uint32_t now){
    if(!from||from==self||p.magic!=Magic||!p.room||p.track>=K3Tracks::Count)return;
    if(p.kind==Offer&&mode==Browse&&p.target==0){int slot=-1;for(int i=0;i<4;i++)if(rooms[i].id==from){slot=i;break;}else if(slot<0&&(!rooms[i].id||now-rooms[i].seen>=2500))slot=i;if(slot>=0){rooms[slot].id=from;rooms[slot].token=p.room;rooms[slot].seen=now;rooms[slot].track=p.track;}return;}
    if(p.target!=self||p.room!=token||p.track!=track)return;
    if(p.kind==Join&&host&&mode==Hosting&&(!peer||peer==from)){peer=from;lastPeer=now;return;}
    if(from!=peer||!peer)return;
    if(p.kind==Leave){mode=Lost;return;}
    if(!host&&p.kind==Accept&&(mode==Joining||mode==Guest)){mode=Guest;lastPeer=now;return;}
    if(host&&p.kind==Ready&&(mode==Hosting||mode==Countdown)){ready=true;lastPeer=now;return;}
    if(!host&&p.kind==Start&&p.remaining<=4000){
      if(canReplay()&&again&&newer(p.seq,remoteSeq))nextRound(now);
      if((mode==Guest||mode==Countdown)&&(mode==Guest||newer(p.seq,startSeq))&&(!haveFence||newer(p.seq,fence))){
        mode=Countdown;startSeq=fence=p.seq;haveFence=true;
        deadline=now+p.remaining;lastPeer=now;
      }
      return;
    }
    if(host&&p.kind==Ack&&mode==Countdown&&(!haveFence||newer(p.seq,fence))){
      acked=true;lastPeer=now;fence=p.seq;haveFence=true;return;
    }
    if(p.kind==State&&(mode==Countdown||mode==Running)&&validState(p)&&
       (!haveFence||newer(p.seq,fence))&&(!haveRemote||newer(p.seq,remoteSeq))){
      if(mode==Countdown){if(host||!due(now,deadline))return;mode=Running;}
      if(haveRemote&&remote.finish>=0&&(!p.finish||fabsf(remote.finish-p.finish*.001f)>.002f))return;
      replayCap=(p.remaining&0xfffeu)==ReplayCap;
      peerAgain=replayCap&&p.finish&&(p.remaining&1u);
      remoteSeq=p.seq;haveRemote=true;lastPeer=now;remote.z=p.progress*.001f;remote.x=p.lateral*.01f;remote.speed=p.speed*.01f;remote.yaw=p.yaw*.001f;remote.finish=p.finish?p.finish*.001f:-1.f;remote.car=p.car;remote.flags=p.flags;remote.color=p.color;remote.rims=p.rims;
    }
  }
  template<class R> void poll(R&r,uint32_t now){Packet p{};uint32_t from=0;for(int i=0;i<24&&r.receive(p,&from);i++)receive(p,from,now);
    if(mode==Hosting&&peer&&now-lastPeer>3500){peer=0;ready=false;}
    if((mode==Joining||mode==Guest||mode==Countdown||mode==Running)&&now-lastPeer>4000){mode=Lost;return;}
    if(mode==Countdown&&host&&due(now,deadline)){if(!acked||now-lastPeer>1500){mode=Lost;return;}mode=Running;lastSend=now-100;}
    if(host&&canReplay()&&again&&peerAgain)nextRound(now);
    if(now-lastSend<80)return;
    switch(mode){case Hosting:emit(r,peer?Accept:Offer,now);break;case Joining:emit(r,Join,now);break;case Guest:emit(r,Ready,now);break;case Countdown:emit(r,host?Start:Ack,now);break;case Running:emit(r,State,now);break;default:break;}
  }
  int place(float z,float finish)const{
    if(!haveRemote)return 1;
    if(finish>=0&&remote.finish>=0){
      // Both consoles compare exactly the timestamps sent on the wire.
      // The received float has already been quantized to milliseconds.
      int32_t gap=int32_t(finishMs(finish))-int32_t(lroundf(remote.finish*1000.f));
      if(gap>-80&&gap<80)return 0;
      return gap<0?1:2;
    }
    if(finish>=0)return 1;
    if(remote.finish>=0)return 2;
    return z>=remote.z?1:2;
  }
};
}
