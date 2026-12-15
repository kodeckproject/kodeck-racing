#include "K3DSurface.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <array>
struct UV {int l,r,ty,tx,dx;};
int main(){
  using namespace K3Surface;
  unsigned cases=0;
  // No read of unpainted data, no out-of-range write. The two targets have
  // deliberately different sentinel values including behind the clip edge.
  for(int track=0;track<5;track++)for(int w:{160,240,320})
  for(int width:{4,17,50,151,170,215,320,416,716})
  for(int left=-width-20;left<w+30;left+=29)
  for(int flags=0;flags<8;flags++){
    std::array<uint16_t,324> a,b;
    a.fill(0x5aa5);b.fill(0xc037);
    float z=(flags&4)?36.f:7.f;
    float distance=(flags&2)?1010.4f:117.1f;
    float step=(128.f*65536.f)/width;
    UV v{left,left+width,int((distance+z)*8)&127,int((max(0,-left)+.5f)*step),int(step+.5f)};
    scan(a.data()+2,w,v,z,distance,track,0x52cf,flags&1,flags&2);
    scan(b.data()+2,w,v,z,distance,track,0x52cf,flags&1,flags&2);
    assert(std::equal(a.begin()+2,a.begin()+w+2,b.begin()+2));
    for(unsigned i=0;i<a.size();i++)if(i<2||int(i)>=w+2)assert(a[i]==0x5aa5&&b[i]==0xc037);
    ++cases;
  }
  for(int w=1;w<=320;w++)for(int off=1;off<=2;off++)for(int fine=0;fine<2;fine++){
    std::array<uint16_t,324> p;p.fill(0xbeef);
    int dx=(128<<16)/w,first=dx/2;
    const auto* row=atlas+128*(w%128);
    texture(p.data()+off,w,row,palettes,first,dx,fine);
    for(int i=0;i<w;i++){
      int j=fine?i:i-(i&1);
      assert(p[i+off]==palettes[row[(first+j*dx)>>16]]);
    }
    assert(p[off-1]==0xbeef&&p[off+w]==0xbeef);
  }
  printf("Surface: %u clipped rows across five tracks, wet/dry, 1280 indexed spans and guard words OK\n",cases);
}
