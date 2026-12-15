// Included inside K3D namespace. Local opaque depth tile, native RGB565 Gouraud raster.
struct Lit {float r,g,b;};
inline Lit lit565(uint16_t c){return {float((c>>11)&31),float((c>>5)&63),float(c&31)};}
inline Vec normalized(Vec n){float len=sqrtf(dot(n,n));return len>1.e-6f?Vec{n.x/len,n.y/len,n.z/len}:Vec{0,1,0};}
inline bool& richLight(){static bool enabled=true;return enabled;}
struct CarSky {uint16_t zenith,horizon;};
// The haze colour is already supplied by each course, even at zero fog.
// The showroom and custom courses use a cool studio light.
inline CarSky carSky(uint16_t fog){
  if(fog==rgb(198,134,148))return {rgb(53,64,151),rgb(255,156,135)};
  if(fog==rgb(246,168,103))return {rgb(83,101,158),rgb(255,210,135)};
  if(fog==rgb(89,69,119))return {rgb(26,19,85),rgb(97,192,255)};
  if(fog==rgb(185,219,239))return {rgb(40,112,186),rgb(219,249,255)};
  if(fog==rgb(150,182,148))return {rgb(36,104,121),rgb(241,233,165)};
  return {rgb(38,84,144),rgb(192,225,255)};
}
inline Lit litMix(Lit a,Lit b,float t){
  return {a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t};
}
inline float lightUnit(float t){return t<0.f?0.f:t>1.f?1.f:t;}
struct Reflections {Vec eye;Lit sky,edge;};
inline Lit vertexLight(uint16_t base,int material,Vec n,Vec light,Vec half,float ambient,uint16_t fog,float haze,const Reflections* env=nullptr){
  Lit c=lit565(base);float d=fmaxf(0.f,dot(n,light));
  if(env&&(material==0||material==6||material==9||material==2||material==8||material==5||material==10)){
    // Vertical component of the reflected eye vector. A shallow viewing
    // angle picks up the sky along the edges of the clear coat.
    float view=lightUnit(dot(n,env->eye)),grazing=1.f-view;
    grazing*=grazing;
    float height=lightUnit(2.f*n.y*view-env->eye.y);
    float sun=lightUnit(dot(n,half));sun*=sun;sun*=sun;sun*=sun;sun*=sun;
    if(material==2||material==8){
      if(material==8)return haze>0.f?litMix(c,lit565(fog),haze):c;
      c=litMix({.35f,1.3f,2.4f},env->sky,.15f+.61f*height);
      c=litMix(c,env->edge,.022f+.22f*grazing);
      sun*=.33f;
    }else if(material==6){
      c=litMix({13.f,30.f,19.f},{31.f,63.f,31.f},lightUnit(.22f+.93f*d+.15f*view));sun=0;
    }else{
      bool metal=material==5||material==10;
      // Sky, dark horizontal strip, and long softbox reflected on rolled edges.
      float k=.13f+.27f*ambient+.69f*d+.16f*lightUnit(n.y);
      if(metal)k=.45f+.55f*d;
      c={c.r*k,c.g*k,c.b*k};
      float strip=lightUnit(1.f-4.8f*fabsf(height-.38f));
      float fresnel=.38f*grazing+.12f*height*(1.f-height);
      c=litMix(c,env->sky,.075f*height);
      c=litMix(c,env->edge,lightUnit(fresnel+(metal?.62f:.32f)*strip*strip));
      sun*=metal?.96f:.75f;
    }
    c=litMix(c,{31.f,62.f,30.f},sun);
    c.r=c.r>31.f?31.f:c.r;c.g=c.g>63.f?63.f:c.g;c.b=c.b>31.f?31.f:c.b;
    return haze>0.f?litMix(c,lit565(fog),haze):c;
  }
  float k=ambient*.76f+(1.f-ambient*.76f)*d;
  float spec=fmaxf(0.f,dot(n,half));spec*=spec;spec*=spec;spec*=spec;
  float gloss=0.f;
  if(material==0||material==6||material==9){k=.16f+ambient*.25f+.58f*d+.13f*fmaxf(0.f,n.y);gloss=.23f*spec+.06f*fmaxf(0.f,n.y);}
  else if(material==2||material==8){k=.52f+.22f*d;gloss=.38f*spec+.16f*fmaxf(0.f,n.y);}
  else if(material==5||material==10){gloss=.28f*spec;}
  else if(material==3||material==11){k=1.f;gloss=.07f;}
  c.r=c.r*k+(31-c.r*k)*gloss;c.g=c.g*k+(59-c.g*k)*gloss;c.b=c.b*k+(27-c.b*k)*gloss;
  if(haze>0){Lit f=lit565(fog);c.r+=(f.r-c.r)*haze;c.g+=(f.g-c.g)*haze;c.b+=(f.b-c.b)*haze;}
  return c;
}
// PIE stores align addresses down to 16 bytes, so peel the unaligned prefix and tail.
// One zero/store per asm block: no Q register value is assumed live across C++ code.
inline void clearDepth(uint16_t* p,size_t count,bool turbo){
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
  if(turbo){while(count&&(uintptr_t(p)&15u)){*p++=0;--count;}
    while(count>=32){asm volatile("ee.zero.q q0\n\tee.vst.128.ip q0, %0, 16\n\tee.vst.128.ip q0, %0, 16\n\tee.vst.128.ip q0, %0, 16\n\tee.vst.128.ip q0, %0, 16" : "+a"(p) : : "memory");count-=32;}
    while(count>=8){asm volatile("ee.zero.q q0\n\tee.vst.128.ip q0, %0, 16" : "+a"(p) : : "memory");count-=8;}while(count--)*p++=0;return;}
#else
  (void)turbo;
#endif
  memset(p,0,count*2);
}
struct DepthTile {
  uint16_t *storage=nullptr,*separateColor=nullptr;size_t capacity=0;uint16_t *depth=nullptr,*pixels=nullptr;int x=0,y=0,w=0,h=0;bool internal=false,fastPolicy=false;
  // Bands are shallow non-owning views; only the owning tile calls release/begin.
  void release(){free(storage);free(separateColor);storage=separateColor=depth=pixels=nullptr;capacity=0;internal=false;}
  bool begin(int xx,int yy,int ww,int hh,bool turbo=false,bool preferInternal=false,bool deferClear=false){
    bool fast=turbo||preferInternal;
    if(ww<=0||hh<=0)return false;
    size_t count=size_t(ww)*hh;
    if(count>capacity||fast!=fastPolicy){
      release();fastPolicy=fast;
#ifdef ARDUINO_ARCH_ESP32
      // Depth is accessed on every candidate pixel, colour only on depth pass.
      size_t bytes=count*2;uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
      if(fast&&bytes<=96*1024&&heap_caps_get_free_size(caps)>=bytes+64*1024&&heap_caps_get_largest_free_block(caps)>=bytes){
        storage=(uint16_t*)heap_caps_malloc(bytes,caps);
        if(storage){separateColor=(uint16_t*)heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(separateColor)internal=true;else{free(storage);storage=nullptr;}}
      }
      if(!storage)storage=(uint16_t*)heap_caps_malloc(count*4,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#endif
      if(!storage)storage=(uint16_t*)malloc(count*4);
      if(!storage)return false;
      capacity=count;
    }
    x=xx;y=yy;w=ww;h=hh;depth=storage;pixels=separateColor?separateColor:storage+capacity;if(!deferClear)clearDepth(depth,count,turbo&&internal);return true;
  }
};
inline DepthTile& depthTile(){static DepthTile t;return t;}
#include "K3DTextures.h"
struct RasterVertex{float x,y,iz;Lit color;float u,v;};
inline float edge(const RasterVertex&a,const RasterVertex&b,float x,float y){return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);}
inline void rasterFloat(DepthTile&t,RasterVertex a,RasterVertex b,RasterVertex c,int texture=-1){
  float area=edge(a,b,c.x,c.y);if(fabsf(area)<.0001f)return;
  int x0=max(t.x,int(floorf(fminf(a.x,fminf(b.x,c.x))))),x1=min(t.x+t.w-1,int(ceilf(fmaxf(a.x,fmaxf(b.x,c.x)))));
  int y0=max(t.y,int(floorf(fminf(a.y,fminf(b.y,c.y))))),y1=min(t.y+t.h-1,int(ceilf(fmaxf(a.y,fmaxf(b.y,c.y)))));
  float da=(b.y-c.y)/area,db=(c.y-a.y)/area;
  for(int y=y0;y<=y1;++y){float wa=edge(b,c,x0+.5f,y+.5f)/area,wb=edge(c,a,x0+.5f,y+.5f)/area;
    int idx=(y-t.y)*t.w+x0-t.x;
    for(int x=x0;x<=x1;++x,++idx,wa+=da,wb+=db){float wc=1-wa-wb;if(wa<-.00001f||wb<-.00001f||wc<-.00001f)continue;
      unsigned iz=unsigned(fminf(65535.f,(wa*a.iz+wb*b.iz+wc*c.iz)*65535.f));if(iz<=t.depth[idx])continue;t.depth[idx]=uint16_t(iz);
      int r=int(wa*a.color.r+wb*b.color.r+wc*c.color.r+.5f),g=int(wa*a.color.g+wb*b.color.g+wc*c.color.g+.5f),bl=int(wa*a.color.b+wb*b.color.b+wc*c.color.b+.5f);
      if(texture>=0){float inv=1.f/(wa*a.iz+wb*b.iz+wc*c.iz);float u=(wa*a.u*a.iz+wb*b.u*b.iz+wc*c.u*c.iz)*inv,v=(wa*a.v*a.iz+wb*b.v*b.iz+wc*c.v*c.iz)*inv;unsigned tex=texel(u,v,texture);r=(r*int(tex)+64)>>7;g=(g*int(tex)+64)>>7;bl=(bl*int(tex)+64)>>7;}
      t.pixels[idx]=uint16_t((min(31,max(0,r))<<11)|(min(63,max(0,g))<<5)|min(31,max(0,bl)));
    }
  }
}
#include "K3DFixed.h"
inline void rasterTriangle(DepthTile&t,RasterVertex a,RasterVertex b,RasterVertex c,int texture=-1){
  if(rasterMode()==FloatRaster)rasterFloat(t,a,b,c,texture);
  else if(rasterMode()==TurboRaster)rasterFixed<true,true>(t,a,b,c,texture);
  else if(rasterMode()==XtensaRaster)rasterFixed<true>(t,a,b,c,texture);
  else rasterFixed<false>(t,a,b,c,texture);
}
// A direct row copy is used only after probing the sprite's actual 16-bit layout.
// Native hot-memory kernels, independent of LovyanGFX's drawing API.
inline uint16_t swap565(uint16_t c){return __builtin_bswap16(c);}
inline bool isInternal(const void* p){
#if defined(ARDUINO_ARCH_ESP32) && defined(K3D_HAS_MEMORY_UTILS)
  return esp_ptr_internal(p);
#else
  (void)p;return false;
#endif
}
inline void copy565(uint16_t* dst,const uint16_t* src,int n,bool swap){
  if(n<=0)return;
  if(!swap){
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
    if(n>=32&&!(uintptr_t(dst)&15u)&&!(uintptr_t(src)&15u)&&isInternal(dst)&&isInternal(src)){
      while(n>=32){asm volatile("ee.vld.128.ip q0, %1, 16\n\tee.vst.128.ip q0, %0, 16\n\tee.vld.128.ip q0, %1, 16\n\tee.vst.128.ip q0, %0, 16\n\tee.vld.128.ip q0, %1, 16\n\tee.vst.128.ip q0, %0, 16\n\tee.vld.128.ip q0, %1, 16\n\tee.vst.128.ip q0, %0, 16" : "+&a"(dst),"+&a"(src) : : "memory");n-=32;}
      while(n>=8){asm volatile("ee.vld.128.ip q0, %1, 16\n\tee.vst.128.ip q0, %0, 16" : "+&a"(dst),"+&a"(src) : : "memory");n-=8;}
    }
#endif
    memcpy(dst,src,size_t(n)*2);return;
  }
  // Two RGB565 pixels per load/store; memcpy avoids strict-aliasing violations.
  while(n>=2){uint32_t x;memcpy(&x,src,4);x=__builtin_bswap32(x);x=(x<<16)|(x>>16);memcpy(dst,&x,4);src+=2;dst+=2;n-=2;}
  if(n)*dst=swap565(*src);
}
inline void fill565(uint16_t* dst,int n,uint16_t c,bool internal=false){
  if(n<=0)return;
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
  if(internal&&n>=32){
    alignas(16) const uint16_t pattern[8]={c,c,c,c,c,c,c,c};
    while(n&&(uintptr_t(dst)&15u)){*dst++=c;--n;}
    while(n>=32){const uint16_t* src=pattern;asm volatile("ee.vld.128.ip q0, %1, 16\n\tee.vst.128.ip q0, %0, 16\n\tee.vst.128.ip q0, %0, 16\n\tee.vst.128.ip q0, %0, 16\n\tee.vst.128.ip q0, %0, 16" : "+&a"(dst),"+&a"(src) : : "memory");n-=32;}
    while(n>=8){const uint16_t* src=pattern;asm volatile("ee.vld.128.ip q0, %1, 16\n\tee.vst.128.ip q0, %0, 16" : "+&a"(dst),"+&a"(src) : : "memory");n-=8;}
  }
#else
  (void)internal;
#endif
  uint32_t pair=uint32_t(c)|(uint32_t(c)<<16);
  if(n&&(uintptr_t(dst)&3u)){*dst++=c;--n;}
  while(n>=2){memcpy(dst,&pair,4);dst+=2;n-=2;}if(n)*dst=c;
}
struct RawRows {
  uint16_t* ptr=nullptr;int w=0,h=0;bool swap=false,internal=false;
  bool write(int x,int y,int n,const uint16_t* p)const{if(!ptr||x<0||y<0||y>=h||n<=0||x>w-n)return false;copy565(ptr+y*w+x,p,n,swap);return true;}
  bool fill(int x,int y,int ww,int hh,uint16_t c)const{
    if(!ptr)return false;
    int l=max(0,x),r=min(w,x+ww),t=max(0,y),b=min(h,y+hh);if(l>=r||t>=b)return true;
    if(swap)c=swap565(c);
    if(l==0&&r==w){fill565(ptr+t*w,(b-t)*w,c,internal);return true;}
    for(int yy=t;yy<b;yy++)fill565(ptr+yy*w+l,r-l,c,internal);
    return true;
  }
};
#include "K3DRoadBand.h"
// Flat integer-coordinate triangles: clip horizontal spans before direct RGB565 stores.
// The two rational edges are evaluated at integer pixel coordinates. Degenerate
// primitives and extreme coordinates fall back to the original drawing API.
inline bool flatTriangle(const RawRows& dst,int ax,int ay,int bx,int by,int cx,int cy,uint16_t color){
  if(!dst.ptr)return false;
  if(abs(ax)>8191||abs(bx)>8191||abs(cx)>8191||abs(ay)>8191||abs(by)>8191||abs(cy)>8191)return false;
  if(ay>by){int x=ax,y=ay;ax=bx;ay=by;bx=x;by=y;}
  if(by>cy){int x=bx,y=by;bx=cx;by=cy;cx=x;cy=y;}
  if(ay>by){int x=ax,y=ay;ax=bx;ay=by;bx=x;by=y;}
  int area=(bx-ax)*(cy-ay)-(cx-ax)*(by-ay);if(!area)return false;
  int y0=max(0,ay),y1=min(dst.h-1,cy);if(y0>y1)return true;
  if(max(ax,max(bx,cx))<0||min(ax,min(bx,cx))>=dst.w)return true;
  // Exact Euclidean edge walker. Divide only at edge setup; each subsequent
  // scanline advances the floor quotient and nonnegative remainder by addition.
  struct EdgeWalk {
    int q,rem,step,delta,den;
    void start(int sx,int sy,int ex,int ey,int row){
      den=ey-sy;int dx=ex-sx,n=sx*den+(row-sy)*dx;
      q=n/den;rem=n-q*den;if(rem<0){--q;rem+=den;}
      step=dx/den;delta=dx-step*den;if(delta<0){--step;delta+=den;}
    }
    void next(){q+=step;rem+=delta;if(rem>=den){rem-=den;++q;}}
    int floor()const{return q;}int ceil()const{return q+(rem!=0);}
  } longEdge,shortEdge;
  longEdge.start(ax,ay,cx,cy,y0);
  bool upper=(y0<by&&by>ay)||by==cy;
  if(upper)shortEdge.start(ax,ay,bx,by,y0);else shortEdge.start(bx,by,cx,cy,y0);
  const bool longLeft=area>0;
  if(dst.swap)color=swap565(color);
  for(int y=y0;y<=y1;y++){
    if(upper&&by!=cy&&y>=by){upper=false;shortEdge.start(bx,by,cx,cy,y);}
    int l=longLeft?longEdge.ceil():shortEdge.ceil(),r=longLeft?shortEdge.floor():longEdge.floor();
    l=max(0,l);r=min(dst.w-1,r);if(r>=l)fill565(dst.ptr+y*dst.w+l,r-l+1,color,dst.internal);
    longEdge.next();shortEdge.next();
  }
  return true;
}
// Lazy RGB565 cache: identical modulation, no repeated multiply/clamp for
// texels with the same base colour. Only used by the single-threaded road pass.
inline uint16_t roadShade(uint16_t base,uint8_t texel){
  struct Cache {uint16_t base=0;uint16_t colors[256]{};uint8_t valid[256]{};};
  static Cache cache;
  if(cache.base!=base){cache.base=base;memset(cache.valid,0,sizeof(cache.valid));}
  if(!cache.valid[texel]){cache.colors[texel]=modulate(base,texel);cache.valid[texel]=1;}
  return cache.colors[texel];
}
// Direct road span, identical fixed-point texel selection and modulation.
// Four small RGB565 palettes retain modulation across alternating base colors.
struct RoadPaletteCache {
  struct Palette {uint16_t base=0;bool swap=false,active=false;uint16_t colors[256]{};uint8_t valid[256]{};};
  Palette cache[4];unsigned next=0;
};
inline RoadPaletteCache& roadPalette(){static RoadPaletteCache c;return c;}
inline RoadPaletteCache& workerRoadPalette(){static RoadPaletteCache c;return c;}
inline void roadPixels(uint16_t* dst,int n,int32_t tx,int32_t dx,const uint8_t* row,uint16_t base,bool swap,RoadPaletteCache& cache=roadPalette()){
  RoadPaletteCache::Palette* p=nullptr;
  for(auto& c:cache.cache)if(c.active&&c.base==base&&c.swap==swap){p=&c;break;}
  if(!p){p=&cache.cache[cache.next++&3u];p->active=true;p->base=base;p->swap=swap;memset(p->valid,0,sizeof(p->valid));}
  auto sample=[&](int32_t coord){unsigned t=row[(coord>>16)&63];
    if(!p->valid[t]){uint16_t c=modulate(base,t);p->colors[t]=swap?swap565(c):c;p->valid[t]=1;}
    return p->colors[t];};
  int pairs=n/2;
  if(!(uintptr_t(dst)&3u)){
    for(int i=0;i<pairs;i++,tx+=dx){uint32_t c=sample(tx);c|=c<<16;memcpy(dst+2*i,&c,4);}
  }else{
    for(int i=0;i<pairs;i++,tx+=dx){uint16_t c=sample(tx);dst[2*i]=c;dst[2*i+1]=c;}
  }
  if(n&1)dst[2*pairs]=sample(tx);
}
// Explicit RGB565 type avoids reliance on mutable swap-byte settings.
template<class G> void push565(G&g,int x,int y,int w,const uint16_t* p){
#ifdef ARDUINO_ARCH_ESP32
  g.pushImage(x,y,w,1,reinterpret_cast<const lgfx::rgb565_t*>(p));
#else
  g.pushImage(x,y,w,1,p);
#endif
}
template<class G> auto meshRow(G&g,int x,int y,int w,const uint16_t* p,int)->decltype(g.meshRow(x,y,w,p),void()){g.meshRow(x,y,w,p);}
template<class G> void meshRow(G&g,int x,int y,int w,const uint16_t* p,long){push565(g,x,y,w,p);}
// Canvas provides native-resolution spans; LGFX_Sprite uses ordinary RGB565 fillRect.
template<class G> auto meshSpan(G&g,int x,int y,int w,uint16_t c,int)->decltype(g.meshSpan(x,y,w,c),void()){g.meshSpan(x,y,w,c);}
template<class G> void meshSpan(G&g,int x,int y,int w,uint16_t c,long){g.fillRect(x,y,w,1,c);}
template<class G> auto meshCount(G&g,uint32_t n,int)->decltype(g.meshCount(n),void()){g.meshCount(n);}
template<class G> void meshCount(G&,uint32_t,long){}
template<class G> void composite(G&g,const DepthTile&t){
  for(int y=0;y<t.h;y++){int off=y*t.w,x=0;while(x<t.w){if(!t.depth[off+x]){x++;continue;}int a=x;uint16_t col=t.pixels[off+x++];
    if(rasterMode()==FloatRaster){while(x<t.w&&t.depth[off+x]&&t.pixels[off+x]==col)x++;meshSpan(g,t.x+a,t.y+y,x-a,col,0);}
    else{while(x<t.w&&t.depth[off+x])x++;meshRow(g,t.x+a,t.y+y,x-a,t.pixels+off+a,0);}}}
}
