// Scalar Xtensa LX7 primitives. Included inside K3D namespace.
template<bool Native> inline int32_t divide32(int32_t n,int32_t d){
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
 if(Native){int32_t q;asm("quos %0, %1, %2" : "=a"(q) : "a"(n), "a"(d));return q;}
#endif
 return n/d;
}
template<bool Native> inline int32_t floorDivide(int32_t n,int32_t d){int32_t q=divide32<Native>(n,d);return q-(n<0&&q*d!=n);}
template<bool Native> inline uint16_t pack565(int r,int g,int b){
 r=min(31,max(0,r));g=min(63,max(0,g));b=min(31,max(0,b));
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
 if(Native){unsigned out,tmp;asm("slli %0, %2, 11\n\tslli %1, %3, 5\n\tor %0, %0, %1\n\tor %0, %0, %4" : "=&a"(out), "=&a"(tmp) : "a"(r),"a"(g),"a"(b));return uint16_t(out);}
#endif
 return uint16_t((r<<11)|(g<<5)|b);
}
