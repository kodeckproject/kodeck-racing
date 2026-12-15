// Member functions of RacingGame. The effects caps are applied only for world().
  void saveVideo(){
    int flags=(scanRoad?1:0)|(roadDetail?2:0)|(showLight?4:0)|(showProps?8:0)|
              (adaptive?16:0)|(raceMusic?32:0)|(closeCars?64:0)|(trailFX?128:0);
    kodeck.save("r32video",flags);
  }
  void loadVideo(){
    int flags=kodeck.load("r32video",207);
    scanRoad=flags&1;roadDetail=flags&2;showLight=flags&4;showProps=flags&8;
    adaptive=flags&16;raceMusic=flags&32;closeCars=flags&64;trailFX=flags&128;
    K3D::richLight()=showLight;richScenery=showProps;
  }
  void videoAction(int row){
    switch(row){
      case 0:maxQuality();return;
      case 1:
        // Retain full screen size, detailed player, material maps and cached skylines.
        cfg.cap=60;cfg.res=cfg.quality=2;
        cfg.smooth=cfg.roadTex=1;cfg.carTex=0;
        showLight=scanRoad=true;roadDetail=showProps=trailFX=closeCars=adaptive=false;
        if(cfg.raster==K3D::FloatRaster)cfg.raster=K3D::FixedRaster;
        break;
      case 2:adaptive=!adaptive;break;
      case 3:showLight=!showLight;break;
      case 4:showProps=!showProps;break;
      case 5:closeCars=!closeCars;break;
      case 6:scanRoad=!scanRoad;break;
      case 7:roadDetail=!roadDetail;break;
      case 8:trailFX=!trailFX;break;
      case 9:raceMusic=!raceMusic;beep();return;
      default:return;
    }
    K3D::richLight()=showLight;richScenery=showProps;
    apply();clearProfiles();beep();
  }
  void videoMenu(){
    using namespace K3UI;
    auto& g=kodeck.screen;g.fillScreen(ink);
    bars(g,10,7,16,mint);txt(43,8,"RACE SETUP",paper,2);backButton();
    touchButton(8,31,150,26,"MAX QUALITY",videoRow==0);
    touchButton(162,31,150,26,"FAST / 60 CAP",videoRow==1);
    const char* names[]={"Adaptive detail","Body reflections","Trackside detail","Near rival detail",
                         "Road renderer","Surface detail","Tyre trails","Race music"};
    bool states[]={adaptive,showLight,showProps,closeCars,scanRoad,roadDetail,trailFX,raceMusic};
    for(int i=0;i<8;i++){
      int y=61+i*21;
      bool focused=videoRow==i+2;
      g.fillRect(8,y,304,19,focused?edge:slate);
      if(focused)g.fillRect(8,y,3,19,sun);
      txt(17,y+6,names[i]);
      const char* label=i==4?(scanRoad?"SCAN":"CLASSIC"):states[i]?"ON":"OFF";
      touchButton(206,y,106,19,label,states[i]);
    }
    char info[52];snprintf(info,sizeof(info),"%dx%d   CAP %d   %s",80*(cfg.res+2),60*(cfg.res+2),cfg.cap,K3D::rasterName(cfg.raster));
    txt(11,231,info,ice);
  }
  void videoTick(int dx,int dy,bool tap,int x,int y){
    if(menuPressed(BUTTON_B)||(tap&&hit(x,y,248,2,68,26))){scene=SETTINGS;settings();return;}
    if(dy)videoRow=(videoRow+10+dy)%10;
    if(dx&&videoRow<2)videoRow=1-videoRow;
    bool select=menuPressed(BUTTON_A);
    if(tap&&hit(x,y,8,31,304,26)&&(x<158||x>=162)){videoRow=x<158?0:1;select=true;}
    if(tap&&hit(x,y,8,61,304,168)&&(y-61)%21<19){videoRow=2+(y-61)/21;select=true;}
    if(select)videoAction(videoRow);
    videoMenu();
  }

