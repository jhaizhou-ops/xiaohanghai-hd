// 原子操作和内存次序：八条线程同时叫原程序自己的“加一、加 n、交换、比较后换”，看丢不丢数；拿它们搭一把锁，看锁不锁得住；一写一读传话，看读到了新标记却读到旧内容没有
#include "bare.h"
#if defined(__arm64__)
void hooktramp(void){}
#endif
enum{T=8,N=200000};static _Alignas(64) struct{u8 pad[0x1c];u32 a;u8 p2[8];u32 b;u8 rest[4000];}obj;static _Alignas(64) u32 c1,c2,lock_,flag;static _Alignas(64) volatile u64 inside;static volatile u64 word;static _Atomic int bad;static u64 swapped;
#define G(b,o,R,...) ((R(*)(__VA_ARGS__))(b+(o)))
#define CAS G(BASE1,0x3d8e70,u32,u32*,u32,u32)
#define SWAP G(BASE1,0x3d8ea0,u32,u32*,u32)
static void *hammer(void *p){
    for(int i=0;i<N;i++){G(BASE0,0x1fbb60,u32,void*)(&obj);G(BASE0,0x1fbc00,u32,void*)(&obj);if(i&1)G(BASE0,0x1fbc20,u32,void*)(&obj);G(BASE1,0x2e41e0,int,u32*)(&c1);G(BASE1,0x3d8ec0,u32,u32*,u32)(&c2,3);
        if(i%10==0){while(CAS(&lock_,0,1)!=0);inside=inside+1;SWAP(&lock_,0);}}
    return 0;
}
static void *teller(void *p){for(u32 i=1;i<=N;i++){word=i;SWAP(&flag,i);}return 0;}
static void *hear(void *p){for(;;){const u32 f=CAS(&flag,0xffffffff,0);const u64 w=word;if(w<f)bad++;if(f==N)return 0;}}
int main(int n,char **v){
    bare_stubs=1;load(v[1]);pthread_t t[T];for(int i=0;i<T;i++)pthread_create(t+i,0,hammer,0);for(int i=0;i<T;i++)pthread_join(t[i],0);
    pthread_t a,b,c;pthread_create(&b,0,hear,0);pthread_create(&c,0,hear,0);pthread_create(&a,0,teller,0);pthread_join(a,0);pthread_join(b,0);pthread_join(c,0);
    const u64 W=(u64)T*N;struct{const char *s;u64 want,got;}R[]={{"加一（主程序 1fbb60）",W,obj.a},{"加一再隔次减一（1fbc00、1fbc20）",W/2,obj.b},{"加一（系统库 2e41e0）",W,c1},{"加三（3d8ec0）",W*3,c2},{"锁里的普通加一（3d8e70 上锁、3d8ea0 放锁）",W/10,inside},{"一写两读传话，读到旧内容的次数",0,(u64)bad}};int no=0;
    for(int i=0;i<6;i++){printf("  %s：期望 %llu → %llu\n",R[i].s,(unsigned long long)R[i].want,(unsigned long long)R[i].got);no+=R[i].want!=R[i].got;}printf("原子操作：期望 0 项不对 → 真结果 %d 项\n",no);return no;
}
