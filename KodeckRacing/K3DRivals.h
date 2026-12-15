#pragma once
// Camera-space distances, in metres. The grid rows are 10.4, 13.6, 21.6
// and 29.6 m from the camera. Never use the distant shell at the player's side.
namespace K3Rivals {
enum Level : uint8_t { Distant, Race, Full };
struct Detail {
  Level state[K3Race::Rivals]{};
  void reset(){for(auto& old:state)old=Distant;}
  Level choose(int index,float z,int quality,bool extended,int relief){
    Level old=state[index];
    const bool high=extended&&quality==2&&!relief;
    const float mid=high?24.f:quality==2?16.f:quality==1?14.f:11.f;
    // A small overlap prevents cycling at constant relative speed in a bend.
    Level next=Distant;
    if(high&&z<12.f+(old==Full?1.25f:0.f))next=Full;
    else if(z<mid+(old!=Distant?1.5f:0.f))next=Race;
    return state[index]=next;
  }
};
// A stopped grid and distant groups often move less than one pixel.
// Retain one depth-tested silhouette per rival, always anchored to the last
// mesh draw. A pass at the side of the camera always renders fresh geometry.
struct View {
  float x,y,scale,yaw,z;
};
struct LastImage {
  K3D::SpanCache<1,6144> spans;
  View ref{};
  int left=0,top=0,right=0,bottom=0;
  bool valid=false;
  static bool reusable(const View& a,const View& b,int dx,int dy){
    // Estimate silhouette motion from translation, rotation and perspective.
    float shift=fmaxf(fabsf(b.x-a.x-dx),fabsf(b.y-a.y-dy));
    float size=fabsf(b.scale-a.scale)*1.6f;
    float swivel=fabsf(b.yaw-a.yaw)*2.65f*fmaxf(a.scale,b.scale);
    float perspective=fabsf(b.x-a.x)*2.65f/(fminf(a.z,b.z)-2.65f);
    return shift+size+swivel+perspective<.86f;
  }
  template<class G> bool restore(const View& v,const K3D::PoseKey& k,G& g){
    if(!valid)return false;
    int dx=K3D::fastRound(v.x-ref.x),dy=K3D::fastRound(v.y-ref.y);
    if(left+dx<=0||right+dx>=k.scale*80||top+dy<=0||bottom+dy>=k.scale*60)return false;
    return reusable(ref,v,dx,dy)&&spans.restore(k,g,dx,dy);
  }
  void store(const View& v,const K3D::PoseKey& k,const K3D::DepthTile& t,uint32_t count){
    valid=false;
    if(t.x<=0||t.y<=0||t.x+t.w>=k.scale*80||t.y+t.h>=k.scale*60)return;
    if(!spans.store(k,t,count))return;
    left=t.x;top=t.y;right=t.x+t.w;bottom=t.y+t.h;ref=v;valid=true;
  }
};
}
