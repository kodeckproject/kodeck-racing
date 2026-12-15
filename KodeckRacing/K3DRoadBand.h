#pragma once
// Included after RawRows in K3D namespace. Exact integer scanlines for the
// horizontal ground trapezoids: compose in a small SRAM row, write PSRAM once.
struct RoadLayer {int l0,r0,l1,r1;uint16_t color;};
struct RoadEdge {
 int q,rem,step,delta,den;
 void begin(int a,int b,int height,int offset){den=height;int n=a*height+(b-a)*offset; q=n/height;rem=n-q*height;if(rem<0){--q;rem+=height;}step=(b-a)/height;delta=(b-a)-step*height;if(delta<0){--step;delta+=height;}}
 void next(){q+=step;rem+=delta;if(rem>=den){++q;rem-=den;}}
};
template<class Opaque,class Paint> inline bool roadBandCompose(const RawRows& dst,int y0,int y1,uint16_t ground,const RoadLayer* layers,int count,Opaque opaque,Paint paint){
 if(!dst.ptr||dst.w!=320||count<1||count>3||y1<=y0||abs(y0)>8191||abs(y1)>8191)return false;
 RoadEdge left[3]{},right[3]{};bool use[3]{};uint16_t colors[3]{};
 int first=max(0,y0),last=min(dst.h-1,y1);if(first>last)return true;
 for(int i=0;i<count;i++){const auto& a=layers[i];
  if(abs(a.l0)>8191||abs(a.r0)>8191||abs(a.l1)>8191||abs(a.r1)>8191)return false;
  if(a.l0==a.r0&&a.l1==a.r1&&a.l0==a.l1&&(a.l0<0||a.l0>=dst.w))continue;
  if(a.l0>=a.r0||a.l1>=a.r1)return false;
  use[i]=true;left[i].begin(a.l0,a.l1,y1-y0,first-y0);right[i].begin(a.r0,a.r1,y1-y0,first-y0);colors[i]=dst.swap?swap565(a.color):a.color;
 }
 if(dst.swap)ground=swap565(ground);
 alignas(16) uint16_t row[320];
 for(int y=first;y<=last;y++){
  uint16_t* out=dst.ptr+y*dst.w;uint16_t* p=dst.internal?out:row;
  int lo[3],hi[3];for(int i=0;i<count;i++){lo[i]=320;hi[i]=320;if(use[i]){lo[i]=min(320,max(0,left[i].q+(left[i].rem!=0)));hi[i]=min(320,max(0,right[i].q+1));if(hi[i]<lo[i])hi[i]=lo[i];left[i].next();right[i].next();}}
  const int a=count-1,c=count-2;
  // Common case: asphalt inside curb, sea (if present) is to the right.
  // Emit each pixel exactly once in SRAM, including the long opaque near-road span.
  if(opaque(y)){/* paint() below replaces all 320 pixels */}
  else if(lo[a]==0&&hi[a]==320){fill565(p,320,colors[a],true);}
  else if(count>=2&&lo[c]<=lo[a]&&hi[a]<=hi[c]&&(count==2||lo[0]>=hi[c])){
    auto span=[&](int l,int r,uint16_t color){if(r>l)fill565(p+l,r-l,color,true);};
    span(0,lo[c],ground);span(lo[c],lo[a],colors[c]);span(lo[a],hi[a],colors[a]);span(hi[a],hi[c],colors[c]);
    if(count==3){span(hi[c],lo[0],ground);span(lo[0],hi[0],colors[0]);span(hi[0],320,ground);}else span(hi[c],320,ground);
  }else{fill565(p,320,ground,true);for(int i=0;i<count;i++)if(hi[i]>lo[i])fill565(p+lo[i],hi[i]-lo[i],colors[i],true);}
  paint(y,p,dst.swap);
  if(!dst.internal)memcpy(out,row,sizeof(row));
 }
 return true;
}

template<class Paint> inline bool roadBandPaint(const RawRows& dst,int y0,int y1,uint16_t ground,const RoadLayer* layers,int count,Paint paint){
 return roadBandCompose(dst,y0,y1,ground,layers,count,[](int){return false;},paint);
}
inline bool roadBand(const RawRows& dst,int y0,int y1,uint16_t ground,const RoadLayer* layers,int count){return roadBandPaint(dst,y0,y1,ground,layers,count,[](int,uint16_t*,bool){});}
