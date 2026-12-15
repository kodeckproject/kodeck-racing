#include "K3DPresent.h"
#include <iostream>
MockKodeck kodeck;bool failDmaAlloc=false;
int main(){for(bool swap:{false,true}){kodeck=MockKodeck{};kodeck.screen.swapped=swap;K3Present::Presenter p;
 kodeck.screen.data.fill(0x1234);p.show(true,60);assert(p.stats().async&&kodeck.lcd.pending&&kodeck.lcd.swap==swap&&kodeck.updates==1);assert(kodeck.screen.data[0]==0x1234&&kodeck.screen.data[320]==0x1234);
 kodeck.screen.data.fill(0x5678);assert(kodeck.lcd.inFlight[0]==0x1234);p.show(true,60);assert(kodeck.lcd.displayed.front()==0x1234&&kodeck.lcd.displayed.back()==0x1234&&kodeck.lcd.starts==2);
 p.show(false,60);assert(!p.stats().async&&kodeck.lcd.displayed.front()==0x5678&&!kodeck.lcd.pending&&kodeck.shows==1);
 p.show(true,60);kodeck.card.active=true;p.show(true,60);assert(!p.stats().async&&!kodeck.lcd.pending&&kodeck.shows==2);}
 // Flip: initial copy only, then alternating immutable buffers with no staging copy.
 for(bool swap:{false,true}){kodeck=MockKodeck{};kodeck.screen.swapped=swap;K3Present::Presenter p;
   kodeck.screen.data.fill(0x1357);p.show(2,60);assert(p.stats().async&&kodeck.lcd.inFlight[0]==0x1357);
   auto* a=kodeck.lcd.inFlight;auto* b=static_cast<uint16_t*>(kodeck.screen.getBuffer());assert(a!=b);
   for(int i=0;i<76800;i++){b[i]=0x2468;}assert(a[0]==0x1357);
   p.show(2,60);assert(kodeck.lcd.displayed.front()==0x1357&&kodeck.lcd.inFlight==b&&kodeck.screen.getBuffer()==a&&p.stats().copy==0&&p.stats().flip);
   static_cast<uint16_t*>(kodeck.screen.getBuffer())[0]=0x7777;assert(b[0]==0x2468);
   p.show(0,60);assert(!kodeck.lcd.pending&&kodeck.lcd.displayed.front()==0x2468);
   p.show(1,60);assert(p.stats().async&&kodeck.lcd.inFlight!=a&&kodeck.lcd.inFlight!=b);p.show(2,60);assert(p.stats().async&&p.stats().copy==0&&p.stats().flip);}
 kodeck=MockKodeck{};failDmaAlloc=true;K3Present::Presenter p;p.show(true,60);assert(!p.stats().async&&kodeck.shows==1);
 std::cout<<"DMA mocked target path: byte-order probe, immutable staging, wait-before-reuse, sync transition, SD busy and allocation fallback, zero-copy FLIP alternation and mode transitions OK\n";}
