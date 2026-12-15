#pragma once
#include <Kodeck.h>
#include "Kodeck3D.h"
#include "K3DStudio.h"
#include "K3DCarCache.h"
#include "K3DRace.h"
#include "K3DRivals.h"
#include "K3DStory.h"
#include "K3DPhysics.h"
#include "K3DCareer.h"
#include "K3DNet.h"
#include "K3DMusic.h"
#include "K3DDiagnostics.h"
#include "K3DPresent.h"
#include "K3DSkyCache.h"
#include "K3DScenery.h"
#include "K3DAutoTune.h"
#include "K3DInterface.h"
#include "K3DMap.h"
#include "K3DSurface.h"
#include "K3DPace.h"
#include "K3DCurves.h"
class RacingGame {
  enum Scene { MENU, VIDEO, RACE, PAUSE, SETTINGS, FINISH, GARAGE, TUNING, CAREER, NETMENU, NETRESULT, ENGINEER, TRACKSELECT, AUTOTUNE, STORY, STORYRESULT, STUDIO } scene=MENU, back=MENU;
  struct Config {int volume=35,quality=1,cap=30,bright=200,fx=1,engine=1,fps=0,track=0,res=2,music=1,batteryVolts=0,batteryPercent=0,smooth=0,carTex=0,roadTex=0,raster=1,asyncDMA=1;} cfg;
  float measuredFps=0;
  uint32_t batteryAt=0; bool batterySampled=false; float batteryV=0; int batteryPct=0;
  K3Race::Field field;
  K3Rivals::Detail rivals;
  K3Career::Progress career;
  K3Career::Result careerResult{};
  bool careerRace=false;
  K3Net::Session net;
  bool networkRace=false, radioStarted=false;
  int netRow=0;
  float netFinish=-1, remoteRenderZ=0, remoteRenderX=0;
  bool remoteDraw=false;
  void leaveNetwork(){if(radioStarted)net.leave(kodeck.radio,millis());networkRace=false;remoteDraw=false;leaveRace();}
  void openNetwork(){if(!radioStarted)radioStarted=kodeck.radio.begin("KRACING10",1);if(radioStarted)net.browse(kodeck.radio.id());scene=NETMENU;netRow=0;careerRace=false;networkRace=false;cfg.track=practiceTrack;}
  void localSnapshot(){auto st=style(carId);net.local.z=netFinish>=0?K3Race::Total:distance;net.local.x=lateral;net.local.speed=speed;net.local.yaw=drive.yaw;net.local.finish=netFinish;net.local.car=carId;net.local.color=paint(carId);net.local.rims=st.rim;net.local.flags=(drive.braking?1:0)|(st.kit?2:0)|(st.wing?4:0);}
  void startNetwork(){careerRace=false;networkRace=true;netFinish=-1;remoteDraw=false;cfg.track=net.track;reset();lateral=net.host?-2.1f:2.1f;field.position=net.host?1:2;field.countdown=0;elapsed=0;localSnapshot();}
  void updateRemote(float dt,uint32_t now){if(!net.haveRemote){remoteDraw=false;return;}auto& r=net.remote;float z=r.z+(r.finish<0?r.speed*fminf(.20f,(now-net.lastPeer)*.001f):0);if(!remoteDraw||fabsf(z-remoteRenderZ)>15.f){remoteRenderZ=z;remoteRenderX=r.x;}else{float alpha=fminf(1,dt*14.f);remoteRenderZ+=(z-remoteRenderZ)*alpha;remoteRenderX+=(r.x-remoteRenderX)*alpha;}remoteDraw=true;ai[0].z=remoteRenderZ+K3Race::PlayerZ;ai[0].x=remoteRenderX;ai[0].speed=r.speed;ai[0].type=r.car;ai[0].color=r.color;ai[0].braking=r.flags&1;}
  int rivalCount()const{return networkRace?(remoteDraw?1:0):K3Race::Rivals;}
  void networkMenu(){auto& g=kodeck.screen;g.fillScreen(K3UI::ink);txt(10,9,"WIRELESS DUEL",K3UI::sun,2);backButton();char b[64];
    if(!radioStarted){txt(16,54,"RADIO INIT FAILED",K3UI::sun,2);txt(16,84,"RETURN AND RETRY");return;}
    if(net.mode==K3Net::Lost){txt(16,62,"CONNECTION LOST",K3UI::sun,2);button(91,"SEARCH AGAIN",true);return;}
    if(net.mode==K3Net::Browse){button(42,"CREATE ROOM",netRow==0);txt(16,82,"AVAILABLE ROOMS (1v1)",K3UI::mint);int n=net.roomCount(millis());if(!n)txt(16,109,"Searching nearby consoles...");for(int i=0;i<n;i++){auto r=net.roomAt(i,millis());snprintf(b,sizeof(b),"%04lX  %s",(unsigned long)(r.id&0xffff),K3Tracks::shortName(r.track));button(100+i*31,b,netRow==i+1);}txt(10,229,"STICK / A / TOUCH");return;}
    snprintf(b,sizeof(b),"ROOM %04lX   %s",(unsigned long)((net.host?net.self:net.peer)&0xffff),K3Tracks::shortName(net.track));txt(14,47,b,K3UI::mint);txt(14,75,net.host?"HOST: YOU":"GUEST: YOU");txt(14,95,net.host?(net.ready?"PLAYER 2 READY":"WAITING FOR PLAYER 2"):(net.mode==K3Net::Joining?"JOINING...":"WAITING FOR HOST"));
    if(net.mode==K3Net::Countdown){snprintf(b,sizeof(b),net.rounds?"REMATCH %d":"START IN %d",int(ceilf(net.remaining(millis()))));txt(73,134,b,K3UI::sun,2);}else if(net.host&&net.ready)button(129,"START DUEL",true);txt(10,218,"3 LAPS | NO AI | GHOST CONTACT");}
  void networkResult(){
    using namespace K3UI;
    auto& g=kodeck.screen;g.fillScreen(ink);char b[64];
    bool both=netFinish>=0&&net.haveRemote&&net.remote.finish>=0;
    int pos=both?net.place(distance,netFinish):0;
    const char* title=both?(pos==0?"DRAW":pos==1?"VICTORY":"SECOND PLACE"):
                      (net.mode==K3Net::Lost?"DISCONNECTED":"WAITING FOR RIVAL");
    bars(g,10,8,15,mint);txt(43,8,"WIRELESS DUEL",paper,2);
    snprintf(b,sizeof(b),"RACE %lu",static_cast<unsigned long>(net.rounds+1));
    txt(245,11,b,ice);
    tab(g,0,33,295,31,pos==1?mint:slate);txt(18,41,title,pos==1?ink:sun,2);
    txt(18,79,"YOU",ice);txt(169,79,"RIVAL",ice);
    if(netFinish>=0)snprintf(b,sizeof(b),"%.2f S",netFinish);else strcpy(b,"--");
    txt(18,95,b,paper,2);
    if(net.haveRemote&&net.remote.finish>=0)snprintf(b,sizeof(b),"%.2f S",net.remote.finish);else strcpy(b,"--");
    txt(169,95,b,paper,2);
    if(both){
      snprintf(b,sizeof(b),"GAP %.3f S   %s",fabsf(netFinish-net.remote.finish),K3Tracks::name(net.track));
      txt(18,122,b,mint);
    }else txt(18,122,net.mode==K3Net::Lost?"LINK LOST":"FINISH TIMES SYNCING",ice);
    if(net.canReplay())button(149,net.again?"VOTE SENT":net.peerAgain?"ACCEPT REMATCH":"A: REMATCH",!net.again);
    else txt(40,157,net.mode==K3Net::Lost?"SESSION ENDED":both?"RIVAL ON LEGACY VERSION":"KEEP BOTH CONSOLES CONNECTED",ice);
    button(193,"B: LEAVE",!net.canReplay());txt(40,229,"WIRELESS RACES PAY NO CREDITS",ice);
  }
  void duelStatus(uint32_t now){
    char label[32];
    if(!net.haveRemote||now-net.lastPeer>450)strcpy(label,"SYNC...");
    else{
      float gap=distance-remoteRenderZ;
      snprintf(label,sizeof(label),"%s %.0f M",gap>=0?"LEAD":"BACK",fabsf(gap));
    }
    K3UI::tab(kodeck.screen,96,0,128,22,K3UI::ink);
    txt(157-int(strlen(label))*3,7,label,K3UI::mint);
  }

  int careerRow=0, practiceTrack=0;
  void saveCareer(){kodeck.save("r7career",career.pack());}
  void openCareer(){scene=CAREER;careerRow=0;careerRace=false;cfg.track=practiceTrack;}
  void startCareer(){careerRace=true;cfg.track=career.track();careerResult={};reset();}
  void leaveRace(){storyRace=careerRace=false;cfg.track=practiceTrack;scene=MENU;menuItem=0;}

  K3Physics::Drive drive;
  K3Race::Rival (&ai)[K3Race::Rivals]=field.ai;
  struct CarSpec {const char* name; uint16_t color; int price; float vmax,accel,grip,brake,offroad;};
  const CarSpec& spec(int i) const {
    static const CarSpec a[]={
      {"VORTEX GT",0xFB42,0,60,17,1.00f,43,23},
      {"NEON R",0x365F,800,57,19,1.18f,46,26},
      {"TITAN V8",0xE986,1250,62,21,.85f,41,20},
      {"RALLY X",0x4DC6,1700,54,18,1.22f,48,38},
      {"PHANTOM RS",0xEF7D,3200,69,20,1.14f,49,22}};
    return a[i];
  }
  int credits=0, owned=1, carId=0, previewCar=0, garageRow=0, earned=0;
  int upgrades[5][7]={};
  // One packed value per visual part: low bits selected style, high bits owned mask.
  int styleOwned[5][4]={},styleEquipped[5][4]={};
  int tuneRow=0,tuneChoice=0;
  int styleCount(int p) const{return p<2?6:2;}
  int stylePrice(int p,int v) const {static const int prices[]={100,180,450,380};return v?prices[p]+(p<2?30*(v-1):0):0;}
  const char* styleName(int p,int v) const {static const char* names[4][6]={{"FACTORY","RED","BLUE","WHITE","GREEN","BLACK"},{"SILVER","GOLD","WHITE","GUNMETAL","BLUE","BRONZE"},{"STOCK","STREET KIT"},{"STOCK","GT WING"}};return names[p][v];}
  uint16_t paint(int c) const {static const uint16_t colors[]={0,0xF986,0x24DF,0xF79E,0x47A7,0x2946};int v=styleEquipped[c][0];return v?colors[v]:spec(c).color;}
  K3D::Style style(int c) const {static const uint16_t rims[]={0,0xDE65,0xEF7D,0x52AA,0x44BF,0xBC46};return {rims[styleEquipped[c][1]],styleEquipped[c][2]!=0,styleEquipped[c][3]!=0};}
  void styleKey(char* key,int car,int p){snprintf(key,12,"rc%cs%c",'0'+car,'0'+p);}
  void saveStyle(int c,int p){char key[12];styleKey(key,c,p);kodeck.save(key,(styleOwned[c][p]<<3)|styleEquipped[c][p]);}
  bool hasStyle(int c,int p,int v) const{return (styleOwned[c][p]&(1<<v))!=0;}
  void chooseTuneRow(int row){tuneRow=row;tuneChoice=row>=3?styleEquipped[previewCar][row-3]:0;}
  void openTuning(){scene=TUNING;chooseTuneRow(0);}

  const char* upgradeName(int i) const {static const char* names[]={"Engine","Turbo","Tires","Brakes","Gearbox","Suspension","Weight"};return names[i];}
  int upgradePrice(int i,int level) const {static const int base[]={140,180,120,100,170,160,200};return base[i]*(level+1);}
  bool isOwned(int i) const {return (owned & (1<<i))!=0;}
  void upgradeKey(char* key,int car,int part){snprintf(key,12,"rc%cu%c",'0'+car,'0'+part);}
  float statSpeed(int i) const{return spec(i).vmax+upgrades[i][1]*2.f+(styleEquipped[i][2]?1.f:0);}
  float statAccel(int i) const{return (spec(i).accel+upgrades[i][0]*1.4f+upgrades[i][4]*.45f)*(1.f+upgrades[i][6]*.035f);}
  float statGrip(int i) const{return spec(i).grip+upgrades[i][2]*.075f+upgrades[i][5]*.035f+(styleEquipped[i][3]?.035f:0);}
  float statBrake(int i) const{return (spec(i).brake+upgrades[i][3]*3.5f)*(1.f+upgrades[i][6]*.025f);}
  LGFX_Sprite lowBuffer;
  int renderRes=-1;
  uint32_t renderUs=0, worldTriangles=0;
  K3Diag::Window profile;
  K3Cycle::Window cycleProfile;
  bool cyclePage=false;
  void clearProfiles(){governor.reset();profile.clear();cycleProfile.clear();}
  K3Diag::Sample lastSample{};
  bool engineeringOverlay=false, resolutionFallback=false, stagePage=false;
  bool envParallel=true, roadParallel=false;
  bool richScenery=true;
  bool scanRoad=true,roadDetail=true,showLight=true,showProps=true;
  bool raceMusic=false,adaptive=false,closeCars=true,trailFX=true;
  int videoRow=0;
  K3Pace::Governor governor;
  int relief()const{return adaptive&&scene==RACE?governor.level:0;}
  #include "K3DVideoMenu.h"

  K3Auto::Tune autoTune;
  int tuneSavedCap=30;
  bool tuneApplied=false;
  uint32_t heapFree=0, heapMin=0, psramFree=0, psramTotal=0;
  void memoryStats(){
#if defined(ARDUINO_ARCH_ESP32)
    heapFree=ESP.getFreeHeap();heapMin=ESP.getMinFreeHeap();psramFree=ESP.getFreePsram();psramTotal=ESP.getPsramSize();
#endif
  }
  void engineerMenu(){auto& g=kodeck.screen;g.fillScreen(K3UI::ink);txt(9,8,"ENGINEER 3.2",K3UI::sun,2);touchButton(176,2,70,26,cyclePage?"TOTAL":stagePage?"CYCLES":"STAGES");backButton();auto a=profile.average();char b[64];
    if(cyclePage){auto c=cycleProfile.average();
      snprintf(b,sizeof(b),"%u frames | %s",cycleProfile.count,K3Cycle::enabled()?"ON":"OFF");txt(12,35,b,K3UI::mint,2);
      touchButton(220,32,92,25,K3Cycle::enabled()?"CYC ON":"CYC OFF",K3Cycle::enabled());
#if defined(ARDUINO_ARCH_ESP32)
      snprintf(b,sizeof(b),"CPU %u MHz | kcycles/frame",unsigned(ESP.getCpuFreqMHz()));txt(12,61,b);
#else
      txt(12,61,"Host time (us/frame)");
#endif
      txt(12,78,"Stage");txt(158,78,"CORE 0");txt(239,78,"CORE 1");
      const char* labels[]={"Sky","Road prep","Road draw","Props","Vertices","Face setup","Raster","Composite"};
      for(unsigned i=0;i<K3Cycle::Count;i++){int y=93+14*i;txt(12,y,labels[i]);snprintf(b,sizeof(b),"%.1f",c.core[0][i]/1000.f);txt(158,y,b);snprintf(b,sizeof(b),"%.1f",c.core[1][i]/1000.f);txt(239,y,b);}
      touchButton(8,215,156,24,engineeringOverlay?"A: OVERLAY ON":"A: OVERLAY OFF",engineeringOverlay);touchButton(170,215,142,24,"X: CLEAR");return;}
    if(stagePage){snprintf(b,sizeof(b),"%s | %u frames",K3D::rasterName(cfg.raster),profile.count);txt(12,35,b,K3UI::mint,2);touchButton(220,32,92,25,cfg.asyncDMA==2?"DMA FLIP":cfg.asyncDMA?"DMA COPY":"DMA OFF",cfg.asyncDMA);
      snprintf(b,sizeof(b),"Sky %.2f ms",a.sky/1000.f);txt(12,62,b);
      snprintf(b,sizeof(b),"Road+props %.2f ms",(a.road>=a.car?a.road-a.car:0)/1000.f);txt(12,78,b);touchButton(220,70,92,19,envParallel?"ENV ON":"ENV OFF",envParallel);
      snprintf(b,sizeof(b),scanEnabled()?"  Scan %.2f | E%u R%u":"  Tex %.2f | E%u R%u",a.tex/1000.f,unsigned((a.env+5)/10),unsigned((a.roadSplit+5)/10));txt(12,94,b);
      snprintf(b,sizeof(b),"Cars %.2f | V%.2f ms",a.car/1000.f,a.project/1000.f);txt(12,110,b);
      snprintf(b,sizeof(b),"  Mesh/lighting/raster %.2f ms",(a.car>=a.blit?a.car-a.blit:0)/1000.f);txt(12,126,b);
      snprintf(b,sizeof(b),"  Car composite %.2f ms",a.blit/1000.f);txt(12,142,b);
      snprintf(b,sizeof(b),"Sky hit %u%% | P%.1f",unsigned((a.skyHit+5)/10),a.prep/1000.f);txt(12,158,b);if(cfg.raster==K3D::TurboRaster)touchButton(220,150,92,19,K3D::fastRasterEnabled()?"OPT ON":"OPT OFF",K3D::fastRasterEnabled());
      snprintf(b,sizeof(b),"3D %.2f | SHOW %.2f ms",a.world/1000.f,a.present/1000.f);txt(12,174,b);
      snprintf(b,sizeof(b),"DMA %u%% F%u W%.1f C%.1f S%.1f",unsigned((a.async+5)/10),unsigned((a.flip+5)/10),a.dmaWait/1000.f,a.dmaCopy/1000.f,a.dmaSubmit/1000.f);txt(12,186,b);
      if(cfg.raster==K3D::TurboRaster){auto& tile=K3D::depthTile();snprintf(b,sizeof(b),"%s | split %u%% | blk %u%%",tile.internal?"Z-SRAM":"EXT",unsigned((a.parallel+5)/10),unsigned((a.block+5)/10));txt(12,198,b,0xBDF7);touchButton(220,194,92,19,K3D::blockActive()?"BLK ON":"BLK OFF",K3D::blockActive());}else {snprintf(b,sizeof(b),"Direct FB %u%% | Tile %s",unsigned((a.raw+5)/10),K3D::depthTile().internal?"Z-SRAM":"EXT/HEAP");txt(12,198,b,0xBDF7);}
      touchButton(8,215,156,24,engineeringOverlay?"A: OVERLAY ON":"A: OVERLAY OFF",engineeringOverlay);touchButton(170,215,142,24,"X: CLEAR");return;}
    snprintf(b,sizeof(b),"FPS %.1f  |  CAP %d",a.logic+a.present?1000000.f/(a.logic+a.present):0.f,cfg.cap);txt(12,35,b,K3UI::mint,2);
    snprintf(b,sizeof(b),"Frame avg %.2f / max %.2f ms",(a.logic+a.present)/1000.f,profile.worst()/1000.f);txt(12,62,b);
    snprintf(b,sizeof(b),"Game+draw %.2f ms",a.logic/1000.f);txt(12,77,b);
    snprintf(b,sizeof(b),"Show+wait %.2f ms",a.present/1000.f);txt(12,92,b);
    snprintf(b,sizeof(b),"3D %.2f ms  |  Tri %lu",a.world/1000.f,(unsigned long)a.triangles);txt(12,107,b);
    snprintf(b,sizeof(b),"Render %dx%d  RGB565",80*(renderRes+2),60*(renderRes+2));txt(12,122,b);
    snprintf(b,sizeof(b),"Buffers %u KiB%s",150u+(renderRes<2?unsigned(80*(renderRes+2)*60*(renderRes+2)*2/1024):0),resolutionFallback?" FALLBACK":"");txt(12,137,b);
    snprintf(b,sizeof(b),"Heap %lu / min %lu KiB",(unsigned long)(heapFree/1024),(unsigned long)(heapMin/1024));txt(12,152,b);
    snprintf(b,sizeof(b),"PSRAM %lu / %lu KiB free",(unsigned long)(psramFree/1024),(unsigned long)(psramTotal/1024));txt(12,167,b);
    snprintf(b,sizeof(b),"Radio %s  |  Drops %lu",radioStarted?"ON":"OFF",(unsigned long)(radioStarted?kodeck.radio.lost():0));txt(12,182,b);
    snprintf(b,sizeof(b),"P95 %.1f ms | %s %d",profile.p95()/1000.f,adaptive?"AUTO":"LOCK",int(governor.level));txt(12,200,b,0xBDF7);touchButton(220,190,92,22,"AUTO TUNE");touchButton(220,173,92,16,roadParallel?"ROAD ON":"ROAD OFF",roadParallel);touchButton(8,215,156,24,engineeringOverlay?"A: OVERLAY ON":"A: OVERLAY OFF",engineeringOverlay);touchButton(170,215,142,24,"X: CLEAR");
  }
  // Reuse LovyanGFX at a genuinely lower pixel resolution; game/HUD keep logical 320x240 coordinates.
  K3D::RawRows rawRows;
  K3D::SkyCache skyCache;
  K3D::CarCache carCache;
  K3Rivals::LastImage opponentImage[K3Race::Rivals];
  void prepareRawRows(){rawRows={};
#if defined(ARDUINO_ARCH_ESP32) || defined(K3D_TEST_RAW)
    if(cfg.raster==K3D::FloatRaster)return;
    auto& g=renderRes==2?kodeck.screen:lowBuffer;
    int w=80*(renderRes+2),h=60*(renderRes+2);
    if(g.getRotation()!=0||g.width()!=w||g.height()!=h||g.bufferLength()!=size_t(w)*h*2||!g.getBuffer()||(uintptr_t(g.getBuffer())&1u))return;
    auto* p=static_cast<uint16_t*>(g.getBuffer());
    // Verify first two columns AND row stride, plus the RGB565 byte order.
    // The full world redraw immediately replaces the three probe pixels.
    g.fillRect(0,0,1,1,uint16_t(0x12a7));g.fillRect(1,0,1,1,uint16_t(0x39c2));g.fillRect(0,1,1,1,uint16_t(0xe4b5));
    bool native=p[0]==0x12a7&&p[1]==0x39c2&&p[w]==0xe4b5;
    bool swapped=p[0]==K3D::swap565(0x12a7)&&p[1]==K3D::swap565(0x39c2)&&p[w]==K3D::swap565(0xe4b5);
    if(native||swapped){rawRows.ptr=p;rawRows.w=w;rawRows.h=h;rawRows.swap=swapped;rawRows.internal=K3D::isInternal(p);}
#endif
  }
  struct Canvas {
    LGFX_Sprite& g; int n; uint32_t* triangles; const K3D::RawRows* raw; bool* rawFailure;
    int sc(int v) const {return v*n/4;}
    void fillScreen(uint16_t c){if(!raw||!raw->fill(0,0,80*n,60*n,c))g.fillScreen(c);}
    void meshSpan(int x,int y,int w,uint16_t c){if(!raw||!raw->fill(x,y,w,1,c)){if(rawFailure)*rawFailure=true;else g.fillRect(x,y,w,1,c);}}
    void meshRow(int x,int y,int w,const uint16_t* p){if(!raw||!raw->write(x,y,w,p)){if(rawFailure)*rawFailure=true;else K3D::push565(g,x,y,w,p);}}
    const K3D::RawRows* meshRaw()const{return raw;}
    void meshCount(uint32_t count){*triangles+=count;}
    void fillRect(int x,int y,int w,int h,uint16_t c){if(w<=0||h<=0)return;int a=sc(x),b=sc(y),ww=max(1,sc(x+w)-a),hh=max(1,sc(y+h)-b);if(!raw||!raw->fill(a,b,ww,hh,c)){if(rawFailure)*rawFailure=true;else g.fillRect(a,b,ww,hh,c);}}
    void fillTriangle(int x,int y,int a,int b,int u,int v,uint16_t c){++*triangles;if(!raw||!K3D::flatTriangle(*raw,sc(x),sc(y),sc(a),sc(b),sc(u),sc(v),c)){if(rawFailure){if(max(y,max(b,v))>=0&&min(y,min(b,v))<240&&max(x,max(a,u))>=0&&min(x,min(a,u))<320)*rawFailure=true;}else g.fillTriangle(sc(x),sc(y),sc(a),sc(b),sc(u),sc(v),c);}}
    void fillCircle(int x,int y,int r,uint16_t c){g.fillCircle(sc(x),sc(y),max(1,sc(r)),c);}
  };
  Canvas canvas(){return renderRes==2?Canvas{kodeck.screen,4,&worldTriangles,&rawRows,nullptr}:Canvas{lowBuffer,renderRes+2,&worldTriangles,&rawRows,nullptr};}
  void applyResolution(){
    if(renderRes==cfg.res)return;
    clearProfiles();
    lowBuffer.deleteSprite();renderRes=2;resolutionFallback=false;
    if(cfg.res<2){
      lowBuffer.setColorDepth(16);lowBuffer.setPsram(psramFound());
      int w=80*(cfg.res+2), h=60*(cfg.res+2);
      if(!lowBuffer.createSprite(w,h)){lowBuffer.setPsram(false);if(!lowBuffer.createSprite(w,h)){cfg.res=2;resolutionFallback=true;return;}}
      lowBuffer.setPivot(w/2,h/2);renderRes=cfg.res;
    }
  }
  void world(){
    K3D::richLight()=showLight&&relief()<3;
    richScenery=showProps&&relief()<2;
    K3Cycle::begin(scene==RACE);worldTriangles=0;K3D::rasterMode()=cfg.raster;auto& p=K3D::renderStages();p={};uint32_t t=micros();prepareRawRows();p.raw=rawRows.ptr?1000:0;frameCenter=center(distance);frameSlope=slope(distance);auto& plan=roadPlan();plan.count=0;uint32_t prepUs=0;
    auto prepare=[&](){K3Cycle::Scope cycles(K3Cycle::RoadPrep);uint32_t t0=micros();prepareRoad(plan);prepUs=micros()-t0;};
    auto drawSky=[&](){K3Cycle::Scope cycles(K3Cycle::Sky);uint32_t t0=micros();sky();p.sky=micros()-t0;};
    uint32_t u=micros();bool parallel=false;
    if(envParallel&&rawRows.ptr&&cfg.raster!=K3D::FloatRaster&&cfg.quality>0)parallel=K3D::runBands(drawSky,prepare);else{drawSky();prepare();}
    uint32_t overlap=micros()-u;p.env=parallel?1000:0;p.prep=prepUs;
    u=micros();road(plan);p.road=micros()-u+(overlap>p.sky?overlap-p.sky:0);speedEffects();if(renderRes<2){u=micros();float zoom=4.f/(renderRes+2);lowBuffer.pushRotateZoom(&kodeck.screen,160,120,0,zoom,zoom);p.scale=micros()-u;}renderUs=micros()-t;rawRows={};K3D::richLight()=showLight;richScenery=showProps;}

  float distance=0, speed=0, lateral=0, steer=0, elapsed=0, best=0, crash=0;
  int passed=0, selected=0, menuItem=0, trackRow=0; bool touchWas=false, stickWas=false, sideWas=false, menuInputBlocked=false;
  uint32_t last=0,lastSound=0; static constexpr float length=K3Race::Total, focal=215.f, roadWidth=4.8f, cameraHeight=1.95f;
  static constexpr int horizon=96;
  uint16_t rgb(int r,int g,int b){return K3D::rgb(r,g,b);}
  float clamp(float a,float lo,float hi){return fminf(hi,fmaxf(lo,a));}
  const char* trackName(){return K3Tracks::name(cfg.track);}
  float center(float z){
#ifdef K3D_ANALYTIC_ROAD
    return K3Race::center(z,cfg.track);
#else
    return K3Curves::center(z,cfg.track);
#endif
  }
  float slope(float z){return K3Race::slope(z,cfg.track);}
  float frameCenter=0,frameSlope=0;
  float localX(float z){return center(z)-frameCenter-frameSlope*(z-distance)-lateral;}
  K3D::Point proj(float x,float y,float z){return K3D::project({x,y-cameraHeight,z},focal,horizon);}
  void apply(){K3D::rasterMode()=cfg.raster;if(cfg.raster!=K3D::TurboRaster){K3D::preparedQueue().release();K3D::blockScratch().release();K3D::stripeSetup(true);}applyResolution();kodeck.setFps(cfg.cap);kodeck.brightness(cfg.bright);kodeck.sound.setVolume(cfg.volume/100.f);kodeck.sound.mute(cfg.volume==0);}
  K3Music::Sequencer music;uint32_t fxUntil=0;
  void persist(){saveVideo();kodeck.save("r18raster",cfg.raster);kodeck.save("r17smooth",cfg.smooth);kodeck.save("r17cartex",cfg.carTex);kodeck.save("r17roadtex",cfg.roadTex);kodeck.save("rbatv",cfg.batteryVolts);kodeck.save("rbatpct",cfg.batteryPercent);kodeck.save("r9music",cfg.music);kodeck.save("rvol",cfg.volume);kodeck.save("rquality",cfg.quality);kodeck.save("rcap",cfg.cap);kodeck.save("rbright",cfg.bright);kodeck.save("rfx",cfg.fx);kodeck.save("rengine",cfg.engine);kodeck.save("rfps",cfg.fps);kodeck.save("rtrack",practiceTrack);kodeck.save("rres",cfg.res);}
  void beep(float hz=660){if(cfg.fx&&cfg.volume){kodeck.sound.beep(hz,65,.4f);fxUntil=millis()+95;}}
  void silence(){kodeck.sound.stop();music.reset();}
  #include "K3DStoryUI.h"
  void reset(){rivals.reset();for(auto& image:opponentImage)image.valid=false;clearProfiles();silence();distance=speed=lateral=steer=elapsed=crash=0;drive.reset();passed=0;earned=0;last=millis();best=kodeck.load(K3Tracks::recordKey(cfg.track),0)/1000.f;
    field.reset();for(int i=0;i<K3Race::Rivals;i++){ai[i].type=(i+1)%5;ai[i].color=spec(ai[i].type).color;if(!storyRace)ai[i].base*=K3Career::aiScale(career.difficulty);}
    if(storyRace)storyGrid();
    scene=RACE;lastSound=0;}
  void txt(int x,int y,const char* s,uint16_t c=0xFFFF,int size=1){auto& g=kodeck.screen;g.setTextSize(size);g.setTextColor(c);g.setCursor(x,y);g.print(s);}
  void button(int y,const char* s,bool on){
    using namespace K3UI;
    auto& g=kodeck.screen;
    tab(g,38,y,244,30,on?mint:slate);
    g.fillRect(38,y,3,30,on?paper:edge);
    int size=strlen(s)>18?1:2;
    txt(50,y+(30-8*size)/2,s,on?ink:paper,size);
    if(on&&strlen(s)<17)bars(g,246,y+9,12,ink);
  }
  static bool hit(int x,int y,int l,int t,int w,int h){return x>=l&&x<l+w&&y>=t&&y<t+h;}
  bool menuPressed(KodeckButton b){return !menuInputBlocked&&kodeck.pressed(b);}
  void touchButton(int x,int y,int w,int h,const char* label,bool active=false){
    using namespace K3UI;
    auto& g=kodeck.screen;
    bool solid=active&&(w<96||h>=25);
    g.fillRect(x,y,w,h,solid?mint:active?0x124c:edge);
    g.fillRect(x,y+h-1,w,1,active?0x2573:slate);
    int tx=x+(w-int(strlen(label))*6)/2,ty=y+(h-8)/2;
    uint16_t color=solid?ink:active?mint:paper;
    if(!strcmp(label,"<")||!strcmp(label,">")){
      int mid=x+w/2,d=label[0]=='<'?1:-1;
      for(int i=0;i<2;i++){
        g.drawLine(mid-2*d+i,y+h/2,mid+2*d+i,y+h/2-4,color);
        g.drawLine(mid-2*d+i,y+h/2,mid+2*d+i,y+h/2+4,color);
      }
    }else txt(tx,ty,label,color);
  }
  bool fullQuality()const{return cfg.quality==2&&cfg.res==2&&cfg.smooth&&cfg.carTex&&cfg.roadTex&&showLight&&showProps&&scanRoad&&roadDetail&&closeCars&&trailFX&&!adaptive;}
  void maxQuality(){
    cfg.quality=cfg.res=2;
    cfg.smooth=cfg.carTex=cfg.roadTex=1;
    showLight=showProps=scanRoad=roadDetail=closeCars=trailFX=true;adaptive=false;
    K3D::richLight()=richScenery=true;
    apply();clearProfiles();beep();
  }
  void backButton(){touchButton(248,2,68,26,"B: BACK");}
  void settings(){auto& g=kodeck.screen;g.fillScreen(K3UI::ink);txt(12,7,"SETTINGS",0xFFFF,2);touchButton(110,2,43,26,selected>=9?"MAIN":"GFX+",selected>=9);touchButton(156,2,70,26,"X: DIAG");backButton();if(selected>=9){touchButton(8,32,84,29,"Y: MAX",fullQuality());touchButton(96,32,60,29,"R: SETUP");touchButton(160,32,152,29,K3D::rasterName(cfg.raster),selected==14);const char* extra[]={"Battery voltage","Battery charge","Smooth shading","Car textures","Road texture"};int states[]={cfg.batteryVolts,cfg.batteryPercent,cfg.smooth,cfg.carTex,cfg.roadTex};for(int i=9;i<=13;i++){int y=66+(i-9)*34;bool on=states[i-9];g.fillRoundRect(8,y,304,29,4,i==selected?K3UI::edge:K3UI::slate);txt(16,y+10,extra[i-9]);touchButton(160,y,152,29,on?"[x] ON":"[ ] OFF",on);}return;}const char* names[]={"Volume","Graphics","Resolution","FPS limit","Brightness","Sound FX","Engine sound","FPS counter","Menu music"};char val[32];for(int i=0;i<9;i++){int y=31+i*23;g.fillRoundRect(8,y,304,21,4,i==selected?K3UI::edge:K3UI::slate);txt(16,y+6,names[i]);switch(i){case 0:snprintf(val,sizeof(val),"%d%%",cfg.volume);break;case 1:snprintf(val,sizeof(val),"%s",cfg.quality==0?"LOW":cfg.quality==1?"MEDIUM":"HIGH");break;case 2:snprintf(val,sizeof(val),"%dx%d",80*(cfg.res+2),60*(cfg.res+2));break;case 3:snprintf(val,sizeof(val),"%d",cfg.cap);break;case 4:snprintf(val,sizeof(val),"%d%%",cfg.bright*100/255);break;case 5:snprintf(val,sizeof(val),"%s",cfg.fx?"ON":"OFF");break;case 6:snprintf(val,sizeof(val),"%s",cfg.engine?"ON":"OFF");break;case 7:snprintf(val,sizeof(val),"%s",cfg.fps?"ON":"OFF");break;default:snprintf(val,sizeof(val),"%s",cfg.music?"ON":"OFF");}if(i<5){touchButton(160,y,42,21,"-");touchButton(205,y,63,21,val,true);touchButton(271,y,41,21,"+");}else touchButton(160,y,152,21,val,!strcmp(val,"ON"));}}
  void change(int d){switch(selected){case 0:cfg.volume=int(clamp(cfg.volume+5*d,0,100));break;case 1:cfg.quality=(cfg.quality+d+3)%3;clearProfiles();break;case 2:cfg.res=(cfg.res+d+3)%3;break;case 3:{clearProfiles();int v=cfg.cap==20?0:cfg.cap==30?1:cfg.cap==45?2:3;const int a[]={20,30,45,60};cfg.cap=a[(v+d+4)%4];break;}case 4:cfg.bright=int(clamp(cfg.bright+20*d,40,255));break;case 5:cfg.fx=!cfg.fx;break;case 6:cfg.engine=!cfg.engine;break;case 7:cfg.fps=!cfg.fps;break;case 8:cfg.music=!cfg.music;if(!cfg.music)silence();break;case 9:cfg.batteryVolts=!cfg.batteryVolts;batterySampled=false;beep();return;case 10:cfg.batteryPercent=!cfg.batteryPercent;batterySampled=false;beep();return;case 11:cfg.smooth=!cfg.smooth;if(!cfg.smooth)cfg.carTex=0;clearProfiles();break;case 12:cfg.carTex=!cfg.carTex;if(cfg.carTex)cfg.smooth=1;clearProfiles();break;case 13:cfg.roadTex=!cfg.roadTex;clearProfiles();break;case 14:cfg.raster=(cfg.raster+d+4)%4;clearProfiles();break;}apply();beep();}
  uint16_t hazeColor(){
    static constexpr uint16_t mist[]={
      K3Scenery::color(0xc68694),K3Scenery::color(0xf6a867),K3Scenery::color(0x594577),
      K3Scenery::color(0xb9dbef),K3Scenery::color(0x96b694)
    };
    return mist[cfg.track];
  }
  float hazeAt(float z){return cfg.quality==0?0.f:clamp((z-30.f)/201.f,0,.78f);}
  uint16_t haze(uint16_t c,float z){if(cfg.quality==0||z<=30.f)return c;return K3D::mix(c,hazeColor(),hazeAt(z));}
  uint32_t hash(uint32_t n){return K3Scenery::seed(n);}
  void sky(){
    auto g=canvas();
    // One quantized angle feeds all layers. Even Desert Run stays within
    // the 64 cached entries over its full range of camera directions.
    int angle=int(frameSlope*(cfg.quality?36:14));
    K3D::SkyKey key{cfg.track,cfg.quality,80*g.n,g.sc(horizon),angle/3,angle/2,angle,angle*3/4,rawRows.swap};
    if(rawRows.ptr&&skyCache.restore(key,rawRows.ptr))K3D::renderStages().skyHit=1000;
    else{
      K3Scenery::Panorama<Canvas>(g,key,horizon).draw();
      if(rawRows.ptr)skyCache.store(key,rawRows.ptr);
    }
    // The road pass overwrites the ground from its far endpoint down.
    int groundRows=cfg.raster==K3D::FloatRaster?240-horizon:proj(0,0,cfg.quality==0?120.f:cfg.quality==1?175.f:225.f).y-horizon;
    g.fillRect(0,horizon,320,groundRows,cfg.track==0?rgb(84,91,137):hazeColor());
  }
  // Composite a rounded contact patch on the existing road. The long lens
  // used by the chase camera puts the rear axle near row 197 at full size.
  void playerShadow(Canvas& g,float yaw){
    if(cfg.quality==0)return;
    const int dx=K3D::fastRound(-66.f*sinf(yaw));
    const int end=carId==3?205:carId==2?211:209;
    if(!g.raw||!g.raw->ptr){
      for(int y=170;y<end;y++){
        int half=47+(y-170)/3-max(0,y-end+6)*3;
        g.fillRect(160+dx-half,y,half*2,1,rgb(20,21,29));
      }
      return;
    }
    const auto& buf=*g.raw;
    for(int y=g.sc(169);y<g.sc(end+5);y++){
      int row=y*4/g.n;
      int cx=g.sc(160+dx*(row-170)/32);
      int r=g.sc(50+(row-169)/3-max(0,row-end+5)*2+int(fabsf(yaw)*21.f));
      int soft=max(1,g.sc(13));
      int cover=min(26,min((row-168)*3,(end+5-row)*3));
      uint16_t* out=buf.ptr+y*buf.w;
      for(int i=max(0,cx-r);i<min(buf.w,cx+r);i++){
        int edge=r-abs(i-cx);
        unsigned scale=32-(edge>=soft?cover:cover*edge/soft);
        uint32_t c=buf.swap?K3D::swap565(out[i]):out[i];
        uint32_t packed=((c|(c<<16))&0x07e0f81fu)*scale;
        packed=(packed>>5)&0x07e0f81fu;
        uint16_t v=uint16_t(packed|(packed>>16));out[i]=buf.swap?K3D::swap565(v):v;
      }
    }
  }
  void shadow(Canvas&g,float x,float z,float yaw=0.f){
    if(cfg.quality==0||z<3)return; // flat ground footprint, no expensive per-pixel alpha
    float sn=sinf(yaw),cs=cosf(yaw);K3D::Point p[8];
    const float xx[]={-1.1f,-.7f,.7f,1.1f,1.1f,.7f,-.7f,-1.1f};
    const float zz[]={-1.65f,-2.f,-2.f,-1.65f,1.65f,2.f,2.f,1.65f};
    for(int i=0;i<8;i++){float d=z+zz[i]*cs-xx[i]*sn;if(d<2.6f)return;p[i]=proj(x+xx[i]*cs+zz[i]*sn,.015f,d);}
    auto c=proj(x,0,z);uint16_t col=haze(rgb(32,34,41),z);for(int i=0;i<8;i++)g.fillTriangle(c.x,c.y,p[i].x,p[i].y,p[(i+1)%8].x,p[(i+1)%8].y,col);
  }
  void scenery(Canvas& g,int index,float z){
    index%=200;
    int side=(index&1)?1:-1;
    const uint32_t variation=hash(index+724);
    const float centerX=localX(distance+z);
    const int h=max(2,int(3.8f*focal/z));
    if(richScenery){
      // Check signed curvature at a fixed lap station ten metres beyond
      // the board. The camera, elapsed time and steering cannot flip it.
      int turn=0;
      if(index&1){
        float station=index*12.f+10.f;
        float bend=center(station-16.f)+center(station+16.f)-2.f*center(station);
        static constexpr float threshold[]={.90f,1.35f,.74f,.72f,1.05f};
        if(fabsf(bend)>threshold[cfg.track])turn=bend<0?-1:1;
      }
      if(turn)side=turn; // leave a clear view of the sign on the outside
      if(cfg.track&&h>=18){
        auto v=proj(centerX-side*(8.4f+float((variation>>5)&3)*.65f),0,z);
        K3Scenery::verge(g,cfg.track,v.x,v.y,h,-side,variation);
      }
      if(h<14){
        // Keep the side assignment even when the panel is too small to draw.
      }else if(turn){
        auto sign=proj(centerX-turn*(roadWidth+1.53f),0,z);
        K3Scenery::chevron(g,cfg.track,sign.x,sign.y,h,turn);
      }else if((cfg.track==0||cfg.track==3)&&(index&3)==2){
        // Narrow race pennants and paired checker blocks in the course colours.
        auto flag=proj(centerX-side*(roadWidth+1.17f),0,z);
        int x=flag.x,y=flag.y-h*3/4,w=max(2,h/6);
        if(x>=-w&&x<320+w){
          int left=x-(side>0?w:0);
          uint16_t race=cfg.track==0?rgb(233,66,97):rgb(26,107,196);
          g.fillRect(x,y,max(1,h/40),h*3/4-(cfg.track==0?h/6:0),rgb(59,55,80));
          g.fillRect(left,y,w,h/3,race);
          g.fillTriangle(left,y+h/3,left+w-1,y+h/3,x,y+h*2/5,race);
          g.fillRect(left,y+w/2,w/2,w/2,0xffff);
          g.fillRect(left+w/2,y+w,w/2,w/2,0xffff);
        }
      }else if(index%3==1){
        auto b=proj(centerX-side*5.7f,0,z);
        if(b.x>=-h/3&&b.x<320+h/3){
          int w=max(2,h/13),bh=h/3;
          if(cfg.track==0)b.y-=h/6;
          g.fillRect(b.x-w/2,b.y-bh,w,bh,cfg.track==2?rgb(66,68,106):rgb(230,225,214));
          g.fillRect(b.x-w/2,b.y-bh+bh/6,w,max(1,bh/3),rgb(40,41,64));
          g.fillRect(b.x-w/2+1,b.y-bh+bh/4,max(1,w-2),max(1,bh/7),cfg.track==2?rgb(64,249,255):rgb(255,117,57));
        }
      }
    }
    const auto p=proj(centerX+side*7.2f,0,z);
    if(p.x<-h||p.x>320+h||p.y<0)return;
    if(richScenery&&h>=18&&cfg.track){
      int x=p.x,y=p.y,dx=h*side/2,dy=max(1,h/18);
      static constexpr uint16_t contact[]={0,K3Scenery::color(0xac5738),K3Scenery::color(0x12162b),K3Scenery::color(0x799ac0),K3Scenery::color(0x253d2d)};
      // Foreshortened shadows and neon pools sit on the outer verge.
      if(cfg.track==2){
        uint16_t glow=index%4<2?rgb(38,70,105):rgb(82,40,86);
        g.fillTriangle(x-h/3,y,x+h/3,y,x,y+dy,glow);
        g.fillTriangle(x-h/3,y,x+h/3,y,x,y-dy,glow);
      }else g.fillTriangle(x-h/8,y,x+h/8,y,x+dx,y+dy,contact[cfg.track]);
    }
    roadsideObject(g,index,z,p,side,h,variation);
  }
  void roadsideObject(Canvas& g,int index,float z,K3D::Point p,int side,int h,uint32_t variation){
    const bool night=cfg.track==2,desert=cfg.track==1,alpine=cfg.track==3,forest=cfg.track==4;
    // On the coastal viaduct the lower part of a palm is hidden by the rail.
    const int x=p.x,y=p.y-(cfg.track==0?h/12:0);
    auto ink=[&](uint32_t color){return haze(K3Scenery::color(color),z);};
    // At long range one or two primitives describe the whole silhouette.
    if(h<(richScenery?14:22)){
      if(forest||alpine){
        int w=max(1,h/3);
        g.fillTriangle(x,y-(forest?h+h/2:h),x-w,y,x+w,y,ink(alpine?0x33536a:0x234337));
      }else if(desert){
        g.fillRect(x,y-h*2/3,1,h*2/3,ink(0x374e3d));
      }else if(night){
        g.fillRect(x,y-h,1,h,ink(0x373751));g.fillRect(x-1,y-h,3,1,ink(0xffdf8d));
      }else{
        g.fillRect(x,y-h,1,h,ink(0x462e39));
        g.fillTriangle(x-h/2,y-h+1,x,y-h-2,x+h/2,y-h+1,ink(0x215042));
      }
      return;
    }
    const bool near=h>=19,detail=richScenery&&cfg.quality==2&&h>=30;
    if(forest||alpine){
      h=h*(forest?27+int(variation%10):18+int(variation%6))/20;
      int base=max(1,h/(forest?5:3)),trunk=max(1,h/(forest?16:21));
      if(near){
        g.fillTriangle(x-base,y,x+base,y,x+trunk,y+h/24,ink(alpine?0x7d9bb7:0x274339));
        g.fillRect(x-trunk,y-h/2,2*trunk,h/2,ink(forest?0x60352c:0x42343e));
        g.fillRect(x-trunk,y-h/2,max(1,trunk/2),h/2,ink(forest?0xb75c34:0x915e46));
      }
      uint16_t dark=ink(alpine?0x163951:0x133636);
      uint16_t light=ink(alpine?0x326273:0x256049);
      int tiers=near?4:2;
      for(int j=0;j<tiers;j++){
        int tip=y-h+j*h/(tiers*2),w=max(1,base*(j+2)/(tiers+1));
        int b=tip+h/(near?3:2);
        // Each tier overlaps the next, with asymmetric sunlit boughs.
        g.fillTriangle(x,tip,x-w,b,x+w,b,dark);
        if(near){
          g.fillTriangle(x,tip,x-w,b,x+w/5,b-h/16,light);
          if(alpine){
            int snow=b-h/9;
            g.fillTriangle(x,tip,x-w*2/3,snow,x+w*2/3,snow,ink(0xc3deed));
            if(detail)g.fillTriangle(x,tip,x-w*2/3,snow,x-w/5,snow+h/22,ink(0xfafaff));
          }else if(detail){
            g.fillTriangle(x,tip,x-w,b,x-w/4,b-h/10,ink(0x4d8750));
            g.fillTriangle(x+w/3,b-h/12,x+w,b,x+w*2/3,b+h/36,dark);
          }
        }
      }
      if(detail&&forest){
        g.fillTriangle(x-trunk*2,y,x-trunk,y-h/7,x,y,ink(0x743c26));
        g.fillTriangle(x+trunk*2,y,x+trunk,y-h/7,x,y,ink(0x452628));
      }
    }else if(night){
      // Cantilevered street lamp. A small illuminated housing leaves the
      // night skyline visible between the post and the road surface.
      int w=max(1,h/22),tx=x-side*h/3,ty=y-h;
      uint16_t metal=ink(0x38365b),trim=ink(0x797bac),neon=ink(index%4<2?0x58edff:0xff609c);
      g.fillRect(x-w/2,ty,w,h,metal);
      g.fillRect(x-w/2,ty,max(1,w/3),h,trim);
      g.fillRect(min(x,tx)-w,ty,h/3+2*w,w,metal);
      if(near){
        g.fillTriangle(x,ty+h/5,x,ty+h/8,tx,ty,metal);
        g.fillRect(x-w, y-h/5,2*w,h/5,metal);
        g.fillRect(x-w, y-h/6,2*w,max(1,h/25),neon);
        int px=x+side*h/10-h/12;
        g.fillRect(px,ty+h/5,h/6,h/3,ink(0x24203d));
        g.fillRect(px,ty+h/5,h/6,max(1,h/30),neon);
        for(int j=0;j<3;j++){
          int yy=ty+h/4+j*h/12;
          g.fillTriangle(px+1,yy,px+h/6-1,yy,px+h/12,yy+h/16,neon);
        }
      }
      g.fillRect(tx-h/9,ty,h/5+1,w+1,trim);
      g.fillRect(tx-h/10,ty+w,h/5+1,w,ink(0xffda73));
      g.fillRect(tx-h/14,ty+w,h/7+1,max(1,w/2),ink(0xfffaca));
    }else if(desert){
      h=h*(14+int(variation%6))/20;
      int w=max(1,h/10),left=x-3*w,right=x+2*w;
      uint16_t shade=ink(0x275048),leaf=ink(0x397354),rim=ink(0x84a357);
      if(near){
        g.fillTriangle(x-w*2,y,x+5*w,y,x+2*w,y+h/21,ink(0xb3623e));
        int rx=x+4*w;
        g.fillTriangle(rx-w,y,rx+w,y-2*w,rx+w*4,y,ink(0xc46838));
        g.fillTriangle(rx+w,y-2*w,rx+2*w,y,rx+4*w,y,ink(0x8e4333));
      }
      g.fillRect(x-w/2,y-h,w,h,shade);
      g.fillRect(left,y-h*2/3,w,h/3,leaf);
      g.fillRect(left,y-h/2,3*w,w,leaf);
      g.fillRect(right,y-4*h/5,w,h/3,shade);
      g.fillRect(x,y-h*3/5,3*w,w,shade);
      if(near){
        g.fillRect(x-w/2,y-h,max(1,w*2/3),h,leaf);
        g.fillRect(x-w/2,y-h+1,max(1,w/4),h-1,rim);
        g.fillRect(left,y-h*2/3,max(1,w/4),h/3,rim);
        g.fillRect(right,y-4*h/5,max(1,w/4),h/4,rim);
        g.fillRect(x-w/3,y-h-1,max(1,w*2/3),2,leaf);
      }
    }else{
      int tx=x-side*h/9,ty=y-h,w=max(1,h/20);
      uint16_t bark=ink(0x6e3c3b),shade=ink(0x362739);
      K3D::quad(g,{x-w,y},{x+w,y},{tx+w/2,ty},{tx-w/2,ty},bark);
      if(near)K3D::quad(g,{x,y},{x+w,y},{tx+w/2,ty},{tx,ty},shade);
      if(detail)for(int j=1;j<7;j++){
        int yy=y-h*j/7,xx=x+(tx-x)*j/7;
        g.fillRect(xx-w,yy,max(1,w*2),max(1,h/40),shade);
      }
      // Pairs of arching fronds in three lengths; small palms use the
      // same silhouette with fewer triangles in the distance.
      static constexpr int fronds[][4]={{19,2,31,29},{32,-11,53,12},{26,-24,54,-13},{9,-23,18,-34}};
      for(int dir=-1;dir<=1;dir+=2){
        int j=0;
        for(const auto& leaf:fronds){
          int mx=tx+dir*h*leaf[0]/100,my=ty+h*(leaf[1]+dir*3)/100;
          int ex=tx+dir*h*leaf[2]/100,ey=ty+h*leaf[3]/100;
          int th=max(1,h/14);
          uint16_t col=ink(j==0?0x123142:j==1?0x164449:j==2?0x215e4e:0x397749);
          if(near){
            g.fillTriangle(tx,ty,mx,my-th,mx-dir*th,my+th,col);
            g.fillTriangle(mx,my-th,mx-dir*th,my+th,ex,ey,col);
            if(detail){
              g.fillTriangle(mx,my-th,mx,my,ex,ey,ink(j>=2?0x6a9850:0x27664c));
              g.fillTriangle(mx,my,mx+dir*th,my+th,mx+dir*th,my+th*2,col);
            }
          }else g.fillTriangle(tx,ty,mx,my-th,ex,ey,col);
          ++j;
        }
      }
    }
  }
  // Ground projection is independent of track, position and steering. Preserve
  // the original floating-point evaluation order, cache only invariant values.
  struct RoadPerspective {float z,scale,factor;};
  static const RoadPerspective* roadPerspective(int n){
    static RoadPerspective rows[240];static int cached=0;
    if(cached!=n){for(int y=0;y<60*n;y++){float sy=(y+.5f)*4.f/n;if(sy<=horizon){rows[y]={0,0,0};continue;}float z=cameraHeight*focal/(sy-horizon),scale=focal/z*n/4.f;rows[y]={z,scale,10.f/scale};}cached=n;}
    return rows;
  }
  // Prepare road geometry and UVs while the main core draws sky. No worker
  // writes to the framebuffer, uses LovyanGFX, or touches shared render stats.
  struct RoadSegment {float a,b,xa,xb,za;K3D::Point al,ar,bl,br;};
  struct RoadUV {int l,r,ty;int32_t tx,dx;};
  struct RoadPlan {RoadSegment segments[128];RoadUV uv[240];int count=0;bool cachedUV=false;};
  static RoadPlan& roadPlan(){static RoadPlan plan;return plan;}
  // Screen-space projection with a one-screen-row working set. No depth sorting
  // or overlapping bands are needed for a single-valued road on flat ground.
  bool scanEnabled()const{return scanRoad&&cfg.quality>0;}
  void prepareScans(RoadPlan& plan,int n){
    const auto* perspective=roadPerspective(n);
    const int w=80*n;
    int first=horizon*n/4;
    for(int y=first+1;y<60*n;y++){
      const auto& pr=perspective[y];
      float z=pr.z;
      auto& uv=plan.uv[y];
      float mid=w*.5f+localX(distance+z)*pr.scale;
      float left=mid-roadWidth*pr.scale;
      uv.l=K3D::fastCeil(left-.5f);
      uv.r=max(uv.l+1,K3D::fastCeil(mid+roadWidth*pr.scale-.5f));
      if(z<24.f&&uv.r>0&&uv.l<w){
        float step=pr.factor*(128.f/(20.f*roadWidth))*65536.f;
        uv.tx=K3D::fastRound((max(0,uv.l)+.5f-left)*step);
        uv.dx=K3D::fastRound(step);
        uv.ty=int((distance+z)*8.f)&127;
      }
    }
  }
  void prepareRoad(RoadPlan& plan){
    int n=renderRes+2,step=cfg.quality==0?8:cfg.quality==1?5:3,far=cfg.quality==0?120:cfg.quality==1?175:225;
    if(scanEnabled()){prepareScans(plan,n);return;}
    plan.count=0;plan.cachedUV=cfg.quality==2&&cfg.roadTex&&cfg.raster!=K3D::FloatRaster;
    float a=far,xa=localX(distance+a);
    while(a>2.6f){float boundary=floorf((distance+a-.001f)/8.f)*8.f-distance;float b=fmaxf(2.6f,fmaxf(a-step,boundary));if(a-b<.001f)b=fmaxf(2.6f,a-step);float za=distance+(a+b)*.5f,xb=localX(distance+b);
      auto al=proj(xa-roadWidth,0,a),ar=proj(xa+roadWidth,0,a),bl=proj(xb-roadWidth,0,b),br=proj(xb+roadWidth,0,b);
      if(!(cfg.raster!=K3D::FloatRaster&&al.y==bl.y&&b>2.6f)){
        // Bounded by ceil(225/3)+ceil(225/8)+2 segments.
        if(plan.count<128)plan.segments[plan.count++]={a,b,xa,xb,za,al,ar,bl,br};
      }a=b;xa=xb;
    }
    if(plan.cachedUV){const auto* perspective=roadPerspective(n);for(int y=horizon*n/4+1;y<60*n;y++){
      auto& v=plan.uv[y];const auto& pr=perspective[y];v.l=0;v.r=-1;
      if(pr.z<2.6f||pr.z>=95.f)continue;
      float cx=localX(distance+pr.z),mid=40.f*n+cx*pr.scale;
      v.l=max(0,K3D::fastCeil(mid-roadWidth*pr.scale));v.r=min(80*n-1,K3D::fastFloor(mid+roadWidth*pr.scale));
      if(v.r<v.l)continue;
      v.ty=K3D::fastFloor((distance+pr.z)*10.f)&63;
      float start=(v.l+.5f-mid)*pr.factor;v.tx=K3D::fastRound(start*65536.f);v.dx=K3D::fastRound(2.f*pr.factor*65536.f);
    }}
  }
  void drawRoadSegments(const RoadPlan& plan,int start,int end,Canvas g,uint32_t& texUs,K3D::RoadPaletteCache& palette){K3Cycle::Scope cycles(K3Cycle::RoadDraw);bool night=cfg.track==2,desert=cfg.track==1,alpine=cfg.track==3,forest=cfg.track==4;
    const RoadPerspective* perspective=plan.cachedUV?roadPerspective(g.n):nullptr;
    for(int si=start;si<end;si++){const auto& seg=plan.segments[si];float a=seg.a,b=seg.b,xa=seg.xa,xb=seg.xb,za=seg.za;
      auto al=seg.al,ar=seg.ar,bl=seg.bl,br=seg.br;bool stripe=(int(za/8)&1);int y0=al.y,y1=min(240,bl.y+1);
      if(y1>y0){
        uint16_t ground=alpine?(stripe?rgb(177,208,228):rgb(202,225,238)):
          forest?(stripe?rgb(62,107,63):rgb(78,123,65)):
          night?(stripe?rgb(26,24,55):rgb(33,31,64)):
          desert?(stripe?rgb(213,133,64):rgb(232,158,78)):
          (stripe?rgb(89,73,98):rgb(102,80,105));
        bool sea=cfg.track==0&&cfg.quality>0;K3D::Point wa{},wb{};
        if(sea){wa=proj(xa+roadWidth+1.4f,0,a);wb=proj(xb+roadWidth+1.4f,0,b);wa.x=min(320,wa.x);wb.x=min(320,wb.x);}
        auto ca=proj(xa-roadWidth-.43f,0,a),cb=proj(xa+roadWidth+.43f,0,a),cc=proj(xb+roadWidth+.43f,0,b),cd=proj(xb-roadWidth-.43f,0,b);
        uint16_t curb=night?(stripe?rgb(56,219,239):rgb(243,63,131)):
          stripe?rgb(250,246,225):desert?rgb(173,44,40):rgb(236,53,52);
        bool wet=K3Physics::wetSection(za,cfg.track);
        uint16_t asphalt=wet?(stripe?rgb(32,43,65):rgb(38,49,72)):
          night?(stripe?rgb(40,40,65):rgb(45,45,73)):
          alpine?(stripe?rgb(64,78,97):rgb(70,84,103)):
          desert?(stripe?rgb(84,68,70):rgb(92,75,73)):
          forest?(stripe?rgb(57,68,70):rgb(63,73,76)):
          (stripe?rgb(73,66,85):rgb(79,71,91));
        uint16_t groundCol=haze(ground,a),curbCol=haze(curb,a),roadCol=haze(asphalt,a),waterCol=sea?haze(stripe?rgb(56,88,138):rgb(70,104,151),a):0;
        K3D::RoadLayer layers[3];int count=0;if(sea)layers[count++]={wa.x,320,wb.x,320,waterCol};layers[count++]={ca.x,cb.x,cd.x,cc.x,curbCol};layers[count++]={al.x,ar.x,bl.x,br.x,roadCol};
        bool textured=cfg.quality==2&&cfg.roadTex&&a<95.f;
        int first=max(horizon*g.n/4+1,g.sc(al.y)),last=min(60*g.n-1,g.sc(bl.y));
        auto textureRow=[&](int yy,uint16_t* output,bool swap){
          if(yy<first||yy>last)return;
          float z,scale;
          if(perspective){const auto& pr=perspective[yy];z=pr.z;scale=pr.scale;}
          else{float sy=(yy+.5f)*4.f/g.n;z=cameraHeight*focal/(sy-horizon);scale=focal/z*g.n/4.f;}
          if(z<b||z>a)return;
          uint16_t base=haze(asphalt,z);
          const uint8_t* map=z>16.f?K3D::asphaltFar:K3D::asphaltMap;
          if(cfg.raster==K3D::FloatRaster){float cx=localX(distance+z),mid=40.f*g.n+cx*scale;int l=max(0,K3D::fastCeil(mid-roadWidth*scale)),r=min(80*g.n-1,K3D::fastFloor(mid+roadWidth*scale));int ty=K3D::fastFloor((distance+z)*10.f)&63;for(int xx=l;xx<=r;xx+=2){int tx=int(floorf((xx+.5f-mid)/scale*10.f))&63;unsigned t=map[ty*64+tx];g.meshSpan(xx,yy,min(2,r-xx+1),K3D::modulate(base,t));}}
          else{const auto& v=plan.uv[yy];int l=v.l,r=v.r;if(r<l)return;int32_t tx=v.tx,dx=v.dx;const uint8_t* row=map+v.ty*64;int pixels=r-l+1;
            if(output)K3D::roadPixels(output+l,pixels,tx,dx,row,base,swap,palette);
            else if(rawRows.ptr&&l>=0&&r<rawRows.w&&yy>=0&&yy<rawRows.h)K3D::roadPixels(rawRows.ptr+yy*rawRows.w+l,pixels,tx,dx,row,base,rawRows.swap,palette);
            else{uint16_t scan[320];K3D::roadPixels(scan,pixels,tx,dx,row,base,false,palette);g.meshRow(l,yy,pixels,scan);}}
        };
        // Fuse texture with opaque road scanline: one external-memory write.
        // Preserve the painter ordering, including shared endpoint scanlines.
        bool band=false,fused=false;
        if(g.n==4){
          if(textured&&perspective){
            // Texture UV and projected edge extents can disagree by one or more pixels.
            // Suppress the opaque undercoat only when the UV pass owns the whole row.
            auto opaque=[&](int yy){
              if(yy<first||yy>last)return false;
              const auto& v=plan.uv[yy];float z=perspective[yy].z;
              return v.l==0&&v.r==319&&z>=b&&z<=a;
            };
            band=K3D::roadBandCompose(rawRows,al.y,bl.y,groundCol,layers,count,opaque,
              [&](int yy,uint16_t* out,bool swap){
                if(yy>=first&&yy<=last){uint32_t t=micros();textureRow(yy,out,swap);texUs+=micros()-t;}
              });
            fused=band;
          }
          else band=K3D::roadBand(rawRows,al.y,bl.y,groundCol,layers,count);
        }
        if(band){g.meshCount(2*count);}else{g.fillRect(0,y0,320,y1-y0,groundCol);if(sea)K3D::quad(g,wa,{320,wa.y},{320,wb.y},wb,waterCol);K3D::quad(g,ca,cb,cc,cd,curbCol);K3D::quad(g,al,ar,br,bl,roadCol);}
        if(textured&&!fused){uint32_t texAt=micros();for(int yy=first;yy<=last;yy++)textureRow(yy,nullptr,false);texUs+=micros()-texAt;}
        if(stripe){
          const uint16_t marking=haze(night?rgb(164,198,231):rgb(241,234,203),a);
          for(int side=-1;side<=1;side+=2){
            float lane=side*roadWidth/3;
            K3D::quad(g,proj(xa+lane-.055f,0,a),proj(xa+lane+.055f,0,a),
                        proj(xb+lane+.055f,0,b),proj(xb+lane-.055f,0,b),marking);
          }
        }
        // Inset edge paint and a narrow gutter, using the same projected
        // endpoints as the curb. Both jobs stay inside their own road rows.
        if(cfg.quality&&a<54.f){
          uint16_t paint=haze(night?rgb(109,154,201):rgb(213,215,203),a);
          uint16_t joint=K3D::shade(roadCol,.62f);
          for(int side=-1;side<=1;side+=2){
            auto p=side<0?al:ar,q=side<0?bl:br;
            if((p.x<-20&&q.x<-20)||(p.x>340&&q.x>340))continue;
            float l=side*(roadWidth-.14f),r=side*(roadWidth-.23f);
            auto u=proj(xa+l,0,a),v=proj(xb+l,0,b);
            if(cfg.quality==2)K3D::quad(g,p,u,v,q,joint);
            K3D::quad(g,u,proj(xa+r,0,a),proj(xb+r,0,b),v,paint);
          }
        }
      }}
  }
  // One gap segment guarantees disjoint rows during the two jobs. Its shared
  // endpoint belongs to the near group; preserve that final row when drawing
  // the gap after the join. A raw-only worker never invokes LovyanGFX.
  int roadSplit(const RoadPlan& plan) const {
    if(plan.count<4)return -1;
    int best=-1,cost=10000;
    for(int i=1;i<plan.count;i++)if(plan.segments[i-1].bl.y>plan.segments[i].al.y)return -1;
    for(int i=1;i+1<plan.count;i++){
      int a=plan.segments[i].al.y,b=plan.segments[i].bl.y;
      if(b<=a||a<120||b>=213||plan.segments[i+1].al.y<b)continue;
      int score=abs((a+b)/2-168)*3+(b-a)*2;
      if(score<cost){best=i;cost=score;}
    }return best;
  }
  void drawScans(const RoadPlan& plan){
    auto g=canvas();int n=g.n,w=80*n;
    const auto* perspective=roadPerspective(n);
    auto& stats=K3D::renderStages();
    const int first=horizon*n/4,last=60*n,split=164*n/4;
    const uint16_t fog=hazeColor();
    const bool textured=cfg.quality==2&&cfg.roadTex;
    auto band=[&](int from,int to){
      K3Cycle::Scope timer(K3Cycle::RoadDraw);
      alignas(16) uint16_t row[320];
      uint32_t started=micros();
      for(int y=from;y<to;y++){
        if(y==first||perspective[y].z>225.f)K3D::fill565(row,w,fog,true);
        else K3Surface::scan(row,w,plan.uv[y],perspective[y].z,distance,cfg.track,fog,textured,roadDetail&&relief()<2);
        if(rawRows.ptr)K3D::copy565(rawRows.ptr+y*w,row,w,rawRows.swap);
        else g.meshRow(0,y,w,row);
      }
      return uint32_t(micros()-started);
    };
    uint32_t a=0,b=0;
    stats.roadSplit=0;
    if(roadParallel&&rawRows.ptr){
      auto farTask=[&](){a=band(first,split);};
      auto nearTask=[&](){b=band(split,last);};
      stats.roadSplit=K3D::runBands(farTask,nearTask)?1000:0;
    }else a=band(first,last);
    // Fused surface CPU time, including road paint and row commit, can overlap.
    stats.tex=a+b;
  }
  void drawRoadSurface(const RoadPlan& plan){
    if(scanEnabled()){drawScans(plan);return;}
    auto g=canvas();auto& stats=K3D::renderStages();stats.roadSplit=0;
    int split=roadParallel&&g.n==4&&rawRows.ptr&&cfg.raster!=K3D::FloatRaster&&cfg.quality>0?roadSplit(plan):-1;
    auto& palette=K3D::roadPalette();
    if(split<0){drawRoadSegments(plan,0,plan.count,g,stats.tex,palette);return;}
    uint32_t nearTex=0,nearTri=0;bool failed=false;
    auto near=g;near.triangles=&nearTri;near.rawFailure=&failed;
    auto farJob=[&](){drawRoadSegments(plan,0,split,g,stats.tex,palette);};
    auto nearJob=[&](){drawRoadSegments(plan,split+1,plan.count,near,nearTex,K3D::workerRoadPalette());};
    bool threaded=K3D::runBands(farJob,nearJob);
    // The boundary row was painted by the near group last in v2.8. The gap
    // is drawn later here, so save/restore just that row, not a whole frame.
    int boundary=plan.segments[split].bl.y;
    alignas(16) uint16_t saved[320];bool shared=plan.segments[split+1].al.y==boundary;
    if(!failed&&shared)memcpy(saved,rawRows.ptr+boundary*320,sizeof(saved));
    drawRoadSegments(plan,split,split+1,g,stats.tex,palette);
    if(failed){drawRoadSegments(plan,split+1,plan.count,g,stats.tex,palette);return;}
    if(shared)memcpy(rawRows.ptr+boundary*320,saved,sizeof(saved));
    stats.tex+=nearTex;worldTriangles+=nearTri;stats.roadSplit=threaded?1000:0;
  }
  // The posts track the same world-space midpoint sampled by the mission.
  // Sort the gate between cars and props so its beam never covers a nearer car.
  void timingGate(Canvas& g,float z){
    float x=localX(distance+z);
    bool radar=K3Story::chapter(storyId).goal==K3Story::Radar;
    float l=radar||storyAttempt.left()?-roadWidth:K3Story::GateOffset;
    float r=radar||!storyAttempt.left()?roadWidth:-K3Story::GateOffset;
    auto left=proj(x+l,0,z),right=proj(x+r,0,z),top=proj(x+l,3.55f,z);
    int h=left.y-top.y,w=right.x-left.x,t=max(1,h/16);
    if(w<=0||right.x<0||left.x>=320)return;
    const uint16_t light=haze(radar?K3UI::sun:K3UI::mint,z);
    const uint16_t frame=haze(K3UI::panel,z);
    for(int u:{left.x,right.x}){
      g.fillRect(u-t,top.y,2*t+1,h,frame);
      g.fillRect(u,top.y,t,h,light);
      for(int k=1;k<=3;k++)g.fillRect(u-t,left.y-k*3*t,2*t+1,t,0xffff);
    }
    g.fillRect(left.x,top.y,w,max(3,3*t),frame);
    g.fillRect(left.x,top.y+t*2,w,t,light);
    if(h>=24)for(int j=0;j<5;j++){
      int at=left.x+w*(j+1)/6;
      g.fillRect(at-t,top.y,2*t,t,light);
    }
    if(h>=12){
      g.fillRect(left.x,left.y,w,max(1,t/2),light);
      if(!radar){
        int a=left.x+w/2;
        g.fillTriangle(a,left.y-2*t,a-3*t,left.y+t,a+3*t,left.y+t,light);
      }
    }
  }
  void tyreTrails(Canvas& g,float z,float x,float yaw,float sideways,bool brake,bool drifting,bool wet){
    if(!trailFX||relief()>0||cfg.quality!=2||z>19||z<3.6f||(!brake&&!drifting&&!wet))return;
    // Twin contact marks extend backwards along the current velocity vector.
    // The projected footprint disappears first as it crosses the near plane.
    const float carZ=z-1.44f;
    if(carZ<=2.94f)return;
    const float cx=x-1.44f*sinf(yaw);
    const float length=min(carZ-2.94f,wet?2.3f:3.7f);
    const uint16_t color=wet?rgb(84,108,149):cfg.track==2?rgb(18,18,37):rgb(43,38,47);
    for(int side=-1;side<=1;side+=2){
      float a=cx+side*.77f,b=a-length*sideways;
      K3D::quad(g,proj(a-.105f,0,carZ),proj(a+.105f,0,carZ),
                proj(b+.070f,0,carZ-length),proj(b-.070f,0,carZ-length),color);
    }
  }
  void road(const RoadPlan& plan){auto g=canvas();int far=cfg.quality==0?120:cfg.quality==1?175:225;bool night=cfg.track==2,alpine=cfg.track==3,forest=cfg.track==4;
    drawRoadSurface(plan);
    {K3Cycle::Scope cycles(K3Cycle::Props);
    // Each rail joint is anchored at a multiple of eight world metres.
    // Reflectors follow the same spacing as the curb blocks.
    if(cfg.track==0&&cfg.quality>0){
      float a=richScenery?(cfg.quality==2?76.f:60.f):49.f,xa=localX(distance+a);
      int joint=int((distance+a-.001f)/8.f);
      while(a>4.5f){
        float b=fmaxf(4.5f,joint*8.f-distance),xb=localX(distance+b);
        uint16_t wall=haze((joint&1)?rgb(89,76,106):rgb(108,86,111),a);
        uint16_t top=haze(rgb(239,170,140),a);
        uint16_t inset=haze(rgb(57,49,80),a);
        for(int side=-1;side<=1;side+=2){
          float l=side*(roadWidth+.65f);
          auto p=proj(xa+l,0,a),q=proj(xb+l,0,b);
          if((p.x<-12&&q.x<-12)||(p.x>332&&q.x>332))continue;
          auto u=proj(xa+l,.69f,a),v=proj(xb+l,.69f,b);
          K3D::quad(g,p,u,v,q,wall);
          if(a<48)K3D::quad(g,u,proj(xa+l+side*.18f,.69f,a),proj(xb+l+side*.18f,.69f,b),v,top);
          if(richScenery&&a<48){
            K3D::quad(g,proj(xa+l,.28f,a),proj(xa+l,.48f,a),
                      proj(xb+l,.48f,b),proj(xb+l,.28f,b),inset);
            if(cfg.quality==2&&b>4.5f){
              int w=max(1,int(15.f/b));
              g.fillRect(v.x-w,v.y,w*2,q.y-v.y,inset);
              g.fillRect(v.x-w,v.y+1,w*2,max(1,w),rgb(255,199,92));
            }
          }
        }
        a=b;xa=xb;--joint;
      }
    }
    else if(richScenery&&cfg.quality){
      // Broken gravel, packed snow and illuminated service strips are
      // outside the painted curb. Only the nearest four joints need detail.
      static constexpr uint16_t tones[][2]={
        {0,0},
        {K3Scenery::color(0xc1753e),K3Scenery::color(0xd2884a)},
        {K3Scenery::color(0x302851),K3Scenery::color(0x2b254c)},
        {K3Scenery::color(0x92b7d2),K3Scenery::color(0xa6c8de)},
        {K3Scenery::color(0x70603c),K3Scenery::color(0x867747)}
      };
      int joint=int(distance/8.f)+4;
      float a=joint*8.f-distance,xa=localX(distance+a);
      for(int k=0;k<4&&a>2.6f;k++){
        float b=fmaxf(2.6f,a-8.f),xb=localX(distance+b);
        const uint16_t tint=tones[cfg.track][joint&1];
        for(int side=-1;side<=1;side+=2){
          float l=side*(roadWidth+.71f);
          auto p=proj(xa+l,0,a),q=proj(xb+l,0,b);
          if((p.x<-54&&q.x<-54)||(p.x>374&&q.x>374))continue;
          auto u=proj(xa+l+side*.57f,0,a),v=proj(xb+l+side*.57f,0,b);
          K3D::quad(g,p,u,v,q,tint);
          if(b<=2.6f)continue;
          int w=max(1,abs(q.x-v.x)/3);
          if(night){
            // Reflective studs on the outer edge of the service lane.
            uint16_t led=side>0?rgb(216,63,149):rgb(67,205,238);
            g.fillRect(v.x-w,v.y,2*w,max(1,w/3),led);
          }else if(cfg.quality==2){
            int x=v.x+side*w*2,j=q.y;
            uint16_t edge=alpine?rgb(241,249,250):forest?rgb(151,144,74):rgb(250,182,96);
            g.fillTriangle(v.x,j,x,j-w/2,x+side*2*w,j,edge);
            g.fillRect(x+side*3*w,j+w,w+1,max(1,w/4),tint);
          }
        }
        --joint;a=b;xa=xb;
      }
    }
    // Start/finish line repeats every lap; draw before cars and scenery.
    float line=(floorf((distance+2.6f-K3Race::PlayerZ)/K3Race::LapLength)+1)*K3Race::LapLength+K3Race::PlayerZ-distance;
    if(line>=2.6f&&line<far-2){for(int row=0;row<2;row++){float a=line+row*.65f,b=a+.65f,xa=localX(distance+a),xb=localX(distance+b);const uint16_t white=haze(0xFFFF,a),black=haze(0x18C3,a);for(int col=0;col<12;col++){float l=-roadWidth+col*roadWidth/6,r=l+roadWidth/6;K3D::quad(g,proj(xa+l,0,a),proj(xa+r,0,a),proj(xb+r,0,b),proj(xb+l,0,b),(row+col)%2?white:black);}}}
    }
    // Merge roadside props and cars in one depth order instead of drawing all props first.
    struct Item{float z;int id;bool car;};Item items[32];int n=0;
    if(cfg.quality>0){
      int start=int(distance/12);
      int limit=richScenery?min(far,166):94;
      for(int i=1;i<=19;i++){
        float z=(start+i)*12-distance;
        if(z>=limit)break;
        if(z<5||(!richScenery&&((start+i)&3)>=2))continue;
        items[n++]={z,start+i,false};
      }
    }
    if(storyRace&&storyAttempt.gates<K3Race::Laps&&scene!=AUTOTUNE){
      auto goal=K3Story::chapter(storyId).goal;
      float z=storyAttempt.nextGate()-distance+K3Race::PlayerZ;
      if((goal==K3Story::Radar||goal==K3Story::Slalom)&&z>2.8f&&z<110.f)
        items[n++]={z,-1,false};
    }
    for(int i=0;i<rivalCount();i++){float z=ai[i].z-distance;if(z>0.f&&z<far)items[n++]={z,i,true};else rivals.state[i]=K3Rivals::Distant;}items[n++]={K3Race::PlayerZ,-1,true};
    for(int i=1;i<n;i++){Item t=items[i];int j=i;while(j&&items[j-1].z<t.z){items[j]=items[j-1];j--;}items[j]=t;}
    for(int i=0;i<n;i++){auto t=items[i];if(!t.car){K3Cycle::Scope cycles(K3Cycle::Props);if(t.id<0)timingGate(g,t.z);else scenery(g,t.id,t.z);continue;}bool player=t.id<0;float x=player?0:localX(ai[t.id].z)+ai[t.id].x;
      // Conservative bound including tuned parts. Reject fully off-screen cars before projection.
      if(!player&&fabsf(x)>3.2f+(t.z+3.2f)*(161.f/focal))continue;
      float yaw=player?drive.yaw+atanf(slope(distance+K3Race::PlayerZ))-atanf(frameSlope):networkRace?net.remote.yaw+atanf(slope(ai[t.id].z)-frameSlope):atanf(slope(ai[t.id].z)-frameSlope);if((player?speed:ai[t.id].speed)>8.f)
        tyreTrails(g,t.z,x,yaw,player?drive.vx/fmaxf(8.f,speed):0.f,
                   player?drive.braking:ai[t.id].braking,player&&drive.drifting,
                   cfg.track==2&&K3Physics::wetSection(distance+t.z,cfg.track));
      if(player)playerShadow(g,yaw);else shadow(g,x,t.z,yaw);
      if(player&&cfg.quality>0&&(drive.drifting||drive.boosting)){
      for(int k=-1;k<=1;k+=2){auto p=proj(k*.63f,.08f,t.z-1.6f);if(drive.drifting){for(int j=0;j<3;j++){int dx=int(drive.vx*float(j)*1.7f);g.fillCircle(p.x-dx,p.y+5+j*5,3+j*2,rgb(142+j*12,147+j*12,151+j*12));}}if(drive.boosting){g.fillTriangle(p.x-4,p.y,p.x+4,p.y,p.x,p.y+9+int(hash(millis()/35+k)%8),rgb(57,174,255));g.fillTriangle(p.x-2,p.y,p.x+2,p.y,p.x,p.y+6,rgb(244,239,164));}}}
      const auto lod=player?K3Rivals::Race:rivals.choose(t.id,t.z,cfg.quality,closeCars,relief());
      const bool detail=lod!=K3Rivals::Distant;
      int type=player?carId:ai[t.id].type;
      uint16_t color=player?(crash>0?rgb(255,192,60):paint(carId)):ai[t.id].color;
      auto trim=player?style(carId):networkRace?K3D::Style{net.remote.rims,!!(net.remote.flags&2),!!(net.remote.flags&4)}:K3D::Style{0,false,false};
      const bool full=player?(cfg.quality==2&&cfg.carTex&&relief()==0):lod==K3Rivals::Full;
      const bool smooth=cfg.quality==2&&(detail||(!player&&closeCars&&!relief()&&t.z<32.f))&&(cfg.smooth||cfg.carTex);
      const bool texture=cfg.carTex&&relief()<3&&(player||t.z<16.f);
      const bool braking=player?drive.braking:ai[t.id].braking;
      const uint32_t carAt=micros();
      // Longer virtual lens for the chase view. Keep the rear tyres on the
      // projected ground while showing less roof and more of the rear fascia.
      K3D::Vec pos=player?K3D::Vec{0,-1.73f,7.53f}:K3D::Vec{x,-cameraHeight,t.z};
      const float lens=player?292.f:focal;
      const int centerY=player?115:horizon;
      bool cache=player&&smooth&&scene==RACE&&cfg.raster!=K3D::FloatRaster;
#ifdef K3D_NO_CAR_CACHE
      cache=false;
#endif
      // 1/512 radian steps, maximum yaw error below 0.057 degrees.
      int turn=player?K3D::fastRound(yaw*512.f):0;
      if(player)yaw=turn*(1.f/512.f);
      K3D::PoseKey key{turn,type,cfg.track,g.n,cfg.raster,color,trim.rim,braking,trim.wing,trim.kit,K3D::richLight(),texture,full};
      K3Rivals::LastImage* rivalCache=nullptr;
      K3Rivals::View view{};
#ifndef K3D_NO_RIVAL_CACHE
      if(!player&&smooth&&scene==RACE&&t.z>=8.f&&t.z<=30.f&&cfg.raster!=K3D::FloatRaster){
        float s=focal*g.n*.25f/t.z;
        view={x*s,cameraHeight*s,s,yaw,t.z};
        key.angle=int(lod);
        rivalCache=&opponentImage[t.id];
      }
#endif
      if(!(cache&&carCache.restore(key,g))&&!(rivalCache&&rivalCache->restore(view,key,g))){
        K3D::DepthTile* captured=nullptr;
        uint32_t start=worldTriangles;
        K3D::car(g,pos,yaw,color,lens,centerY,detail,type,night?.35f:alpine?.66f:forest?.44f:.55f,
          hazeColor(),hazeAt(t.z),braking,trim,!full,smooth,g.n,texture,160.f,(cache||rivalCache)?&captured:nullptr,!player);
        if(captured){
          if(rivalCache)rivalCache->store(view,key,*captured,worldTriangles-start);
          else carCache.store(key,*captured,worldTriangles-start);
        }
      }
      K3D::renderStages().car+=micros()-carAt;
    }
  }
  void speedEffects(){if(cfg.quality==0||speed<38||scene!=RACE)return;auto g=canvas();int count=drive.boosting?8:3;uint16_t color=drive.boosting?rgb(115,204,238):haze(rgb(140,148,153),65);for(int i=0;i<count;i++){uint32_t h=hash(i+millis()/75);int y=110+int(h%108),x=12+int((h>>9)%43),len=5+int((h>>17)%14);if(i&1)x=320-x;int dx=x<160?-len:len;g.fillTriangle(x,y,x+dx,y+len,x+dx+1,y+len,color);}}
  void batteryHud(){
    if(!cfg.batteryVolts&&!cfg.batteryPercent)return;
    uint32_t now=millis();if(!batterySampled||uint32_t(now-batteryAt)>=1000){
      if(cfg.batteryVolts)batteryV=kodeck.battery.volts();
      if(cfg.batteryPercent)batteryPct=int(clamp(kodeck.battery.percent(),0,100));
      batteryAt=now;batterySampled=true;
    }
    char b[24];if(cfg.batteryVolts&&cfg.batteryPercent)snprintf(b,sizeof(b),"%.2fV %d%%",batteryV,batteryPct);
    else if(cfg.batteryVolts)snprintf(b,sizeof(b),"%.2fV",batteryV);
    else snprintf(b,sizeof(b),"%d%%",batteryPct);
    int w=int(strlen(b))*6+10;auto&g=kodeck.screen;g.fillRoundRect(315-w,54,w,13,3,rgb(12,19,29));txt(320-w,57,b,cfg.batteryPercent&&batteryPct<=15?K3UI::sun:0xFFFF);
  }
  void hudText(int x,int y,const char* text,uint16_t color){
    txt(x+1,y+1,text,K3UI::ink);txt(x,y,text,color);
  }
  K3Map::Lap lapMap;
  void hud(){
    using namespace K3UI;
    auto& g=kodeck.screen;char b[45];
    tab(g,0,0,73,34,ink,10);
    g.fillRect(0,0,3,34,mint);
    char place[]={char('0'+field.position),0};
    display(g,8,6,place,sun,3);
    txt(35,6,"POS",ice);
    txt(35,18,networkRace?"/ 2":"/ 8",paper);
    g.fillRect(224,0,96,34,ink);
    g.fillTriangle(214,33,224,0,224,33,ink);
    txt(232,5,"LAP",ice);
    snprintf(b,sizeof(b),"%d / %d",min(K3Race::Laps,field.laps+1),K3Race::Laps);
    txt(279,5,b,mint);
    int sec=int(elapsed);
    snprintf(b,sizeof(b),"%d:%02d.%02d",sec/60,sec%60,int(elapsed*100)%100);
    txt(316-int(strlen(b))*12,17,b,paper,2);

    // Low-profile tachometer, gear and speed. No trigonometry or per-digit outline passes.
    g.fillRect(229,199,91,41,ink);
    g.fillTriangle(219,239,229,199,229,239,ink);
    int revs=int(clamp(drive.rpm*.002f,0,16));
    for(int i=0;i<16;i++)g.fillRect(234+5*i,203,4,5,i>=revs?edge:i>=14?coral:i>=11?sun:mint);
    int kmh=int(clamp(speed*3.6f,0,999));
    char digits[]={char('0'+kmh/100),char('0'+kmh/10%10),char('0'+kmh%10),0};
    display(g,231,213,digits,paper,3);
    g.fillRect(291,211,22,17,drive.rpm>=7300?coral:mint);
    char gear[]={char('0'+drive.gear),0};
    display(g,295,212,gear,ink,2);txt(291,231,"KM/H",ice);

    lapMap.draw(g,cfg.track,distance,ai,rivalCount(),networkRace);
    tab(g,0,217,96,23,ink,8);
    txt(6,224,"N2O",drive.boosting?paper:mint);
    int charge=int(clamp(drive.nitro*.54f,0,54));
    g.fillRect(28,224,54,7,edge);
    if(charge)g.fillRect(28,224,charge,7,drive.boosting?paper:mint);
    for(int i=1;i<6;i++)g.fillRect(27+9*i,224,1,7,ink);
    if(networkRace&&!cfg.fps)duelStatus(millis());
    if(cfg.fps){snprintf(b,sizeof(b),"FPS %.1f",measuredFps>0?measuredFps:kodeck.fps());hudText(125,5,b,0xFFFF);snprintf(b,sizeof(b),"3D %.1fms",renderUs/1000.f);hudText(125,16,b,0xFFFF);}if(careerRace&&!cfg.fps){snprintf(b,sizeof(b),"CUP %d/%d",career.stage+1,K3Career::cup(career.selected).count);hudText(125,5,b,K3UI::sun);hudText(125,16,K3Career::difficultyName(career.difficulty),0xFFFF);}
    if(networkRace){touchButton(112,31,108,14,"Y: LEAVE");}else{g.fillRect(142,29,36,21,ink);g.fillRect(152,34,4,11,0xFFFF);g.fillRect(164,34,4,11,0xFFFF);}if(field.lastLap>0){snprintf(b,sizeof(b),"BEST %.1fs",field.bestLap);hudText(5,53,b,0xFFFF);}if(drive.contact!=K3Physics::Asphalt)hudText(119,68,K3Physics::ground(drive.contact).name,K3UI::sun);batteryHud();
    if(storyRace&&scene==RACE)storyHud();
    if(drive.drifting){snprintf(b,sizeof(b),"DRIFT %.1fs",drive.driftSeconds);hudText(120,76,b,K3UI::sun);}else if(drive.boosting)hudText(130,76,"BOOST!",K3UI::mint);
    if(engineeringOverlay){g.fillRoundRect(111,185,204,49,4,rgb(12,19,29));snprintf(b,sizeof(b),"CPU %.1f  SHOW %.1f ms",lastSample.logic/1000.f,lastSample.present/1000.f);txt(116,190,b);snprintf(b,sizeof(b),"3D %.1f ms  TRI %lu",renderUs/1000.f,(unsigned long)worldTriangles);txt(116,203,b);snprintf(b,sizeof(b),"%dx%d  FPS %.1f",80*(renderRes+2),60*(renderRes+2),measuredFps>0?measuredFps:kodeck.fps());txt(116,216,b,K3UI::mint);}
    if(field.countdown>0){
      int stage=int(ceilf(field.countdown));
      tab(g,101,56,124,33,ink,10);
      for(int i=0;i<3;i++){
        g.fillCircle(119+i*23,72,9,edge);
        g.fillCircle(119+i*23,72,7,i<=3-stage?coral:slate);
        if(i<=3-stage)g.fillRect(116+i*23,68,4,2,paper);
      }
      char digit[]={char('0'+stage),0};display(g,187,62,digit,sun,3);
    }else if(elapsed<.72f){tab(g,124,55,76,33,mint);txt(132,60,"GO!",ink,3);}
  }
  void race(float dt){
    if(field.countdown>0){int before=int(ceilf(field.countdown));field.countdown=fmaxf(0,field.countdown-dt);int after=int(ceilf(field.countdown));if(after!=before)beep(after?440:1040);world();hud();return;}
    steer=kodeck.stick.x/100.f;bool gas=kodeck.held(BUTTON_A)||kodeck.stick.y< -50;bool brake=kodeck.held(BUTTON_B)||kodeck.stick.y>50;
    const K3Physics::Spec physics{statSpeed(carId),statAccel(carId),statGrip(carId),statBrake(carId),spec(carId).offroad+upgrades[carId][2]*1.5f+upgrades[carId][5]*.6f,1.f-upgrades[carId][4]*.09f,1.f+upgrades[carId][5]*.10f};
    const K3Physics::Input input{steer,gas,brake,kodeck.held(BUTTON_L),kodeck.held(BUTTON_R)};
    float prev=distance,oldX=lateral,oldSpeed=speed;distance+=drive.step(dt,distance,speed,lateral,physics,input,cfg.track,roadWidth,crash<=0);
    float timingDt=networkRace?fmaxf(0,(millis()-net.deadline)*.001f-elapsed):dt;elapsed+=timingDt;crash=fmaxf(0,crash-dt);
    float oldZ[K3Race::Rivals];for(int i=0;i<K3Race::Rivals;i++)oldZ[i]=ai[i].z;
    if(!networkRace)field.step(dt,elapsed,prev,distance,lateral,speed,cfg.track);
    if(storyRace)storyAttempt.sample(K3Story::chapter(storyId).goal,elapsed,prev,distance,oldSpeed,speed,oldX,lateral,roadWidth);
    // Swept longitudinal collision catches crossings even on slow frames.
    for(int i=0;i<(networkRace?0:K3Race::Rivals);i++){auto&t=ai[i];float a=oldZ[i]-prev-K3Race::PlayerZ,b=t.z-distance-K3Race::PlayerZ;float f=clamp(-a/(fabsf(b-a)<.0001f?.0001f:b-a),0,1);float gap=fabsf(a+(b-a)*f);if(crash<=0&&gap<3.6f&&fabsf(t.x-(oldX+(lateral-oldX)*f))<1.7f){float relative=fabsf(speed-t.speed);if(speed>t.speed)speed=fminf(speed,t.speed+relative*.35f);else t.speed=fminf(t.speed,speed+relative*.35f);lateral=clamp(lateral+(lateral<t.x?-.45f:.45f),-8.5f,8.5f);drive.impact(lateral<t.x?-1.f:1.f);crash=.65f;if(cfg.fx&&cfg.volume){kodeck.sound.noise(140,.55f);fxUntil=millis()+145;}}}
    int previousLap=field.laps;field.updateLaps(prev,distance,timingDt,elapsed);if(networkRace)field.position=max(1,net.place(distance,field.playerFinish));passed=field.passes;if(field.laps!=previousLap&&field.playerFinish<0)beep(880);
    if(field.playerFinish>=0){elapsed=field.playerFinish;silence();
      if(storyRace){
        float t=clamp((K3Race::Total-prev)/fmaxf(.0001f,distance-prev),0,1);
        finishStory(K3Race::Total+K3Race::PlayerZ-oldZ[0]-(ai[0].z-oldZ[0])*t);return;
      }
      if(networkRace){netFinish=elapsed;localSnapshot();scene=NETRESULT;beep(1050);return;}const int reward[]={900,700,550,450,350,280,220,180};earned=K3Career::rewardFor(reward[field.position-1],career.difficulty);if(careerRace){careerResult=career.finish(field.position);earned+=careerResult.bonus;saveCareer();}credits=min(999999,credits+earned);kodeck.save("rcredits",credits);if(best<=0||elapsed<best){best=elapsed;kodeck.save(K3Tracks::recordKey(cfg.track),int(elapsed*1000));}scene=FINISH;beep(1050);return;}
    if(cfg.engine&&cfg.volume&&crash<=0&&millis()-lastSound>=(raceMusic?180u:100u)&&music.engineAllowed(millis(),fxUntil)){
      lastSound=millis();
      float gain=(drive.boosting?.29f:gas?.22f:.11f)*(raceMusic?.45f:1.f);
      kodeck.sound.beep(32.f+drive.rpm/38.f,100,gain);
    }if(networkRace)localSnapshot();world();hud();}
  // Synchronous Kodeck::show preserves the sprite. Do not redraw static screens
  // until selection changes. Input, presentation, frame pacing and music still run.
  int lastHome=-1,lastTrack=-1;
  void mainMenu(){
    if(lastHome==menuItem)return;
    lastHome=menuItem;
    using namespace K3UI;
    auto& g=kodeck.screen;
    // The title needs only the panorama. Skip the entire road/AI/physics pass.
    prepareRawRows();frameSlope=0;sky();rawRows={};
    if(renderRes<2){float zoom=4.f/(renderRes+2);lowBuffer.pushRotateZoom(&g,160,120,0,zoom,zoom);}
    floorGrid(g,96,240,244);
    tab(g,0,0,275,34,ink,13);bars(g,10,7,20,mint);
    display(g,40,6,"KODECK",paper,3);display(g,151,6,"RACING",mint,3);
    tab(g,0,34,151,18,panel);
    char t[40];snprintf(t,sizeof(t),"CR %d",credits);txt(12,39,t,sun);
    txt(95,39,"V3.2",ice);
    touchButton(153,37,72,24,"Y: STORY");touchButton(228,37,59,23,"X: NET");
    const char* labels[]={"START RACE",trackName(),"GARAGE","SETTINGS","CAREER"};
    for(int i=0;i<5;i++){
      bool on=menuItem==i;int y=61+37*i;
      tab(g,8,y,166,30,on?mint:panel,10);
      g.fillRect(8,y,3,30,on?paper:edge);
      txt(18,y+8,labels[i],on?ink:paper,2);
      if(on)g.fillTriangle(151,y+10,151,y+20,157,y+15,ink);
    }
    for(int i=0;i<5;i++)g.fillRect(182+i*i,148+i*3,123-2*i*i,3,ink);
    K3D::car(g,{0,-1.64f,8.5f},2.33f,paint(carId),231,102,true,carId,.66f,0,0,false,style(carId),false,true,4,true,237);
    g.fillRect(179,174,134,48,panel);
    g.fillRect(179,174,134,2,mint);
    txt(186,182,spec(carId).name,paper,2);
    snprintf(t,sizeof(t),"%d KM/H",int(statSpeed(carId)*3.6f));txt(187,205,t,ice);
    check(g,282,204,4,mint);
  }
  void openTracks(){scene=TRACKSELECT;trackRow=practiceTrack;}
  void selectTrack(){cfg.track=practiceTrack=trackRow;persist();scene=MENU;menuItem=1;beep();}
  // Thumbnails reuse actual landmark geometry with no image buffer.
  struct MiniSky {
    LGFX_Sprite& g;int x,y;
    void fillRect(int a,int b,int w,int h,uint16_t c){
      int l=max(0,a/4),r=min(80,(a+w+3)/4),t=max(0,b/4),v=min(24,(b+h+3)/4);
      if(r>l&&v>t)g.fillRect(x+l,y+t,r-l,v-t,c);
    }
    void fillCircle(int a,int b,int r,uint16_t c){g.fillCircle(x+a/4,y+b/4,max(1,r/4),c);}
    void fillTriangle(int a,int b,int u,int v,int e,int f,uint16_t c){
      g.fillTriangle(x+a/4,y+b/4,x+u/4,y+v/4,x+e/4,y+f/4,c);
    }
  };
  void trackMenu(){
    if(lastTrack==trackRow)return;
    lastTrack=trackRow;
    using namespace K3UI;auto& g=kodeck.screen;
    g.fillScreen(ink);bars(g,12,8,15,mint);txt(43,8,"SELECT TRACK",paper,2);backButton();
    for(int i=0;i<K3Tracks::Count;i++){
      int y=39+i*37;bool on=i==trackRow;
      g.fillRect(38,y,244,30,on?mint:slate);
      MiniSky mini{g,199,y+3};
      K3D::SkyKey k{i,2,320,96,0,0,0,0,false};
      K3Scenery::Panorama<MiniSky>(mini,k,96).draw();
      g.fillRect(0,y,38,30,ink);g.fillRect(282,y,38,30,ink);
      g.fillRect(38,y,161,30,on?mint:slate);
      char number[4];snprintf(number,sizeof(number),"0%d",i+1);
      txt(16,y+11,number,on?mint:ice);
      txt(48,y+8,K3Tracks::name(i),on?ink:paper,2);
      if(i==practiceTrack)check(g,290,y+9,4,mint);
    }
    txt(39,228,"A: SELECT",ice);txt(195,228,"3 LAPS  7.2 KM",ice);
  }
  void careerMenu(){auto& g=kodeck.screen;g.fillScreen(K3UI::ink);txt(10,8,"CAREER",K3UI::sun,2);backButton();char b[48];
    const auto& c=K3Career::cup(career.selected);
    g.fillRoundRect(8,31,304,30,4,careerRow==0?K3UI::edge:K3UI::slate);touchButton(8,31,34,30,"<");txt(49,38,c.name,K3UI::sun,2);touchButton(278,31,34,30,">");
    for(int i=0;i<3;i++){int y=66+i*19;snprintf(b,sizeof(b),"%d. %s",i+1,K3Career::cup(i).name);g.fillRoundRect(8,y-3,304,18,3,i==career.selected?K3UI::edge:K3UI::slate);txt(14,y,b,career.unlocked(i)?0xFFFF:0x8410);txt(230,y,(career.cleared&(1<<i))?"CLEARED":career.unlocked(i)?"OPEN":"LOCKED",(career.cleared&(1<<i))?0x07E0:0xBDF7);}
    snprintf(b,sizeof(b),"EVENT %d/%d   POINTS %d/%d",career.stage+1,c.count,career.points,c.target);txt(12,128,b,K3UI::sun);
    snprintf(b,sizeof(b),"NEXT: %s",K3Tracks::name(career.track()));txt(12,143,b);
    g.fillRoundRect(8,157,304,24,4,careerRow==1?K3UI::edge:K3UI::slate);txt(15,165,"DIFFICULTY");if(career.stage)txt(178,165,"LOCKED",0xBDF7);else{touchButton(160,157,40,24,"<");touchButton(201,157,69,24,K3Career::difficultyName(career.difficulty),true);touchButton(272,157,40,24,">");}
    button(190,career.stage?"CONTINUE CUP":"START CUP",careerRow==2);txt(12,226,"POINTS TARGET TO UNLOCK NEXT CUP",0xBDF7);
  }
  void careerChange(int d){bool changed=careerRow==0?career.choose(d):careerRow==1?career.setDifficulty(d):false;if(changed){saveCareer();beep();}else beep(220);}
  int photoAngle=9,photoHeight=1;
  bool photoClean=false;
  void renderPhoto(){
    using namespace K3UI;
    auto& g=kodeck.screen;
    g.fillScreen(ink);
    K3Studio::photo(g,previewCar,style(previewCar),paint(previewCar),photoAngle,photoHeight);
    if(photoClean)return;
    bars(g,10,8,14,mint);txt(43,8,spec(previewCar).name,paper,2);backButton();
    char label[32];snprintf(label,sizeof(label),"0%d / 05    %d KM/H",previewCar+1,int(statSpeed(previewCar)*3.6f));
    txt(44,28,label,ice);
    touchButton(8,208,48,25,"L: <");touchButton(264,208,48,25,"R: >");
    touchButton(62,208,56,25,"<");touchButton(123,208,74,25,"A: HIDE",true);touchButton(202,208,56,25,">");
  }
  void photoTick(int dx,int dy,bool tap,int x,int y){
    if(menuPressed(BUTTON_B)||(!photoClean&&tap&&hit(x,y,248,2,68,26))){scene=GARAGE;garage();return;}
    int change=int(menuPressed(BUTTON_R))-int(menuPressed(BUTTON_L));
    bool hide=menuPressed(BUTTON_A);
    if(tap){
      if(photoClean)hide=true;
      else if(y>=201){
        if(x<59||x>=261)change=x<59?-1:1;
        else if(x<121||x>=199)dx=x<121?-1:1;
        else hide=true;
      }else if(x<105||x>=215)dx=x<105?-1:1;
      else dy=1;
    }
    if(!dx&&!dy&&!hide&&!change)return;
    if(hide)photoClean=!photoClean;
    previewCar=(previewCar+change+5)%5;
    photoAngle=(photoAngle+dx+24)%24;photoHeight=(photoHeight+dy+3)%3;
    renderPhoto();
  }
  void garage(){auto& g=kodeck.screen;g.fillScreen(K3UI::ink);txt(10,8,"GARAGE",K3UI::sun,2);touchButton(94,2,77,26,"X: VIEW",true);char b[42];snprintf(b,sizeof(b),"CR %d",credits);txt(180,11,b,K3UI::sun);backButton();
    K3UI::studio(g,29,115,previewCar);
    K3D::car(g,{0,-1.45f,9.5f},2.96f-(millis()%9666)*.000650018f,paint(previewCar),363,44,true,previewCar,.66f,0,0,false,style(previewCar),false,true);
    g.fillRoundRect(8,116,304,19,3,garageRow==0?K3UI::edge:K3UI::slate);touchButton(8,116,29,19,"<");txt(44,122,spec(previewCar).name,0xFFFF);touchButton(283,116,29,19,">");
    if(!isOwned(previewCar)){snprintf(b,sizeof(b),"BUY $%d",spec(previewCar).price);}else snprintf(b,sizeof(b),"%s",carId==previewCar?"EQUIPPED":"A: EQUIP");touchButton(190,116,91,19,b,carId!=previewCar);
    for(int i=0;i<4;i++){int y=137+i*20;g.fillRoundRect(8,y,304,18,3,garageRow==i+1?K3UI::edge:K3UI::slate);txt(13,y+5,upgradeName(i));for(int j=0;j<5;j++)g.fillRect(103+j*13,y+5,10,8,j<upgrades[previewCar][i]?K3UI::sun:rgb(67,78,91));if(upgrades[previewCar][i]==5)snprintf(b,sizeof(b),"MAX");else snprintf(b,sizeof(b),"CR %d",upgradePrice(i,upgrades[previewCar][i]));touchButton(195,y,117,18,b,isOwned(previewCar)&&upgrades[previewCar][i]<5);}
    g.fillRoundRect(8,219,304,18,3,garageRow==5?K3UI::edge:K3UI::slate);txt(13,224,"ADVANCED TUNING",K3UI::sun);snprintf(b,sizeof(b),"%d KM/H",int(statSpeed(previewCar)*3.6f));txt(235,224,b);}
  void buyUpgrade(int i){
    int& level=upgrades[previewCar][i];if(!isOwned(previewCar)||level>=5||credits<upgradePrice(i,level)){beep(220);return;}
    credits-=upgradePrice(i,level);level++;char key[12];upgradeKey(key,previewCar,i);kodeck.save(key,level);kodeck.save("rcredits",credits);beep(880);
  }
  void garageAction(){
    if(garageRow==5){openTuning();return;}
    if(garageRow==0){if(!isOwned(previewCar)){if(credits<spec(previewCar).price){beep(220);return;}credits-=spec(previewCar).price;owned|=1<<previewCar;kodeck.save("rowned",owned);kodeck.save("rcredits",credits);}carId=previewCar;kodeck.save("rcar",carId);beep(880);return;}
    buyUpgrade(garageRow-1);
  }
  void tuning(){auto& g=kodeck.screen;g.fillScreen(K3UI::ink);txt(8,7,"TUNING",K3UI::sun,2);char b[42];snprintf(b,sizeof(b),"CR %d",credits);txt(180,10,b,K3UI::sun);backButton();
    // Preview the highlighted option without changing the saved build or its physics.
    int p=tuneRow-3,old=0;if(p>=0){old=styleEquipped[previewCar][p];styleEquipped[previewCar][p]=tuneChoice;}
    K3UI::studio(g,29,92,previewCar);
    K3D::car(g,{0,-1.48f,9.5f},2.96f-(millis()%9666)*.000650018f,paint(previewCar),260,39,true,previewCar,.66f,0,0,false,style(previewCar),false,true);
    if(p>=0)styleEquipped[previewCar][p]=old;
    for(int r=0;r<7;r++){int y=94+r*18;g.fillRoundRect(8,y,304,16,3,r==tuneRow?K3UI::edge:K3UI::slate);
      if(r<3){int i=r+4;txt(13,y+4,upgradeName(i));for(int j=0;j<5;j++)g.fillRect(100+j*12,y+4,9,7,j<upgrades[previewCar][i]?K3UI::sun:rgb(67,78,91));if(upgrades[previewCar][i]==5)snprintf(b,sizeof(b),"MAX");else snprintf(b,sizeof(b),"CR %d",upgradePrice(i,upgrades[previewCar][i]));}
      else{int k=r-3;static const char* names[]={"Paint","Wheels","Body kit","Spoiler"};int v=r==tuneRow?tuneChoice:styleEquipped[previewCar][k];txt(13,y+4,names[k]);touchButton(72,y,26,16,"<");txt(102,y+4,styleName(k,v));touchButton(189,y,35,16,">");if(v==styleEquipped[previewCar][k])snprintf(b,sizeof(b),"FITTED");else if(hasStyle(previewCar,k,v))snprintf(b,sizeof(b),"EQUIP");else snprintf(b,sizeof(b),"CR %d",stylePrice(k,v));}
      touchButton(225,y,87,16,b,isOwned(previewCar));}
    if(!isOwned(previewCar))txt(12,226,"BUY CAR FIRST",K3UI::sun);else{snprintf(b,sizeof(b),"%d KM/H  ACC %.1f  GRIP %.2f",int(statSpeed(previewCar)*3.6f),statAccel(previewCar),statGrip(previewCar));txt(12,226,b,0xBDF7);}
  }
  void tuneAction(){if(tuneRow<3){buyUpgrade(tuneRow+4);return;}if(!isOwned(previewCar)){beep(220);return;}int p=tuneRow-3,v=tuneChoice;if(!hasStyle(previewCar,p,v)){int price=stylePrice(p,v);if(credits<price){beep(220);return;}credits-=price;styleOwned[previewCar][p]|=1<<v;kodeck.save("rcredits",credits);}styleEquipped[previewCar][p]=v;saveStyle(previewCar,p);beep(880);}
  void tuneChange(int dx){if(tuneRow>=3){int n=styleCount(tuneRow-3);tuneChoice=(tuneChoice+dx+n)%n;}}
  void pauseMenu(){auto& g=kodeck.screen;world();hud();g.fillRoundRect(25,49,270,169,8,K3UI::ink);txt(103,59,"PAUSED",K3UI::sun,2);button(83,"RESUME",menuItem==0);button(121,"SETTINGS",menuItem==1);button(159,"MAIN MENU",menuItem==2);}
  void finishMenu(){auto& g=kodeck.screen;g.fillScreen(K3UI::ink);char b[50];if(field.position==1)snprintf(b,sizeof(b),"VICTORY!");else snprintf(b,sizeof(b),"FINISHED %d/8",field.position);txt(47,20,b,K3UI::sun,2);snprintf(b,sizeof(b),"Time: %.2fs",elapsed);txt(42,54,b,0xFFFF,2);snprintf(b,sizeof(b),"Record: %.2fs",best);txt(42,80,b,0xFFFF);snprintf(b,sizeof(b),"Best lap: %.2fs",field.bestLap);txt(42,97,b);snprintf(b,sizeof(b),"Overtakes: %d",passed);txt(42,114,b);snprintf(b,sizeof(b),"Drift %.1fs",drive.driftSeconds);txt(165,114,b);snprintf(b,sizeof(b),"REWARD +$%d",earned);txt(42,130,b,K3UI::sun);if(careerRace){snprintf(b,sizeof(b),"CUP +%d PTS  TOTAL %d",careerResult.points,careerResult.total);txt(42,142,b,0xFFFF);button(155,careerResult.ended?(careerResult.passed?"CUP CLEARED":"RETRY CUP"):"NEXT EVENT",menuItem==0);}else button(155,"RACE AGAIN",menuItem==0);button(193,"MAIN MENU",menuItem==1);}
  void openSettings(Scene from){back=from;scene=SETTINGS;selected=0;silence();}
  void menuAction(){beep();if(scene==MENU){if(menuItem==0){careerRace=false;cfg.track=practiceTrack;reset();}else if(menuItem==1){openTracks();}else if(menuItem==2){scene=GARAGE;previewCar=carId;garageRow=0;}else if(menuItem==3)openSettings(MENU);else openCareer();}else if(scene==PAUSE){if(menuItem==0){scene=RACE;}else if(menuItem==1)openSettings(PAUSE);else{if(careerRace)openCareer();else leaveRace();}}else if(scene==FINISH){if(menuItem==0){if(careerRace){if(careerResult.ended)openCareer();else startCareer();}else reset();}else leaveRace();}}
public:
  // Call once after the physical frame is presented. show() includes frame pacing.
  int asyncRequested()const{return (scene==RACE||(scene==AUTOTUNE&&autoTune.running))?cfg.asyncDMA:0;}
  int fpsCap()const{return cfg.cap;}
  void recordFrame(uint32_t logic,uint32_t present,K3Present::Stats dma={}){uint32_t elapsedUs=logic+present;if(elapsedUs){float f=1000000.f/elapsedUs;measuredFps=measuredFps?measuredFps*.9f+f*.1f:f;}auto p=K3D::renderStages();lastSample={logic,present,renderUs,worldTriangles,p.sky,p.road,p.car,p.tex,p.blit,p.scale,p.parallel?1000u:0u,dma.wait,dma.copy,dma.submit,dma.async?1000u:0u,p.skyHit,p.raw,dma.flip?1000u:0u,p.block?1000u:0u,p.env,p.prep,p.project,p.roadSplit};if(scene==RACE&&renderUs){profile.add(lastSample);
    if(adaptive&&field.countdown<=0)governor.sample(logic,present,cfg.cap);
    if(K3Cycle::active())cycleProfile.add(K3Cycle::frame());}K3Cycle::end();if(scene==AUTOTUNE&&autoTune.running&&renderUs){autoTune.sample(elapsedUs,cfg.asyncDMA==0||(cfg.asyncDMA==1?dma.async:dma.flip));}}
  K3Auto::Choice currentTune() const {return {cfg.raster,cfg.asyncDMA,envParallel,roadParallel,K3D::blockEnabled(),K3D::fastRasterEnabled()};}
  void applyTune(K3Auto::Choice c){
    cfg.raster=c.raster;cfg.asyncDMA=c.dma;envParallel=c.env;roadParallel=c.road;
    K3D::rasterMode()=cfg.raster;K3D::blockEnabled()=c.block;K3D::fastRasterEnabled()=c.opt;
    if(cfg.raster!=K3D::TurboRaster){K3D::preparedQueue().release();K3D::blockScratch().release();K3D::stripeSetup(true);}
    else{if(!c.block)K3D::blockScratch().release();if(!c.block||!c.opt)K3D::stripeSetup(true);}
  }
  void startAuto(){
    autoTune.begin(currentTune(),renderRes==2);tuneSavedCap=cfg.cap;cfg.cap=60;kodeck.setFps(60);tuneApplied=false;
    silence();scene=AUTOTUNE;
  }
  void finishAuto(bool accept){
    if(!tuneApplied){
      applyTune(accept&&autoTune.bestUs?autoTune.best:autoTune.original);cfg.cap=tuneSavedCap;kodeck.setFps(cfg.cap);tuneApplied=true;clearProfiles();
      if(accept&&autoTune.bestUs){kodeck.save("r18raster",cfg.raster);kodeck.save("r20dma",cfg.asyncDMA);kodeck.save("r27env",envParallel);kodeck.save("r29road",roadParallel);kodeck.save("r25block",K3D::blockEnabled());kodeck.save("r26opt",K3D::fastRasterEnabled());}
    }
    if(!accept){autoTune.running=false;scene=ENGINEER;}
  }
  void autoResult(){auto& g=kodeck.screen;g.fillScreen(K3UI::ink);txt(9,8,"AUTO TUNE RESULT",K3UI::sun,2);backButton();char b[64];
    if(!autoTune.bestUs){txt(12,54,"No valid timing. Settings restored.");return;}
    snprintf(b,sizeof(b),"Before %.2f ms / %.1f FPS",autoTune.baselineUs/1000.f,autoTune.baselineUs?1000000.f/autoTune.baselineUs:0.f);txt(12,48,b);
    snprintf(b,sizeof(b),"Best   %.2f ms / %.1f FPS",autoTune.bestUs/1000.f,1000000.f/autoTune.bestUs);txt(12,68,b,K3UI::mint);
    snprintf(b,sizeof(b),"%s | DMA %s",K3D::rasterName(cfg.raster),cfg.asyncDMA==2?"FLIP":cfg.asyncDMA?"COPY":"OFF");txt(12,98,b,K3UI::sun,2);
    snprintf(b,sizeof(b),"ENV %s | ROAD %s",envParallel?"ON":"OFF",roadParallel?"ON":"OFF");txt(12,124,b);
    snprintf(b,sizeof(b),"BLK %s | OPT %s",K3D::blockEnabled()?"ON":"OFF",K3D::fastRasterEnabled()?"ON":"OFF");txt(12,144,b);
    snprintf(b,sizeof(b),"%u profiles | CAP restored %d",autoTune.count,cfg.cap);txt(12,166,b);
    txt(12,184,"Same resolution, effects and quality.");txt(12,198,"Synthetic 3-pose benchmark, CAP 60.");touchButton(38,215,244,24,"B: BACK",true);
  }
  void autoFrame(){
    if(autoTune.complete){finishAuto(true);autoResult();return;}
    if(autoTune.frame==0)applyTune(autoTune.current());
    // Snapshot only the render-facing state. No race step, rewards, lap update,
    // multiplayer traffic or persistent career changes during benchmarking.
    const auto savedField=field;const auto savedDrive=drive;const auto savedLod=rivals;rivals.reset();float oldD=distance,oldX=lateral,oldS=speed,oldE=elapsed,oldCrash=crash;
    const float poses[3]={0.f,347.25f,1172.75f},offsets[3]={0.f,-.6f,.7f};unsigned pose=autoTune.pose();
    distance=poses[pose];lateral=offsets[pose];speed=32.f;elapsed=10.f;crash=0;drive.reset();drive.yaw=pose==1?-.10f:pose==2?.10f:0.f;
    field.reset();field.countdown=0;for(int i=0;i<K3Race::Rivals;i++){ai[i].z+=distance;ai[i].type=(i+1)%5;ai[i].color=spec(ai[i].type).color;}
    world();hud();field=savedField;drive=savedDrive;rivals=savedLod;distance=oldD;lateral=oldX;speed=oldS;elapsed=oldE;crash=oldCrash;
    char b[40];snprintf(b,sizeof(b),"AUTO %u/%u %s",autoTune.index+1,autoTune.count,K3D::rasterName(cfg.raster));
    auto& g=kodeck.screen;g.fillRect(0,0,320,29,K3UI::ink);txt(8,7,b,K3UI::sun);touchButton(244,2,72,25,"CANCEL");
    g.fillRect(8,21,225,4,0x2946);g.fillRect(8,21,225*int(autoTune.frame+1)/K3Auto::Tune::Frames,4,K3UI::mint);
  }
  void begin(){loadVideo();lastHome=lastTrack=-1;K3Cycle::enabled()=false;K3Cycle::end();roadParallel=!!kodeck.load("r29road",0);envParallel=!!kodeck.load("r27env",1);K3D::fastRasterEnabled()=!!kodeck.load("r26opt",1);K3D::blockEnabled()=!!kodeck.load("r25block",1);cfg.asyncDMA=int(clamp(kodeck.load("r20dma",1),0,2));cfg.raster=int(clamp(kodeck.load("r18raster",1),0,3));cfg.smooth=!!kodeck.load("r17smooth",1);cfg.carTex=!!kodeck.load("r17cartex",1);cfg.roadTex=!!kodeck.load("r17roadtex",1);if(cfg.carTex)cfg.smooth=1;cfg.batteryVolts=!!kodeck.load("rbatv",0);cfg.batteryPercent=!!kodeck.load("rbatpct",0);batterySampled=false;engineeringOverlay=!!kodeck.load("r10diag",0);cfg.volume=int(clamp(kodeck.load("rvol",35),0,100));cfg.quality=int(clamp(kodeck.load("rquality",2),0,2));cfg.cap=kodeck.load("rcap",30);if(cfg.cap!=20&&cfg.cap!=30&&cfg.cap!=45&&cfg.cap!=60)cfg.cap=30;cfg.bright=int(clamp(kodeck.load("rbright",200),40,255));cfg.music=!!kodeck.load("r9music",1);cfg.fx=!!kodeck.load("rfx",1);cfg.engine=!!kodeck.load("rengine",1);cfg.fps=!!kodeck.load("rfps",0);cfg.track=practiceTrack=int(clamp(kodeck.load("rtrack",0),0,K3Tracks::Count-1));career.load(kodeck.load("r7career",1<<13));cfg.res=int(clamp(kodeck.load("rres",2),0,2));credits=int(clamp(kodeck.load("rcredits",0),0,999999));owned=(kodeck.load("rowned",1)&31)|1;carId=int(clamp(kodeck.load("rcar",0),0,4));if(!isOwned(carId))carId=0;for(int c=0;c<5;c++){for(int i=0;i<7;i++){char key[12];upgradeKey(key,c,i);upgrades[c][i]=int(clamp(kodeck.load(key,0),0,5));}for(int p=0;p<4;p++){char key[12];styleKey(key,c,p);int packed=kodeck.load(key,8);styleOwned[c][p]=((packed>>3)&((1<<styleCount(p))-1))|1;int v=packed&7;styleEquipped[c][p]=(v<styleCount(p)&&hasStyle(c,p,v))?v:0;}}apply();last=millis();reset();scene=MENU;}
  void tick(){
    if(scene!=MENU)lastHome=-1;
    if(scene!=TRACKSELECT)lastTrack=-1;
    K3Cycle::end();renderUs=0;worldTriangles=0;uint32_t now=millis();
    bool victory=(scene==FINISH&&field.position==1)||(scene==STORYRESULT&&storyScore.passed)||
      (scene==NETRESULT&&net.finished()&&net.place(distance,netFinish)==1);
    bool menuMusic=scene==STUDIO||scene==MENU||scene==GARAGE||scene==TUNING||scene==CAREER||scene==SETTINGS||
                   scene==VIDEO||scene==NETMENU||scene==TRACKSELECT||scene==STORY;
    bool running=scene==RACE&&field.countdown<=0;
    bool enabled=cfg.volume&&((cfg.music&&(menuMusic||victory))||(running&&raceMusic));
    music.tick(kodeck.sound,now,enabled,fxUntil,
      victory?K3Music::Victory:running?K3Music::trackTheme(cfg.track):K3Music::Menu, running&&cfg.engine);
    float dt=clamp((now-last)*.001f,0,.12f);last=now;bool touch=kodeck.touch.count>0;int tx=kodeck.touch.x,ty=kodeck.touch.y;bool tap=kodeck.touch.count==1&&!touchWas&&hit(tx,ty,0,0,320,240);menuInputBlocked=touch||touchWas;touchWas=touch;bool vertical=abs(kodeck.stick.y)>55;int dy=vertical&&!stickWas?(kodeck.stick.y>0?1:-1):0;stickWas=vertical;bool horizontal=abs(kodeck.stick.x)>55;int dx=horizontal&&!sideWas?(kodeck.stick.x>0?1:-1):0;sideWas=horizontal;if(menuInputBlocked)dx=dy=0;
    if(scene==MENU&&(menuPressed(BUTTON_Y)||(tap&&hit(tx,ty,153,37,72,24)))){
      story.load(kodeck.load(K3Story::SaveKey,0));openStory(story.suggest());storyMenu();return;
    }
    if(scene==STORY||scene==STORYRESULT){storyTick(dx?dx:dy,tap,tx,ty);return;}
    if(scene==AUTOTUNE){if(menuPressed(BUTTON_B)||(tap&&(hit(tx,ty,244,2,76,27)||(autoTune.complete&&hit(tx,ty,38,215,244,24))))){finishAuto(autoTune.complete);scene=ENGINEER;engineerMenu();return;}autoFrame();return;}
    if(scene==TRACKSELECT){if(menuPressed(BUTTON_B)||(tap&&hit(tx,ty,248,2,68,26))){scene=MENU;menuItem=1;return;}if(dy)trackRow=(trackRow+dy+K3Tracks::Count)%K3Tracks::Count;if(menuPressed(BUTTON_A)){selectTrack();mainMenu();return;}if(tap&&tx>=38&&tx<282)for(int i=0;i<K3Tracks::Count;i++)if(hit(tx,ty,38,39+i*37,244,30)){trackRow=i;selectTrack();mainMenu();return;}trackMenu();return;}
    if(scene==MENU&&(menuPressed(BUTTON_X)||(tap&&hit(tx,ty,228,37,59,23)))){openNetwork();networkMenu();return;}
    if(scene==NETMENU){if(menuPressed(BUTTON_B)||(tap&&hit(tx,ty,248,2,68,26))){leaveNetwork();return;}if(!radioStarted){networkMenu();return;}
      if(net.mode==K3Net::Lost&&(menuPressed(BUTTON_A)||(tap&&hit(tx,ty,38,91,244,30)))){net.browse(kodeck.radio.id());netRow=0;networkMenu();return;}
      if(net.mode==K3Net::Browse){int n=net.roomCount(now)+1;netRow=min(netRow,n-1);if(dy)netRow=(netRow+dy+n)%n;bool act=menuPressed(BUTTON_A);if(tap&&tx>=38&&tx<=282){if(ty>=42&&ty<72){netRow=0;act=true;}else if(ty>=100&&ty<100+(n-1)*31){netRow=1+(ty-100)/31;act=true;}}
        if(act){if(!netRow){uint32_t token=uint32_t(random(1,2147483647))^now^kodeck.radio.id();net.create(kodeck.radio.id(),token,practiceTrack,now);}else{auto r=net.roomAt(netRow-1,now);if(r.id)net.join(r,now);}}}
      else if(net.mode==K3Net::Hosting&&(menuPressed(BUTTON_A)||(tap&&ty>=129&&ty<159&&tx>=38&&tx<=282)))net.start(now);
      // Set correct car and lane even in the first State packet, before gameplay starts.
      net.local.car=carId;net.local.color=paint(carId);auto st=style(carId);net.local.rims=st.rim;net.local.flags=(st.kit?2:0)|(st.wing?4:0);net.local.x=net.host?-2.1f:2.1f;
      net.poll(kodeck.radio,now);if(net.mode==K3Net::Running){startNetwork();updateRemote(dt,now);world();hud();return;}networkMenu();return;}
    if(networkRace&&(scene==RACE||scene==NETRESULT)){
      net.poll(kodeck.radio,now);
      if(net.mode==K3Net::Lost&&scene==RACE){silence();scene=NETRESULT;}
      if(scene==NETRESULT){
        if(menuPressed(BUTTON_B)||(tap&&hit(tx,ty,38,193,244,30))){leaveNetwork();return;}
        if(net.mode==K3Net::Countdown){
          networkRace=false;remoteDraw=false;scene=NETMENU;networkMenu();return;
        }
        if(net.canReplay()&&(menuPressed(BUTTON_A)||(tap&&hit(tx,ty,38,149,244,30))))net.vote();
        networkResult();return;
      }
      if(kodeck.pressed(BUTTON_Y)||(tap&&hit(tx,ty,112,31,108,14))){silence();leaveNetwork();return;}
      updateRemote(dt,now);race(dt);return;
    }
    if(scene==RACE){if(kodeck.pressed(BUTTON_Y)||(tap&&hit(tx,ty,142,29,36,21))){scene=PAUSE;menuItem=0;silence();pauseMenu();}else race(dt);if(scene==FINISH)menuItem=0;return;}
    if(scene==CAREER){if(menuPressed(BUTTON_B)||(tap&&hit(tx,ty,248,2,68,26))){leaveRace();menuItem=4;return;}if(dy)careerRow=(careerRow+dy+3)%3;if(dx)careerChange(dx);if(menuPressed(BUTTON_A)){if(careerRow==2){startCareer();return;}careerChange(1);}if(tap&&hit(tx,ty,8,31,304,30)){careerRow=0;if(tx<42||tx>=278)careerChange(tx<42?-1:1);}else if(tap&&hit(tx,ty,8,63,304,57)){int cup=(ty-63)/19;careerRow=0;if(!career.stage&&career.unlocked(cup)){career.selected=cup;saveCareer();beep();}else beep(220);}else if(tap&&hit(tx,ty,8,157,304,24)){careerRow=1;if(tx>=160&&tx<200)careerChange(-1);else if(tx>=272)careerChange(1);}else if(tap&&hit(tx,ty,38,190,244,30)){startCareer();return;}careerMenu();return;}
    if(scene==ENGINEER){if(cyclePage&&tap&&hit(tx,ty,220,32,92,25)){K3Cycle::enabled()=!K3Cycle::enabled();clearProfiles();}if(!cyclePage&&!stagePage&&tap&&hit(tx,ty,220,190,92,22)){startAuto();return;}if(!cyclePage&&!stagePage&&tap&&hit(tx,ty,220,173,92,16)){roadParallel=!roadParallel;kodeck.save("r29road",roadParallel?1:0);clearProfiles();}if(!cyclePage&&stagePage&&tap&&hit(tx,ty,220,70,92,19)){envParallel=!envParallel;kodeck.save("r27env",envParallel?1:0);clearProfiles();}if(!cyclePage&&stagePage&&cfg.raster==K3D::TurboRaster&&tap&&hit(tx,ty,220,150,92,19)){K3D::fastRasterEnabled()=!K3D::fastRasterEnabled();if(!K3D::fastRasterEnabled())K3D::stripeSetup(true);kodeck.save("r26opt",K3D::fastRasterEnabled()?1:0);clearProfiles();}if(!cyclePage&&stagePage&&cfg.raster==K3D::TurboRaster&&tap&&hit(tx,ty,220,194,92,19)){K3D::blockEnabled()=!K3D::blockEnabled();if(!K3D::blockEnabled()){K3D::blockScratch().release();K3D::stripeSetup(true);}kodeck.save("r25block",K3D::blockEnabled()?1:0);clearProfiles();}if(!cyclePage&&stagePage&&tap&&hit(tx,ty,220,32,92,25)){cfg.asyncDMA=cfg.asyncDMA==1?0:cfg.asyncDMA==0?2:1;kodeck.save("r20dma",cfg.asyncDMA);clearProfiles();}if(menuPressed(BUTTON_Y)||(tap&&hit(tx,ty,176,2,70,26))){if(cyclePage){cyclePage=false;stagePage=false;}else if(stagePage){cyclePage=true;stagePage=false;}else stagePage=true;}if(menuPressed(BUTTON_B)||(tap&&hit(tx,ty,248,2,68,26))){scene=SETTINGS;return;}if(menuPressed(BUTTON_A)||(tap&&hit(tx,ty,8,215,156,24))){engineeringOverlay=!engineeringOverlay;kodeck.save("r10diag",engineeringOverlay);}if(menuPressed(BUTTON_X)||(tap&&hit(tx,ty,170,215,142,24)))clearProfiles();memoryStats();engineerMenu();return;}
    if(scene==VIDEO){videoTick(dx,dy,tap,tx,ty);return;}
    if(scene==SETTINGS){
      if(menuPressed(BUTTON_R)||(selected>=9&&tap&&hit(tx,ty,96,32,60,29))){
        videoRow=0;scene=VIDEO;videoMenu();return;
      }
      if(menuPressed(BUTTON_X)||(tap&&hit(tx,ty,156,2,70,26))){scene=ENGINEER;memoryStats();engineerMenu();return;}if(menuPressed(BUTTON_B)||(tap&&hit(tx,ty,248,2,68,26))){persist();scene=back;menuItem=0;return;}if(tap&&hit(tx,ty,110,2,43,26)){selected=selected>=9?0:9;settings();return;}if(dy)selected=(selected+dy+15)%15;if(dx)change(dx);if(menuPressed(BUTTON_A))change(1);if(selected>=9){if(menuPressed(BUTTON_Y)||(tap&&hit(tx,ty,8,32,84,29))){maxQuality();}else if(tap&&hit(tx,ty,160,32,152,29)){selected=14;change(1);}else if(tap&&hit(tx,ty,8,66,304,170)){int row=(ty-66)/34;if((ty-66)%34<29){selected=9+row;change(1);}}}else if(tap&&hit(tx,ty,8,31,304,207)){int row=(ty-31)/23;if((ty-31)%23<21){selected=row;if(row>=5){if(tx>=160)change(1);}else if(tx>=160&&tx<202)change(-1);else if(tx>=271)change(1);}}settings();return;}
    if(scene==TUNING){if(menuPressed(BUTTON_B)||(tap&&hit(tx,ty,248,2,68,26))){scene=GARAGE;return;}if(dy)chooseTuneRow((tuneRow+dy+7)%7);if(dx)tuneChange(dx);if(menuPressed(BUTTON_A))tuneAction();if(tap&&hit(tx,ty,8,94,304,126)&&(ty-94)%18<16){int row=(ty-94)/18;if(row!=tuneRow)chooseTuneRow(row);if(tx>=225)tuneAction();else if(row>=3&&(hit(tx,ty,72,94+row*18,26,16)||hit(tx,ty,189,94+row*18,35,16)))tuneChange(tx<99?-1:1);}tuning();return;}
    if(scene==STUDIO){photoTick(dx,dy,tap,tx,ty);return;}
    if(scene==GARAGE&&(menuPressed(BUTTON_X)||(tap&&(hit(tx,ty,94,2,77,26)||hit(tx,ty,0,29,320,86))))){
      scene=STUDIO;photoAngle=9;photoHeight=1;photoClean=false;renderPhoto();return;
    }
    if(scene==GARAGE){if(menuPressed(BUTTON_B)||(tap&&hit(tx,ty,248,2,68,26))){scene=MENU;menuItem=2;return;}if(dy)garageRow=(garageRow+dy+6)%6;if(dx){previewCar=(previewCar+dx+5)%5;garageRow=0;}if(menuPressed(BUTTON_A))garageAction();if(tap&&hit(tx,ty,8,219,304,18)){garageRow=5;garageAction();}else if(tap&&hit(tx,ty,8,116,304,19)){garageRow=0;if(tx<37||tx>=283)previewCar=(previewCar+(tx<37?4:1))%5;else if(tx>=190&&tx<281)garageAction();}else if(tap&&hit(tx,ty,8,137,304,80)&&(ty-137)%20<18){garageRow=1+(ty-137)/20;if(tx>=195)garageAction();}garage();return;}
    if(scene==PAUSE&&(menuPressed(BUTTON_Y)||menuPressed(BUTTON_B))){scene=RACE;return;}int n=scene==FINISH?2:scene==MENU?5:3;if(dy)menuItem=(menuItem+dy+n)%n;bool activate=menuPressed(BUTTON_A);if(tap&&(scene==MENU?tx>=8&&tx<174:tx>=38&&tx<=282)){int y=scene==MENU?61:scene==PAUSE?83:155;int spacing=scene==MENU?37:38;int index=(ty-y)/spacing;if(ty>=y&&index<n&&(ty-y)%spacing<30){menuItem=index;activate=true;}}if(activate)menuAction();if(scene==MENU)mainMenu();else if(scene==PAUSE)pauseMenu();else if(scene==FINISH)finishMenu();else if(scene==SETTINGS)settings();else if(scene==GARAGE)garage();else if(scene==TUNING)tuning();else if(scene==CAREER)careerMenu();else if(scene==TRACKSELECT)trackMenu();else{world();hud();}}
};
