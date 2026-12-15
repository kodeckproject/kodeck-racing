#include "K3DGame.h"
#include <cassert>
#include <iostream>
Kodeck kodeck;uint32_t clockMs=100;bool failAlloc=false,skipDraw=false;int zoomCount=0,spriteW=0,spriteH=0;
void tick(RacingGame&g,int button=-1){clockMs+=33;kodeck.pressBits=button<0?0:1<<button;g.tick();kodeck.pressBits=0;}
void tap(RacingGame&g,int x,int y){kodeck.touch.x=x;kodeck.touch.y=y;kodeck.touch.count=1;tick(g);kodeck.touch.count=0;tick(g);}
void ppm(const LGFX_Sprite&s,const char*path){FILE*f=fopen(path,"wb");fprintf(f,"P6\n%d %d\n255\n",s.w,s.h);for(auto c:s.buf){unsigned char p[]={static_cast<unsigned char>(((c>>11)&31)*255/31),static_cast<unsigned char>(((c>>5)&63)*255/63),static_cast<unsigned char>((c&31)*255/31)};fwrite(p,1,3,f);}fclose(f);}
int main(int argc,char**){
  // Actual depth/Gouraud raster: near triangle wins independent of draw order;
  // interpolation produces a nonconstant color, and tile reuse clears coverage.
  {K3D::DepthTile t;assert(t.begin(0,0,20,20));using K3D::RasterVertex;using K3D::Lit;
    RasterVertex a{1,1,.20f,{31,0,0},0,0},b{18,1,.20f,{0,63,0},1,0},c{1,18,.20f,{0,0,31},0,1};
    K3D::rasterTriangle(t,a,b,c);auto v=t.pixels[3*20+3];assert(t.depth[3*20+3]>0&&v!=t.pixels[3*20+8]);
    a.iz=b.iz=c.iz=.10f;a.color=b.color=c.color={0,0,0};K3D::rasterTriangle(t,a,b,c);assert(t.pixels[3*20+3]==v);
    a.iz=b.iz=c.iz=.30f;a.color=b.color=c.color={31,63,31};K3D::rasterTriangle(t,a,b,c);assert(t.pixels[3*20+3]==0xffff);
    assert(t.begin(0,0,10,10)&&t.depth[0]==0&&t.depth[33]==0);
    a.iz=b.iz=c.iz=.3f;a.color=b.color=c.color={20,40,20};K3D::rasterTriangle(t,a,b,c,3);bool varied=false;uint16_t ref=t.pixels[33];for(int i=0;i<100;i++)if(t.depth[i]&&t.pixels[i]!=ref)varied=true;assert(varied);free(t.storage);}
  // Same triangles in FLOAT, FIXED and host fallback for XTENSA; compare coverage and RGB565.
  {using namespace K3D;DepthTile t[3];for(auto& x:t)assert(x.begin(0,0,96,72));
    RasterVertex a{-12.3f,4.4f,.12f,{30,7,9},-.4f,.13f},b{90.1f,18.3f,.33f,{7,60,8},1.7f,-.2f},c{12.2f,69.8f,.42f,{8,9,30},.3f,1.3f};
    for(int m=0;m<3;m++){rasterMode()=m;rasterTriangle(t[m],a,b,c,3);rasterTriangle(t[m],c,b,a,3);}
    int covered=0,miss=0,changed=0;for(int i=0;i<96*72;i++){assert(t[1].depth[i]==t[2].depth[i]);if(t[1].depth[i])assert(t[1].pixels[i]==t[2].pixels[i]);if(t[0].depth[i])++covered;if(bool(t[0].depth[i])!=bool(t[1].depth[i]))++miss;if(t[0].depth[i]&&t[1].depth[i]&&t[0].pixels[i]!=t[1].pixels[i])++changed;}
    assert(covered>2000&&miss<=2&&changed<covered/20);for(auto&x:t)free(x.storage);rasterMode()=FixedRaster;
    for(int n=-300;n<=300;n++)for(int d=1;d<20;d++)assert(floorDivide<true>(n,d)==int(floorf(float(n)/d))&&floorDivide<true>(n,d)==floorDivide<false>(n,d));
    for(int r=0;r<=31;r++)for(int g=0;g<=63;g++)for(int b=0;b<=31;b++)assert(pack565<true>(r,g,b)==pack565<false>(r,g,b));}
  {K3D::RawRows r;uint16_t out[24]={},in[]={0x1234,0xabcd,0x7654};r.ptr=out;r.w=6;r.h=4;assert(r.write(2,1,3,in)&&out[8]==in[0]&&out[10]==in[2]);r.swap=true;assert(r.write(2,2,3,in)&&out[14]==0x3412&&out[15]==0xcdab);assert(!r.write(5,2,3,in)&&!r.write(0,4,1,in));}
  // Bounded float rounding agrees with libm, including negative half ties.
  {using namespace K3D;for(int i=-65536;i<=65536;i++){float x=i*.125f;assert(fastFloor(x)==int(floorf(x)));assert(fastCeil(x)==int(ceilf(x)));assert(fastRound(x)==lroundf(x));}}
  // Direct road pixels preserve sampling, native/swapped colors and guard words.
  {using namespace K3D;alignas(4) uint16_t dst[324];for(int n=1;n<=320;n++){for(int sw=0;sw<2;sw++)for(int off=1;off<=2;off++){
    uint16_t base=uint16_t(n*197);int32_t tx=-n*9831,dx=31731+n*53;const uint8_t* row=asphaltMap+(n&63)*64;
    for(auto& x:dst)x=0x5aa5;
    roadPixels(dst+off,n,tx,dx,row,base,sw);
    for(int i=0;i<n;i++){uint16_t c=modulate(base,row[((tx+(i/2)*dx)>>16)&63]);assert(dst[i+off]==(sw?swap565(c):c));}assert(dst[off-1]==0x5aa5&&dst[n+off]==0x5aa5);
  }}}
  std::cout<<"Fast rounding: 131073 cases; direct road spans: 1280 native/swapped aligned/unaligned cases OK\n";
  // Blocked SRAM raster must exactly match a contiguous depth tile, including
  // clipped triangles, overdraw, partial final stripe and untouched colours.
  {using namespace K3D;DepthTile ref,out;assert(ref.begin(7,11,101,83));assert(out.begin(7,11,101,83));
    std::vector<uint16_t> temp(101*32*2);std::vector<RasterVertex> v;uint32_t rng=991;
    auto rand=[&](){rng=rng*1664525u+1013904223u;return rng;};
    for(int i=0;i<300;i++)v.push_back({float(int(rand()%170)-20)+.3f,float(int(rand()%140)-15)+.7f,float(1+rand()%90)*.01f,{float(rand()%32),float(rand()%64),float(rand()%32)},float(int(rand()%160)-80)*.02f,float(int(rand()%160)-80)*.02f});
    auto draw=[&](DepthTile& t){for(int i=0;i<300;i+=3)rasterFixed<true,true>(t,v[i],v[i+1],v[i+2],i%4?i%6:-1);};draw(ref);
    for(int h:{12,16,24,32}){assert(out.begin(7,11,101,83));renderBlockedBand(out,temp.data(),101*32,h,draw);for(int i=0;i<101*83;i++){assert(ref.depth[i]==out.depth[i]);if(ref.depth[i])assert(ref.pixels[i]==out.pixels[i]);}}
    for(bool swap:{false,true}){std::vector<uint16_t> frame(128*112,0xa55a);RawRows raw;raw.ptr=frame.data();raw.w=128;raw.h=112;raw.swap=swap;
      renderBlockedBand(out,temp.data(),101*32,16,draw,&raw);
      for(int y=0;y<112;y++)for(int x=0;x<128;x++){uint16_t expected=0xa55a;if(x>=7&&x<108&&y>=11&&y<94){int i=(y-11)*101+x-7;if(ref.depth[i])expected=swap?swap565(ref.pixels[i]):ref.pixels[i];}assert(frame[y*128+x]==expected);}}
    ref.release();out.release();std::cout<<"Block tiles: 4 stripe sizes, 100 overlapping triangles, depth and RGB565 match\n";
  }
  // Conservative depth rejection, including full unsigned range and equality.
  {using namespace K3D;alignas(16) uint16_t z[8];uint32_t rng=73;
   for(int i=0;i<100000;i++){rng=rng*1664525u+1013904223u;uint16_t upper=rng>>16;bool want=true;
    for(int k=0;k<8;k++){rng=rng*1664525u+1013904223u;z[k]=i%3==0?upper:i%3==1?uint16_t(upper+(65535u-upper)*(rng>>16)/65535u):uint16_t(rng>>16);want=want&&z[k]>=upper;}assert(occluded8(z,upper)==want);}
   for(int tex=0;tex<2;tex++)for(int slope=-4;slope<=4;slope++){DepthTile a,b;assert(a.begin(0,0,96,1)&&b.begin(0,0,96,1));b.internal=true;
    for(int x=0;x<96;x++){a.depth[x]=b.depth[x]=x%32<24?60000:100;a.pixels[x]=b.pixels[x]=0x1234;}
    SpanPoint p{4000000,1200000,2000000,900000,3000000,-3000000},d{slope*3500,1000,2000,-1000,200000,-200000};
    if(tex){fixedSpan<true,true,true>(a,0,96,p,d,materialMaps);fixedSpan<true,true,true>(b,0,96,p,d,materialMaps);}else{fixedSpan<true,false,true>(a,0,96,p,d,nullptr);fixedSpan<true,false,true>(b,0,96,p,d,nullptr);}
    for(int x=0;x<96;x++)assert(a.depth[x]==b.depth[x]&&a.pixels[x]==b.pixels[x]);
    a.release();b.release();}
   std::cout<<"Depth blocks: 100000 unsigned mask cases and 18 overlapping span cases OK\n";
  }
  // Packed lane modulation: exhaustive 128x128x256 legal red/blue/texel values.
  {using namespace K3D;for(int r=0;r<128;r++)for(int b=0;b<128;b++)for(unsigned k=0;k<256;k++){
    int g=(r+b+int(k))&127;assert(modulate565<false>(r,g,b,k,true)==modulate565<false>(r,g,b,k,false));}
   for(int r:{-2,-1,0,31,127,128,255})for(int b:{-2,-1,0,31,127,128,255})for(unsigned k=0;k<256;k++)assert(modulate565<true>(r,33,b,k,true)==modulate565<true>(r,33,b,k,false));
   std::cout<<"Packed RGB565: 4194304 bounded combinations and 12544 fallback/boundary combinations OK\n";
  }
  // New batched projection versus reference, including sub-native scales,
  // partial screen clipping and rejection by near plane.
  {using namespace K3D;rasterMode()=TurboRaster;
   for(int model=0;model<5;model++)for(int scale=2;scale<=4;scale++)for(int pose=0;pose<6;pose++){
     LGFX_Sprite a,b;a.fillScreen(0x18C3);b.fillScreen(0x18C3);
     Vec pos={pose==4?3.5f:pose==5?-3.5f:0.f,-1.7f,pose==3?1.1f:6.6f};
     fastRasterEnabled()=false;car(a,pos,pose*.63f,0xF986,330,75,true,model,.62f,0,0,false,{0,true,true},true,true,scale,true);
     fastRasterEnabled()=true;car(b,pos,pose*.63f,0xF986,330,75,true,model,.62f,0,0,false,{0,true,true},true,true,scale,true);
     assert(a.buf==b.buf&&a.triangles==b.triangles);
   }
   rasterMode()=FixedRaster;std::cout<<"Batched projection: 90 OPT ON/OFF image and count cases OK\n";
  }
  // TURBO row partition must preserve pixels and triangle counter at all angles.
  {using namespace K3D;renderStages().parallel=0;for(int model=0;model<5;model++)for(int i=0;i<8;i++)for(int tex=0;tex<2;tex++){
    LGFX_Sprite a,b;a.fillScreen(0x18C3);b.fillScreen(0x18C3);rasterMode()=FixedRaster;car(a,{0,-1.7f,6.6f},i*.785398f,0xF986,330,75,true,model,.62f,0,0,false,{0,true,true},true,true,4,tex);
    rasterMode()=TurboRaster;car(b,{0,-1.7f,6.6f},i*.785398f,0xF986,330,75,true,model,.62f,0,0,false,{0,true,true},true,true,4,tex);assert(a.buf==b.buf&&a.triangles==b.triangles);}
    #if defined(K3D_TEST_THREADS)
    assert(renderStages().parallel>0);
#ifndef K3D_NO_BLOCK_TILE
    assert(renderStages().block>0);
#endif
    #endif
    alignas(16) uint16_t test[48];for(int offset=0;offset<8;offset++)for(int count=0;count<=32;count++){for(auto& x:test)x=0x5a5a;clearDepth(test+offset,count,true);for(int i=0;i<48;i++)assert(test[i]==(i>=offset&&i<offset+count?0:0x5a5a));}rasterMode()=FixedRaster;}
  std::cout<<"TURBO: 80 car image and triangle count equivalence cases; depth clear bounds OK\n";
  for(int c=0;c<5;c++)for(int d=0;d<3;d++){const auto&m=K3D::models[c][d];assert(m.nv+K3D::kits[c].nv+K3D::wings[c].nv<=K3D::MeshVertexLimit&&m.nf+K3D::kits[c].nf+K3D::wings[c].nf<=K3D::MeshFaceLimit);}
  const uint16_t colors[]={0xFB42,0x365F,0xE986,0x4DC6,0xEF7D};
  // exercise geometry all cars and angles, ensure visible triangles and valid indexed faces
  for(int c=0;c<5;c++)for(int d=0;d<3;d++){
    const auto&m=K3D::models[c][d];assert(m.nv<=1350&&m.nf<=1120);for(int i=0;i<m.nf;i++){auto f=m.f[i];assert(f.a<m.nv&&f.b<m.nv&&f.c<m.nv&&f.d<m.nv&&f.material<13);}
    for(int angle=0;angle<12;angle++){LGFX_Sprite img;img.fillScreen(0x18C3);K3D::car(img,{0,-1.8f,7.2f},angle*3.14159265f/6,colors[c],330,75,d!=0,c,.55f,0,0,false,{0,false,false},d==2);assert(img.triangles>10);if(argc>1&&d==1&&(angle==7||angle==1||angle==3)){char path[80];snprintf(path,sizeof(path),"car%d_%d.ppm",c,angle);ppm(img,path);}}
  }
  RacingGame game; kodeck.nvs["rcredits"]=5000;game.begin();tick(game);
  tick(game,BUTTON_X);tick(game,BUTTON_A);tick(game,BUTTON_B);tick(game); // wireless lobby, host, back to solo
  assert(kodeck.nvs["rcredits"]==5000);
  tap(game,150,185); // settings
  tap(game,299,84); // native -> 160x120
  assert(spriteW==160&&spriteH==120);
  tap(game,299,84); // 240x180
  assert(spriteW==240&&spriteH==180);
  tick(game,BUTTON_B);tick(game);assert(kodeck.nvs["rres"]==1&&zoomCount>0);
  tap(game,150,147); // garage
  tap(game,300,123); // next car
  tap(game,240,123); // buy/equip
  assert(kodeck.nvs["rcar"]==1&&kodeck.nvs["rowned"]==3&&kodeck.nvs["rcredits"]==4200);
  tap(game,240,143); // engine upgrade
  assert(kodeck.nvs["rc1u0"]==1&&kodeck.nvs["rcredits"]==4060);
  for(int i=0;i<5;i++){tap(game,240,143);}assert(kodeck.nvs["rc1u0"]==5&&kodeck.nvs["rcredits"]==2100);
  tick(game,BUTTON_B);tick(game);tap(game,150,72); // start race
  kodeck.heldBits=1<<BUTTON_A;for(int i=0;i<140;i++)tick(game);if(argc>1)ppm(kodeck.screen,"race.ppm");kodeck.heldBits=0;
  tick(game,BUTTON_Y);tick(game);tap(game,150,133); // paused -> settings
  failAlloc=true;tap(game,299,84); // native (2) then request low (0) fails => native
  tap(game,299,84);tick(game,BUTTON_B);assert(kodeck.nvs["rres"]==2);
  failAlloc=false;
  for(int track=0;track<K3Tracks::Count;track++)for(int quality=0;quality<3;quality++)for(int res=0;res<3;res++){
    kodeck.nvs["rtrack"]=track;kodeck.nvs["rquality"]=quality;kodeck.nvs["rres"]=res;
    RacingGame test;test.begin();tick(test);tap(test,150,72);
    kodeck.heldBits=1<<BUTTON_A;for(int f=0;f<100;f++)tick(test);kodeck.heldBits=0;
    assert(kodeck.screen.buf.size()==320*240);
    if(argc>1&&quality==2&&res==2){char path[40];snprintf(path,sizeof(path),"track%d.ppm",track);ppm(kodeck.screen,path);}
  }
  // Road periodicity, timed crossings, final ranking and real AI progress.
  for(int tr=0;tr<K3Tracks::Count;tr++)for(float z: {0.f,12.f,399.f,2399.f}){
    assert(fabsf(K3Race::center(z,tr)-K3Race::center(z+K3Race::LapLength,tr))<.002f);
    assert(fabsf(K3Race::slope(z,tr)-K3Race::slope(z+K3Race::LapLength,tr))<.0001f);}
  K3Race::Field field;field.reset();assert(field.position==8&&field.countdown==3);
  field.updateLaps(2399,2401,.1f,50);assert(field.laps==1&&fabsf(field.lastLap-49.95f)<.001f);
  field.updateLaps(4799,4801,.1f,98);assert(field.laps==2&&fabsf(field.bestLap-48)<.001f);
  field.ai[0].finish=145;field.ai[1].finish=149.99f;
  field.updateLaps(7199,7201,.1f,150);assert(field.laps==3&&field.position==2&&fabsf(field.playerFinish-149.95f)<.001f);
  for(int tr=0;tr<K3Tracks::Count;tr++){
    field.reset();bool changed=false;float prev=0;
    for(int k=1;k<=6000;k++){float t=k*.04f,pos=t*49;field.step(.04f,t,prev,pos,0,49,tr);prev=pos;for(auto&r:field.ai){assert(std::isfinite(r.z)&&r.speed>=0&&fabsf(r.x)<=2.71f);if(fabsf(r.x-r.target)>.01f)changed=true;}}
    assert(changed);for(auto&r:field.ai)assert(r.finish>=0);
  }
  // Independent physics: gear transitions, braking, boost, drift recharge and surface behavior.
  using namespace K3Physics;
  const Spec base{60,17,1,43,23}, tuned{70,24,1.375f,60.5f,30.5f};
  Drive d;float v=0,x=0,z=0;
  for(int i=0;i<500;i++){z+=d.step(.02f,z,v,x,base,{0,true,false,false,false},0,4.8f);x=0;}
  assert(v>55&&v<=60.001f&&d.gear==6&&d.rpm>=1100&&d.rpm<8300);
  float noBoost=v;float firstNitro=d.nitro;
  for(int i=0;i<150;i++){z+=d.step(.02f,z,v,x,base,{0,true,false,false,true},0,4.8f);x=0;}
  assert(v>noBoost+5&&v<=71.401f&&d.nitro<firstNitro-65&&d.boosting);
  for(int i=0;i<400;i++){z+=d.step(.02f,z,v,x,base,{0,true,false,false,true},0,4.8f);x=0;}
  assert(d.nitro==0&&!d.boosting&&v<=60.01f);
  float before=d.nitro;v=43;x=0;d.vx=0;d.yaw=0;bool sawDrift=false;
  for(int i=0;i<55;i++){z+=d.step(.02f,z,v,x,base,{.85f,true,false,true,false},0,4.8f);sawDrift|=d.drifting;x=0;}
  assert(sawDrift&&d.nitro>before&&d.driftSeconds>0&&d.braking);
  for(int i=0;i<200;i++){z+=d.step(.02f,z,v,x,base,{0,false,true,false,true},0,4.8f);x=0;}
  assert(v==0&&d.gear==1&&!d.boosting);
  assert(surface(0,1000,2,4.8f)==Wet&&surface(5,0,0,4.8f)==Grass&&surface(5,0,1,4.8f)==Sand&&surface(5,0,2,4.8f)==Gravel);
  assert(surface(0,1450,2,4.8f)==Asphalt&&surface(0,3400,2,4.8f)==Wet);
  Drive asphalt,sand,rally;float va=40,vs=40,vr=40,xa=0,xs=6,xr=6;
  for(int i=0;i<300;i++){asphalt.step(.02f,0,va,xa,base,{0,true,false,false,false},1,4.8f);sand.step(.02f,0,vs,xs,base,{0,true,false,false,false},1,4.8f);rally.step(.02f,0,vr,xr,tuned,{0,true,false,false,false},1,4.8f);xa=0;xs=xr=6;}
  assert(va>vs+20&&vr>vs+4&&sand.contact==Sand);
  Drive stock,up;float vb=0,vu=0,xb=0,xu=0;
  for(int i=0;i<100;i++){stock.step(.02f,0,vb,xb,base,{0,true,false,false,false},0,4.8f);up.step(.02f,0,vu,xu,tuned,{0,true,false,false,false},0,4.8f);}
  assert(vu>vb+5);
  Drive dryBrake,wetBrake,tunedBrake;float vd=45,vw=45,vt=45,xd=0,xw=0,xt=0;
  for(int i=0;i<30;i++){dryBrake.step(.02f,0,vd,xd,base,{0,false,true,false,false},2,4.8f);wetBrake.step(.02f,1000,vw,xw,base,{0,false,true,false,false},2,4.8f);tunedBrake.step(.02f,0,vt,xt,tuned,{0,false,true,false,false},2,4.8f);}
  assert(vw>vd+3&&vd>vt+5);
  Drive blocked;float blockedV=30,blockedX=0;blocked.step(.1f,0,blockedV,blockedX,base,{0,true,false,false,true},0,4.8f,false);assert(!blocked.boosting&&blocked.nitro==100);
  Drive small,large;float v1=30,v2=30,x1=0,x2=0;
  float dz1=0,dz2=large.step(.12f,100,v2,x2,base,{.4f,true,false,false,false},0,4.8f);
  for(int i=0;i<6;i++)dz1+=small.step(.02f,100+dz1,v1,x1,base,{.4f,true,false,false,false},0,4.8f);
  assert(fabsf(v1-v2)<.01f&&fabsf(x1-x2)<.01f&&fabsf(dz1-dz2)<.01f);
  // No false drift in ordinary turns: all tracks, speeds and both steering directions.
  for(int tr=0;tr<5;tr++)for(float initial: {0.f,8.f,25.f,55.f})for(float dir: {-1.f,1.f}){
    Drive steerTest;float sp=initial,lat=0,pos=270;
    for(int k=0;k<40;k++){pos+=steerTest.step(.02f,pos,sp,lat,base,{dir,true,false,false,false},tr,4.8f);assert(!steerTest.drifting&&fabsf(steerTest.yaw)<=.161f&&steerTest.nitro==100);}
    assert(lat*dir>0);
    for(int k=0;k<60;k++){pos+=steerTest.step(.02f,pos,sp,lat,base,{0,true,false,false,false},tr,4.8f);assert(!steerTest.drifting);}
    assert(fabsf(steerTest.yaw)<.01f&&fabsf(steerTest.vx)<.05f);
  }
  {Drive parked;float sp=0,lat=0;for(int k=0;k<50;k++)parked.step(.02f,0,sp,lat,base,{1,false,false,false,false},0,4.8f);assert(lat==0&&parked.yaw==0);}
  d.reset();assert(d.nitro==100&&d.gear==1&&d.vx==0&&d.driftSeconds==0);
  // Tuning: geometry differences, real part indices and visible add-ons at all angles.
  for(int c=0;c<5;c++)for(int detail=0;detail<2;detail++){
    const auto&m=K3D::models[c][detail];assert(m.nv+K3D::kits[c].nv+K3D::wings[c].nv<=K3D::MeshVertexLimit);assert(m.nf+K3D::kits[c].nf+K3D::wings[c].nf<=K3D::MeshFaceLimit);
    for(int angle=0;angle<12;angle++){LGFX_Sprite stockImg,tunedImg;stockImg.fillScreen(0x18C3);tunedImg.fillScreen(0x18C3);float a=angle*3.14159265f/6;
      K3D::car(stockImg,{0,-1.7f,6.6f},a,colors[c],210,90,detail,c);K3D::car(tunedImg,{0,-1.7f,6.6f},a,colors[c],210,90,detail,c,.55f,0,0,false,{0xDE65,true,true});assert(tunedImg.triangles>10&&stockImg.buf!=tunedImg.buf);
      if(argc>1&&detail&&angle==7){char path[80];snprintf(path,sizeof(path),"tuned%d.ppm",c);ppm(tunedImg,path);}}
  }
  kodeck.nvs.clear();kodeck.nvs["rcredits"]=5000;kodeck.nvs["rc0u0"]=2;RacingGame tuning;tuning.begin();tick(tuning);tap(tuning,150,147);tap(tuning,150,226);
  tap(tuning,260,100);assert(kodeck.nvs["rc0u4"]==1&&kodeck.nvs["rcredits"]==4830);
  tap(tuning,260,118);assert(kodeck.nvs["rc0u5"]==1&&kodeck.nvs["rcredits"]==4670);
  tap(tuning,260,136);assert(kodeck.nvs["rc0u6"]==1&&kodeck.nvs["rcredits"]==4470);
  tap(tuning,200,154);tap(tuning,260,154);assert(kodeck.nvs["rc0s0"]==25&&kodeck.nvs["rcredits"]==4370);
  tap(tuning,260,154);assert(kodeck.nvs["rcredits"]==4370); // already fitted
  tap(tuning,85,154);tap(tuning,260,154);assert(kodeck.nvs["rc0s0"]==24&&kodeck.nvs["rcredits"]==4370); // factory
  tap(tuning,200,154);tap(tuning,260,154);assert(kodeck.nvs["rc0s0"]==25&&kodeck.nvs["rcredits"]==4370); // free re-equip
  tap(tuning,200,172);tap(tuning,260,172);assert(kodeck.nvs["rc0s1"]==25&&kodeck.nvs["rcredits"]==4190);
  tap(tuning,200,190);tap(tuning,260,190);assert(kodeck.nvs["rc0s2"]==25&&kodeck.nvs["rcredits"]==3740);
  tap(tuning,200,208);tap(tuning,260,208);assert(kodeck.nvs["rc0s3"]==25&&kodeck.nvs["rcredits"]==3360);
  RacingGame reload;reload.begin();tick(reload);tap(reload,150,147);tap(reload,150,226);tap(reload,260,208);assert(kodeck.nvs["rcredits"]==3360&&kodeck.nvs["rc0s3"]==25&&kodeck.nvs["rc0u0"]==2);
  tick(reload,BUTTON_B);tick(reload);tap(reload,300,123);tap(reload,150,226);tap(reload,260,100);tap(reload,200,154);tap(reload,260,154);assert(!kodeck.nvs.count("rc1s0")&&!kodeck.nvs.count("rc1u4")&&kodeck.nvs["rcredits"]==3360);
  // Transmission and suspension parameter effects independent of the UI.
  const Spec fastShift{60,17,1,43,23,.55f,1}, firm{60,17,1,43,23,1,1.5f};
  Drive normalShift,quickShift;float vn=14,vq=14,xn=0,xq=0;normalShift.step(.02f,0,vn,xn,base,{0,true,false,false,false},0,4.8f);quickShift.step(.02f,0,vq,xq,fastShift,{0,true,false,false,false},0,4.8f);assert(quickShift.gear==2&&normalShift.gear==2&&quickShift.shiftTime<normalShift.shiftTime);
  Drive soft,hard;vn=vq=25;xn=xq=0;soft.step(.1f,0,vn,xn,base,{.8f,true,false,false,false},0,4.8f);hard.step(.1f,0,vq,xq,firm,{.8f,true,false,false,false},0,4.8f);assert(hard.vx>soft.vx);
  // Full game, accelerated host rendering, pause freezes simulation, one-time payout.
  skipDraw=true;kodeck.nvs.clear();kodeck.nvs["rquality"]=0;kodeck.nvs["rres"]=2;kodeck.nvs["rcredits"]=500;
  RacingGame full;full.begin();tick(full);tap(full,150,72);kodeck.heldBits=1<<BUTTON_A;
  for(int k=0;k<30;k++){tick(full);}
  tick(full,BUTTON_Y);for(int k=0;k<100;k++){tick(full);}
  assert(kodeck.nvs["rcredits"]==500);tick(full,BUTTON_Y);
  // A fixed centered stick is deliberately a poor driver, but can finish even off-road.
  for(int k=0;k<22000&&kodeck.nvs["rcredits"]==500;k++){clockMs+=100;full.tick();}
  int reward=kodeck.nvs["rcredits"]-500;assert(reward>=180&&reward<=900);assert(kodeck.nvs["r4best0"]>0);
  assert(kodeck.nvs.count("rbest0")==0);for(int k=0;k<100;k++)tick(full);assert(kodeck.nvs["rcredits"]==500+reward);
  kodeck.heldBits=0;skipDraw=false;
  // Career: locked cups, failure/retry, difficulty, saved stages and one-time bonus.
  using namespace K3Career;
  Progress cp;assert(cp.unlocked(0)&&!cp.unlocked(1)&&!cp.choose(1));assert(cp.setDifficulty(-1)&&cp.difficulty==0);
  auto rr=cp.finish(8);assert(!rr.ended&&cp.stage==1&&cp.points==1&&!cp.setDifficulty(1)&&!cp.choose(1));
  Progress restored;restored.load(cp.pack());assert(restored.stage==1&&restored.points==1&&restored.difficulty==0);
  rr=restored.finish(8);assert(rr.ended&&!rr.passed&&rr.bonus==0&&restored.stage==0);
  restored.finish(1);rr=restored.finish(8);assert(rr.passed&&rr.firstClear&&rr.bonus==360&&restored.unlocked(1));
  restored.finish(1);rr=restored.finish(1);assert(rr.passed&&!rr.firstClear&&rr.bonus==0);
  assert(restored.choose(1)&&restored.selected==1&&restored.track()==1);assert(restored.setDifficulty(1));
  restored.finish(2);assert(restored.track()==0);restored.finish(3);assert(restored.track()==1);rr=restored.finish(8);assert(!rr.passed&&!restored.unlocked(2));
  restored.finish(1);restored.finish(3);rr=restored.finish(4);assert(rr.passed&&rr.bonus==850&&restored.choose(1)&&restored.track()==2);
  restored.setDifficulty(1);restored.finish(2);restored.finish(2);rr=restored.finish(2);assert(rr.passed&&rr.bonus==1875&&restored.cleared==7);
  assert(aiScale(0)<aiScale(1)&&aiScale(1)<aiScale(2)&&rewardFor(900,2)==1125);
  // Full career race through actual game UI. Resume last Rookie event with 9 points.
  kodeck.nvs.clear();kodeck.nvs["rcredits"]=500;kodeck.nvs["rtrack"]=2;kodeck.nvs["rquality"]=0;
  Progress active;active.finish(2);kodeck.nvs["r7career"]=active.pack();skipDraw=true;
  RacingGame cupGame;cupGame.begin();tick(cupGame);tap(cupGame,150,221);tap(cupGame,150,204);
  kodeck.heldBits=1<<BUTTON_A;for(int k=0;k<22000&&kodeck.nvs["rcredits"]==500;k++){clockMs+=100;cupGame.tick();}
  kodeck.heldBits=0;Progress saved;saved.load(kodeck.nvs["r7career"]);assert(saved.unlocked(1)&&saved.stage==0&&saved.points==0);int paid=kodeck.nvs["rcredits"];assert(paid>=1130&&paid<=1850&&kodeck.nvs["rtrack"]==2&&kodeck.nvs["r4best0"]>0);
  for(int k=0;k<100;k++){tick(cupGame);}assert(kodeck.nvs["rcredits"]==paid);tap(cupGame,150,205);assert(kodeck.nvs["rtrack"]==2);
  RacingGame careerReload;careerReload.begin();tick(careerReload);tap(careerReload,150,221);tap(careerReload,300,42);Progress next;next.load(kodeck.nvs["r7career"]);assert(next.selected==1&&next.track()==1);
  skipDraw=false;
  assert(K3D::mix(0,0xffff,0)==0&&K3D::mix(0,0xffff,1)==0xffff);
  // Music: scheduled notes, no blocking, FX priority, stop and restart.
  struct TestSound {int notes=0,stops=0;void beep(float hz,int duration,float volume){assert(((hz>=262&&hz<=659&&duration==95)||(hz>=131&&hz<=196&&duration==250))&&volume>0);++notes;}void stop(){++stops;}} sound;
  K3Music::Sequencer seq;seq.tick(sound,100,true,0);assert(sound.notes==2);seq.tick(sound,150,true,0);assert(sound.notes==2);seq.tick(sound,230,true,300);assert(sound.notes==2);seq.tick(sound,310,true,300);assert(sound.notes==3);seq.tick(sound,320,false,0);assert(sound.stops==1);seq.tick(sound,330,false,0);assert(sound.stops==1);seq.tick(sound,340,true,0);assert(sound.notes==5);
  assert(surface(6,0,3,4.8f)==Snow&&surface(6,0,4,4.8f)==Grass&&ground(Snow).grip<ground(Grass).grip);
  for(int tr=0;tr<K3Tracks::Count;tr++)for(int other=0;other<tr;other++)assert(strcmp(K3Tracks::recordKey(tr),K3Tracks::recordKey(other))!=0);
  kodeck.nvs.clear();kodeck.nvs["rtrack"]=3;RacingGame polish;polish.begin();tick(polish);tap(polish,150,108);tap(polish,150,200);assert(kodeck.nvs["rtrack"]==4);tap(polish,150,108);tap(polish,150,50);assert(kodeck.nvs["rtrack"]==0);tap(polish,150,185);tap(polish,299,225);tick(polish,BUTTON_B);assert(kodeck.nvs["r9music"]==0);RacingGame reloadMusic;reloadMusic.begin();tick(reloadMusic);tap(reloadMusic,150,185);tap(reloadMusic,299,225);tick(reloadMusic,BUTTON_B);assert(kodeck.nvs["r9music"]==1);
  // Engineering window wrap, reset and overflow-safe averaging.
  K3Diag::Window w;assert(w.count==0&&w.average().logic==0&&w.worst()==0);
  for(unsigned i=1;i<=70;i++)w.add({i*1000,2000,500,40});
  assert(w.count==60&&w.average().logic==40500&&w.average().present==2000&&w.worst()==72000);
  w.clear();assert(w.count==0&&w.worst()==0);
  // Open diagnostic screen from settings and persist the overlay independently.
  kodeck.nvs.clear();RacingGame diag;diag.begin();tick(diag);tap(diag,150,185);tick(diag,BUTTON_X);tick(diag,BUTTON_A);assert(kodeck.nvs["r10diag"]==1);tick(diag,BUTTON_X);tick(diag,BUTTON_B);tick(diag,BUTTON_B);tick(diag);
  RacingGame diagReload;diagReload.begin();tick(diagReload);tap(diagReload,150,185);tick(diagReload,BUTTON_X);tick(diagReload,BUTTON_A);assert(kodeck.nvs["r10diag"]==0);tick(diagReload,BUTTON_B);tick(diagReload,BUTTON_B);
  // Touch-only navigation, settings, direct track selection, and one action per contact.
  kodeck.nvs.clear();kodeck.nvs["rcredits"]=5000;kodeck.nvs["rquality"]=1;RacingGame touchGame;touchGame.begin();tick(touchGame);
  tap(touchGame,150,108);tap(touchGame,150,200);assert(kodeck.nvs["rtrack"]==4);
  tap(touchGame,150,108);tap(touchGame,280,14);assert(kodeck.nvs["rtrack"]==4); // cancel track selection
  tap(touchGame,150,185);
  tap(touchGame,291,40); // volume +5
  tap(touchGame,180,40); // volume -5
  tap(touchGame,291,40); // final 40%
  tap(touchGame,291,63); // high
  tap(touchGame,291,86); // 160x120
  tap(touchGame,291,109); // 45fps
  tap(touchGame,180,132); // brightness -20
  tap(touchGame,230,155); // fx off
  tap(touchGame,230,178); // engine off
  tap(touchGame,230,201); // fps on
  tap(touchGame,230,224); // music off
  tap(touchGame,180,15); // diagnostics
  tap(touchGame,80,227);assert(kodeck.nvs["r10diag"]==1);
  tap(touchGame,230,227);tap(touchGame,280,14);tap(touchGame,280,14);
  assert(kodeck.nvs["rvol"]==40&&kodeck.nvs["rquality"]==2&&kodeck.nvs["rres"]==0&&kodeck.nvs["rcap"]==45&&kodeck.nvs["rbright"]==180);
  assert(kodeck.nvs["rfx"]==0&&kodeck.nvs["rengine"]==0&&kodeck.nvs["rfps"]==1&&kodeck.nvs["r9music"]==0);
  tap(touchGame,150,147);tap(touchGame,300,123);tap(touchGame,240,123);assert(kodeck.nvs["rcredits"]==4200);
  // Hold + concurrent A: only one upgrade; dragging into another price does not buy it.
  kodeck.touch.count=1;kodeck.touch.x=240;kodeck.touch.y=143;tick(touchGame,BUTTON_A);
  for(int i=0;i<30;i++){tick(touchGame);}kodeck.touch.y=163;tick(touchGame);
  kodeck.touch.count=0;tick(touchGame);assert(kodeck.nvs["rcredits"]==4060&&kodeck.nvs["rc1u0"]==1&&!kodeck.nvs.count("rc1u1"));
  // Multi-finger start ignored until full release, and touch outside target is ignored.
  kodeck.touch.count=2;tick(touchGame);kodeck.touch.count=1;tick(touchGame);kodeck.touch.count=0;tick(touchGame);
  tap(touchGame,315,143);assert(kodeck.nvs["rcredits"]==4060);
  tap(touchGame,150,226);tap(touchGame,200,154);tap(touchGame,260,154);assert(kodeck.nvs["rc1s0"]==25&&kodeck.nvs["rcredits"]==3960);
  tap(touchGame,280,14);tap(touchGame,280,14);tap(touchGame,150,221);tap(touchGame,291,169);
  Progress touchCareer;touchCareer.load(kodeck.nvs["r7career"]);assert(touchCareer.difficulty==2);tap(touchGame,280,14);
  tap(touchGame,255,48);tap(touchGame,150,55);tap(touchGame,280,14);tick(touchGame); // browse, host, back
  tap(touchGame,150,72);tap(touchGame,165,37);tap(touchGame,150,133);tap(touchGame,291,40);tap(touchGame,280,14);
  assert(kodeck.nvs["rvol"]==45);tap(touchGame,150,93); // resume
  // Battery HUD: independent toggles, persistence, no reads while disabled, cache at 1 Hz.
  auto printed=[](const char* label){auto& a=kodeck.screen.printed;return std::find(a.begin(),a.end(),label)!=a.end();};
  kodeck.nvs.clear();kodeck.battery.voltsReads=kodeck.battery.pctReads=0;
  RacingGame batteryGame;batteryGame.begin();tick(batteryGame);tap(batteryGame,150,185);tap(batteryGame,130,15);
  assert(printed("[ ] OFF"));tap(batteryGame,230,80);assert(printed("[x] ON"));tap(batteryGame,280,14);
  assert(kodeck.nvs["rbatv"]==1&&kodeck.nvs["rbatpct"]==0);
  tap(batteryGame,150,72);kodeck.screen.printed.clear();tick(batteryGame);assert(printed("3.92V"));assert(kodeck.battery.voltsReads==1&&kodeck.battery.pctReads==0);
  for(int i=0;i<20;i++){tick(batteryGame);}assert(kodeck.battery.voltsReads==1);for(int i=0;i<20;i++){tick(batteryGame);}assert(kodeck.battery.voltsReads==2);
  tick(batteryGame,BUTTON_Y);tick(batteryGame);tap(batteryGame,150,133);tap(batteryGame,130,15);tap(batteryGame,230,119);tap(batteryGame,280,14);assert(kodeck.nvs["rbatv"]==1&&kodeck.nvs["rbatpct"]==1);tap(batteryGame,150,93);kodeck.screen.printed.clear();tick(batteryGame);assert(printed("3.92V 76%"));
  RacingGame batteryReload;batteryReload.begin();tick(batteryReload);tap(batteryReload,150,185);tap(batteryReload,130,15);tap(batteryReload,230,80);tap(batteryReload,280,14);assert(kodeck.nvs["rbatv"]==0&&kodeck.nvs["rbatpct"]==1);tap(batteryReload,150,72);kodeck.screen.printed.clear();tick(batteryReload);assert(printed("76%")&&!printed("3.92V 76%"));
  tick(batteryReload,BUTTON_Y);tick(batteryReload);tap(batteryReload,150,133);tap(batteryReload,130,15);tap(batteryReload,230,119);tap(batteryReload,280,14);assert(kodeck.nvs["rbatv"]==0&&kodeck.nvs["rbatpct"]==0);tap(batteryReload,150,93);int batteryVr=kodeck.battery.voltsReads,batteryPr=kodeck.battery.pctReads;kodeck.screen.printed.clear();for(int i=0;i<40;i++)tick(batteryReload);assert(!printed("76%")&&!printed("3.92V")&&kodeck.battery.voltsReads==batteryVr&&kodeck.battery.pctReads==batteryPr);
  // Clean install, low preset restoration, MAX shortcut, and retained legacy switches.
  {
    kodeck.nvs.clear();RacingGame fresh;fresh.begin();tick(fresh);
    tap(fresh,150,185);tap(fresh,280,14);
    auto checkMax=[](){assert(kodeck.nvs["rquality"]==2&&kodeck.nvs["rres"]==2&&kodeck.nvs["r17smooth"]==1&&kodeck.nvs["r17cartex"]==1&&kodeck.nvs["r17roadtex"]==1);};
    checkMax();
    for(int method=0;method<2;method++){
      for(auto key:{"rquality","rres","r17smooth","r17cartex","r17roadtex"})kodeck.nvs[key]=0;
      kodeck.nvs["rcap"]=45;kodeck.nvs["rcredits"]=772;
      RacingGame low;low.begin();tick(low);tap(low,150,185);tap(low,130,15);
      if(method)tick(low,BUTTON_Y);else tap(low,42,45);
      tap(low,280,14);checkMax();
      assert(kodeck.nvs["rcap"]==45&&kodeck.nvs["rcredits"]==772);
    }
    float worst=0;
    for(int track=0;track<5;track++)for(int j=-16;j<=8*7480;j++){
      float z=j*.125f;
      worst=max(worst,fabsf(K3Race::center(z,track)-K3Curves::center(z,track)));
    }
    std::cout<<"MAX: fresh profile, touch and Y, saved cap/credits OK; max road error (m) "<<worst<<"\n";
    assert(worst<.004f);
  }
  // Existing profiles with effects off: touch switches, dependency and persistence.
  kodeck.nvs.clear();kodeck.nvs["r17smooth"]=kodeck.nvs["r17cartex"]=kodeck.nvs["r17roadtex"]=0;RacingGame effects;effects.begin();tick(effects);tap(effects,150,185);tap(effects,130,15);tap(effects,230,149);tap(effects,230,183);tap(effects,230,217);tap(effects,280,14);assert(kodeck.nvs["r17smooth"]==1&&kodeck.nvs["r17cartex"]==1&&kodeck.nvs["r17roadtex"]==1);
  RacingGame effectsReload;effectsReload.begin();tick(effectsReload);tap(effectsReload,150,185);tap(effectsReload,130,15);tap(effectsReload,230,149);tap(effectsReload,280,14);assert(kodeck.nvs["r17smooth"]==0&&kodeck.nvs["r17cartex"]==0&&kodeck.nvs["r17roadtex"]==1);
  std::cout<<"HIGH effects switches, texture dependency, persistence OK\n";
  // New optimized RGB565 memory kernels: native/swapped, odd lengths and alignment.
  {alignas(16) uint16_t src[80],dst[80];for(int i=0;i<80;i++)src[i]=uint16_t(i*1777+123);
    for(int a=0;a<8;a++)for(int b=0;b<8;b++)for(int n=0;n<65;n++)for(int sw=0;sw<2;sw++){
      for(auto& d:dst)d=0x5a5a;
      K3D::copy565(dst+b,src+a,n,sw);
      for(int i=0;i<80;i++)assert(dst[i]==(i>=b&&i<b+n?(sw?K3D::swap565(src[a+i-b]):src[a+i-b]):0x5a5a));}
    for(int a=0;a<8;a++)for(int n=0;n<65;n++){for(auto& d:dst)d=0x5a5a;K3D::fill565(dst+a,n,0xa7cd,true);for(int i=0;i<80;i++)assert(dst[i]==(i>=a&&i<a+n?0xa7cd:0x5a5a));}
    K3D::RawRows raw;raw.ptr=dst;raw.w=10;raw.h=8;raw.swap=true;for(auto&d:dst)d=0;
    assert(raw.fill(-2,3,7,9,0x1234));for(int y=0;y<8;y++)for(int x=0;x<10;x++)assert(dst[y*10+x]==(y>=3&&x<5?0x3412:0));
    for(unsigned base=0;base<65536;base+=137)for(unsigned t=0;t<256;t++)assert(K3D::roadShade(base,t)==K3D::modulate(base,t));
  }
  // Exact coherent UV quotient across positive/negative numerators and changing depth.
  {uint32_t rng=0x12345678;int32_t prev=0x7fff;for(int i=0;i<100000;i++){rng=rng*1664525u+1013904223u;int32_t d=int32_t((rng>>7)%16777216u)+1;int32_t n=int32_t(rng%2000000001u)-1000000000;int32_t q=K3D::floorDivide<false>(n,d);assert(K3D::coherentQuotient<false>(n,d,prev)==q);assert(K3D::coherentQuotient<false>(n,d,q)==q);assert(K3D::coherentQuotient<false>(n,d,q-1)==q);assert(K3D::coherentQuotient<false>(n,d,q+1)==q);prev=q;}}
  // Exact incremental perspective UV: varying denominator, skips, large jumps,
  // negative coordinates and fallback slopes. Compare every sampled pixel.
  {uint32_t rng=0x749275u;auto r=[&](uint32_t m){rng=rng*1664525u+1013904223u;return int32_t((rng>>5)%m);};
   int samples=0;for(int i=0;i<12000;i++){K3D::UVWalk walk;int32_t z=2000000+r(10000000),n=r(160000001)-80000000,dz=r(40001)-20000,dn=r(4000001)-2000000;
     if(i%11==0)dn*=40;
     if(i%17==0)dz*=60;
     for(int x=0;x<96;x++){if(z<=0||z>16777216||n< -1000000000||n>1000000000)break;
       if(r(5)){assert(walk.sample<false>(n,z,dn,dz,x)==K3D::floorDivide<false>(n,z));++samples;}
       int64_t next=int64_t(n)+dn;if(next<INT32_MIN||next>INT32_MAX)break;n=int32_t(next);z+=dz;
     }}assert(samples>500000);std::cout<<"Exact UV walk: "<<samples<<" perspective samples, skips and fallback OK\n";
  }
  // Fused band texture callback is applied to the row before the final copy.
  {uint16_t pixels[320*8]{};K3D::RawRows raw;raw.ptr=pixels;raw.w=320;raw.h=8;K3D::RoadLayer l{20,300,30,290,0x7654};
   for(int sw=0;sw<2;sw++)for(int direct=0;direct<2;direct++){raw.swap=sw;raw.internal=direct;int rows=0;
     assert(K3D::roadBandPaint(raw,0,7,0x1234,&l,1,[&](int y,uint16_t* out,bool swap){assert(y==rows++);out[100]=swap?K3D::swap565(0xa7cd):0xa7cd;}));assert(rows==8);
     for(int y=0;y<8;y++){assert(pixels[y*320+100]==(sw?K3D::swap565(0xa7cd):0xa7cd));assert(pixels[y*320+101]==(sw?K3D::swap565(0x7654):0x7654));}}
  }
  // Direct triangle coverage against the reference mock, including clipping and flat edges.
  {LGFX_Sprite a,b;a.createSprite(32,24);b.createSprite(32,24);K3D::RawRows raw;raw.ptr=b.buf.data();raw.w=32;raw.h=24;
    uint32_t rng=123;auto coord=[&](){rng=rng*1664525u+1013904223u;return int((rng>>16)%64)-16;};int checked=0;
    for(int i=0;i<10000;i++){int x=coord(),y=coord(),u=coord(),v=coord(),w=coord(),z=coord();a.fillScreen(0);b.fillScreen(0);a.fillTriangle(x,y,u,v,w,z,0x7654);if(!K3D::flatTriangle(raw,x,y,u,v,w,z,0x7654))continue;assert(a.buf==b.buf);++checked;}assert(checked>9000);}
  // Road compositor: compare native and swapped output with two reference triangles per layer.
  {LGFX_Sprite a,b;a.createSprite(320,48);b.createSprite(320,48);K3D::RawRows raw;raw.ptr=b.buf.data();raw.w=320;raw.h=48;
   uint32_t rng=0x93815;auto random=[&](int n){rng=rng*1664525u+1013904223u;return int((rng>>8)%unsigned(n));};
   for(int i=0;i<2000;i++){int y0=random(64)-20,y1=y0+1+random(60);K3D::RoadLayer l[3];int count=1+random(3);for(int j=0;j<count;j++){int x=random(650)-180,u=random(650)-180;l[j]={x,x+1+random(400),u,u+1+random(400),uint16_t(random(65536))};}
     a.fillScreen(0x4567);b.fillScreen(i&1?K3D::swap565(0x4567):0x4567);raw.swap=i&1;raw.internal=(i>>1)&1;
     a.fillRect(0,y0,320,y1-y0+1,0x7654);for(int j=0;j<count;j++){auto q=l[j];a.fillTriangle(q.l0,y0,q.r0,y0,q.r1,y1,q.color);a.fillTriangle(q.l0,y0,q.r1,y1,q.l1,y1,q.color);}
     assert(K3D::roadBand(raw,y0,y1,0x7654,l,count));for(size_t k=0;k<a.buf.size();k++)assert(b.buf[k]==(raw.swap?K3D::swap565(a.buf[k]):a.buf[k]));
   }
   K3D::RoadLayer bad{0,0,20,30,0x5555};auto before=b.buf;assert(!K3D::roadBand(raw,1,8,0,&bad,1)&&b.buf==before);
  }
  {K3D::SkyCache cache;K3D::SkyKey k{0,2,8,4,0,0,0,0,false};uint16_t src[32]{},out[32]{};for(int i=0;i<64;i++){k.cloud=i;src[0]=i;cache.store(k,src);}for(int i=0;i<64;i++){k.cloud=i;assert(cache.restore(k,out)&&out[0]==i);}k.track=1;cache.store(k,src);k.track=0;assert(!cache.restore(k,out));}
  std::cout<<"Road scanline compositor: 2000 randomized clipped/layered cases, both byte orders; expanded sky cache OK\n";
  {K3D::SkyCache cache;K3D::SkyKey k{0,2,8,4,1,2,3,4,false};uint16_t src[32],out[32]{};for(int i=0;i<32;i++)src[i]=i*123;assert(!cache.restore(k,out));cache.store(k,src);assert(cache.restore(k,out)&&memcmp(src,out,sizeof(src))==0);auto different=k;different.cloud++;assert(!cache.restore(different,out));different=k;different.swap=true;assert(!cache.restore(different,out));different=k;different.track=1;assert(!cache.restore(different,out));}
  std::cout<<"Direct triangle clipping/coverage (10000 cases), sky cache keys and exact native copy OK\n";
  {K3Diag::Window p;p.add({100,200,90,3,10,60,30,4,5,10,1000,11,12,13,1000});p.add({100,200,90,3,10,60,30,4,5,10,0,21,22,23,0});auto a=p.average();assert(a.dmaWait==16&&a.dmaCopy==17&&a.dmaSubmit==18&&a.async==500);}
  std::cout<<"Native RGB565 copy/fill, clipping, exact road LUT and DMA profiling OK\n";
  // Raster mode menu and diagnostic stages navigation persist independently of effects.
  kodeck.nvs.clear();RacingGame rm;rm.begin();tick(rm);tap(rm,150,185);tap(rm,130,15);tap(rm,230,45);assert(K3D::rasterMode()==K3D::XtensaRaster);tap(rm,280,14);assert(kodeck.nvs["r18raster"]==2);
  RacingGame rmReload;rmReload.begin();tick(rmReload);tap(rmReload,150,185);tap(rmReload,180,15);tap(rmReload,210,15);assert(std::find_if(kodeck.screen.printed.begin(),kodeck.screen.printed.end(),[](const std::string& s){return s.find("Direct FB")==0;})!=kodeck.screen.printed.end());tap(rmReload,266,45);assert(kodeck.nvs["r20dma"]==0);tap(rmReload,266,45);assert(kodeck.nvs["r20dma"]==2);tap(rmReload,266,45);assert(kodeck.nvs["r20dma"]==1);tap(rmReload,210,15);tap(rmReload,280,14);tap(rmReload,280,14);
  kodeck.nvs.clear();kodeck.nvs["r18raster"]=2;RacingGame turboMenu;turboMenu.begin();tick(turboMenu);tap(turboMenu,150,185);tap(turboMenu,130,15);tap(turboMenu,230,45);assert(K3D::rasterMode()==K3D::TurboRaster);tap(turboMenu,280,14);assert(kodeck.nvs["r18raster"]==3);
  RacingGame turboReload;turboReload.begin();assert(K3D::rasterMode()==K3D::TurboRaster);
  tick(turboReload);tap(turboReload,150,185);tap(turboReload,180,15);tap(turboReload,210,15);tap(turboReload,266,203);assert(!K3D::blockEnabled()&&kodeck.nvs["r25block"]==0);tap(turboReload,266,203);assert(K3D::blockEnabled()&&kodeck.nvs["r25block"]==1);tap(turboReload,266,159);assert(!K3D::fastRasterEnabled()&&kodeck.nvs["r26opt"]==0);tap(turboReload,266,159);assert(K3D::fastRasterEnabled()&&kodeck.nvs["r26opt"]==1);
  K3Diag::Window stages;stages.add({100,200,90,3,10,60,30,4,5,10});stages.add({100,200,90,3,20,50,20,6,7,10});auto av=stages.average();assert(av.sky==15&&av.road==55&&av.car==25&&av.tex==5&&av.blit==6&&av.scale==10);
  std::cout<<"FLOAT/FIXED coverage and color, XTENSA host fallback, mode persistence, stage diagnostics OK\n";
  // Actual host worker vs sequential preparation, all tracks/resolutions.
  for(int track=0;track<5;track++)for(int res=0;res<3;res++){
    std::vector<uint16_t> reference;
    for(int parallel=0;parallel<2;parallel++){
      clockMs=100;kodeck.nvs.clear();kodeck.nvs["r27env"]=parallel;kodeck.nvs["rtrack"]=track;kodeck.nvs["rres"]=res;
      kodeck.nvs["rquality"]=2;kodeck.nvs["r18raster"]=3;kodeck.nvs["r17smooth"]=1;kodeck.nvs["r17cartex"]=1;kodeck.nvs["r17roadtex"]=1;
      RacingGame env;env.begin();tick(env);tap(env,150,72);for(int k=0;k<94;k++)tick(env);
      kodeck.heldBits=1<<BUTTON_A;for(int k=0;k<36;k++)tick(env);kodeck.heldBits=0;
      #if defined(K3D_TEST_THREADS) && defined(K3D_TEST_RAW)
      assert(K3D::renderStages().env==(parallel?1000u:0u));
      #endif
      if(parallel)assert(reference==kodeck.screen.buf);else reference=kodeck.screen.buf;
    }
  }
  {kodeck.nvs.clear();RacingGame envMenu;envMenu.begin();tick(envMenu);tap(envMenu,150,185);tap(envMenu,180,15);tap(envMenu,210,15);tap(envMenu,266,79);assert(kodeck.nvs["r27env"]==0);tap(envMenu,266,79);assert(kodeck.nvs["r27env"]==1);}
  std::cout<<"ENV: 15 track/resolution pairs, parallel/sequential image equivalence and switch persistence OK\n";
  // Road split: compare every sampled frame while the cars and curvature change.
  unsigned roadMatched=0,roadThreaded=0,roadFallback=0;
  for(int track=0;track<5;track++)for(int quality=1;quality<=2;quality++){
    std::vector<std::vector<uint16_t>> images;
    for(int split=0;split<2;split++){
      clockMs=100;kodeck.nvs.clear();kodeck.nvs["r29road"]=split;kodeck.nvs["rtrack"]=track;kodeck.nvs["rquality"]=quality;kodeck.nvs["rres"]=2;
      kodeck.nvs["r18raster"]=3;kodeck.nvs["r17smooth"]=1;kodeck.nvs["r17cartex"]=1;kodeck.nvs["r17roadtex"]=1;
      RacingGame road;road.begin();tick(road);tap(road,150,72);for(int k=0;k<94;k++)tick(road);
      kodeck.heldBits=1<<BUTTON_A;for(int k=0;k<64;k++){
        tick(road);if(k%4==0){if(split){assert(images[k/4]==kodeck.screen.buf);++roadMatched;if(K3D::renderStages().roadSplit)++roadThreaded;else ++roadFallback;}else images.push_back(kodeck.screen.buf);}
      }kodeck.heldBits=0;
    }
  }
  #if defined(K3D_TEST_THREADS) && defined(K3D_TEST_RAW)
  assert(roadThreaded>0);
  #endif
  std::cout<<"ROAD: "<<roadMatched<<" identical images; "<<roadThreaded<<" split, "<<roadFallback<<" fallback (sampled frames) OK\n";
  // Score trimming, baseline hysteresis, candidate coverage and DMA fallback.
  {using namespace K3Auto;Tune t;Choice original(3,2,true,false,true,true);Choice expected(2,1,false,true,true,true);t.begin(original,true);assert(t.count==24);
    unsigned n=0;while(t.running){Choice c=t.current();uint32_t base=c.raster==2&&!c.env&&c.road?30000:45000;if(c.dma==1)base-=3000;else if(c.dma==0)base+=7000;
      bool valid=c.dma!=2||c.raster==2;uint32_t us=t.frame==Tune::Warmup?base+200000:t.frame==Tune::Warmup+1?base-2000:base;
      t.sample(us,valid);assert(++n<1000);
    }assert(t.complete&&t.best==expected&&t.bestUs==27000&&t.baselineUs==45000&&t.count==26);
    Tune f;f.begin(Choice(1,1,true,false,true,true),false);while(f.running){auto c=f.current();f.sample(c.dma==0?55000:c.raster==2?33000:40000,c.dma==0);}assert(f.best.dma==0&&f.best.raster==2&&f.bestUs==55000);for(unsigned i=0;i<f.count;i++)assert(f.candidates[i].dma!=2&&!f.candidates[i].road);
  }
  // Actual menu start/cancel; full benchmark loop with deterministic simulated timing.
  {kodeck.nvs.clear();kodeck.nvs["r18raster"]=1;kodeck.nvs["rcap"]=30;kodeck.nvs["rquality"]=2;kodeck.nvs["rres"]=2;kodeck.nvs["r17smooth"]=1;kodeck.nvs["r17cartex"]=1;kodeck.nvs["r17roadtex"]=1;
    RacingGame tune;tune.begin();tick(tune);tap(tune,150,185);tap(tune,180,15);tap(tune,266,180);assert(kodeck.nvs["r29road"]==1);tap(tune,266,180);assert(kodeck.nvs["r29road"]==0);tap(tune,266,201);assert(tune.fpsCap()==60);tick(tune,BUTTON_B);assert(tune.fpsCap()==30&&K3D::rasterMode()==1&&kodeck.nvs["r18raster"]==1);
    tap(tune,266,201);assert(tune.fpsCap()==60);K3Present::Stats dma;for(int i=0;i<600&&tune.fpsCap()==60;i++){tick(tune);dma.async=tune.asyncRequested()==1;dma.flip=tune.asyncRequested()==2;tune.recordFrame(K3D::rasterMode()==2?28000:48000,5000,dma);}
    assert(tune.fpsCap()==30&&kodeck.nvs["r18raster"]==2&&kodeck.nvs["rcap"]==30&&kodeck.nvs["rquality"]==2&&kodeck.nvs["rres"]==2&&kodeck.nvs["r17cartex"]==1&&kodeck.nvs["r17roadtex"]==1);
    assert(std::find(kodeck.screen.printed.begin(),kodeck.screen.printed.end(),"AUTO TUNE RESULT")!=kodeck.screen.printed.end());tick(tune,BUTTON_B);
  }
  std::cout<<"AUTO TUNE: trimmed scores, mode coverage, DMA validity, cancellation, winner persistence, cap and quality preservation OK\n";
  // Cycle counter rollover, 32-frame window, optional collection, two-core scope accounting.
  {using namespace K3Cycle;assert(delta(0xfffffff0u,0x10u)==32u);Window w;Frame f;for(unsigned i=1;i<=40;i++){f.core[0][Sky]=i*1000;f.core[1][Raster]=i*2000;w.add(f);}assert(w.count==32&&w.average().core[0][Sky]==24500&&w.average().core[1][Raster]==49000);w.clear();assert(w.count==0&&w.average().core[1][Raster]==0);
    enabled()=true;K3Cycle::begin(true);auto a=[](){Scope scope(Sky);volatile unsigned n=0;for(unsigned i=0;i<10000;i++)n+=i;};auto b=[](){Scope scope(Raster);volatile unsigned n=0;for(unsigned i=0;i<10000;i++)n+=i;};bool threaded=K3D::runBands(a,b);assert(frame().core[0][Sky]>0&&frame().core[threaded?1:0][Raster]>0);K3Cycle::end();K3Cycle::begin(false);assert(!K3Cycle::active());enabled()=false;K3Cycle::begin(true);assert(!K3Cycle::active());K3Cycle::end();}
  // New diagnostic page and live sampling; compare actual images with profiler disabled/enabled.
  {kodeck.nvs.clear();kodeck.nvs["rquality"]=2;kodeck.nvs["r18raster"]=3;kodeck.nvs["r17smooth"]=1;kodeck.nvs["r17cartex"]=1;kodeck.nvs["r17roadtex"]=1;RacingGame g;g.begin();tick(g);tap(g,150,185);tap(g,180,15);tap(g,210,15);tap(g,210,15);assert(std::find(kodeck.screen.printed.begin(),kodeck.screen.printed.end(),"CORE 0")!=kodeck.screen.printed.end());tap(g,266,45);assert(K3Cycle::enabled());tap(g,280,14);tap(g,280,14);tap(g,150,72);for(int i=0;i<40;i++){tick(g);g.recordFrame(45000,5000);}assert(K3Cycle::frame().core[0][K3Cycle::Sky]>0);tick(g,BUTTON_Y);tap(g,150,132);tick(g,BUTTON_X);assert(std::find(kodeck.screen.printed.begin(),kodeck.screen.printed.end(),"32 frames | ON")!=kodeck.screen.printed.end());tap(g,266,45);assert(!K3Cycle::enabled());}
  std::cout<<"CYCLES: rollover, 32-frame rolling mean, independent core counters, UI enable/disable and race sampling OK\n";
  if(argc>1){
    for(int mode=0;mode<8;mode++){
      clockMs=100;kodeck.nvs.clear();kodeck.nvs["rquality"]=mode==0?1:2;kodeck.nvs["rres"]=2;kodeck.nvs["r17smooth"]=mode>=2;kodeck.nvs["r17cartex"]=mode>=3;kodeck.nvs["r17roadtex"]=mode>=3;kodeck.nvs["r18raster"]=mode==4?0:mode==5?1:mode==6?2:mode==7?3:1;
      RacingGame compare;compare.begin();tick(compare);tap(compare,150,72);for(int i=0;i<94;i++)tick(compare);kodeck.heldBits=1<<BUTTON_A;for(int i=0;i<48;i++)tick(compare);kodeck.heldBits=0;char name[32];snprintf(name,sizeof(name),"compare%d.ppm",mode);ppm(kodeck.screen,name);
    }
    kodeck.nvs.clear();kodeck.nvs["rquality"]=2;kodeck.nvs["rres"]=2;kodeck.nvs["rc0s0"]=25;kodeck.nvs["rtrack"]=0;RacingGame hero;hero.begin();tick(hero);ppm(kodeck.screen,"hero_menu.ppm");tap(hero,150,72);
    for(int i=0;i<94;i++){tick(hero);}ppm(kodeck.screen,"hero_start.ppm");kodeck.heldBits=1<<BUTTON_A;for(int i=0;i<48;i++)tick(hero);ppm(kodeck.screen,"hero_race.ppm");for(int i=0;i<32;i++)tick(hero);kodeck.heldBits=0;
    LGFX_Sprite img;img.fillScreen(0x18C3);K3D::car(img,{0,-1.7f,6.6f},.40f,0xF986,330,75,true,0,.62f,0,0,false,{0,false,false},true,true);ppm(img,"hero_model.ppm");
  }
  std::cout<<"Gouraud interpolation, perspective UV texture sampling, depth occlusion and tile reset OK\n";
  std::cout<<"Steering: 40 track/speed/direction cases, normal yaw, no false drift, self-centering, stationary steering and handbrake drift OK\n";
  std::cout<<"Battery HUD independent toggles, voltage/percent/both/off, reload, 1Hz cache OK\n";
  std::cout<<"Touch-only settings, track picker, diagnostic buttons, garage/tuning, career, lobby, pause and hold/multitouch protection OK\n";
  std::cout<<"Engineering rolling profile, UI navigation, overlay persistence OK\n";
  std::cout<<"New tracks, snow physics, independent record keys, music timing, FX priority, music toggle and persistence OK\n";
  std::cout<<"Mesh, resolution, garage, upgrade limit, race, allocation fallback and 45 track/quality/resolution combinations, periodic road, AI finish, lap timing, full race and single payout, physics, gears, nitro, drift, surfaces, upgrade effects, substeps, tuning geometry, purchases, re-equip, persistence and transmission/suspension, career progression, difficulty, save/resume, full career race and one-time bonus OK\n";
}
