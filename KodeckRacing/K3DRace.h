#pragma once
#include <math.h>
#include <stdint.h>
#include "K3DTracks.h"
namespace K3Race {
constexpr int Rivals=7, Laps=3;
constexpr float LapLength=2400.f, Total=LapLength*Laps, PlayerZ=5.6f;
inline float limit(float x,float lo,float hi){return fmaxf(lo,fminf(hi,x));}
inline float approach(float x,float y,float step){return x<y?fminf(y,x+step):fmaxf(y,x-step);}
// Periodic road: position and tangent match exactly at the lap boundary.
inline float phase(float z){return fmodf(z,LapLength)*(6.28318530718f/LapLength);}
inline float center(float z,int track){float a=track==1?1.5f:track==2?.82f:1.f,p=phase(z);if(track==3)return 34.f*sinf(3*p)+15.f*sinf(7*p);if(track==4)return 20.f*sinf(5*p)+12.f*sinf(9*p);return a*(24.f*sinf(4*p)+9.f*sinf(10*p));}
inline float slope(float z,int track){float a=track==1?1.5f:track==2?.82f:1.f,p=phase(z);float k=6.28318530718f/LapLength;if(track==3)return k*(102.f*cosf(3*p)+105.f*cosf(7*p));if(track==4)return k*(100.f*cosf(5*p)+108.f*cosf(9*p));return a*k*(96.f*cosf(4*p)+90.f*cosf(10*p));}
struct Rival {float z,x,speed,target,base,finish,decision; uint16_t color; int type; bool braking;};
struct Field {
  Rival ai[Rivals];
  float countdown=3.f, lastLap=0,bestLap=0,lapStart=0,playerFinish=-1;
  int laps=0,position=8,passes=0;
  void reset(){countdown=3;lastLap=bestLap=lapStart=0;playerFinish=-1;laps=passes=0;position=8;
    for(int i=0;i<Rivals;i++){int row=3-i/2;float x=i%2?2.45f:-2.45f;ai[i]={PlayerZ+row*8.f+(i==6?3.f:0.f),x,0,x,44.f+(i*7%12),-1.f,0.f,0,i%5,false};}
    // Last rival is immediately ahead in the other lane, never overlaps the player.
    ai[6].z=PlayerZ+4.8f;ai[6].x=ai[6].target=2.45f;
  }
  static float crossing(float old,float now,float line,float dt,float end){return end-dt+dt*limit((line-old)/fmaxf(.0001f,now-old),0,1);}
  int rank(float progress,float time) const {int n=1;for(const auto&t:ai){if(playerFinish>=0){if(t.finish>=0&&t.finish<playerFinish)n++;}else if(t.finish>=0||t.z-PlayerZ>progress+.001f)n++;} (void)time;return n;}
  void updateLaps(float prev,float progress,float dt,float time){while(laps<Laps&&progress>=(laps+1)*LapLength){float at=crossing(prev,progress,(laps+1)*LapLength,dt,time);lastLap=at-lapStart;lapStart=at;if(bestLap==0||lastLap<bestLap)bestLap=lastLap;++laps;if(laps==Laps)playerFinish=at;}position=rank(progress,time);}
  // AI uses a snapshot: decisions do not depend on update order.
  void step(float dt,float time,float playerOld,float playerProgress,float playerX,float playerSpeed,int track){
    Rival old[Rivals];for(int i=0;i<Rivals;i++)old[i]=ai[i];
    for(int i=0;i<Rivals;i++){
      auto&t=ai[i];const auto&o=old[i];float want=t.base;
      float bend=fabsf(slope(t.z+24,track)-slope(t.z,track));want*=1.f-fminf(.30f,bend*.70f);
      if(t.finish>=0)want=28;
      t.decision-=dt;
      if(t.decision<=0&&t.finish<0){t.decision=.22f+.035f*i;float best=1e9f,chosen=t.target;
        for(int lane=-1;lane<=1;lane++){float x=lane*2.7f,cost=fabsf(x-t.x)*.65f+(x==t.target?0:1.0f)+fabsf(x)*.12f;
          auto obstacle=[&](float z,float ox,float v){float gap=z-t.z;if(fabsf(x-ox)>1.8f)return;if(gap> -7&&gap<9)cost+=80;else if(gap>=9&&gap<45)cost+=(45-gap)*.15f+fmaxf(0,t.speed-v)*.45f;};
          for(int j=0;j<Rivals;j++)if(j!=i)obstacle(old[j].z,old[j].x,old[j].speed);
          obstacle(playerProgress+PlayerZ,playerX,playerSpeed);if(cost<best){best=cost;chosen=x;}}
        t.target=chosen;
      }
      t.x=approach(t.x,t.target,(2.3f+t.speed*.025f)*dt);
      auto follow=[&](float z,float x,float v){float gap=z-o.z;if(gap>0&&gap<24&&fabsf(x-t.x)<1.75f)want=fminf(want,fmaxf(0,v+(gap-7)*.7f));};
      for(int j=0;j<Rivals;j++)if(j!=i)follow(old[j].z,old[j].x,old[j].speed);
      follow(playerProgress+PlayerZ,playerX,playerSpeed);
      t.braking=want<t.speed-2; t.speed=approach(t.speed,want,(want<t.speed?24.f:13.f+(i%3))*dt);t.z+=t.speed*dt;
      if(t.finish<0&&t.z-PlayerZ>=Total)t.finish=crossing(o.z,t.z,Total+PlayerZ,dt,time);
      if(o.z-PlayerZ>playerOld&&t.z-PlayerZ<=playerProgress)passes++;
    }
  }
};
}
