// 指令对拍的两头。原生那头：寄存器装进真 ARM 核、执行那一条、再存出来。-DXL 是译文那头。随机数两边一样。
#include "port.h"
#include "cases.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
static u64 seed;static u64 dice(void){u64 z=(seed+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return z^z>>31;}
static u64 val(void){                                      // 一半是随机位，一半是容易出事的数
    static const u64 E[]={0,1,2,~0ull,1ull<<63,(1ull<<63)-1,0x80000000,0x7fffffff,0xffffffff,0xffffffff80000000ull};u64 r=dice();
    switch(r&7){case 0:return E[(r>>8)%10];case 1:return dice()&0xffff;case 2:return (u64)(i64)(i32)dice();default:return dice();}
}
static u64 fval(void){
    static const u64 D[]={0,1ull<<63,0x3ff0000000000000ull,0xbff0000000000000ull,0x7ff0000000000000ull,0xfff0000000000000ull,0x7ff8000000000000ull,0xfff8000000001234ull,0x7ff0000000000001ull,0xfff4000000000001ull,1,0x000fffffffffffffull,0x7fefffffffffffffull,0x41dfffffffc00000ull,0xc1e0000000000000ull,0x43e0000000000000ull,0x3fe0000000000000ull,0x4004000000000000ull};
    static const u32 F[]={0,0x80000000,0x3f800000,0xbf800000,0x7f800000,0xff800000,0x7fc00000,0xffc01234,0x7f800001,0xffa00001,1,0x7fffff,0x7f7fffff,0x4effffff,0xcf000000,0x5f000000,0x3f000000,0x40200000};
    u64 r=dice();double d;float f[2];
    switch(r&7){case 0:return D[(r>>8)%18];case 1:return F[(r>>8)%18]|(u64)F[(r>>16)%18]<<32;case 2:case 3:d=(double)(i64)dice()/(double)(1ull<<(r>>8&63));memcpy(&r,&d,8);return r;
    case 4:case 5:f[0]=(float)(i32)dice()/(float)(1u<<(r>>8&31));f[1]=(float)(i32)dice()/(float)(1u<<(r>>16&31));memcpy(&r,f,8);return r;default:return dice();}
}
#ifdef XL
#include "all.h"
u64 port_base[16];u64 port_tsd(void){return 0;}u64 port_ticks(void){return 0;}void port_pause(void){}void port_fpcr(C *c,u32 v){}
#else
// 寄存器全占着。执行完先把 x0、x1 存到被测的 sp 下面 512 字节处（x18 借不得：系统随时会清它）
extern void native(C *c,void *code);extern void *const N_[];C *cur;
__asm__(".globl _native\n.p2align 2\n_native:\n stp x29,x30,[sp,#-176]!\n stp x19,x20,[sp,#16]\n stp x21,x22,[sp,#32]\n stp x23,x24,[sp,#48]\n stp x25,x26,[sp,#64]\n stp x27,x28,[sp,#80]\n stp d8,d9,[sp,#96]\n stp d10,d11,[sp,#112]\n stp d12,d13,[sp,#128]\n stp d14,d15,[sp,#144]\n adrp x3,_cur@PAGE\n str x0,[x3,_cur@PAGEOFF]\n mov x3,sp\n str x3,[x0,#824]\n str x1,[x0,#816]\n"
" ldp q0,q1,[x0,#256]\n ldp q2,q3,[x0,#288]\n ldp q4,q5,[x0,#320]\n ldp q6,q7,[x0,#352]\n ldp q8,q9,[x0,#384]\n ldp q10,q11,[x0,#416]\n ldp q12,q13,[x0,#448]\n ldp q14,q15,[x0,#480]\n ldp q16,q17,[x0,#512]\n ldp q18,q19,[x0,#544]\n ldp q20,q21,[x0,#576]\n ldp q22,q23,[x0,#608]\n ldp q24,q25,[x0,#640]\n ldp q26,q27,[x0,#672]\n ldp q28,q29,[x0,#704]\n ldp q30,q31,[x0,#736]\n ldr w3,[x0,#776]\n msr nzcv,x3\n ldr x3,[x0,#248]\n mov sp,x3\n ldp x2,x3,[x0,#16]\n ldp x4,x5,[x0,#32]\n ldp x6,x7,[x0,#48]\n ldp x8,x9,[x0,#64]\n ldp x10,x11,[x0,#80]\n ldp x12,x13,[x0,#96]\n ldp x14,x15,[x0,#112]\n ldp x16,x17,[x0,#128]\n ldp x20,x21,[x0,#160]\n ldp x22,x23,[x0,#176]\n ldp x24,x25,[x0,#192]\n ldp x26,x27,[x0,#208]\n ldp x28,x29,[x0,#224]\n ldr x19,[x0,#152]\n ldr x30,[x0,#240]\n ldr x1,[x0,#816]\n br x1\n"
"_native_done:\n stp x0,x1,[sp,#-512]\n adrp x0,_cur@PAGE\n ldr x0,[x0,_cur@PAGEOFF]\n stp q0,q1,[x0,#256]\n stp q2,q3,[x0,#288]\n stp q4,q5,[x0,#320]\n stp q6,q7,[x0,#352]\n stp q8,q9,[x0,#384]\n stp q10,q11,[x0,#416]\n stp q12,q13,[x0,#448]\n stp q14,q15,[x0,#480]\n stp q16,q17,[x0,#512]\n stp q18,q19,[x0,#544]\n stp q20,q21,[x0,#576]\n stp q22,q23,[x0,#608]\n stp q24,q25,[x0,#640]\n stp q26,q27,[x0,#672]\n stp q28,q29,[x0,#704]\n stp q30,q31,[x0,#736]\n stp x2,x3,[x0,#16]\n stp x4,x5,[x0,#32]\n stp x6,x7,[x0,#48]\n stp x8,x9,[x0,#64]\n stp x10,x11,[x0,#80]\n stp x12,x13,[x0,#96]\n stp x14,x15,[x0,#112]\n stp x16,x17,[x0,#128]\n stp x20,x21,[x0,#160]\n stp x22,x23,[x0,#176]\n stp x24,x25,[x0,#192]\n stp x26,x27,[x0,#208]\n stp x28,x29,[x0,#224]\n str x19,[x0,#152]\n str x30,[x0,#240]\n ldp x2,x3,[sp,#-512]\n stp x2,x3,[x0]\n mov x3,sp\n str x3,[x0,#248]\n mrs x3,nzcv\n str w3,[x0,#776]\n ldr x3,[x0,#824]\n mov sp,x3\n ldp x19,x20,[sp,#16]\n ldp x21,x22,[sp,#32]\n ldp x23,x24,[sp,#48]\n ldp x25,x26,[sp,#64]\n ldp x27,x28,[sp,#80]\n ldp d8,d9,[sp,#96]\n ldp d10,d11,[sp,#112]\n ldp d12,d13,[sp,#128]\n ldp d14,d15,[sp,#144]\n ldp x29,x30,[sp],#176\n ret\n");
#include "native.inc"
#endif
static u8 *arena;enum{AR=0x40000};
int main(int n,char **v){
    arena=mmap((void*)0x300000000000ull,AR,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON|MAP_FIXED,-1,0);if(arena==MAP_FAILED){perror("arena");return 1;}
    static C c;static u8 rec[8*32+16*32+8+256];
    int only=n>1?atoi(v[1]):-1;
    for(int k=only<0?0:only;k<(only<0?NK:only+1);k++)for(int r=0;r<RUNS;r++){
        seed=(u64)k<<32|(u32)r;memset(&c,0,sizeof c);u8 *mid=arena+AR/2;for(int i=0;i<256/8;i++)((u64*)(mid-128))[i]=r&1?fval():val();
        for(int i=0;i<31;i++)c.x[i]=val();c.sp=(u64)arena+AR/2+0x4000;for(int i=0;i<32;i++)for(int j=0;j<2;j++)c.v[i].d[j]=(r&3)==3?dice():fval();c.nzcv=(u32)(dice()&15)<<28;
        if(K[k].base>=0){                                  // 地址落在中间：先不管偏移，执行前让译文和原生用同一个
            u64 b=(u64)mid;u32 w=K[k].w;int ix=K[k].idx;
            if(ix>=0&&ix!=K[k].base)c.x[ix]=dice()&15;
            // 立即数偏移从编码里抠：把基址往回挪，让真正访问的地方落在中间
            i64 off=0;u32 t=w>>24&0x3f;
            if((w&0x3b000000)==0x39000000){int s=(w>>30)|((w>>26&1)&&(w>>23&1)?4:0);off=(i64)(w>>10&0xfff)<<s;}
            else if((w&0x3b200000)==0x38000000){off=(i64)((i32)(w<<11)>>23);if((w>>10&3)==1)off=0;}
            else if((w&0x3a000000)==0x28000000){int s=(w>>26&1)?2+(w>>30):(w>>31)+2;off=(i64)((i32)(w<<10)>>25)<<s;if((w>>23&3)==1)off=0;}
            (void)t;b-=off;if(K[k].base==31)c.sp=b&~15ull;else c.x[K[k].base]=b;
        }
        if(K[k].spsrc>=0)c.x[K[k].spsrc]=c.sp;if(K[k].spidx>=0)c.x[K[k].spidx]=(dice()&15)<<4;
        u64 k18=c.x[18];
#ifdef XL
        run(k,&c);
#else
        native(&c,N_[k]);
#endif
        c.x[18]=k18;c.nzcv&=0xf0000000u;memcpy(rec,c.x,248);memcpy(rec+248,&c.sp,8);memcpy(rec+256,c.v,512);u64 f=c.nzcv;memcpy(rec+768,&f,8);memcpy(rec+776,mid-128,256);if(only>=0)fwrite(rec,1,sizeof rec,stdout);else{u64 h=0;for(int i=0;i<(int)sizeof rec/8;i++)h=(h^((u64*)rec)[i])*0x9e3779b97f4a7c15ull,h^=h>>29;fwrite(&h,1,8,stdout);}
    }
    return 0;
}
