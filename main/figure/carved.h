// 船首像：装在船头的立体木雕。号是原版的 0–11，13 是没装。海面和城里换装的仪式都读这一份，C、C++ 都能包含。
// 网格 model/figure/NN.pack 由 界面/船首像/ 的脚本做，最后一步 装箱.py；装在哪、多大见 mount34.h（装配.py 按船模算）。
// 摆进船身坐标以后和船壳是同一种顶点，跟着船壳走同一套着色：影子、倒影、入水、战损都不用另管。
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../pack/pack.h"
enum { CARVED_KINDS=12, CARVED_NONE=13 };
typedef struct { float x,y,lean,size; } CarvedMount;             // 底座落在船身的哪一点、前倾几度、多高
#include "mount34.h"
#include "clearBow.h"
typedef struct { float x,y,z; uint32_t shade; float u,v; } CarvedSkin;      // 船壳的顶点；u 是法线，v 是 -9000 减去露出多少（255 全露）
typedef struct { CarvedSkin *v; uint32_t *i; uint32_t nv,ni; } CarvedWood;
static inline void carved_free(CarvedWood *w){free(w->v);pack_drop(w->i);memset(w,0,sizeof *w);}
// far：0 近看 1 远看。读不出来返回 0。用完 carved_free
static inline int carved_read(CarvedWood *w,const char *at,int far_,CarvedMount m){      // at：哪个箱子。霸者之证（proof.inc）也是这种箱子
    memset(w,0,sizeof *w);Pack k;if(!pack_open(&k,at))return 0;
    size_t a=0,b=0;uint32_t *g=(uint32_t*)pack_take(&k,far_?3:1,&a);w->i=(uint32_t*)pack_take(&k,far_?4:2,&b);pack_close(&k);w->nv=(uint32_t)(a/16);w->ni=(uint32_t)(b/4);w->v=(CarvedSkin*)malloc((size_t)w->nv*sizeof *w->v+1);const int ok=g&&w->i&&w->v;
    const float c=cosf(m.lean*.0174533f),s=sinf(m.lean*.0174533f);
    for(uint32_t j=0;ok&&j<w->nv;j++){
        const uint32_t *q=g+4*j;const float x=(int16_t)(q[0]&0xffff)/8192.f,y=(int16_t)(q[0]>>16)/8192.f,z=(int16_t)(q[1]&0xffff)/8192.f;float a=(q[2]&0xffff)/2047.5f-1,b=(q[2]>>16)/2047.5f-1,d=1-fabsf(a)-fabsf(b),t=a;if(d<0){a=(1-fabsf(b))*(a<0?-1:1);b=(1-fabsf(t))*(b<0?-1:1);}      // 八面体法线展开，跟着前倾转，再折回去
        t=a;a=a*c+b*s;b=b*c-t*s;const float l=1/(fabsf(a)+fabsf(b)+fabsf(d));a*=l;b*=l;if(d<0){t=a;a=(1-fabsf(b))*(a<0?-1:1);b=(1-fabsf(t))*(b<0?-1:1);}
        w->v[j]=(CarvedSkin){m.x+m.size*(x*c+y*s),m.y+m.size*(y*c-x*s),m.size*z,0x0d000000u|(q[3]&255)<<16|(q[3]&0xff00)|(q[3]>>16&255),roundf((a*.5f+.5f)*4095)*4096+roundf((b*.5f+.5f)*4095),-9000.f-(float)(q[1]>>16)};
    }
    pack_drop(g);if(!ok)carved_free(w);return ok;
}
static inline int carved_stand(CarvedWood *w,const char *root,int kind,int far_,CarvedMount m){char at[1024];snprintf(at,sizeof at,"%s/model/figure/%02d.pack",root,kind);return carved_read(w,at,far_,m);}
