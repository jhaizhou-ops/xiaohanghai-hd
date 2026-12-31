// 里斯本三张固定镜头的排班表（pack/quays.py 出的 towns/host/<景>.pack，格式写在那个脚本开头）。画法在 lisbon.metal。
#pragma once
#include <Metal/Metal.h>
#include "../../pack/pack.h"
typedef struct { uint32_t frames,trips,steps; float haze,colour; } LisbonHead;
typedef struct { uint32_t first,count,from,length,hold,shift; } LisbonTrip;
typedef struct { float x,y,h,phase; uint32_t style; } LisbonStep;
enum { LISBON_W=1920,LISBON_H=1080,LISBON_CROWD=40 };                                  // 同时在场最多几个，排班表里最多 15
typedef struct { LisbonHead head; LisbonTrip *trip; id<MTLBuffer> steps; id<MTLTexture> cover,plate; } LisbonScene;   // plate 只有街道有
static id<MTLTexture> lisbon_sheet(id<MTLDevice> dev,const Pack *k,uint32_t tag,MTLPixelFormat f,unsigned b){
    size_t n;void *p=pack_take(k,tag,&n);if(!p)return nil;id<MTLTexture> t=nil;
    if(n==LISBON_W*LISBON_H*(size_t)b){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:LISBON_W height:LISBON_H mipmapped:NO];d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageShaderRead;t=[dev newTextureWithDescriptor:d];[t replaceRegion:MTLRegionMake2D(0,0,LISBON_W,LISBON_H) mipmapLevel:0 withBytes:p bytesPerRow:LISBON_W*b];}
    pack_drop(p);return t;
}
static void lisbon_close(LisbonScene *s){pack_drop(s->trip);s->trip=NULL;s->steps=nil;s->cover=s->plate=nil;}
static int lisbon_open(LisbonScene *s,id<MTLDevice> dev,const char *path){
    Pack k;if(!pack_open(&k,path))return 0;
    size_t a=0,b=0,c=0;LisbonHead *h=(LisbonHead*)pack_take(&k,1,&a);LisbonStep *q=(LisbonStep*)pack_take(&k,3,&c);s->trip=(LisbonTrip*)pack_take(&k,2,&b);
    int ok=h&&q&&s->trip&&a==sizeof *h&&b==h->trips*sizeof(LisbonTrip)&&c==h->steps*sizeof(LisbonStep);
    if(ok){s->head=*h;s->steps=[dev newBufferWithBytes:q length:c options:MTLResourceStorageModeShared];s->cover=lisbon_sheet(dev,&k,4,MTLPixelFormatRG8Unorm,2);s->plate=lisbon_sheet(dev,&k,5,MTLPixelFormatRGBA8Unorm,4);
        for(uint32_t i=0;i<h->trips;i++){const LisbonTrip *t=s->trip+i;if(!t->count||!t->hold||t->first>h->steps||t->count>h->steps-t->first)ok=0;}}
    pack_drop(h);pack_drop(q);pack_close(&k);if(!ok||!s->steps||!s->cover){lisbon_close(s);return 0;}
    return 1;
}
// 第 n 帧谁在场：第几步，按脚下从远到近排好。返回人数
static unsigned lisbon_cast(const LisbonScene *s,uint32_t n,uint32_t who[LISBON_CROWD]){
    const LisbonStep *q=(const LisbonStep*)s->steps.contents;unsigned c=0;const uint32_t N=s->head.frames;
    for(uint32_t i=0;i<s->head.trips&&c<LISBON_CROWD;i++){
        const LisbonTrip *t=s->trip+i;const uint32_t at=(n+N-t->from)%N;if(at>=t->length)continue;
        const uint32_t k=t->first+(at/t->hold+t->shift)%t->count;unsigned j=c++;for(;j&&q[who[j-1]].y>q[k].y;j--)who[j]=who[j-1];who[j]=k;
    }
    return c;
}
