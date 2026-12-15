#pragma once
// The driving model is a periodic road along Z. These are schematic lap
// diagrams, with markers placed by distance along the entire polyline.
namespace K3Map {
struct Node {int x,y;};
struct Location {Node p;int segment;};
constexpr int N=12;
inline const Node* route(int track){
  static const Node routes[5][N+1]={
    {{17,207},{10,196},{15,183},{27,171},{40,165},{56,146},{69,141},{76,151},{67,168},{53,178},{42,190},{34,205},{17,207}},
    {{22,205},{10,196},{14,173},{27,155},{40,155},{49,144},{68,144},{77,154},{70,165},{47,178},{58,189},{50,204},{22,205}},
    {{16,206},{10,200},{10,172},{23,172},{23,146},{56,146},{56,158},{76,158},{76,185},{54,185},{44,194},{44,206},{16,206}},
    {{16,203},{10,190},{21,179},{11,169},{32,144},{52,145},{74,155},{60,167},{45,165},{35,176},{62,189},{51,204},{16,203}},
    {{18,203},{9,191},{17,173},{34,170},{42,160},{34,146},{55,142},{73,157},{69,175},{52,181},{49,196},{33,207},{18,203}}
  };
  return routes[track>=0&&track<5?track:0];
}
struct Lap {
  const Node* points=nullptr;
  float metres[N+1]{};
  void setTrack(int track){
    const Node* p=route(track);
    if(p==points)return;
    points=p;
    for(int i=1;i<=N;i++){
      int dx=p[i].x-p[i-1].x,dy=p[i].y-p[i-1].y;
      metres[i]=metres[i-1]+sqrtf(float(dx*dx+dy*dy));
    }
    float scale=K3Race::LapLength/metres[N];
    for(int i=1;i<N;i++)metres[i]*=scale;
    metres[N]=K3Race::LapLength;
  }
  Location locate(float distance)const{
    float z=fmaxf(distance,0.f);
    z=z>=K3Race::Total?K3Race::LapLength:z-int(z/K3Race::LapLength)*K3Race::LapLength;
    int i=0;
    while(i<N-1&&metres[i+1]<=z)i++;
    const Node& a=points[i];const Node& b=points[i+1];
    float t=(z-metres[i])/(metres[i+1]-metres[i]);
    return {{K3D::fastRound(a.x+t*(b.x-a.x)),K3D::fastRound(a.y+t*(b.y-a.y))},i};
  }
  // Stroke along the short axis for consistent width on horizontal edges.
  template<class G> static void stroke(G& g,Node a,Node b,uint16_t c,int width){
    bool steep=abs(a.y-b.y)>abs(a.x-b.x);
    for(int i=-width/2;i<=(width-1)/2;i++){
      int x=steep?i:0,y=steep?0:i;
      g.drawLine(a.x+x,a.y+y,b.x+x,b.y+y,c);
    }
  }
  template<class G> void draw(G& g,int track,float distance,const K3Race::Rival* rivals,int count,bool duel){
    using namespace K3UI;
    setTrack(track);
    Location player=locate(distance);
    for(int i=0;i<N;i++){
      const Node& a=points[i];stroke(g,a,points[i+1],ink,5);
      g.fillRect(a.x-2,a.y-2,5,5,ink);
    }
    for(int i=0;i<N;i++)stroke(g,points[i],points[i+1],i<player.segment?mint:paper,2);
    stroke(g,points[player.segment],player.p,mint,2);
    const Node& line=points[0];
    g.fillRect(line.x-1,line.y-5,10,8,ink);
    for(int y=0;y<3;y++)for(int x=0;x<4;x++)if(!((x+y)&1))g.fillRect(line.x+x*2,line.y-4+y*2,2,2,paper);
    for(int i=0;i<count;i++){
      Node r=locate(rivals[i].z-K3Race::PlayerZ).p;
      g.fillCircle(r.x,r.y,duel?4:3,ink);
      g.fillCircle(r.x,r.y,duel?3:2,duel?0x2dff:coral);
    }
    g.fillCircle(player.p.x,player.p.y,5,ink);
    g.fillCircle(player.p.x,player.p.y,3,sun);
    g.fillRect(player.p.x-1,player.p.y-1,2,2,paper);
  }
};
}
