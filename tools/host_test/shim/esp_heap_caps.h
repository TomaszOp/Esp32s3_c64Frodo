#pragma once
#include <stdlib.h>
#define MALLOC_CAP_INTERNAL 1
#define MALLOC_CAP_8BIT 2
#define MALLOC_CAP_SPIRAM 4
static inline void * heap_caps_malloc(size_t s, int) { return malloc(s); }
static inline void heap_caps_free(void * p) { free(p); }
#define MALLOC_CAP_DMA 8
static inline size_t heap_caps_get_free_size(int) { return 123456; }
