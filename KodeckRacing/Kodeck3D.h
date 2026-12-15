#pragma once
#include <Arduino.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <new>
#include <string.h>
#if defined(K3D_TEST_THREADS) && !defined(ARDUINO_ARCH_ESP32)
#include <thread>
#endif
#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#include <esp_heap_caps.h>
#include <esp_attr.h>
#if __has_include(<esp_memory_utils.h>)
#include <esp_memory_utils.h>
#define K3D_HAS_MEMORY_UTILS 1
#endif
#include <LovyanGFX.hpp>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#endif
#include "K3DCycles.h"
// Original perspective geometry helpers; no PsyZ/PS1 code.
namespace K3D {
struct Vec { float x,y,z; };
struct Point { int x,y; };
inline int32_t fastRound(float x);
inline Point project(Vec p,float focal=150.f,int horizon=91) {
  float z=fmaxf(p.z,1.f);
  return {int(fastRound(160.f+p.x*focal/z)),int(fastRound(horizon-p.y*focal/z))};
}
inline uint16_t rgb(int r,int g,int b) { r=r<0?0:r>255?255:r;g=g<0?0:g>255?255:g;b=b<0?0:b>255?255:b;return uint16_t((r>>3)<<11 | (g>>2)<<5 | (b>>3)); }
inline uint16_t shade(uint16_t c,float k) {
  return rgb(int(((c>>11)&31)*255/31*k),int(((c>>5)&63)*255/63*k),int((c&31)*255/31*k));
}
inline uint16_t mix(uint16_t a,uint16_t b,float t){t=fminf(1.f,fmaxf(0.f,t));return rgb(int(((a>>11)&31)*255/31*(1-t)+((b>>11)&31)*255/31*t),int(((a>>5)&63)*255/63*(1-t)+((b>>5)&63)*255/63*t),int((a&31)*255/31*(1-t)+(b&31)*255/31*t));}
template<class G> void quad(G& g,Point a,Point b,Point c,Point d,uint16_t col) {
  g.fillTriangle(a.x,a.y,b.x,b.y,c.x,c.y,col);
  g.fillTriangle(a.x,a.y,c.x,c.y,d.x,d.y,col);
}
// Meshes use independent procedural geometry, not game assets or sprite impostors.
struct Face { uint16_t a,b,c,d; uint8_t material; int8_t nx,ny,nz; uint8_t stockWing; };
struct CornerNormals {int8_t n[12];};
struct Mesh { const Vec* v; const Face* f; uint16_t nv,nf; const CornerNormals* normals; };
#include "K3DMeshes.h"
inline Vec sub(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
#include "K3DSmooth.h"
#include "K3DParallel.h"
// Painter sorting is sufficient for these simple opaque car meshes. No general Z-buffer yet.
struct Style {uint16_t rim; bool kit,wing;};
struct DrawFace {float depth;uint16_t a,b,c,d,col,serial;};
struct MeshScratch {Point screen[MeshVertexLimit];float z[MeshVertexLimit],px[MeshVertexLimit],py[MeshVertexLimit];DrawFace draw[MeshFaceLimit];};
// One shared workspace even for the two different drawing target types.
inline MeshScratch& scratch(){static MeshScratch value;return value;}
// Prepared visible faces, shared read-only by both render cores. Allocate only
// from spare internal RAM on target; never trade a slow PSRAM queue for speed.
struct PreparedFace {const Mesh* part;uint16_t face,offset;Lit color[4];int8_t tex;uint8_t axes;int16_t minY,maxY;};
struct PreparedQueue {
  PreparedFace* data=nullptr;size_t capacity=0;
  bool reserve(size_t n){
    if(capacity>=n)return true;
    free(data);data=nullptr;capacity=0;
#ifdef ARDUINO_ARCH_ESP32
    size_t bytes=n*sizeof(PreparedFace);uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
    if(heap_caps_get_free_size(caps)<bytes+64*1024||heap_caps_get_largest_free_block(caps)<bytes)return false;
    data=static_cast<PreparedFace*>(heap_caps_malloc(bytes,caps));
#else
    data=static_cast<PreparedFace*>(malloc(n*sizeof(PreparedFace)));
#endif
    if(!data)return false;
    capacity=n;return true;
  }
  void release(){free(data);data=nullptr;capacity=0;}
};
inline PreparedQueue& preparedQueue(){static PreparedQueue q;return q;}
// Two independent hot scratch tiles. Each worker renders a stripe entirely in
// internal SRAM, then commits it once to the existing full external tile.
// This preserves face order, depth ties and the original composite path.
struct BlockScratch {
  uint16_t* mem[2]={nullptr,nullptr};size_t capacity=0;
  void release(){for(auto& p:mem){free(p);p=nullptr;}capacity=0;}
  bool reserve(size_t pixels){
    if(capacity>=pixels)return true;
    release();
    size_t bytes=pixels*4;
#ifdef ARDUINO_ARCH_ESP32
    const uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
    if(heap_caps_get_free_size(caps)<bytes*2+64*1024||heap_caps_get_largest_free_block(caps)<bytes)return false;
    for(auto& p:mem)p=static_cast<uint16_t*>(heap_caps_malloc(bytes,caps));
#else
    for(auto& p:mem)p=static_cast<uint16_t*>(malloc(bytes));
#endif
    if(!mem[0]||!mem[1]){release();return false;}
    capacity=pixels;return true;
  }
  int rows(int width,int height){
#ifndef K3D_NO_BLOCK_TILE
    if(width<=0||height<32)return 0;
    // Reuse a smaller successful allocation instead of retrying larger
    // allocations on every frame when internal RAM is fragmented.
    if(capacity>=size_t(width)*12)return min(32,int(capacity/size_t(width)));
    for(int h=32;h>=12;h-=4)if(reserve(size_t(width)*h))return h;
#else
    (void)width;(void)height;
#endif
    return 0;
  }
};
inline BlockScratch& blockScratch(){static BlockScratch b;return b;}
inline bool& blockEnabled(){static bool enabled=true;return enabled;}
inline bool blockActive(){
#ifdef K3D_NO_BLOCK_TILE
  return false;
#else
  return blockEnabled();
#endif
}
// Deliberately never call graphics APIs on the worker. Only independent rows
// of the destination tile are written; both cores join before composition.
template<class G> auto blockRawTarget(G& g,int)->decltype(g.meshRaw()){return g.meshRaw();}
template<class G> const RawRows* blockRawTarget(G&,long){return nullptr;}
template<class Draw> inline void renderBlockedBand(DepthTile& dest,uint16_t* mem,size_t cap,int rows,Draw draw,const RawRows* raw=nullptr){
  for(int y=0;y<dest.h;y+=rows){
    DepthTile block=dest;block.y+=y;block.h=min(rows,dest.h-y);
    block.depth=mem;block.pixels=mem+cap;block.internal=true;
    size_t n=size_t(block.w)*block.h;
    clearDepth(block.depth,n,true);
    draw(block);
    if(raw){
      // Only disjoint full framebuffer rows are touched by each core. The
      // sprite's byte order has already been probed by the caller.
      for(int yy=0;yy<block.h;yy++){int off=yy*block.w,x=0;while(x<block.w){
        while(x<block.w&&!block.depth[off+x])++x;
        int start=x;
        while(x<block.w&&block.depth[off+x])++x;
        if(x>start)raw->write(block.x+start,block.y+yy,x-start,block.pixels+off+start);
      }}
      continue;
    }
    size_t off=size_t(y)*dest.w;
    memcpy(dest.depth+off,block.depth,n*2);
    // Copy only covered pixel runs. Uncovered colour is irrelevant and may
    // be uninitialized; avoiding it reduces traffic and keeps tools happy.
    for(size_t i=0;i<n;){while(i<n&&!block.depth[i])++i;size_t first=i;
      while(i<n&&block.depth[i])++i;
      if(i>first)memcpy(dest.pixels+off+first,block.pixels+first,(i-first)*2);}
  }
}

// Stable face bins for stripes; 512 faces, at most 22 stripes at 320x240.
// A bounded shared cache prepares triangles crossing stripe boundaries once.
struct StripeSetup {
  static const int MaxBands=24,MaxFaces=512,MaxCross=32;
  struct Cross {RasterVertex v[4];FixedSetup tri[2];uint8_t corners;};
  uint32_t bits[MaxBands][MaxFaces/32];int16_t firstY[MaxBands];
  uint8_t cached[MaxFaces];Cross cross[MaxCross];int bands=0,used=0;
  void reset(){memset(bits,0,sizeof(bits));memset(cached,255,sizeof(cached));bands=used=0;}
  void addBands(int y,int h,int rows){for(int i=0;i<h;i+=rows)firstY[bands++]=int16_t(y+i);}
  int bandFor(int y)const{for(int b=0;b<bands;b++)if(firstY[b]==y)return b;return -1;}
};
inline StripeSetup* stripeSetup(bool release=false){static StripeSetup* s=nullptr;
 if(release){free(s);s=nullptr;return nullptr;}
 if(!s){
#ifdef ARDUINO_ARCH_ESP32
  uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
  if(heap_caps_get_free_size(caps)<sizeof(StripeSetup)+64*1024||heap_caps_get_largest_free_block(caps)<sizeof(StripeSetup))return nullptr;
  void* mem=heap_caps_malloc(sizeof(StripeSetup),caps);
#else
  void* mem=malloc(sizeof(StripeSetup));
#endif
  if(mem)s=new(mem) StripeSetup;
 }
 return s;
}
template<class G> void car(G& g,Vec p,float yaw,uint16_t paint,float focal,int horizon,bool detail,int type=0,float ambient=.55f,uint16_t fog=0,float haze=0.f,bool braking=false,Style style={0,false,false},bool raceMesh=false,bool smooth=false,int rasterScale=4,bool textures=true,float originX=160.f,DepthTile** capture=nullptr,bool passing=false) {
  if(capture)*capture=nullptr;
  if(type<0||type>=5)return;
  const Mesh& m=models[type%5][detail?(raceMesh?2:1):0];
  // Combine the selected parts with the stock car in the same depth sort.
  const Mesh* parts[]={&m,style.kit?&kits[type%5]:nullptr,style.wing?&wings[type%5]:nullptr};
  int nv=0,nf=0; for(auto part:parts)if(part){nv+=part->nv;nf+=part->nf;}
  if(nv>MeshVertexLimit||nf>MeshFaceLimit)return;
  // Project source vertices directly; no copies of entire mesh or face arrays.
  // Scratch shared between sequential draws; not reentrant.
  auto& work=scratch();auto& screen=work.screen;auto& z=work.z;auto& draw=work.draw;
  const uint32_t projectAt=micros();
  const float sn=sinf(yaw),cs=cosf(yaw);
  // A rival overtaken at the side of the screen can straddle the camera.
  // Limit projection only below the visible road, not at the first near vertex.
  // Scale reciprocal depth and UV together so 16-bit depth cannot saturate.
  const bool nearPass=passing&&p.z<4.2f;
  int offset=0,minX=32767,maxX=-32768,minY=32767,maxY=-32768;
  // Preserve exact float projection, but round only the four extrema.
  // The flat fallback reconstructs the original integer coordinates.
  const bool batch=smooth&&rasterMode()==TurboRaster&&fastRasterEnabled();
  if(batch){
    struct Bounds {float lx=32767.f,hx=-32768.f,ly=32767.f,hy=-32768.f;bool valid=true;};
    Bounds bounds[2];
    auto projectRange=[&](int first,int last,Bounds& b){
      K3Cycle::Scope cycles(K3Cycle::Vertices);
      int off=0;for(auto part:parts)if(part){
        int begin=max(0,first-off),end=min(int(part->nv),last-off);
        for(int i=begin;i<end;i++){
          const auto& a=part->v[i];Vec v={p.x+a.x*cs+a.z*sn,p.y+a.y,p.z+a.z*cs-a.x*sn};
          if(v.z<1.f){if(!nearPass){b.valid=false;return;}v.z=fastMax(v.z,.35f);}
          int ix=off+i;z[ix]=v.z;
          float sx=originX+v.x*focal/v.z,sy=horizon-v.y*focal/v.z;
          work.px[ix]=sx*rasterScale*.25f;work.py[ix]=sy*rasterScale*.25f;
          b.lx=fastMin(b.lx,sx);b.hx=fastMax(b.hx,sx);b.ly=fastMin(b.ly,sy);b.hy=fastMax(b.hy,sy);
        }off+=part->nv;
      }
    };
    if(nv>=256){int mid=nv/2;auto first=[&](){projectRange(0,mid,bounds[0]);};auto second=[&](){projectRange(mid,nv,bounds[1]);};runBands(first,second);}
    else projectRange(0,nv,bounds[0]);
    if(!bounds[0].valid||!bounds[1].valid)return;
    minX=fastRound(fastMin(bounds[0].lx,bounds[1].lx));maxX=fastRound(fastMax(bounds[0].hx,bounds[1].hx));
    minY=fastRound(fastMin(bounds[0].ly,bounds[1].ly));maxY=fastRound(fastMax(bounds[0].hy,bounds[1].hy));
  }else{
  K3Cycle::Scope cycles(K3Cycle::Vertices);
  for(auto part:parts)if(part){for(int i=0;i<part->nv;i++){
    const auto& a=part->v[i];Vec v={p.x+a.x*cs+a.z*sn,p.y+a.y,p.z+a.z*cs-a.x*sn};
    if(v.z<1.f){if(!nearPass)return;v.z=fastMax(v.z,.35f);}
    int ix=offset+i;z[ix]=v.z;
    // Same division order as the reference; reuse projected coordinates for smooth rendering.
    float sx=originX+v.x*focal/v.z,sy=horizon-v.y*focal/v.z;
    screen[ix]={fastRound(sx),fastRound(sy)};if(smooth){work.px[ix]=sx*rasterScale*.25f;work.py[ix]=sy*rasterScale*.25f;}
    const auto q=screen[ix];if(q.x<minX)minX=q.x;if(q.x>maxX)maxX=q.x;if(q.y<minY)minY=q.y;if(q.y>maxY)maxY=q.y;
  }offset+=part->nv;}
  }
  renderStages().project+=micros()-projectAt;
  if(maxX<0||minX>=320||maxY<0||minY>=240)return;
  uint16_t palette[]={paint,rgb(30,34,40),rgb(25,49,71),braking?rgb(255,118,92):rgb(238,26,38),rgb(18,20,24),style.rim?style.rim:rgb(167,178,188),rgb(246,239,209),rgb(12,13,16),rgb(90,158,192),mix(paint,0xffff,0.22f),rgb(86,93,105),braking?rgb(255,202,86):rgb(255,112,30),rgb(217,222,213)};
  const bool rich=richLight();
  const CarSky sky=rich?carSky(fog):CarSky{0,0};
  if(rich){
    palette[2]=mix(rgb(8,19,33),sky.zenith,.29f);
    palette[8]=mix(sky.horizon,rgb(222,248,255),.76f);
    palette[6]=rgb(230,242,250);
    palette[1]=rgb(43,48,59);
    palette[4]=rgb(26,26,34);
    palette[5]=style.rim?style.rim:rgb(200,206,214);
    palette[9]=mix(paint,sky.horizon,.32f);
    palette[3]=braking?rgb(255,130,78):rgb(255,20,40);
    palette[11]=braking?rgb(255,240,147):rgb(255,147,21);
  }
  const Vec eye={-p.x*cs+p.z*sn,-p.y,-p.x*sn-p.z*cs};
  const Vec light={-.35f*cs+.43f*sn,.83f,-.35f*sn-.43f*cs};
  if(smooth){
    int tx=max(0,minX*rasterScale/4-2),ty=max(0,minY*rasterScale/4-2),ex=min(80*rasterScale,maxX*rasterScale/4+3),ey=min(60*rasterScale,maxY*rasterScale/4+3);
    auto& tile=depthTile();
    bool turbo=rasterScale<=4&&rasterMode()==TurboRaster;
    if(turbo&&fastRasterEnabled())checkDepthSIMD();
    if(capture&&rasterScale>4){ex=min(80*rasterScale,(ex+1)&~1);ey=min(60*rasterScale,(ey+1)&~1);}
    if(tile.begin(tx,ty,ex-tx,ey-ty,turbo,rasterMode()!=FloatRaster,turbo)){
      K3Cycle::Scope setupCycles(K3Cycle::FaceSetup);
      Vec l=normalized(light),e=normalized(eye),half=normalized({l.x+e.x,l.y+e.y,l.z+e.z});
      const Reflections reflection{e,lit565(sky.zenith),lit565(sky.horizon)};
      // Cache reciprocal depth exactly once per projected vertex (flat fallback is no longer needed).
      const float depthScale=nearPass?.35f:1.f;
      for(int i=0;i<nv;i++)z[i]=depthScale/z[i];
      struct LightEntry {uint32_t key;Lit color;};
      static LightEntry lightCache[256];for(auto& entry:lightCache)entry.key=0xffffffffu;
      auto cachedLight=[&](const int8_t* nn,int mat)->Lit{
        uint32_t key=uint32_t(uint8_t(nn[0]))|(uint32_t(uint8_t(nn[1]))<<8)|(uint32_t(uint8_t(nn[2]))<<16)|(uint32_t(mat)<<24);
        auto& entry=lightCache[((key^(key>>13))*0x9e3779b1u)>>24];
        if(entry.key!=key){Vec q={nn[0]/127.f,nn[1]/127.f,nn[2]/127.f};entry.color=vertexLight(palette[mat],mat,q,l,half,ambient,fog,haze,rich?&reflection:nullptr);entry.key=key;}
        return entry.color;
      };
      auto makeFace=[&](PreparedFace& job,const Mesh* part,int i,int off){
        const Face& a=part->f[i];job.part=part;job.face=i;job.offset=off;
        float ax=abs(int(a.nx)),ay=abs(int(a.ny)),az=abs(int(a.nz));job.axes=(ax>ay&&ax>az?1:0)|(ay>=ax&&ay>=az?2:0);
        int mat=a.material;job.tex=textures?(mat==0||mat==6||mat==9?0:mat==2||mat==8?1:mat==3||mat==11?2:mat==4?3:mat==5||mat==10?4:5):-1;
        if(mat==12){
          // Every car has one plate, its own number, and a single UV rectangle.
          job.tex=6+type;
          Lit c=lit565(palette[mat]);
          if(haze>0)c=litMix(c,lit565(fog),haze);
          for(auto& col:job.color)col=c;
        }else if(rich&&(mat==3||mat==11)){
          // Lamp optics use the local height across each car's light cluster.
          // This gradient is interpolated by the existing triangle rasterizer.
          static constexpr float edge[5]={.63f,.598f,.694f,.739f,.526f};
          static constexpr float slope[5]={7.f,8.f,7.f,6.6f,8.5f};
          const uint16_t ids[]={a.a,a.b,a.c,a.d};
          const Lit low=mat==3?(braking?Lit{31,10,3}:Lit{21,0,2}):Lit{29,15,0};
          const Lit high=mat==3?(braking?Lit{31,53,24}:Lit{31,12,7}):(braking?Lit{31,62,28}:Lit{31,49,10});
          for(int j=0;j<4;j++){
            float t=lightUnit((part->v[ids[j]].y-edge[type])*slope[type]);
            Lit c=litMix(low,high,t);
            job.color[j]=haze>0.f?litMix(c,lit565(fog),haze):c;
          }
        }else{
          for(int j=0;j<4;j++)job.color[j]=cachedLight(part->normals[i].n+j*3,mat);
          if(rich&&(mat==0||mat==9)){
            // Soft undercut below the shoulder and reflected light at sill height.
            const uint16_t ids[]={a.a,a.b,a.c,a.d};
            for(int j=0;j<4;j++){
              const auto& v=part->v[ids[j]];
              float t=lightUnit((v.y-.32f)*1.62f);
              float k=1.f-(1.f-t)*(.32f-.12f*lightUnit(-4.f*(v.y-.4f)))*(1.f-haze);
              Lit& c=job.color[j];c.r*=k;c.g*=k;c.b*=k;
            }
          }
          if(rich&&mat==2){
            // Side glass shares normals along its length. A faint reflected
            // skyline follows the upper window edge around the entire cabin.
            static constexpr float roof[5]={1.336f,1.316f,1.416f,1.559f,1.18f};
            const uint16_t ids[]={a.a,a.b,a.c,a.d};
            for(int j=0;j<4;j++){
              const Vec& v=part->v[ids[j]];
              float t=lightUnit(1.f+2.35f*(v.y-roof[type])-.21f*v.x);
              job.color[j]=litMix(job.color[j],reflection.edge,.54f*t*t*(1.f-haze));
            }
          }
        }
      };
      auto faceVertices=[&](const PreparedFace& job,RasterVertex* v){
        const Face& a=job.part->f[job.face];const uint16_t ids[]={a.a,a.b,a.c,a.d};int corners=a.c==a.d?3:4;
        for(int j=0;j<corners;j++){int ix=job.offset+ids[j];v[j]={work.px[ix],work.py[ix],z[ix],job.color[j],0,0};
          if(job.tex>=6){v[j].u=(j==0||j==3)?.998f:.002f;v[j].v=j<2?.998f:.002f;}
          else if(job.tex>=0){auto pos=job.part->v[ids[j]];v[j].u=(job.axes&1?pos.z:pos.x)*.65f;v[j].v=(job.axes&2?pos.z:pos.y)*.65f;}}
        return corners;
      };
      auto renderFace=[&](DepthTile& region,const PreparedFace& job,bool clipped){
        if(clipped&&(job.minY>=region.y+region.h||job.maxY<region.y))return;
        RasterVertex v[4];int corners=faceVertices(job,v);
        rasterTriangle(region,v[0],v[1],v[2],job.tex);if(corners==4)rasterTriangle(region,v[0],v[2],v[3],job.tex);
      };
      auto visible=[&](const Mesh* part,const Face& a){return !(style.wing&&a.stockWing)&&dot(Vec{float(a.nx),float(a.ny),float(a.nz)},sub(eye,part->v[a.a]))>0;};
      // Small decals can cost more to shade than the rest of a distant rival.
      // Reject only when the projected bounds contain no LCD sample centre.
      // The guard covers the rasterizers' barycentric edge tolerance.
      auto missesSamples=[&](const Face& a,int off){
        if(!passing)return false;
        int i=off+a.a,j=off+a.b,k=off+a.c,h=off+a.d;
        auto empty=[](const float* v,int i,int j,int k,int h,int first,int end){
          float lo=fastMin(fastMin(v[i],v[j]),fastMin(v[k],v[h]));
          float hi=fastMax(fastMax(v[i],v[j]),fastMax(v[k],v[h]));
          return hi<first+.49f||lo>end-.49f||fastCeil(lo-.51f)>fastFloor(hi-.49f);
        };
        return empty(work.py,i,j,k,h,tile.y,tile.y+tile.h)||empty(work.px,i,j,k,h,tile.x,tile.x+tile.w);
      };
      uint32_t drawn=0;auto& queue=preparedQueue();
      // Prepare/cull/light once. No duplicate geometry pass on the second core.
      // If the queue is too large or SRAM unavailable, run once on the current core.
      bool split=turbo&&tile.w*tile.h>=6000&&tile.h>=24&&nf>=150;
      if(!turbo){if(queue.capacity)queue.release();blockScratch().release();stripeSetup(true);}
      size_t jobs=0;bool ready=split&&queue.reserve(min(nf,512));bool directBlock=false;
      // Estimate work per row from clipped face bounds, not tile height alone.
      // Difference array avoids per-face-per-row loops. Cost combines pixels
      // and row setup, keeping both band sizes bounded.
      int32_t rowCost[241]{};
      if(ready){int off=0;for(auto part:parts)if(part){for(int i=0;i<part->nf;i++){
        const Face& a=part->f[i];if(!visible(part,a)||missesSamples(a,off))continue;
        if(jobs==queue.capacity){ready=false;break;}
        auto& job=queue.data[jobs++];makeFace(job,part,i,off);drawn+=a.c==a.d?1:2;
        const uint16_t ids[]={a.a,a.b,a.c,a.d};float lx=work.px[off+ids[0]],hx=lx,ly=work.py[off+ids[0]],hy=ly;
        for(int j=1;j<4;j++){float x=work.px[off+ids[j]],y=work.py[off+ids[j]];lx=fastMin(lx,x);hx=fastMax(hx,x);ly=fastMin(ly,y);hy=fastMax(hy,y);}
        int lo=max(0,min(tile.h,fastFloor(ly)-tile.y)),hi=max(-1,min(tile.h-1,fastCeil(hy)-tile.y));
        job.minY=int16_t(tile.y+lo);job.maxY=int16_t(tile.y+hi);
        int left=max(tile.x,fastFloor(lx)),right=min(tile.x+tile.w-1,fastCeil(hx));
        if(lo<=hi&&left<=right){int cost=(right-left+1)+8;rowCost[lo]+=cost;rowCost[hi+1]-=cost;}
      }off+=part->nv;if(!ready)break;}}
      if(ready){
        int mid=tile.h/2;
        int32_t cost=0,total=0;for(int y=0;y<tile.h;y++){cost+=rowCost[y];total+=cost;}
        if(total>0){cost=0;int32_t accum=0;for(int y=0;y<tile.h;y++){cost+=rowCost[y];accum+=cost;if(accum>=total/2){mid=max(8,min(tile.h-8,y+1));break;}}}
        DepthTile top=tile,bottom=tile;top.h=mid;bottom.y+=mid;bottom.h-=mid;bottom.depth+=mid*tile.w;bottom.pixels+=mid*tile.w;
        auto& blocks=blockScratch();
        int blockRows=blockActive()&&!tile.internal?blocks.rows(tile.w,tile.h):0;
        if(tile.internal&&blocks.capacity)blocks.release();
        const RawRows* raw=blockRows&&!capture?blockRawTarget(g,0):nullptr;
        if(raw&&(!raw->ptr||tile.x<0||tile.y<0||tile.x+tile.w>raw->w||tile.y+tile.h>raw->h||((raw->w*2)&15)))raw=nullptr;
        directBlock=raw!=nullptr;
        if(!blockRows)clearDepth(tile.depth,size_t(tile.w)*tile.h,tile.internal);
        // Prepare immutable bins before launching the worker. Face order is
        // retained within every stripe, including equal-depth overlap cases.
        StripeSetup* stripe=nullptr;bool bins=false;
#ifndef K3D_NO_STRIPE_SETUP
        stripe=fastRasterEnabled()&&blockRows?stripeSetup():nullptr;if(stripe){auto& stripes=*stripe;stripes.reset();stripes.addBands(top.y,top.h,blockRows?blockRows:top.h);stripes.addBands(bottom.y,bottom.h,blockRows?blockRows:bottom.h);bins=true;
        for(size_t i=0;i<jobs;i++){
          const auto& job=queue.data[i];int hits=0;
          for(int b=0;b<stripes.bands;b++){
            int end=b+1<stripes.bands?stripes.firstY[b+1]:tile.y+tile.h;
            if(job.minY>=end||job.maxY<stripes.firstY[b])continue;
            stripes.bits[b][i>>5]|=uint32_t(1)<<(i&31);++hits;
          }
          if(hits>1&&stripes.used<StripeSetup::MaxCross){
            int index=stripes.used++;stripes.cached[i]=uint8_t(index);auto& c=stripes.cross[index];
            c.corners=uint8_t(faceVertices(job,c.v));c.tri[0]=prepareFixed(tile,c.v[0],c.v[1],c.v[2],job.tex);
            if(c.corners==4)c.tri[1]=prepareFixed(tile,c.v[0],c.v[2],c.v[3],job.tex);
          }
        }}
#endif
        auto drawRegion=[&](DepthTile& region){
          int band=bins?stripe->bandFor(region.y):-1;
          if(band<0){for(size_t i=0;i<jobs;i++)renderFace(region,queue.data[i],true);return;}
          const auto& stripes=*stripe;
          for(size_t word=0;word<(jobs+31)/32;word++){
            uint32_t mask=stripes.bits[band][word];while(mask){unsigned bit=__builtin_ctz(mask);mask&=mask-1;size_t i=word*32+bit;
              const auto& job=queue.data[i];unsigned k=stripes.cached[i];
              if(k>=unsigned(stripes.used)){renderFace(region,job,false);continue;}
              const auto& c=stripes.cross[k];drawPrepared<true,true>(region,c.v[0],c.v[1],c.v[2],job.tex,c.tri[0]);
              if(c.corners==4)drawPrepared<true,true>(region,c.v[0],c.v[2],c.v[3],job.tex,c.tri[1]);
            }
          }
        };
        setupCycles.stop();
        auto first=[&](){K3Cycle::Scope cycles(K3Cycle::Raster);if(blockRows)renderBlockedBand(top,blocks.mem[0],blocks.capacity,blockRows,drawRegion,raw);else drawRegion(top);};
        auto second=[&](){K3Cycle::Scope cycles(K3Cycle::Raster);if(blockRows)renderBlockedBand(bottom,blocks.mem[1],blocks.capacity,blockRows,drawRegion,raw);else drawRegion(bottom);};
        if(blockRows)++renderStages().block;
        if(runBands(first,second))++renderStages().parallel;
      }else{setupCycles.stop();K3Cycle::Scope cycles(K3Cycle::Raster);if(turbo)clearDepth(tile.depth,size_t(tile.w)*tile.h,tile.internal);drawn=0;int off=0;for(auto part:parts)if(part){for(int i=0;i<part->nf;i++){
        const Face& a=part->f[i];if(!visible(part,a)||missesSamples(a,off))continue;PreparedFace job;makeFace(job,part,i,off);renderFace(tile,job,false);drawn+=a.c==a.d?1:2;
      }off+=part->nv;}}
      if(capture){*capture=&tile;if(rasterScale>4)return;}
      meshCount(g,drawn,0);if(!directBlock){K3Cycle::Scope cycles(K3Cycle::Composite);uint32_t blitAt=micros();composite(g,tile);renderStages().blit+=micros()-blitAt;}return;
    }
  }
  if(capture&&rasterScale>4)return;
  if(batch){
    // Only on tile-allocation failure: reconstruct flat screen positions
    // without dividing scaled coordinates (would alter half-pixel rounding).
    int off=0;for(auto part:parts)if(part){for(int i=0;i<part->nv;i++){
      const auto& a=part->v[i];float vx=p.x+a.x*cs+a.z*sn,vy=p.y+a.y;
      int ix=off+i;screen[ix]={fastRound(originX+vx*focal/z[ix]),fastRound(horizon-vy*focal/z[ix])};
    }off+=part->nv;}
  }
  K3Cycle::Scope flatSetup(K3Cycle::FaceSetup);
  int count=0;offset=0;
  for(auto part:parts)if(part){for(int i=0;i<part->nf;i++){
    const Face& a=part->f[i];if(style.wing&&a.stockWing)continue;Vec n={float(a.nx),float(a.ny),float(a.nz)};
    if(dot(n,sub(eye,part->v[a.a]))<=0)continue;
    uint16_t ia=offset+a.a,ib=offset+a.b,ic=offset+a.c,id=offset+a.d;
    float depth=(z[ia]+z[ib]+z[ic]+z[id])*.25f;
    float lambert=fminf(1.f,fmaxf(0.f,dot(n,light)/127.f));
    // Shade native RGB565 channels directly and add a broad, inexpensive paint highlight.
    float k=ambient+(1.f-ambient)*lambert;
    if(a.material==0||a.material==9)k=fminf(1.14f,k+.13f*fmaxf(0.f,n.y/127.f));
    const uint16_t base=palette[a.material];unsigned q=unsigned(k*256.f);
    uint16_t col=a.material==3||a.material==6||a.material==11||a.material==12?base:uint16_t(min(31u,(((base>>11)&31u)*q)>>8)<<11|min(63u,(((base>>5)&63u)*q)>>8)<<5|min(31u,((base&31u)*q)>>8));
    if(rich&&a.material==8)col=base;
    if(haze>0.f)col=mix(col,fog,haze);
    draw[count]={depth,ia,ib,ic,id,col,uint16_t(count)};++count;
  }offset+=part->nv;}
  // Shell sort uses bounded scratch and preserves original tie order via serial.
  auto before=[](const DrawFace& a,const DrawFace& b){return a.depth>b.depth||(a.depth==b.depth&&a.serial<b.serial);};
  for(int gap=count/2;gap>0;gap/=2)for(int i=gap;i<count;i++){auto v=draw[i];int j=i;while(j>=gap&&before(v,draw[j-gap])){draw[j]=draw[j-gap];j-=gap;}draw[j]=v;}
  flatSetup.stop();K3Cycle::Scope flatRaster(K3Cycle::Raster);
  for(int k=0;k<count;k++){const auto& a=draw[k];g.fillTriangle(screen[a.a].x,screen[a.a].y,screen[a.b].x,screen[a.b].y,screen[a.c].x,screen[a.c].y,a.col);if(a.c!=a.d)g.fillTriangle(screen[a.a].x,screen[a.a].y,screen[a.c].x,screen[a.c].y,screen[a.d].x,screen[a.d].y,a.col);}
}
}
