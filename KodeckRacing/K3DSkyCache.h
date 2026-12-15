#pragma once
// The static sky above the horizon is cached in native sprite byte order.
// Keys are the exact integer offsets used by all parallax layers (not rounded angles).
namespace K3D {
struct SkyKey {int track,quality,w,rows,cloud,mountain0,mountain1,city;bool swap;
 bool operator==(const SkyKey& k)const{return track==k.track&&quality==k.quality&&w==k.w&&rows==k.rows&&cloud==k.cloud&&mountain0==k.mountain0&&mountain1==k.mountain1&&city==k.city&&swap==k.swap;}
};
class SkyCache {
 struct Slot {SkyKey key{};uint16_t* p=nullptr;size_t cap=0;uint32_t used=0;bool valid=false;};
 Slot slots[64];uint32_t clock=0;
 public:
 SkyCache()=default;SkyCache(const SkyCache&)=delete;SkyCache& operator=(const SkyCache&)=delete;
 ~SkyCache(){for(auto& s:slots)free(s.p);}
 bool restore(const SkyKey& k,uint16_t* dst){for(auto& s:slots)if(s.valid&&s.key==k){memcpy(dst,s.p,size_t(k.w)*k.rows*2);s.used=++clock;return true;}return false;}
 void store(const SkyKey& k,const uint16_t* src){Slot* s=&slots[0];for(auto& a:slots){if(!a.valid){s=&a;break;}if(a.used<s->used)s=&a;}
  for(auto& a:slots)if(a.valid&&(a.key.track!=k.track||a.key.quality!=k.quality||a.key.w!=k.w||a.key.rows!=k.rows||a.key.swap!=k.swap)){free(a.p);a.p=nullptr;a.cap=0;a.valid=false;s=&a;}
  size_t bytes=size_t(k.w)*k.rows*2;if(s->cap<bytes){free(s->p);s->p=nullptr;s->cap=0;s->valid=false;
#ifdef ARDUINO_ARCH_ESP32
   if(heap_caps_get_free_size(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)>=bytes+2u*1024u*1024u)
     s->p=(uint16_t*)heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
   s->p=(uint16_t*)malloc(bytes);
#endif
   if(!s->p)return;
   s->cap=bytes;
  }
  memcpy(s->p,src,bytes);s->key=k;s->used=++clock;s->valid=true;
 }
};
}
