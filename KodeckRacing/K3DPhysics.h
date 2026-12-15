#pragma once
#include "K3DRace.h"
namespace K3Physics {
enum Surface { Asphalt, Grass, Sand, Wet, Gravel, Snow };
struct Ground {float grip, drag, brake, speedFactor; const char* name;};
inline bool wetSection(float z,int track){float p=fmodf(z,K3Race::LapLength);return track==2&&p>=900&&p<1450;}
inline Surface surface(float x,float z,int track,float width){if(fabsf(x)>width)return track==3?Snow:track==0||track==4?Grass:track==1?Sand:Gravel;return wetSection(z,track)?Wet:Asphalt;}
inline Ground ground(Surface s){switch(s){case Grass:return {.62f,4.0f,.65f,.92f,"GRASS"};case Sand:return {.45f,6.f,.55f,.80f,"SAND"};case Wet:return {.72f,1.3f,.76f,.93f,"WET"};case Snow:return {.50f,4.6f,.60f,.84f,"SNOW"};case Gravel:return {.70f,3.8f,.72f,.96f,"GRAVEL"};default:return {1.f,1.f,1.f,1.f,"ASPHALT"};}}
struct Spec {float top,accel,grip,brake,offroad,shift,stability;
  Spec(float t,float a,float g,float b,float o,float sh=1.f,float st=1.f):top(t),accel(a),grip(g),brake(b),offroad(o),shift(sh),stability(st){}
};
struct Input {float steer;bool gas,brake,handbrake,boost;};
struct Drive {
  float vx=0,yaw=0,steerFiltered=0,slip=0,rpm=1100,nitro=100,driftSeconds=0,shiftTime=0;
  int gear=1;bool drifting=false,boosting=false,braking=false;Surface contact=Asphalt;
  void reset(){*this=Drive();}
  void impact(float direction){vx=K3Race::limit(vx+direction*2.0f,-9,9);boosting=false;}
  // Semi-fixed substeps; distance returned is integrated from actual speed.
  float step(float dt,float z,float& speed,float& x,const Spec& car,const Input& input,int track,float width,bool allowBoost=true){
    using K3Race::limit;using K3Race::approach;
    float travel=0;dt=limit(dt,0,.25f);
    while(dt>0.00001f){float h=fminf(dt,.02f);dt-=h;
      contact=surface(x,z+travel,track,width);Ground g=ground(contact);bool off=contact==Grass||contact==Sand||contact==Gravel||contact==Snow;
      float grip=limit(car.grip*g.grip,.35f,1.65f);float u=limit(input.steer,-1,1);if(fabsf(u)<.09f)u=0;
      braking=input.brake||input.handbrake;
      float norm=speed/fmaxf(1,car.top); // speed bands with hysteresis
      static const float limits[]={.22f,.39f,.56f,.73f,.90f,1.12f};
      shiftTime=fmaxf(0,shiftTime-h);int oldGear=gear;
      if(shiftTime==0){if(gear<6&&norm>limits[gear-1])++gear;else if(gear>1&&norm<limits[gear-2]-.045f)--gear;if(oldGear!=gear)shiftTime=.13f*car.shift;}
      float bottom=gear==1?0:limits[gear-2]-.06f,top=limits[gear-1];float targetRpm=gear==1?1100+6500*limit(norm/top,0,1.12f):3100+4500*limit((norm-bottom)/(top-bottom),0,1.12f);
      rpm=approach(rpm,targetRpm,12500*h);
      boosting=allowBoost&&input.boost&&input.gas&&!braking&&!off&&nitro>0.01f&&speed>7;
      if(boosting)nitro=fmaxf(0,nitro-23*h);
      float cap=off?car.offroad*g.speedFactor:car.top*g.speedFactor*(boosting?1.19f:1.f);
      float drag=g.drag+1.6f*norm*norm;
      float drive=input.gas?car.accel*(1.f-.34f*limit(norm,0,1.2f))*(shiftTime>0?.48f:1.f)*fminf(1.f,grip+.18f):0;
      if(boosting)drive+=12.f;
      float decel=input.brake?car.brake*g.brake:input.handbrake?12.f*g.brake:0;
      if(braking)drive=0;
      float a=drive-decel-drag-(input.gas?0:2.1f);
      if(speed>cap)a=fminf(a,-(4.f+(speed-cap)*1.6f));
      float before=speed;speed=fmaxf(0,speed+a*h);if(before<=cap)speed=fminf(speed,cap);
      // Track-relative arcade steering: stick requests a lateral velocity, not a drift angle.
      // Rescale the dead zone, then soften small inputs and reduce sensitivity at high speed.
      u=u==0?0:copysignf((fabsf(u)-.09f)/.91f,u);
      u=u*(.55f+.45f*fabsf(u));
      steerFiltered=approach(steerFiltered,u,4.2f*h);
      float motion=limit(speed/7.f,0,1), fast=limit(speed/fmaxf(1,car.top),0,1.2f);
      float desired=steerFiltered*motion*(3.8f-1.0f*fast)*fminf(1.15f,grip);
      bool hand=input.handbrake&&speed>11&&fabsf(steerFiltered)>.18f;
      float traction=(hand?.30f:1.f)*grip;
      vx+=(desired-vx)*limit((3.f+6.f*traction*car.stability)*h,0,1);
      // Sliding is a separate state; only the handbrake can initiate deliberate drift.
      float slipTarget=hand?steerFiltered*.61f:0.f;
      slip=approach(slip,slipTarget,(hand?2.5f:3.8f*grip*car.stability)*h);
      if(hand)vx=limit(vx+steerFiltered*3.0f*h,-7,7);
      if(speed<.15f){vx=0;slip=0;}
      // Body follows travel direction, with a small additional drift angle only while slipping.
      float heading=atan2f(vx,fmaxf(8.f,speed));
      float targetYaw=limit(heading,-.16f,.16f)+slip;
      yaw=approach(yaw,targetYaw,(hand?3.f:4.8f*car.stability)*h);
      drifting=!off&&speed>11&&fabsf(slip)>.27f;
      if(drifting){driftSeconds+=h;if(!boosting)nitro=fminf(100,nitro+12*h);}
      float nx=x+vx*h;x=limit(nx,-8.5f,8.5f);if(nx!=x)vx=0;
      travel+=(before+speed)*.5f*h;
    }
    contact=surface(x,z+travel,track,width);return travel;
  }
};
}
