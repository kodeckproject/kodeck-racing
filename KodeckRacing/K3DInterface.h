#pragma once
// Shared 320 x 240 screen-space components. The 3D resolution never scales the type.
namespace K3UI {
constexpr uint16_t ink=0x0863, panel=0x1085, slate=0x1908, edge=0x322c,
                   ice=0xb65c, mint=0x47f8, sun=0xff25, coral=0xfa6b, paper=0xffff;
template<class G> void tab(G& g,int x,int y,int w,int h,uint16_t fill,int cut=6){
  g.fillRect(x,y,w-cut,h,fill);
  g.fillTriangle(x+w-cut,y,x+w-1,y,x+w-cut,y+h-1,fill);
}
template<class G> void bars(G& g,int x,int y,int h,uint16_t color){
  for(int i=0;i<3;i++,x+=7){
    g.fillTriangle(x+6,y,x+10,y,x,y+h-1,color);
    g.fillTriangle(x+10,y,x+4,y+h-1,x,y+h-1,color);
  }
}
template<class G> void check(G& g,int x,int y,int n,uint16_t c){
  for(int j=0;j<3;j++)for(int i=0;i<6;i++)if((i+j)%2==0)g.fillRect(x+n*i,y+n*j,n,n,c);
}
// Wide numerals and compact slanted wordmark, 5x7. Runs share one rectangle.
template<class G> void display(G& g,int x,int y,const char* s,uint16_t c,int z){
  static const char keys[]="0123456789KODECRAING/";
  static const uint8_t rows[][7]={
    {14,17,17,17,17,17,14},{4,12,4,4,4,4,14},{30,1,1,14,16,16,31},
    {30,1,1,14,1,1,30},{17,17,17,31,1,1,1},{31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},
    {17,18,20,24,20,18,17},{14,17,17,17,17,17,14},{30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},{15,16,16,16,16,16,15},{30,17,17,30,20,18,17},
    {14,17,17,31,17,17,17},{31,4,4,4,4,4,31},{17,25,25,21,19,19,17},
    {15,16,16,23,17,17,15},{1,1,2,4,8,16,16}
  };
  for(;*s;s++,x+=6*z){
    const char* k=strchr(keys,*s);if(!k)continue;
    for(int r=0;r<7;r++){
      unsigned mask=rows[k-keys][r];
      for(int a=0;a<5;){
        if(!(mask&(16>>a))){a++;continue;}
        int start=a;while(a<5&&(mask&(16>>a)))a++;
        g.fillRect(x+start*z+(6-r)*z/4,y+r*z,(a-start)*z+1,z,c);
      }
    }
  }
}
template<class G> void floorGrid(G& g,int y,int last,int vanishing){
  g.fillRect(0,y,320,last-y,ink);
  for(int i=0;i<7;i++)g.fillRect(0,y+i*3,320,3,K3D::mix(edge,ink,i/6.f));
  for(int x=-200;x<540;x+=56)g.drawLine(vanishing+(x-vanishing)/6,y,x,last-1,slate);
  for(int j=2;j<last-y;j+=3+j/2)g.fillRect(0,y+j,320,1,slate);
  g.fillRect(0,y,320,1,mint);
}
template<class G> void studio(G& g,int top,int bottom,int type){
  static constexpr uint16_t tint[]={0x82ab,0x1af1,0x78ed,0x232e,0x42b1};
  int floor=top+(bottom-top)*2/3;
  for(int y=top;y<floor;y+=2)g.fillRect(0,y,320,2,K3D::mix(panel,tint[type],float(y-top)/(floor-top)));
  for(int x=12;x<320;x+=43){
    g.fillRect(x,top,2,floor-top,panel);
    g.fillRect(x+3,top,1,floor-top,slate);
    g.fillRect(x+6,top+3,28,2,ice);
  }
  floorGrid(g,floor,bottom,160);
  for(int i=0;i<6;i++)g.fillRect(82+i*i,bottom-14+i*2,156-2*i*i,2,ink);
}
}
