#pragma once
// Static inspection view. Render just the car's bounding rectangle into a
// 2x depth/colour tile. Resolve 4 samples per LCD pixel, including silhouettes.
// No permanent framebuffer. This path is never executed during a race.
namespace K3Studio {
using namespace K3D;
struct View {
  float yaw,height,dist,focal,cx;
  int cy;
  View(int type,Style style,int angle,int elevation){
    yaw=angle*.261799388f;
    height=elevation==0?.83f:elevation==1?1.66f:3.26f;
    dist=10.6f;
    const float sn=sinf(yaw),cs=cosf(yaw);
    const Mesh* parts[]={&models[type][1],style.kit?&kits[type]:nullptr,style.wing?&wings[type]:nullptr};
    float x0=1,x1=-1,y0=1,y1=-1;
    for(auto part:parts)if(part)for(int j=0;j<part->nv;j++){
      Vec a=part->v[j];float d=1.f/(dist+a.z*cs-a.x*sn);
      float x=(a.x*cs+a.z*sn)*d,y=(height-a.y)*d;
      x0=fminf(x,x0);x1=fmaxf(x,x1);y0=fminf(y,y0);y1=fmaxf(y,y1);
    }
    focal=fminf(284.f/(x1-x0),142.f/(y1-y0));
    cx=160.f-focal*.5f*(x0+x1);cy=fastRound(115.f-focal*.5f*(y0+y1));
  }
};
inline uint16_t resolve(const DepthTile& tile,int k,uint16_t bg){
  uint32_t v=0;
  for(int j=0;j<2;j++,k+=tile.w)for(int i=k;i<=k+1;i++){
    uint32_t c=tile.depth[i]?tile.pixels[i]:bg;
    v+=(c|(c<<16))&0x07e0f81fu;
  }
  v=((v+0x00401002u)>>2)&0x07e0f81fu;
  return uint16_t(v|(v>>16));
}
template<class G> void backdrop(G& g,const View& v,const DepthTile* tile){
  // Wide seamless backdrop. Fade the contact patch in vehicle space, so
  // its long axis stays under the chassis when the camera orbits the car.
  static uint16_t line[320];
  static int16_t bottom[320];
  int floorY=v.cy+int(v.focal*v.height/v.dist);
  int seam=min(126,floorY-16);
  const float sn=sinf(v.yaw),cs=cosf(v.yaw);
  int left=tile?tile->x/2:0,right=tile?left+tile->w/2:0;
  for(int x=left;x<right;x++){
    int k=(x-left)*2;
    int j=tile->h-1;
    while(j>=0&&!tile->depth[j*tile->w+k]&&!tile->depth[j*tile->w+k+1])--j;
    bottom[x]=j<0?-1:(j+tile->y)/2;
  }
  static const int8_t dither[4][4]={{-4,0,-3,1},{2,-2,3,-1},{-3,1,-4,0},{3,-1,2,-2}};
  for(int y=0;y<240;y++){
    int a=abs(y-seam);
    int level=y<seam?157-min(143,(a*215)/(seam+20)):100-min(83,a*3/4);
    int cool=y<seam?32:17;
    float z=(y>v.cy)?v.focal*v.height/(y-v.cy):1000.f;
    float dz=z-v.dist;
    bool shadow=fabsf(dz)<3.2f;
    float u=-(v.cx-.5f)*z/v.focal*cs-dz*sn,w=-(v.cx-.5f)*z/v.focal*sn+dz*cs;
    float du=z/v.focal*cs,dw=z/v.focal*sn;
    for(int x=0;x<320;x++,u+=du,w+=dw){
      int dx=x-156;
      int light=level-(dx*dx*(level+15)>>17)+dither[y&3][x&3];
      uint16_t c=rgb(light-8,light+3,light+cool);
      if(tile&&x>=left&&x<right){
        int i=(x-left)*2,b=bottom[x];int r=y-b;
        if(b>0&&r>0&&r<40){
          int j=(b-r+1)*2-tile->y;
          if(j>=0&&j+1<tile->h){
            uint16_t refl=resolve(*tile,j*tile->w+i,c);
            c=mix(c,refl,.25f-r*.00625f);
          }
        }
      }
      if(shadow){
        float ox=fmaxf(0.f,fabsf(u)-.68f),oz=fmaxf(0.f,fabsf(w)-1.51f);
        float contact=lightUnit(1.13f-2.95f*ox*ox-1.42f*oz*oz);
        c=mix(c,rgb(3,5,11),.95f*contact);
      }
      if(tile&&x>=left&&x<right){
        int j=y*2-tile->y;
        if(j>=0&&j+1<tile->h)c=resolve(*tile,j*tile->w+2*(x-left),c);
      }
      line[x]=c;
    }
    push565(g,0,y,320,line);
  }
}
template<class G> void photo(G& g,int type,Style style,uint16_t paint,int angle,int elevation){
  View v(type,style,angle,elevation);
  // A 2x capture has its own bounds and does not use the 240-row racing bins.
  int previous=rasterMode();bool env=richLight();rasterMode()=FixedRaster;richLight()=true;
  DepthTile* tile=nullptr;
  car(g,{0,-v.height,v.dist},v.yaw,paint,v.focal,v.cy,true,type,.65f,0,0,false,style,false,true,8,true,v.cx,&tile);
  backdrop(g,v,tile);
  if(!tile)car(g,{0,-v.height,v.dist},v.yaw,paint,v.focal,v.cy,true,type,.65f,0,0,false,style,false,true,4,true,v.cx);
  depthTile().release();
  rasterMode()=previous;richLight()=env;
}
}
