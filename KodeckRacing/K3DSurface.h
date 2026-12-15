#pragma once
#include "Kodeck3D.h"
namespace K3Surface {
#include "K3DSurfaceData.h"
struct Colors {
  uint16_t ground[2],edge,rumble[2],gutter,line,dash,shoulder,asphalt,sea;
};
constexpr uint16_t rgb(unsigned c){return uint16_t(((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31));}
constexpr Colors themes[]={
 {{rgb(0x604e65),rgb(0x67546a)},rgb(0xb58078),{rgb(0xf23a40),rgb(0xffefd5)},rgb(0x30293e),rgb(0xe1d7c6),rgb(0xffe6bf),rgb(0x92737b),rgb(0x494251),rgb(0x426889)},
 {{rgb(0xd58440),rgb(0xe69d50)},rgb(0xffc674),{rgb(0xb1292a),rgb(0xffefcb)},rgb(0x342531),rgb(0xe6d7bf),rgb(0xf8dba8),rgb(0xa4593f),rgb(0x534245),0},
 {{rgb(0x171831),rgb(0x232241)},rgb(0x564578),{rgb(0x36dbff),rgb(0xff408e)},rgb(0x0d1026),rgb(0x889cdd),rgb(0xcfdfff),rgb(0x33244b),rgb(0x24243a),0},
 {{rgb(0xadcde4),rgb(0xc6deec)},rgb(0xf1faff),{rgb(0x235285),rgb(0xf8fdff)},rgb(0x313d53),rgb(0xbacbe0),rgb(0xffce68),rgb(0x7094b0),rgb(0x3c4d5e),0},
 {{rgb(0x3a6a42),rgb(0x4c7a46)},rgb(0x8c954a),{rgb(0xec512e),rgb(0xffeac3)},rgb(0x172b31),rgb(0xc8d7ba),rgb(0xffdd97),rgb(0x705038),rgb(0x373f42),0},
};
inline int bound(int x,int width){return min(width,max(0,x));}
// One horizontal road sample advances in Q16.16. Clamp only at the two
// clip edges. The interpolator always stays in the 128-texel footprint.
inline void texture(uint16_t* out,int n,const uint8_t* src,const uint16_t* lut,int u,int du,bool fine){
  const int umax=127<<16;
  u=max(0,u);
  if(n<=0)return;
  // Correct the final quantization overshoot once, outside the hot loop.
  if(n>1&&u+(n-1)*du>=(128<<16))du=((128<<16)-1-u)/(n-1);
  if(u>=(128<<16)){K3D::fill565(out,n,lut[src[127]],true);return;}
  if(fine){
    int i=0;
    for(;i+3<n;i+=4){
      out[i]=lut[src[u>>16]];u+=du;
      out[i+1]=lut[src[u>>16]];u+=du;
      out[i+2]=lut[src[u>>16]];u+=du;
      out[i+3]=lut[src[u>>16]];u+=du;
    }
    for(;i<n;i++,u+=du)out[i]=lut[src[u>>16]];
  }else{
    int i=0;
    for(;i+1<n;i+=2,u+=du*2){
      uint32_t v=lut[src[u>>16]];v|=v<<16;
      memcpy(out+i,&v,4);
    }
    if(i<n)out[i]=lut[src[min(umax,u)>>16]];
  }
}
template<class UV> inline void scan(uint16_t* out,int w,const UV& uv,float z,float distance,
                                  int track,uint16_t fog,bool textured,bool enhanced){
  const Colors& theme=themes[track];
  float position=distance+z;
  int metre=int(position),stripe=(metre>>3)&1;
  int l=uv.l,r=uv.r,width=r-l;
  int a=bound(l,w),b=bound(r,w);
  bool far=z>=24.f;
  auto tint=[&](uint16_t c){return z>30.f?K3D::mix(c,fog,min(.78f,(z-30.f)/201.f)):c;};
  auto span=[&](int lo,int hi,uint16_t color){
    lo=max(0,lo);hi=min(w,hi);if(hi>lo)K3D::fill565(out+lo,hi-lo,color,true);
  };
  if(a||b<w){
    uint16_t ground=tint(theme.ground[stripe]);
    span(0,a,ground);span(b,w,ground);
    int kerb=max(1,(width*12)>>8),shoulder=max(1,width>>4);
    if(track==0)span(r+kerb+shoulder,w,tint(theme.sea));
    uint16_t curb=tint(theme.rumble[(metre>>2)&1]);
    span(l-kerb,l,curb);span(r,r+kerb,curb);
    if(!far){
      int seam=max(1,width>>7);
      span(l-kerb-shoulder,l-kerb,theme.shoulder);
      span(r+kerb,r+kerb+shoulder,theme.shoulder);
      if(enhanced){
        span(l-kerb-seam,l-kerb,theme.gutter);span(r+kerb,r+kerb+seam,theme.gutter);
        span(l-kerb-shoulder-seam,l-kerb-shoulder,theme.edge);
        span(r+kerb+shoulder,r+kerb+shoulder+seam,theme.edge);
        if((metre&7)==0){
          span(l-kerb-shoulder,l-kerb-seam,theme.line);
          span(r+kerb+seam,r+kerb+shoulder,theme.line);
        }
      }
    }
  }
  if(b<=a)return;
  bool wet=track==2&&metre%2400>=900&&metre%2400<1450;
  if(textured&&!far){
    const uint16_t* colors=palettes+(wet?5:track)*256;
    texture(out+a,b-a,atlas+128*uv.ty,colors,uv.tx,uv.dx,enhanced&&width<170);
  }else span(a,b,tint(wet?rgb(0x233555):theme.asphalt));
  if(!far){
    int inset=max(1,(width*4)>>8),paint=max(1,(width*3)>>8);
    span(l,l+inset,theme.gutter);span(r-inset,r,theme.gutter);
    span(l+inset,l+inset+paint,theme.line);span(r-inset-paint,r-inset,theme.line);
  }
  if((metre&7)<4&&z<75.f){
    int line=max(1,(width*3+128)>>8),d=width/3;
    uint16_t color=tint(theme.dash);
    int x=l+d-line/2;
    span(x,x+line,color);x=r-d-line/2;span(x,x+line,color);
  }
}
}

