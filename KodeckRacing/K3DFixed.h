// Original scanline raster. Included in K3D namespace after RasterVertex.
// FLOAT is the reference; FIXED uses bounded fixed-point span interpolation;
// XTENSA uses native scalar instructions (not PIE SIMD).
enum RasterMode { FloatRaster=0, FixedRaster=1, XtensaRaster=2, TurboRaster=3 };
inline int& rasterMode(){static int mode=FixedRaster;return mode;}
inline bool nativeAvailable(){
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
 return true;
#else
 return false;
#endif
}
inline const char* rasterName(int mode){return mode==0?"FLOAT":mode==1?"FIXED":mode==3?(nativeAvailable()?"TURBO":"TURBO*"):(nativeAvailable()?"XTENSA":"XTENSA*");}
struct RenderStages {uint32_t sky,road,car,tex,blit,scale,parallel,skyHit,raw,block,env,prep,project,roadSplit;};
inline RenderStages& renderStages(){static RenderStages p{};return p;}
#include "K3DXtensa.h"
// Finite bounded projection/interpolation values: avoid libm floor/ceil/round calls.
inline float fastMin(float a,float b){return a<b?a:b;}
inline float fastMax(float a,float b){return a>b?a:b;}
inline int fastFloor(float x){int i=int(x);return i-(x<float(i));}
inline int fastCeil(float x){int i=int(x);return i+(x>float(i));}
inline int32_t fastRound(float x){int32_t i=int32_t(x);float f=x-float(i);return i+(f>=.5f)-(f<=-.5f);}
// Floating point only during triangle and span setup; no per-pixel FP in the span.
// Q24 reciprocal depth/UV, Q16 color. Endpoint setup bounds all interpolants.
struct SpanPoint {int32_t z,r,g,b,u,v;};
inline SpanPoint spanPoint(const RasterVertex&a,const RasterVertex&b,const RasterVertex&c,float wa,float wb,bool textured){
 float wc=1.f-wa-wb;
 SpanPoint p{int32_t(fastRound((wa*a.iz+wb*b.iz+wc*c.iz)*16777216.f)),
 int32_t(fastRound((wa*a.color.r+wb*b.color.r+wc*c.color.r)*65536.f)),
 int32_t(fastRound((wa*a.color.g+wb*b.color.g+wc*c.color.g)*65536.f)),
 int32_t(fastRound((wa*a.color.b+wb*b.color.b+wc*c.color.b)*65536.f)),0,0};
 if(textured){p.u=int32_t(fastRound((wa*a.u*a.iz+wb*b.u*b.iz+wc*c.u*c.iz)*536870912.f));p.v=int32_t(fastRound((wa*a.v*a.iz+wb*b.v*b.iz+wc*c.v*c.iz)*536870912.f));}return p;
}
// Preserve the exact floor quotient. On coherent spans adjacent texels often
// reuse the previous quotient or move by one; hardware division is the fallback.
template<bool Native> inline int32_t coherentQuotient(int32_t n,int32_t d,int32_t prev){
  // The range limits prove that n-prev*d fits signed 32 bits.
  if(d>0&&d<=16777216&&uint32_t(prev)+60u<=120u&&uint32_t(n)+1000000000u<=2000000000u){
    int32_t rem=n-prev*d;
    if(rem>=0&&rem<d)return prev;
    if(rem>=d&&rem<d+d)return prev+1;
    if(rem<0&&rem>=-d)return prev-1;
  }
  return floorDivide<Native>(n,d);
}
// Exact perspective UV walker. Consecutive depth passes usually stay in one
// texel or move by one; advance the remainder and its slope using additions.
// For large jumps, skipped depth pixels or extreme slopes use the reference
// floor quotient. The bounded path cannot overflow signed 32-bit arithmetic.
struct UVWalk {
 int32_t q=0,rem=0,step=0;int last=-2;bool valid=false;
 template<bool Native> inline int32_t sample(int32_t n,int32_t z,int32_t dn,int32_t dz,int x){
  if(valid&&x==last+1&&z>0&&z<=16777216){
   int32_t r=rem+step;
   if(r>=0&&r<z){rem=r;last=x;return q;}
   if(r>=z&&r<z+z&&q<60){++q;rem=r-z;step-=dz;last=x;return q;}
   if(r<0&&r>=-z&&q>-60){--q;rem=r+z;step+=dz;last=x;return q;}
  }
  q=coherentQuotient<Native>(n,z,valid?q:0x7fff);last=x;
  valid=z>0&&z<=16777216&&q>=-60&&q<=60&&dn>=-67108864&&dn<=67108864&&dz>=-1048576&&dz<=1048576;
  if(valid){rem=n-q*z;step=dn-q*dz;}
  return q;
 }
};
inline bool& fastRasterEnabled(){static bool enabled=true;return enabled;}
inline int depth16(int32_t z){return min(65535,max(0,int((z-(z>>16))>>8)));}
// All eight old depths >= upper bound: none can pass the strict depth test.
// Signed SIMD comparison with XOR bias preserves full unsigned RGB565-depth range.
inline bool occluded8(const uint16_t* src,uint16_t upper){
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(K3D_NO_SIMD_DEPTH)
 if(!(uintptr_t(src)&15u)){
  alignas(16) uint16_t bias[8]={0x8000,0x8000,0x8000,0x8000,0x8000,0x8000,0x8000,0x8000};
  uint16_t u=upper^0x8000u;alignas(16) uint16_t bound[8]={u,u,u,u,u,u,u,u};
  alignas(16) uint32_t mask[4];const uint16_t* p=src,*b=bias,*q=bound;uint32_t* out=mask;
  asm volatile("ee.vld.128.ip q0, %0, 16\n\tee.vld.128.ip q1, %1, 16\n\tee.vld.128.ip q2, %2, 16\n\tee.xorq q0, q0, q1\n\tee.vcmp.lt.s16 q3, q0, q2\n\tee.vst.128.ip q3, %3, 16" : "+&a"(p),"+&a"(b),"+&a"(q),"+&a"(out) : : "memory");
  return !(mask[0]|mask[1]|mask[2]|mask[3]);
 }
#endif
 for(int i=0;i<8;i++)if(src[i]<upper)return false;
 return true;
}
// One-time self-check on the real device before either render core uses PIE.
// This also verifies equality and unsigned ordering across the sign boundary.
inline bool& depthSIMDOK(){static bool ok=!nativeAvailable();return ok;}
inline void checkDepthSIMD(){
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(K3D_NO_SIMD_DEPTH)
 static bool checked=false;if(checked)return;checked=true;
 alignas(16) uint16_t values[8];bool ok=true;
 const uint16_t bounds[]={0,1,32767,32768,32769,65534,65535};
 for(uint16_t upper:bounds){for(int i=0;i<8;i++)values[i]=upper;ok=ok&&occluded8(values,upper);
  if(upper){for(int i=0;i<8;i++){values[i]=upper-1;ok=ok&&!occluded8(values,upper);values[i]=upper;}}
  if(upper<65535){for(int i=0;i<8;i++)values[i]=upper+1;ok=ok&&occluded8(values,upper);}}
 depthSIMDOK()=ok;
#endif
}
inline bool step8Safe(const SpanPoint& d,bool textured){
 const int32_t lim=1<<26;
 auto small=[&](int32_t v){return v>=-lim&&v<=lim;};
 return small(d.z)&&small(d.r)&&small(d.g)&&small(d.b)&&(!textured||(small(d.u)&&small(d.v)));
}
// Two independent 16-bit lanes in a single unsigned multiply. For RGB
// values in [0,127] the lane product plus rounding never carries into its
// neighbour (127*255+64 < 65536). Outside the bounded domain use the exact
// scalar reference. This is SWAR, not a PIE floating-point instruction.
template<bool Native> inline uint16_t modulate565(int r,int g,int b,unsigned k,bool packed){
 if(packed&&unsigned(r)<=127u&&unsigned(b)<=127u){
  uint32_t rb=(uint32_t(r)|(uint32_t(b)<<16))*k+0x00400040u;
  r=int((rb&0xffffu)>>7);b=int(rb>>23);
 }else{r=(r*int(k)+64)>>7;b=(b*int(k)+64)>>7;}
 g=(g*int(k)+64)>>7;
 return pack565<Native>(r,g,b);
}
template<bool Native,bool Textured,bool Walk=false> inline __attribute__((always_inline)) void fixedSpan(DepthTile&t,int idx,int count,SpanPoint p,SpanPoint d,const uint8_t* tex){
 int32_t prevU=0x7fff,prevV=0x7fff;
 UVWalk u,v;
 const bool packed=Walk&&fastRasterEnabled();
#ifndef K3D_NO_SIMD_DEPTH
 const bool rejectBlocks=Walk&&t.internal&&count>=16&&fastRasterEnabled()&&depthSIMDOK()&&step8Safe(d,Textured);
#endif
 for(int x=0;x<count;x++,idx++){
  // Convert Q24 to the same 16-bit inverse depth as the reference raster.
  int z=depth16(p.z);
#ifndef K3D_NO_SIMD_DEPTH
  // Use only on long internal-memory spans where both ends are occluded.
  // Depth is monotone across a fixed-point span. Skipping cannot change UV state:
  // UVWalk already detects nonconsecutive depth-passing pixels.
  if(rejectBlocks&&count-x>=16&&!(uintptr_t(t.depth+idx)&15u)&&z<=t.depth[idx]){
    int last=depth16(p.z+7*d.z),upper=max(z,last);
    if(last<=t.depth[idx+7]&&occluded8(t.depth+idx,uint16_t(upper))){
      p.z+=8*d.z;p.r+=8*d.r;p.g+=8*d.g;p.b+=8*d.b;if(Textured){p.u+=8*d.u;p.v+=8*d.v;}
      x+=7;idx+=7;continue;
    }
  }
#endif
  if(z>t.depth[idx]){
   int r=(p.r+32768)>>16,g=(p.g+32768)>>16,b=(p.b+32768)>>16;
   if(Textured){
     int uu,vv;
#ifndef K3D_LEGACY_UV
     if(Walk){uu=u.sample<Native>(p.u,p.z,d.u,d.z,x);vv=v.sample<Native>(p.v,p.z,d.v,d.z,x);}
     else
#endif
     {uu=prevU=coherentQuotient<Native>(p.u,p.z,prevU);vv=prevV=coherentQuotient<Native>(p.v,p.z,prevV);}
     int k=tex[(vv&31)*32+(uu&31)];
     t.pixels[idx]=modulate565<Native>(r,g,b,unsigned(k),packed);
   }else t.pixels[idx]=pack565<Native>(r,g,b);
   t.depth[idx]=uint16_t(z);
  }
  if(x+1<count){p.z+=d.z;p.r+=d.r;p.g+=d.g;p.b+=d.b;if(Textured){p.u+=d.u;p.v+=d.v;}}
 }
}
// Only the pixel loops are placed in IRAM, not whole libraries. Target wrappers
// are separate non-template functions so their section is not lost to COMDAT.
#if defined(ARDUINO_ARCH_ESP32) && defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(K3D_NO_IRAM)
#define K3D_SPAN_ATTR IRAM_ATTR __attribute__((noinline))
#else
#define K3D_SPAN_ATTR inline
#endif
static K3D_SPAN_ATTR void spanPlain(DepthTile&t,int idx,int n,SpanPoint p,SpanPoint d,const uint8_t* tex){fixedSpan<false,false>(t,idx,n,p,d,tex);}
static K3D_SPAN_ATTR void spanTex(DepthTile&t,int idx,int n,SpanPoint p,SpanPoint d,const uint8_t* tex){fixedSpan<false,true>(t,idx,n,p,d,tex);}
static K3D_SPAN_ATTR void spanPlainNative(DepthTile&t,int idx,int n,SpanPoint p,SpanPoint d,const uint8_t* tex){fixedSpan<true,false>(t,idx,n,p,d,tex);}
static K3D_SPAN_ATTR void spanTexNative(DepthTile&t,int idx,int n,SpanPoint p,SpanPoint d,const uint8_t* tex){fixedSpan<true,true>(t,idx,n,p,d,tex);}
static K3D_SPAN_ATTR void spanTexWalkNative(DepthTile&t,int idx,int n,SpanPoint p,SpanPoint d,const uint8_t* tex){fixedSpan<true,true,true>(t,idx,n,p,d,tex);}
#undef K3D_SPAN_ATTR
inline bool clipWeight(float w,float step,float invStep,float& lo,float& hi){
 const float eps=.00001f;
 if(fabsf(step)<1.e-12f)return w>=-eps;
 float edge=(-eps-w)*invStep;if(step>0)lo=fastMax(lo,edge);else hi=fastMin(hi,edge);return lo<=hi;
}
// Setup is independent of horizontal bands: all bands have the same x/w.
// A prepared triangle can therefore be reused without changing rounding or depth ties.
struct FixedSetup {
 int x0,x1,y0,y1;float inv,da,db,dc,ia,ib,ic;SpanPoint d;uint8_t state;
};
inline FixedSetup prepareFixed(const DepthTile&t,const RasterVertex&a,const RasterVertex&b,const RasterVertex&c,int texture){
 FixedSetup f{};
 float area=edge(a,b,c.x,c.y);if(fabsf(area)<.0001f)return f;
 f.x0=max(t.x,fastFloor(fastMin(a.x,fastMin(b.x,c.x))));f.x1=min(t.x+t.w-1,fastCeil(fastMax(a.x,fastMax(b.x,c.x))));
 f.y0=max(t.y,fastFloor(fastMin(a.y,fastMin(b.y,c.y))));f.y1=min(t.y+t.h-1,fastCeil(fastMax(a.y,fastMax(b.y,c.y))));
 if(f.x1<f.x0||f.y1<f.y0)return f;
 float inv=1.f/area,da=(b.y-c.y)*inv,db=(c.y-a.y)*inv;
 float dc=-da-db,ia=fabsf(da)<1.e-12f?0:1.f/da,ib=fabsf(db)<1.e-12f?0:1.f/db,ic=fabsf(dc)<1.e-12f?0:1.f/dc;
 f.inv=inv;f.da=da;f.db=db;f.dc=dc;f.ia=ia;f.ib=ib;f.ic=ic;
 bool textured=texture>=0;
 float dz=(da*(a.iz-c.iz)+db*(b.iz-c.iz))*16777216.f;
 float dr=(da*(a.color.r-c.color.r)+db*(b.color.r-c.color.r))*65536.f;
 float dg=(da*(a.color.g-c.color.g)+db*(b.color.g-c.color.g))*65536.f;
 float dbl=(da*(a.color.b-c.color.b)+db*(b.color.b-c.color.b))*65536.f;
 float du=textured?(da*(a.u*a.iz-c.u*c.iz)+db*(b.u*b.iz-c.u*c.iz))*536870912.f:0;
 float dv=textured?(da*(a.v*a.iz-c.v*c.iz)+db*(b.v*b.iz-c.v*c.iz))*536870912.f:0;
 if(fabsf(dz)>1.e9f||fabsf(dr)>1.e9f||fabsf(dg)>1.e9f||fabsf(dbl)>1.e9f||fabsf(du)>1.e9f||fabsf(dv)>1.e9f){f.state=2;return f;}
 f.d={int32_t(fastRound(dz)),int32_t(fastRound(dr)),int32_t(fastRound(dg)),int32_t(fastRound(dbl)),int32_t(fastRound(du)),int32_t(fastRound(dv))};f.state=1;return f;
}
template<bool Native,bool Walk=false> inline void drawPrepared(DepthTile&t,const RasterVertex&a,const RasterVertex&b,const RasterVertex&c,int texture,const FixedSetup&f){
 if(!f.state)return;
 int y0=max(t.y,f.y0),y1=min(t.y+t.h-1,f.y1);if(y1<y0)return;
 if(f.state==2){rasterFloat(t,a,b,c,texture);return;}
 int x0=f.x0,x1=f.x1;float inv=f.inv,da=f.da,db=f.db,dc=f.dc,ia=f.ia,ib=f.ib,ic=f.ic;
 bool textured=texture>=0;const uint8_t* tex=textured?materialMaps+texture*1024:nullptr;
 const SpanPoint& d=f.d;
 for(int y=y0;y<=y1;y++){
  float wa=edge(b,c,x0+.5f,y+.5f)*inv,wb=edge(c,a,x0+.5f,y+.5f)*inv;
  float lo=0,hi=float(x1-x0);
  if(!clipWeight(wa,da,ia,lo,hi)||!clipWeight(wb,db,ib,lo,hi)||!clipWeight(1.f-wa-wb,dc,ic,lo,hi))continue;
  int l=max(0,fastCeil(lo)),r=min(x1-x0,fastFloor(hi));if(r<l)continue;
  SpanPoint p=spanPoint(a,b,c,wa+da*l,wb+db*l,textured);
  int idx=(y-t.y)*t.w+x0+l-t.x;
  if(textured){if(Walk)spanTexWalkNative(t,idx,r-l+1,p,d,tex);else if(Native)spanTexNative(t,idx,r-l+1,p,d,tex);else spanTex(t,idx,r-l+1,p,d,tex);}else{if(Native)spanPlainNative(t,idx,r-l+1,p,d,nullptr);else spanPlain(t,idx,r-l+1,p,d,nullptr);}
 }
}
template<bool Native,bool Walk=false> inline void rasterFixed(DepthTile&t,RasterVertex a,RasterVertex b,RasterVertex c,int texture){
 auto f=prepareFixed(t,a,b,c,texture);drawPrepared<Native,Walk>(t,a,b,c,texture,f);
}
