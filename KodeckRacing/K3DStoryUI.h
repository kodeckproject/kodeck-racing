#pragma once
// Included inside RacingGame. Story races use the same car and controls,
// but have a fixed grid pace and pay only unclaimed chapter rewards.
#ifdef K3D_STORY_TEST
  friend struct StoryTest;
#endif
  K3Story::Progress story;
  K3Story::Attempt storyAttempt;
  K3Story::Score storyScore{};
  int storyId=0;
  bool storyRace=false;

  void openStory(int id){
    storyRace=careerRace=false;
    cfg.track=practiceTrack;
    storyId=id;
    scene=STORY;
  }
  void startStory(){
    if(!story.unlocked(storyId)){beep(220);return;}
    cfg.track=K3Story::chapter(storyId).track;
    storyRace=true;
    reset();
  }
  void storyGrid(){
    storyAttempt={};
    const auto& p=K3Story::pilot(story.rival(storyId));
    ai[0].type=p.car;
    ai[0].color=p.color;
    ai[0].base=storyId==7?58.f:54.f;
  }
  float storyGap()const{return distance+K3Race::PlayerZ-ai[0].z;}
  void finishStory(float gap){
    const bool ahead=ai[0].finish<0||elapsed<ai[0].finish;
    storyScore=storyAttempt.score(K3Story::chapter(storyId).goal,field.position,
      elapsed,field.bestLap,drive.driftSeconds,ahead,gap);
    auto award=story.finish(storyId,storyScore);
    earned=min(award.bonus,999999-credits);
    if(award.bonus){
      kodeck.save(K3Story::SaveKey,story.pack());
      credits+=earned;
      kodeck.save("rcredits",credits);
    }
    scene=STORYRESULT;
    beep(storyScore.passed?1050:220);
  }
  void storyHud(){
    using namespace K3Story;
    const auto& e=chapter(storyId);
    char b[40];
    auto& a=storyAttempt;
    uint16_t color=K3UI::paper;
    if(field.countdown>0||elapsed<.72f){
      if(!cfg.fps)hudText(86,10,e.radio,K3UI::sun);
      return;
    }
    switch(e.goal){
      case Radar:case Slalom:
        if(elapsed-a.gateAt<1.6f||a.gates==K3Race::Laps){
          color=a.lastHit?K3UI::mint:K3UI::coral;
          snprintf(b,sizeof b,"%s  %d/3 GATES",a.lastHit?"HIT":"MISS",a.hits);
        }else{
          const char* target=e.goal==Radar?"225 KM/H":a.left()?"< LEFT":"RIGHT >";
          if(e.goal==Slalom?a.correctLane(lateral,roadWidth):speed*3.6f>=GateSpeed)color=K3UI::mint;
          snprintf(b,sizeof b,"%d/3  %s  %dm",a.hits,target,int(ceilf(a.nextGate()-distance)));
        }
        break;
      case Place: snprintf(b,sizeof b,"FINISH TOP 5");break;
      case Lap: snprintf(b,sizeof b,"LAP %.1f / 47s",elapsed-field.lapStart);break;
      case Duel: snprintf(b,sizeof b,"VS %s  %+.0fm",pilot(story.rival(storyId)).name,storyGap());break;
      case Drift: snprintf(b,sizeof b,"TOP 4  DRIFT %.1f/1s",drive.driftSeconds);break;
      case Clock: snprintf(b,sizeof b,"LIMIT 140s");break;
      case Crown: snprintf(b,sizeof b,"WIN THE CROWN");break;
    }
    const int w=int(strlen(b))*6;
    kodeck.screen.fillRect(156-w/2,51,w+8,14,K3UI::ink);
    txt(160-w/2,54,b,color);
  }
  void storyMenu(){
    using namespace K3UI;
    using namespace K3Story;
    const bool result=scene==STORYRESULT;
    const auto& e=chapter(storyId);
    const auto& p=pilot(e.voice);
    const bool clear=result&&storyScore.passed;
    auto& g=kodeck.screen;
    g.fillScreen(ink);
    tab(g,0,3,140,24,mint);
    txt(9,8,"BAY SEVEN",ink,2);
    char b[64];
    int n=0,stars=0;
    for(int i=0;i<Count;i++){n+=story.done(i);stars+=story.medalled(i);}
    snprintf(b,sizeof b,"%d/8 CLEAR",n);txt(153,6,b);
    snprintf(b,sizeof b,"%d/8 GOLD",stars);txt(153,17,b,sun);
    backButton();
    for(int i=0;i<Count;i++){
      int x=8+i*38;
      bool sel=storyId==i;
      uint16_t c=story.medalled(i)?sun:story.done(i)?mint:story.unlocked(i)?paper:edge;
      g.fillRect(x,32,36,23,sel?c:slate);
      g.fillRect(x,54,36,2,c);
      char num[]={char('1'+i),0};
      txt(x+15,40,num,sel?ink:c);
    }
    txt(10,64,e.title,paper,2);
    txt(213,68,K3Tracks::shortName(e.track),ice);
    tab(g,8,86,304,46,panel);
    g.fillRect(8,86,3,46,p.color);
    txt(17,91,p.name,p.color);
    if(e.goal==Duel){
      snprintf(b,sizeof b,"SPONSOR  %s",pilot(story.rival(storyId)).name);
      txt(175,91,b,mint);
    }
    txt(17,104,clear?e.reply1:result?e.tip1:e.brief1);
    txt(17,116,clear?e.reply2:result?e.tip2:e.brief2);
    txt(11,139,"GOAL",mint);txt(51,139,e.target);
    txt(11,152,"GOLD",sun);txt(51,152,e.medal,sun);
    if(result){
      snprintf(b,sizeof b,"P%d   %.2fs   LAP %.2fs   DRIFT %.1fs",field.position,elapsed,field.bestLap,drive.driftSeconds);
      txt(11,166,b,ice);
      snprintf(b,sizeof b,"%s   +$%d",!clear?"TRY AGAIN":storyScore.gold?"GOLD":storyId==7?"BAY SEVEN SAVED":"CLEAR",earned);
      txt(11,180,b,clear?mint:coral,2);
      if(e.goal==Radar||e.goal==Slalom){
        snprintf(b,sizeof b,"%d/3 GATES",storyAttempt.hits);txt(238,183,b);
      }
      touchButton(8,204,120,30,clear?"X: RETRY":"B: BRIEFING");
      touchButton(134,204,178,30,clear?"A: CONTINUE":"A: RETRY",true);
    }else{
      txt(11,166,e.tip1,ice);txt(11,178,e.tip2,ice);
      snprintf(b,sizeof b,"$%d + $%d GOLD",story.done(storyId)?0:e.bonus,story.medalled(storyId)?0:e.bonus/2);
      txt(11,191,b,sun);
      touchButton(8,204,65,30,"< PREV");
      touchButton(78,204,164,30,story.done(storyId)?"A: REPLAY":"A: RACE",true);
      touchButton(247,204,65,30,"NEXT >");
    }
  }
  void storyTick(int dir,bool tap,int x,int y){
    bool result=scene==STORYRESULT;
    if(menuPressed(BUTTON_B)||(tap&&hit(x,y,248,2,68,26))){
      if(!result){leaveRace();return;}
      openStory(storyId);
    }else if(result){
      if(!storyScore.passed&&tap&&hit(x,y,8,204,120,30))openStory(storyId);
      else if(menuPressed(BUTTON_X)||(tap&&hit(x,y,8,204,120,30)))startStory();
      else if(menuPressed(BUTTON_A)||(tap&&hit(x,y,134,204,178,30))){
        if(storyScore.passed)openStory(story.suggest());
        else startStory();
      }
    }else if(menuPressed(BUTTON_A)||(tap&&hit(x,y,78,204,164,30)))startStory();
    else if(tap&&hit(x,y,8,32,304,24)){
      int i=(x-8)/38;
      if(story.unlocked(i))storyId=i;else beep(220);
    }else{
      if(tap&&hit(x,y,8,204,65,30))dir=-1;
      if(tap&&hit(x,y,247,204,65,30))dir=1;
      if(dir)do{storyId=(storyId+dir+K3Story::Count)%K3Story::Count;}while(!story.unlocked(storyId));
    }
    if(scene==STORY||scene==STORYRESULT)storyMenu();
  }
