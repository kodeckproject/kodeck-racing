#pragma once
#include "Kodeck3D.h"
#include "K3DSkyCache.h"

// The panorama uses a 320 x 96 design grid, anchored at the camera horizon.
// All movement is derived from SkyKey, including the small landmark details.
// Geometry is emitted through Canvas so native, swapped and scaled sprites agree.
namespace K3Scenery {
constexpr uint16_t color(uint32_t c){
  return uint16_t(((c>>8)&0xf800)|((c>>5)&0x07e0)|((c>>3)&0x001f));
}
inline uint32_t seed(uint32_t n){
  n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);
}

// Frontal chevron panels on the outside of signed bends. Units are the
// projected height of a 3.8 m object, so the feet and arrows scale together.
template<class Canvas>
inline void chevron(Canvas& g,int track,int x,int y,int h,int turn){
  const int w=h/4,bh=max(3,h*3/20);
  if(x+w<0||x-w>=320)return;
  const int foot=y-(track==0?h/6:0);
  const int top=y-h*3/5,bottom=top+bh*2;
  const uint16_t frame=color(0x191b30),face=color(0x222033);
  const uint16_t accent=track==2?color(0x4af7ff):track==3?color(0xff6142):color(0xffc638);
  int post=max(1,h/28);
  if(track!=0&&h>=32)
    g.fillTriangle(x-w/2,foot,x+w,foot,x+w/3,foot+post,track==3?color(0x789dbf):track==1?color(0xad603e):color(0x153339));
  g.fillRect(x-post/2,bottom,post,foot-bottom,color(0x575361));
  if(h>30)g.fillRect(x-post/2,bottom,1,foot-bottom,color(0xcac1b2));
  g.fillRect(x-w,top,2*w+1,bh*2+1,frame);
  if(w>6)g.fillRect(x-w+1,top+1,2*w-1,2*bh-1,face);
  int mid=top+bh;
  if(w>=9){
    g.fillRect(x-w+1,top,2*w-1,1,color(0xfff0cc));
    for(int k=-1;k<=1;k+=2){
      int a=x+k*w/2-turn*(w/3);
      g.fillTriangle(a,top+2,a,mid+bh-2,a+turn*(w*3/4),mid,accent);
      g.fillTriangle(a,top+2,a,mid+bh-2,a+turn*(w/3),mid,face);
    }
  }else{
    int a=x-turn*(w-2);
    g.fillTriangle(a,top+1,a,bottom-1,x+turn*(w-2),mid,accent);
    if(w>4)g.fillTriangle(a,top+1,a,bottom-1,x,mid,face);
  }
}

// Small groups are part of the same depth-sorted item as the tree or lamp.
// Their feet stay on the outer shoulder. The longest shadow points away
// from the tarmac and does not cross the kerb.
template<class Canvas>
inline void verge(Canvas& g,int track,int x,int y,int h,int side,unsigned variant){
  if(x+h/2<0||x-h/2>319)return;
  int w=max(2,h/5),s=max(1,h/18);
  if(track==1){
    // Sandstone, chips, and a tuft of agave.
    g.fillTriangle(x-w,y,x+2*w,y,x+w/3,y+s,color(0xac5c34));
    g.fillTriangle(x-w,y,x-w/3,y-w,x+w,y,color(0xbc5d36));
    g.fillTriangle(x-w/3,y-w,x+w/3,y-w*2/3,x+w,y,color(0x824035));
    g.fillTriangle(x-w,y,x-w/3,y-w,x-w/3,y-w/3,color(0xffac55));
    int p=x+side*w;
    if(variant&1){
      g.fillTriangle(p,y,p-w/2,y-w/2,p+s,y,color(0x435f39));
      g.fillTriangle(p,y,p+s,y-w,p+s,y,color(0x62783d));
      g.fillTriangle(p,y,p+w,y-w/2,p+s,y,color(0x384c39));
    }else{
      g.fillRect(p,y-s,w/2,s,color(0xaf4f30));
      g.fillRect(x-w-s,y,s,s,color(0xffc271));
    }
  }else if(track==3){
    // The drift lies over a dark, broken shale outcrop.
    g.fillTriangle(x-w*2,y,x+w*2,y,x,y+s,color(0x7d9ec3));
    g.fillTriangle(x-w,y,x,y-w,x+w,y,color(0x506987));
    g.fillTriangle(x,y-w,x+w/3,y,x+w,y,color(0x314d6c));
    g.fillTriangle(x-w,y,x,y-w,x+w/2,y-w/2,color(0xf6fcff));
    g.fillTriangle(x-w*2,y,x-w/2,y-s*2,x+w,y,color(0xf4faff));
  }else if(track==4){
    // Copper-tipped ferns and two overlapping understory silhouettes.
    g.fillTriangle(x-w*2,y,x+w*2,y,x,y+s,color(0x263e2e));
    g.fillTriangle(x-w*2,y,x-w/2,y-w,x+w/2,y,color(0x334f29));
    g.fillTriangle(x-w,y,x+w/3,y-w-s,x+w,y,color(0x1e412e));
    g.fillTriangle(x-w/2,y,x-w,y-w,x,y,color(0x80952f));
    g.fillTriangle(x,y,x+w/3,y-w,x+s,y,color(0xe28c36));
    g.fillTriangle(x,y,x+w,y-w/2,x+s,y,color(0x8caa42));
  }else if(track==2){
    // Illuminated safety blocks behind the edge stripe.
    uint16_t led=(variant&2)?color(0xf059a1):color(0x37dbf6);
    g.fillRect(x-w,y-w,w*2,w,color(0x171831));
    g.fillRect(x-w,y-w,w*2,s,color(0x4e4978));
    g.fillRect(x-w+1,y-w+s,w*2-2,s,led);
    g.fillRect(x+w/3,y-w+s,s,w-s,color(0x27254a));
  }
}


template<class Canvas> class Panorama {
  Canvas& g;
  const K3D::SkyKey& key;
  int dy;
  void box(int x,int y,int w,int h,uint32_t c){g.fillRect(x,y+dy,w,h,color(c));}
  void tri(int x,int y,int u,int v,int a,int b,uint32_t c){
    g.fillTriangle(x,y+dy,u,v+dy,a,b+dy,color(c));
  }
  void disc(int x,int y,int r,uint32_t c){g.fillCircle(x,y+dy,r,color(c));}

  // The clipped gradient doubles as the sky clear on a cache miss.
  void atmosphere(){
    static constexpr uint32_t stops[][3]={
      {0x463282,0xe76486,0xffbb67}, {0x8b567c,0xf28a58,0xffdd8f},
      {0x080f30,0x353275,0xeb568d}, {0x2167ad,0x6bbcec,0xe3f6f7},
      {0x286681,0x84b9b1,0xffe6a3}
    };
    const auto& s=stops[key.track];
    int step=key.quality==0?8:2;
    for(int y=0;y<96;y+=step){
      int j=y/48;
      g.fillRect(0,y+dy,320,step,K3D::mix(color(s[j]),color(s[j+1]),(y%48)/48.f));
    }
    if(dy>0)g.fillRect(0,0,320,dy,color(s[0]));
    if(key.track==2){
      if(key.quality)for(int i=0;i<42;i++){
        uint32_t h=seed(i+4);
        int x=h%320,y=(h>>10)%48;
        box(x,y,1,1,(h&64)?0x9ca7eb:0x7584cc);
        if(i%13==0){box(x-1,y,3,1,0x909bdb);box(x,y-1,1,3,0xd7e6ff);}
      }
      disc(206,35,13,0x847ccd);
      disc(206,35,11,0xf9efff);
      box(199,36,4,3,0xe3d8f6);box(203,39,2,2,0xe3d8f6);
      box(210,30,3,2,0xe3d8f6);
      return;
    }
    if(key.track==0){
      disc(210,56,22,0xff9a61);disc(210,56,19,0xffed99);
      box(191,58,38,1,0xffbf71);box(192,63,36,2,0xffb066);
      box(195,68,30,3,0xffa464);
    }else if(key.track==1){
      disc(125,53,24,0xffb269);disc(125,53,21,0xffec9c);
      box(104,62,43,1,0xffce80);box(99,67,61,2,0xffbd73);
    }else if(key.track==4){
      disc(193,51,22,0xe4dba4);disc(193,51,17,0xffe6a9);disc(193,51,13,0xfffdd1);
    }
    if(!key.quality)return;
    const uint32_t shadow=key.track==0?0xbd5885:key.track==1?0xda755c:key.track==3?0xb5dcf4:0x9ec5b2;
    const uint32_t light=key.track==0?0xffad83:key.track==1?0xffbc79:key.track==3?0xf9fafa:0xffe2a8;
    // Tapered bands of cirrus, with ragged, sunlit lower edges.
    static constexpr int cloud[][3]={{-27,39,81},{61,23,47},{112,39,74},{246,46,87},{181,17,45},{32,52,61}};
    for(const auto& row:cloud){
      int x=row[0]-key.cloud,y=row[1],w=row[2];
      box(x+w/5,y-3,w/3,3,shadow);box(x+w/3,y-5,w/5,3,shadow);
      box(x+w/8,y-1,w*3/4,3,shadow);box(x,y+2,w,1,light);
      box(x+w/3,y+3,w/3,1,light);box(x+w-4,y-1,12,1,light);
    }
  }

  // A continuous broken ridge, with unequal slopes and a second lit plane.
  void ridge(int offset,int base,int height,uint32_t rock,uint32_t facet){
    for(int i=-1;i<=5;i++){
      uint32_t h=seed(i+base);
      int x=i*68-offset,px=x+19+int(h%28),y=base-int((h>>6)%height);
      tri(x-17,95,px,y,x+87,95,rock);
      if(key.quality)tri(px,y,px+9,y+(95-y)*2/3,x+87,95,facet);
    }
  }

  void coast(){
    ridge(key.mountain0,86,19,0xc07481,0xdd8380);
    int s=key.mountain1;
    // Two headlands open onto a bay. The left bank has an Art Deco hotel district.
    tri(-65,95,11-s,56,151-s,95,0x705179);
    tri(250-s,95,315-s,60,366,95,0x805581);
    tri(266-s,95,299-s,75,323-s,95,0x644d76);
    static constexpr int hotels[][3]={{-14,50,24},{13,65,21},{36,38,19},{57,59,13},{72,49,21},{95,68,14},{112,75,10}};
    for(const auto& h:hotels){
      int x=h[0]-s,y=h[1],w=h[2];
      box(x,y,w,96-y,0x423764);box(x+w-5,y,5,96-y,0x86567d);
      box(x+3,y-3,w-7,3,0x493861);
      if(key.quality){
        box(x+w-1,y,1,96-y,0xeb8b78);
        box(x+2,y-1,w-3,1,0xffbb88);
        for(int j=y+4;j<91;j+=6){
          box(x+2,j,w-8,2,0x79638b);
          if((j%5)<3)box(x+2,j,3,2,0xffc079);
        }
      }
    }
    box(46-s,25,1,11,0x493861);box(46-s,25,1,2,0xffdf8f);
    // Harbour bridge and suspended cables, drawn in short stair steps.
    if(key.quality){
      int a=152-key.city;
      for(int i=0;i<2;i++){
        int x=a+99*i;
        box(x,62,4,33,0x6d456a);box(x+3,62,1,30,0xcb7780);
        box(x+1,60,2,2,0xffe08b);
        for(int j=0;j<10;j++){
          int y=81-(10-j)*(10-j)/6;
          int next=81-(9-j)*(9-j)/6;
          int p=x+2+(i?-1:1)*j*5;
          box(i?p-5:p,y,6,1,0x764b6c);box(p+(i?-5:5),y,1,next-y+1,0x764b6c);
          if(!(j&1))box(p,y,1,86-y,0x835070);
        }
        tri(x,66,x+(i?32:-32),86,x,68,0x74466a);
      }
      box(a-50,85,215,3,0x574168);box(a-50,85,215,1,0xf59a78);
      for(int x=a-34;x<320;x+=24)box(x,88,2,7,0x61416b);
    }
    box(0,92,320,4,0x554d81);
    box(174,92,68,1,0xe4878c);box(192,94,32,1,0xffb082);
    if(key.quality==2)for(int i=0;i<13;i++){
      int x=i*31-key.city;
      box(x,93+(i%3),7,1,0x9880aa);
    }
  }

  void mesa(int x,int y,int w){
    int h=95-y,l=x-w/2,r=x+w/2;
    tri(l,y,l-w,95,l,95,0xce704c);
    tri(r-1,y,r+w,95,r-1,95,0x8f4754);
    box(l,y,w,h,0xc05b46);box(x,y,w/2+1,h,0x934352);
    box(l,y,w,2,0xf7a65a);box(l+1,y+2,3,h/2,0xe8844b);
    if(key.quality){
      box(l-2,y+5,w+4,2,0x98434b);box(x-2,y+6,3,h/2,0xa54a4f);
      box(l-3,y+h/2,w+8,2,0xb85749);
      tri(l-4,95,x-4,y+h/3,x+1,95,0xa84c4a);
      tri(l-w,95,l,y+h/2,l+3,95,0xde794a);
    }
  }
  void desert(){
    ridge(key.mountain0,83,12,0xe98e58,0xec9858);
    int s=key.mountain1;
    mesa(34-s,48,36);mesa(66-s,58,12);mesa(82-s,66,8);
    mesa(216-s,59,27);mesa(264-s,37,29);mesa(289-s,48,12);mesa(336-s,57,38);
    tri(-34,95,68-s,81,197-s,95,0x923f4a);
    tri(111-s,95,268-s,76,402,95,0xa54640);
    tri(223-s,95,306-s,72,393,95,0x753747);
    if(key.quality)for(int i=0;i<3;i++){
      int x=150+i*9-s,y=39+i%2*4;
      box(x,y,2,1,0x713e4a);box(x+2,y+1,2,1,0x713e4a);box(x+4,y,2,1,0x713e4a);
    }
  }

  void city(){
    for(int i=-2;i<19;i++){
      int x=i*19-key.mountain0,y=52+int(seed(i+1)%25);
      box(x,y,20,96-y,0x5c417e);box(x+4,y-4,6,4,0x5c417e);
      box(x+14,y,2,96-y,0x834986);
    }
    // A mix of stepped skyscrapers and rooftop antennae frames the moon.
    static constexpr int blocks[][3]={{-18,52,29},{13,37,24},{40,55,17},{60,26,25},{87,53,18},{106,46,21},
      {128,64,23},{153,45,17},{171,69,21},{194,61,19},{215,53,15},{233,32,23},{258,49,28},{288,24,15},{305,43,32}};
    for(const auto& b:blocks){
      int x=b[0]-key.mountain1,y=b[1],w=b[2];
      uint32_t neon=(w&2)?0x45e1f3:0xff5898;
      box(x,y,w,96-y,0x181b40);box(x+w-6,y,6,96-y,0x302558);
      box(x+3,y-3,w-7,3,0x242344);
      if(y<45){
        box(x+6,y-6,w-12,4,0x22234a);box(x+w/2,y-16,1,10,0x393561);
        box(x+w/2,y-16,1,2,0xff657f);
      }
      box(x,y,w,1,neon);box(x+w-6,y,1,10+(w%13),neon);
      if(!key.quality)continue;
      if(w%3==0){
        box(x+2,y+3,2,86-y,0x544cc0);
        box(x+6,y+3,1,86-y,neon);
      }else for(int yy=y+5;yy<90;yy+=5){
        uint32_t mask=seed(yy+w*21);
        if(mask&1)box(x+2,yy,w-10,1,0x49508b);
        if(mask&2)box(x+2,yy,3,2,(mask&4)?0xffc572:0x80caf5);
        if(mask&8)box(x+w-4,yy,2,2,0xd569a9);
      }
    }
    box(0,88,320,8,0x121631);
    if(key.quality)for(int i=-1;i<20;i++){
      int x=i*18-key.city,y=78+int(seed(i+11)%12);
      box(x,y,16,96-y,0x121631);box(x+2,y+3,9,2,(i%3)?0x8150be:0x3098b5);
      if(key.quality==2)box(x+5,y+3,4,1,(i%3)?0xff82b6:0x5cf1e3);
    }
  }

  void timberline(int shift,int x0,int x1,int tallest,uint32_t tint){
    for(int x=x0;x<x1;x+=8){
      int h=6+int(seed(x+32)%tallest);
      tri(x-shift,95-h,x-shift-6,95,x-shift+6,95,tint);
    }
  }
  void alpine(){
    ridge(key.mountain0,55,26,0xa0c9e3,0xe4f3fc);
    int s=key.mountain1;
    static constexpr int peaks[][3]={{-21,55,62},{42,36,64},{101,17,82},{143,47,51},{245,24,90},{301,49,71}};
    for(const auto& p:peaks){
      int x=p[0]-s,y=p[1],w=p[2];
      tri(x-w,95,x,y,x+w,95,0x749fc9);
      tri(x,y,x-w/5,95,x+w,95,0x476fa4);
      tri(x,y,x+w/4,95,x+w/2,95,0x6086ad);
      int r=w/3,b=y+(95-y)/3;
      tri(x-r,b,x,y,x+r,b,0xf5fbff);
      tri(x,y,x-5,b,x+r,b,0xb6d8f4);
      tri(x-r,b,x-12,b,x-r-9,b+10,0xf5fbff);
      tri(x-17,b,x-11,b+11,x-3,b,0xf5fbff);
      tri(x-5,b,x+6,b+7,x+12,b,0xb6d8f4);
      tri(x+10,b,x+r,b,x+r+13,b+12,0xb6d8f4);
      if(key.quality){
        tri(x-w/2,95,x-14,b+5,x-23,95,0x93b9dd);
        tri(x+6,b+8,x+w/3,95,x+w/2,95,0x396493);
      }
    }
    tri(-46,95,4-s,54,213-s,95,0x386487);tri(117-s,95,322-s,59,400,95,0x42738a);
    if(!key.quality)return;
    timberline(s,-16,350,12,0x29536c);
    // One small cable car in the saddle between two high peaks.
    int u=key.city;
    for(int i=0;i<38;i++)box(164+i*5-u,61-i,5,1,0x3e5770);
    int x=210-u;
    box(x,52,1,7,0x1d3b5f);box(x-3,58,7,2,0x1d3b5f);
    box(x-6,60,13,9,0xac2f40);box(x-5,61,11,4,0x263953);
    box(x-4,61,3,2,0x8bc4e5);box(x,61,1,4,0xde4a44);
    box(x-5,66,8,2,0xff613d);box(x-4,69,9,1,0x263953);
    box(168-u,60,3,34,0x354c68);box(164-u,59,11,2,0x354c68);
  }

  void redwood(){
    ridge(key.mountain0,72,17,0x76a195,0x99b29a);
    int s=key.mountain1;
    tri(-60,95,12-s,49,198-s,95,0x4c8276);
    tri(137-s,95,311-s,51,400,95,0x518c7b);
    if(key.quality){
      timberline(key.mountain0,-13,348,24,0x44796c);
      box(0,89,320,7,0x6a9780);
      box(0,85,110-s,2,0x6a9780);box(220-s,87,135,2,0x6a9780);
    }
    timberline(s,-19,350,12,0x225251);
    if(key.quality){
      timberline(s,-17,93,42,0x204b49);
      timberline(s,267,350,42,0x204b49);
      // Wooden lookout above the tree line.
      int x=124-key.city;
      for(int i=-1;i<=1;i+=2){
        tri(x+6*i,57,x+9*i,95,x+12*i,95,0x493733);
        tri(x+6*i,57,x-8*i,82,x-6*i,82,0x493733);
      }
      box(x-14,57,29,3,0x4b3b37);box(x-9,48,19,9,0x673e32);
      for(int j=-7;j<9;j+=5)box(x+j,49,4,5,0xffc167);
      tri(x-14,48,x,41,x+14,48,0x653937);
      tri(x,41,x+14,48,x+2,48,0xbe613a);
      box(x-4,37,1,7,0x4b3b37);box(x-3,37,6,3,0xed713b);
    }
  }

public:
  Panorama(Canvas& target,const K3D::SkyKey& k,int horizon):g(target),key(k),dy(horizon-96){}
  void draw(){
    atmosphere();
    switch(key.track){
      case 1:desert();break;
      case 2:city();break;
      case 3:alpine();break;
      case 4:redwood();break;
      default:coast();break;
    }
  }
};
}
