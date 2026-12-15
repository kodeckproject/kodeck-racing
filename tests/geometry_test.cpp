#include "Kodeck.h"
#include "Kodeck3D.h"
#include <cassert>
#include <vector>
#include <cstring>
Kodeck kodeck;uint32_t clockMs=100;bool failAlloc=false,skipDraw=false;int zoomCount=0,spriteW=0,spriteH=0;
const uint16_t blank=0xf81f;
using namespace K3D;
static void checkParts(int i){
  for(const Mesh* p:{&models[i][0],&models[i][1],&models[i][2],&kits[i],&wings[i]}){
    for(int k=0;k<p->nv;k++){
      const Vec& v=p->v[k];
      assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z));
      assert(fabsf(v.x)<1.50f&&v.y>=-.01f&&v.y<2.f&&fabsf(v.z)<2.9f);
    }
    for(int k=0;k<p->nf;k++){
      const Face& f=p->f[k];assert(f.a<p->nv&&f.b<p->nv&&f.c<p->nv&&f.d<p->nv);
      assert(f.material<13&&f.a!=f.b&&f.a!=f.c&&f.b!=f.c);
      float n=sqrtf(float(f.nx*f.nx+f.ny*f.ny+f.nz*f.nz));assert(n>125&&n<129);
      for(int j=0;j<4;j++){
        auto normal=&p->normals[k].n[3*j];
        float len=sqrtf(normal[0]*normal[0]+normal[1]*normal[1]+normal[2]*normal[2]);
        assert(len>125&&len<129);
      }
    }
  }
}
int main(){
  constexpr uint16_t colors[]={0xFB42,0x365F,0xE986,0x4DC6,0xEF7D};int comparisons=0;
  LGFX_Sprite a,b;
  for(int i=0;i<5;i++){
    checkParts(i);
    for(int lod:{1,2})for(int tuned:{0,1}){
      const Style st=tuned?Style{0xde65,true,true}:Style{0,false,false};
      for(int angle=0;angle<36;angle++){
        float yaw=angle*.1745329252f;
        auto draw=[&](LGFX_Sprite& g,int mode,bool fast){
          rasterMode()=mode;fastRasterEnabled()=fast;g.fillScreen(blank);g.triangles=0;
          car(g,{0,-1.62f,8.4f},yaw,colors[i],499,60,true,i,.68f,0,0,false,st,lod==2,true,4,true);
        };
        draw(a,FixedRaster,false);draw(b,TurboRaster,true);
        assert(a.buf==b.buf&&a.triangles==b.triangles);
        assert(std::count(a.buf.begin(),a.buf.end(),blank)<int(a.buf.size())-4000);
        comparisons++;
      }
    }
  }
  printf("%d pixel-exact fixed/turbo pairs, valid indices and normals OK\n",comparisons);
}
