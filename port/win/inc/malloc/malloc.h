// 苹果的分区堆：只有虚幻引擎的游戏用，这里直接落到普通堆
#pragma once
#include <stdlib.h>
#include <malloc.h>
typedef struct{int x;}malloc_zone_t;size_t w_malloc_size(const void*);
#define malloc_size w_malloc_size
static inline size_t malloc_good_size(size_t n){return n;}static inline malloc_zone_t *malloc_create_zone(size_t a,unsigned f){static malloc_zone_t z;return &z;}static inline malloc_zone_t *malloc_default_zone(void){return malloc_create_zone(0,0);}static inline void malloc_set_zone_name(malloc_zone_t *z,const char *n){}
static inline void *malloc_zone_malloc(malloc_zone_t *z,size_t n){return malloc(n);}static inline void *malloc_zone_calloc(malloc_zone_t *z,size_t k,size_t n){return calloc(k,n);}static inline void malloc_zone_free(malloc_zone_t *z,void *p){free(p);}static inline void *malloc_zone_realloc(malloc_zone_t *z,void *p,size_t n){return realloc(p,n);}static inline void *malloc_zone_memalign(malloc_zone_t *z,size_t a,size_t n){void *p;return posix_memalign(&p,a<16?16:a,n)?0:p;}
static inline size_t malloc_zone_pressure_relief(void *z,size_t n){return 0;}
