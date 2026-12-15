#pragma once
#include <cstdlib>
#include <cstddef>
#include <cstdint>
#define MALLOC_CAP_INTERNAL 1
#define MALLOC_CAP_DMA 2
#define MALLOC_CAP_8BIT 4
#define MALLOC_CAP_SPIRAM 8
extern bool failDmaAlloc;
inline size_t heap_caps_get_free_size(uint32_t){return 0;}
inline size_t heap_caps_get_largest_free_block(uint32_t){return 0;}
#ifdef _WIN32
#include <malloc.h>
inline void* heap_caps_aligned_alloc(size_t align,size_t size,uint32_t){
  return failDmaAlloc?nullptr:_aligned_malloc(size,align);
}
inline void heap_caps_free(void* p){_aligned_free(p);}
#else
inline void* heap_caps_aligned_alloc(size_t align,size_t size,uint32_t){void* p=nullptr;if(failDmaAlloc||posix_memalign(&p,align,size))return nullptr;return p;}
inline void heap_caps_free(void* p){free(p);}
#endif
