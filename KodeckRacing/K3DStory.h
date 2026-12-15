#pragma once
#include "K3DRace.h"

// The Bay Seven campaign has its own save slot. It can run between two cup
// events without changing the selected cup, points, difficulty or stage.
namespace K3Story {
constexpr int Count=8;
constexpr char SaveKey[]="r32story";
enum Goal { Place, Radar, Lap, Duel, Drift, Slalom, Clock, Crown };
enum Voice { Jo, Inez, Dex, Rook };
struct Pilot {const char* name; int car; uint16_t color;};
inline const Pilot& pilot(Voice id){
  static const Pilot people[]={
    {"JO",0,0x47f8},{"INEZ",2,0xfbaa},{"DEX",1,0x461f},{"ROOK",4,0xfa6b}
  };
  return people[id];
}
struct Episode {
  const char* title;
  int track;
  Goal goal;
  Voice voice;
  int bonus;
  const char *target,*medal,*brief1,*brief2,*reply1,*reply2,*tip1,*tip2,*radio;
};
inline const Episode& chapter(int i){
  static const Episode chapters[]={
    {"THE SPARE KEY",0,Place,Jo,200,
     "Finish in the top 5","Win in 130s or less",
     "Dad left us Bay Seven and a rent bill.",
     "The Crown purse could save our garage.",
     "Our old race tag still works! Pick a",
     "qualifier. Inez or Dex can get us in.",
     "Hold A to accelerate. Steer to pass.",
     "Use R with A for a burst of nitro.",
     "JO   FIND A GAP"},
    {"FLASH POINT",1,Radar,Inez,300,
     "Hit 225 km/h at 2 gates","Hit all 3 gates",
     "I clocked your dad at 225 out here.",
     "Match him twice and I'll sign you in.",
     "That flash was for your dad. Here's",
     "my signature. See you in the woods.",
     "One radar gate halfway around each lap.",
     "Hold A and R about 95m before the gate.",
     "INEZ   SAVE NITRO"},
    {"NIGHT SHIFT",2,Lap,Dex,300,
     "One lap in 47s or less","One lap in 41s or less",
     "My first job? Sweeping Bay Seven.",
     "Show me a quick lap. I'll vouch for you.",
     "Still got it. Take my spot on the",
     "Redwood grid. I'll be there too.",
     "Only your fastest complete lap counts.",
     "Carry speed across the start line.",
     "DEX   WATCH THE WET"},
    {"OLD FRIENDS",4,Duel,Jo,450,
     "Finish ahead of your sponsor","Beat your sponsor by 100m",
     "Your sponsor wants a rematch. Check",
     "the gap on the radio. No free passes.",
     "Rook called. He recognized the tag.",
     "He wants a stunt reel for the semis.",
     "Your sponsor starts on the front left.",
     "Open a 100m gap on them for gold.",
     "JO   MAKE IT CLEAN"},
    {"SLIDE SHOW",3,Drift,Inez,500,
     "Drift 1s total and place top 4","Drift 2.5s and win",
     "Rook needs footage? I'll film from",
     "the snowbank. Get that tail out.",
     "The clip is on the big screen. Look!",
     "Half the crowd wears Bay Seven hats.",
     "At speed, steer and hold L on the road.",
     "Use short slides. Drifts refill nitro.",
     "INEZ   CAMERA ON"},
    {"THREAD IT",0,Slalom,Dex,500,
     "Pass 2 lane gates on the road","Pass all 3 gates",
     "I've set up three cameras for Rook.",
     "Left, right, left. Make them count.",
     "Look at those kids by the fence.",
     "They painted our number on their bikes.",
     "One gate halfway around each lap.",
     "Follow the arrow. Stay off the center.",
     "DEX   SWITCH SIDES"},
    {"LAST CALL",1,Clock,Rook,650,
     "Finish in 140s or less","Finish in 124s or less",
     "Your dad taught me to drive for free.",
     "Beat the cutoff and I'll tell you why.",
     "I had no money. He said to teach the",
     "next kid. Tomorrow we race for them.",
     "The clock starts at GO. Stay on asphalt.",
     "Tune the turbo for a higher top speed.",
     "ROOK   KEEP PUSHING"},
    {"OPEN SUNDAY",2,Crown,Rook,1000,
     "Win the Crown against Rook","Win in 116s or less",
     "One trophy. A year of rent. If you",
     "win, save me a shift at the garage.",
     "Bay Seven is ours for another year.",
     "It's Sunday. Rook has six new pupils.",
     "Rook drives the pink Phantom RS.",
     "Bring a tuned car for the gold time.",
     "ROOK   ONE TO GO"}
  };
  static_assert(sizeof(chapters)/sizeof(chapters[0])==Count,"Check route links");
  return chapters[i];
}

struct Score {bool passed,gold;};
struct Award {int bonus; bool first,firstGold;};
struct Progress {
  int cleared=0,gold=0;
  bool dexFirst=false;
  bool done(int i)const{return i>=0&&i<Count&&(cleared&(1<<i));}
  bool medalled(int i)const{return i>=0&&i<Count&&(gold&(1<<i));}
  bool unlocked(int i)const{
    switch(i){
      case 0:return true;
      case 1:case 2:return done(0);
      case 3:return done(1)||done(2);
      case 4:case 5:return done(3);
      case 6:return done(4)||done(5);
      case 7:return done(6);
      default:return false;
    }
  }
  int suggest()const{
    // At either fork, suggest the next story beat once one route is clear.
    for(int i=0;i<Count;i++){
      if((i==1&&done(2))||(i==2&&done(1))||(i==4&&done(5))||(i==5&&done(4)))continue;
      if(unlocked(i)&&!done(i))return i;
    }
    for(int i=0;i<Count;i++)if(!done(i))return i;
    for(int i=0;i<Count;i++)if(!medalled(i))return i;
    return Count-1;
  }
  Voice rival(int i)const{
    static const Voice opponent[]={Dex,Inez,Dex,Inez,Inez,Dex,Rook,Rook};
    return i==3&&dexFirst?Dex:opponent[i];
  }
  int pack()const{
    // The marker separates this layout from erased storage or older saves.
    return 0x07000000|cleared|(gold<<8)|(int(dexFirst)<<16);
  }
  void load(int32_t value){
    *this=Progress();
    if((value&0xfffe0000u)!=0x07000000u)return;
    for(int i=0;i<Count;i++)if((value&(1<<i))&&unlocked(i))cleared|=1<<i;
    gold=(value>>8)&cleared;
    dexFirst=done(2)&&(!done(1)||(value&(1<<16)));
  }
  Award finish(int i,Score result){
    if(!unlocked(i)||!result.passed)return {0,false,false};
    const bool first=!done(i),firstGold=result.gold&&!medalled(i);
    if(i==2&&first&&!done(1))dexFirst=true;
    cleared|=1<<i;
    if(firstGold)gold|=1<<i;
    return {(first?chapter(i).bonus:0)+(firstGold?chapter(i).bonus/2:0),first,firstGold};
  }
};

constexpr float GateSpeed=225.f, GateOffset=0.75f;
struct Attempt {
  int gates=0,hits=0;
  bool lastHit=false;
  float gateAt=-10.f;
  float nextGate()const{return (gates+.5f)*K3Race::LapLength;}
  bool left()const{return gates%2==0;}
  bool correctLane(float x,float width)const{return fabsf(x)<=width&&(left()?-x:x)>=GateOffset;}
  // At most one midpoint is crossed per physics frame. Interpolate both
  // speed and steering at that point, independent of the display frame cap.
  void sample(Goal goal,float elapsed,float prev,float z,float vx0,float vx1,float x0,float x1,float width){
    if((goal!=Radar&&goal!=Slalom)||gates>=K3Race::Laps)return;
    const float line=nextGate();
    if(prev>=line||z<line)return;
    float t=(line-prev)/(z-prev);
    lastHit=goal==Radar?(vx0+(vx1-vx0)*t)*3.6f>=GateSpeed:correctLane(x0+(x1-x0)*t,width);
    gates++;
    if(lastHit)hits++;
    gateAt=elapsed;
  }
  Score score(Goal goal,int place,float elapsed,float lap,float drift,bool ahead,float gap)const{
    switch(goal){
      case Place:return {place<=5,place==1&&elapsed<=130};
      case Radar:case Slalom:return {hits>=2,hits==3};
      case Lap:return {lap>0&&lap<=47,lap>0&&lap<=41};
      case Duel:return {ahead,ahead&&gap>=100};
      case Drift:return {place<=4&&drift>=1,place==1&&drift>=2.5f};
      case Clock:return {elapsed<=140,elapsed<=124};
      case Crown:return {place==1,place==1&&elapsed<=116};
    }
    return {false,false};
  }
};
}
