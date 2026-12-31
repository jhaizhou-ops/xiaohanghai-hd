// 苹果的派发队列、代码块、SHA-256，只靠 pthread 写，哪个系统都能编。接口声明在 port/win/inc/apple.h。
// 现在安卓用；Windows 那份还在 port/win/apple.c 里，移植线点头后并到这里
#include "apple.h"
#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define lock_(l) pthread_mutex_lock(l)
#define open_(l) pthread_mutex_unlock(l)
static uint64_t ticks(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000ull+(uint64_t)t.tv_nsec;}
static void bell(pthread_cond_t *c){pthread_condattr_t a;pthread_condattr_init(&a);pthread_condattr_setclock(&a,CLOCK_MONOTONIC);pthread_cond_init(c,&a);pthread_condattr_destroy(&a);}
static int until(pthread_cond_t *c,pthread_mutex_t *l,uint64_t t){if(t==~0ull)return pthread_cond_wait(c,l);struct timespec s={(time_t)(t/1000000000ull),(long)(t%1000000000ull)};return pthread_cond_timedwait(c,l,&s);}
// ---------- 代码块：带 Objective-C 运行库的用它那一套，不带的用这份 ----------
typedef struct{unsigned long res,size;void(*copy)(void*,const void*);void(*drop)(const void*);}Desc;typedef struct{void *isa;int flags,res;void(*invoke)(void*,...);Desc *d;}Block;typedef struct Ref{void *isa;struct Ref *to;int flags,size;void(*keep)(struct Ref*,struct Ref*);void(*drop)(struct Ref*);}Ref;
#ifdef PORT_OBJC
void *_Block_copy(const void*);void _Block_release(const void*);void *objc_autoreleasePoolPush(void);void objc_autoreleasePoolPop(void*);
#define POOL for(void *p_=objc_autoreleasePoolPush(),*o_=&p_;o_;objc_autoreleasePoolPop(p_),o_=0)      // 每件活自带一个释放池，不然线程常驻，放不掉
#else
#define POOL
void *_NSConcreteStackBlock[32],*_NSConcreteGlobalBlock[32],*_NSConcreteMallocBlock[32];enum{COUNT=0xfffe,HEAP=1<<24,HELPS=1<<25,GLOBAL=1<<28};
static int bump(int *f,int by){return __atomic_fetch_add(f,by,__ATOMIC_ACQ_REL);}
void *_Block_copy(const void *a){Block *b=(void*)a;if(!b||b->flags&GLOBAL)return b;if(b->flags&HEAP){bump(&b->flags,2);return b;}Block *n=malloc(b->d->size);memcpy(n,b,b->d->size);n->flags=(b->flags&~COUNT)|HEAP|2;n->isa=_NSConcreteMallocBlock;if(n->flags&HELPS)n->d->copy(n,b);return n;}
void _Block_release(const void *a){Block *b=(void*)a;if(!b||!(b->flags&HEAP))return;if((bump(&b->flags,-2)&COUNT)==2){if(b->flags&HELPS)b->d->drop(b);free(b);}}
void _Block_object_assign(void *to,const void *from,int how){
    if((how&15)==8){Ref *s=((Ref*)from)->to;if(!(s->flags&HEAP)){Ref *n=malloc(s->size);memcpy(n,s,s->size);n->flags=(s->flags&~COUNT)|HEAP|4;n->to=n;s->to=n;if(n->flags&HELPS)s->keep(n,s);s=n;}else bump(&s->flags,2);*(void**)to=s;}
    else if((how&15)==7)*(void**)to=_Block_copy(from);else *(const void**)to=from;}
void _Block_object_dispose(const void *a,int how){if((how&15)==8){Ref *r=((Ref*)a)->to;if(r->flags&HEAP&&(bump(&r->flags,-2)&COUNT)==2){if(r->flags&HELPS)r->drop(r);free(r);}}else if((how&15)==7)_Block_release(a);}
#endif
// ---------- 队列 ----------
typedef struct Job{struct Job *next;void *ctx;dispatch_function_t f;}Job;
struct Dq{pthread_mutex_t l;pthread_cond_t c;Job *head,**tail;int width,idle,threads,left;};
static struct Dq pool={.l=PTHREAD_MUTEX_INITIALIZER,.width=64},mainq={.l=PTHREAD_MUTEX_INITIALIZER,.width=1};static __thread struct Dq *mine;
__attribute__((constructor(102))) static void up(void){bell(&pool.c);bell(&mainq.c);}
static void(*mainBell)(void);                              // 有窗口时主队列归主线程办：来活只敲一下
static void run(Job *j){POOL{j->f(j->ctx);}free(j);}
// 闲五秒就收工，来活再起：队列造了没人收，线程不退就一场仗多一批（一条 8 兆栈，连它攒下的零碎），Windows 上打八分钟多占两个 G
static void *work(void *p){struct Dq *q=mine=p;for(;;){lock_(&q->l);while(!q->head){struct timespec to;clock_gettime(CLOCK_MONOTONIC,&to);to.tv_sec+=5;q->idle++;const int late=pthread_cond_timedwait(&q->c,&q->l,&to);q->idle--;if(late&&!q->head){q->threads--;open_(&q->l);return 0;}}Job *j=q->head;q->head=j->next;q->left--;if(!q->head)q->tail=&q->head;open_(&q->l);run(j);}return 0;}
static void post(struct Dq *q,Job *j){
    lock_(&q->l);if(!q->tail||!q->head)q->tail=&q->head;*q->tail=j;q->tail=&j->next;q->left++;void(*ring)(void)=q==&mainq?mainBell:0;const int more=!ring&&q->left>q->idle&&q->threads<q->width;if(more)q->threads++;if(!more&&!ring)pthread_cond_signal(&q->c);open_(&q->l);
    if(ring){ring();return;}if(!more)return;
    pthread_t t;pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,8<<20);pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED);const int e=pthread_create(&t,&a,work,q);pthread_attr_destroy(&a);if(e){fprintf(stderr,"[队列] 起不了干活的线程 %d\n",e);abort();}
}
void dispatch_main_wake(void(*f)(void)){lock_(&mainq.l);mainBell=f;open_(&mainq.l);mine=&mainq;}
bool dispatch_main_drain(void){struct Dq *q=&mainq;lock_(&q->l);Job *j=q->head;q->head=0;q->left=0;q->tail=&q->head;open_(&q->l);if(!j)return false;while(j){Job *n=j->next;run(j);j=n;}return true;}      // 只办这会儿排着的；办的当中新来的留到下一轮，免得占住不放
static Job *job(void *x,dispatch_function_t f){Job *j=calloc(1,sizeof *j);j->ctx=x;j->f=f;return j;}
dispatch_queue_t dispatch_get_global_queue(intptr_t k,uintptr_t f){return &pool;}dispatch_queue_t dispatch_get_main_queue(void){return &mainq;}dispatch_queue_attr_t dispatch_queue_attr_make_with_qos_class(dispatch_queue_attr_t a,int c,int r){return a;}
dispatch_queue_t dispatch_queue_create(const char *n,dispatch_queue_attr_t a){struct Dq *q=calloc(1,sizeof *q);pthread_mutex_init(&q->l,0);bell(&q->c);q->width=a?16:1;return q;}
void dispatch_async_f(dispatch_queue_t q,void *x,dispatch_function_t f){post(q?q:&pool,job(x,f));}
// ---------- 信号灯 ----------
struct Ds{pthread_mutex_t l;pthread_cond_t c;intptr_t n;int waits;};
static void lamp(struct Ds *s,intptr_t n){pthread_mutex_init(&s->l,0);bell(&s->c);s->n=n;s->waits=0;}static void dark(struct Ds *s){pthread_mutex_destroy(&s->l);pthread_cond_destroy(&s->c);}
dispatch_semaphore_t dispatch_semaphore_create(intptr_t n){struct Ds *s=calloc(1,sizeof *s);lamp(s,n);return s;}
intptr_t dispatch_semaphore_signal(dispatch_semaphore_t s){lock_(&s->l);s->n++;const intptr_t w=s->waits>0;pthread_cond_signal(&s->c);open_(&s->l);return w;}
intptr_t dispatch_semaphore_wait(dispatch_semaphore_t s,dispatch_time_t t){if(!t)t=ticks();lock_(&s->l);s->waits++;while(s->n<=0)if(until(&s->c,&s->l,t)==ETIMEDOUT)break;s->waits--;const intptr_t ok=s->n>0;if(ok)s->n--;open_(&s->l);return !ok;}
typedef struct{void *x;dispatch_function_t f;struct Ds e;}Sync;static void syncRun(void *p){Sync *s=p;s->f(s->x);dispatch_semaphore_signal(&s->e);}
void dispatch_sync_f(dispatch_queue_t q,void *x,dispatch_function_t f){if(q==&pool||q==mine||q->width>1){f(x);return;}Sync s={x,f};lamp(&s.e,0);dispatch_async_f(q,&s,syncRun);dispatch_semaphore_wait(&s.e,DISPATCH_TIME_FOREVER);dark(&s.e);}
// ---------- 定时 ----------
dispatch_time_t dispatch_time(dispatch_time_t t,int64_t d){if(t==DISPATCH_TIME_FOREVER)return t;return (t?t:ticks())+(uint64_t)d;}
struct Dt{uint64_t at,every;dispatch_queue_t q;dispatch_function_t f;void *x;int on,dead,timer;};                  // 定时的都归一条线程管
typedef struct Late{struct Late *next;uint64_t at;dispatch_queue_t q;void *x;dispatch_function_t f;struct Dt *s;}Late;static Late *late;static pthread_mutex_t lateL=PTHREAD_MUTEX_INITIALIZER;static pthread_cond_t lateC;
static void fire(void *p){struct Dt *s=p;if(!s->dead&&s->on&&s->f)s->f(s->x);}
static void *clockwork(void *p){lock_(&lateL);for(;;){
    const uint64_t n=ticks();uint64_t soon=~0ull;for(Late **k=&late;*k;){Late *l=*k;if(l->at<=n){if(!l->s||!l->s->dead)dispatch_async_f(l->q,l->s?(void*)l->s:l->x,l->s?fire:l->f);if(l->s&&l->s->every&&!l->s->dead){l->at+=l->s->every;if(l->at<n)l->at=n+l->s->every;if(l->at<soon)soon=l->at;k=&l->next;}else{*k=l->next;free(l);}}else{if(l->at<soon)soon=l->at;k=&l->next;}}
    until(&lateC,&lateL,soon);}return 0;}
static void lateUp(void){bell(&lateC);pthread_t t;pthread_create(&t,0,clockwork,0);pthread_detach(t);}
static void later(uint64_t at,dispatch_queue_t q,void *x,dispatch_function_t f,struct Dt *s){static pthread_once_t once=PTHREAD_ONCE_INIT;pthread_once(&once,lateUp);Late *l=calloc(1,sizeof *l);*l=(Late){0,at,q,x,f,s};lock_(&lateL);l->next=late;late=l;pthread_cond_signal(&lateC);open_(&lateL);}
void dispatch_after_f(dispatch_time_t t,dispatch_queue_t q,void *x,dispatch_function_t f){later(t?t:ticks(),q,x,f,0);}
void dispatch_once_f(dispatch_once_t *o,void *x,dispatch_function_t f){
    static pthread_mutex_t l=PTHREAD_MUTEX_INITIALIZER;static pthread_cond_t c=PTHREAD_COND_INITIALIZER;if(__atomic_load_n(o,__ATOMIC_ACQUIRE)==2)return;
    lock_(&l);if(!*o){*o=1;open_(&l);f(x);lock_(&l);__atomic_store_n(o,2,__ATOMIC_RELEASE);pthread_cond_broadcast(&c);}else while(*o!=2)pthread_cond_wait(&c,&l);open_(&l);}
dispatch_source_t dispatch_source_create(dispatch_source_type_t k,uintptr_t h,uintptr_t m,dispatch_queue_t q){struct Dt *s=calloc(1,sizeof *s);s->q=q?q:&pool;s->timer=k==DISPATCH_SOURCE_TYPE_TIMER;return s;}
void dispatch_source_set_timer(dispatch_source_t s,dispatch_time_t t,uint64_t every,uint64_t slack){s->at=t?t:ticks();s->every=every==~0ull?0:every;if(s->on&&s->timer)later(s->at,s->q,0,0,s);}
void dispatch_source_set_event_handler_f(dispatch_source_t s,dispatch_function_t f){s->f=f;}uintptr_t dispatch_source_get_data(dispatch_source_t s){return 1;}void dispatch_source_cancel(dispatch_source_t s){s->dead=1;}void dispatch_set_context(void *s,void *x){((struct Dt*)s)->x=x;}
void dispatch_resume(void *p){struct Dt *s=p;if(!s->on){s->on=1;if(s->timer&&s->at)later(s->at,s->q,0,0,s);}}void dispatch_release(void *p){}void dispatch_retain(void *p){}      // 只有几个，开着就不收
#if __BLOCKS__
static void callB(void *b){((Block*)b)->invoke(b);}static void callFree(void *b){((Block*)b)->invoke(b);_Block_release(b);}
static __thread int(^sortBy)(const void*,const void*);static int sortGo(const void *a,const void *b){return sortBy(a,b);}void qsort_b(void *p,size_t n,size_t z,int(^f)(const void*,const void*)){int(^was)(const void*,const void*)=sortBy;sortBy=f;qsort(p,n,z,sortGo);sortBy=was;}
struct Dg{pthread_mutex_t l;pthread_cond_t c;int n;};typedef struct{dispatch_group_t g;void *b;}GJob;
dispatch_group_t dispatch_group_create(void){struct Dg *g=calloc(1,sizeof *g);pthread_mutex_init(&g->l,0);bell(&g->c);return g;}void dispatch_group_enter(dispatch_group_t g){lock_(&g->l);g->n++;open_(&g->l);}void dispatch_group_leave(dispatch_group_t g){lock_(&g->l);if(!--g->n)pthread_cond_broadcast(&g->c);open_(&g->l);}
static void groupRun(void *p){GJob j=*(GJob*)p;free(p);callFree(j.b);dispatch_group_leave(j.g);}void dispatch_group_async(dispatch_group_t g,dispatch_queue_t q,dispatch_block_t b){dispatch_group_enter(g);GJob *j=malloc(sizeof *j);j->g=g;j->b=_Block_copy((void*)b);dispatch_async_f(q,j,groupRun);}
intptr_t dispatch_group_wait(dispatch_group_t g,dispatch_time_t t){if(!t)t=ticks();lock_(&g->l);while(g->n)if(until(&g->c,&g->l,t)==ETIMEDOUT)break;const intptr_t r=g->n!=0;open_(&g->l);return r;}
void dispatch_async(dispatch_queue_t q,dispatch_block_t b){dispatch_async_f(q,_Block_copy((void*)b),callFree);}void dispatch_sync(dispatch_queue_t q,dispatch_block_t b){dispatch_sync_f(q,(void*)b,callB);}void dispatch_after(dispatch_time_t t,dispatch_queue_t q,dispatch_block_t b){dispatch_after_f(t,q,_Block_copy((void*)b),callFree);}void dispatch_once(dispatch_once_t *o,dispatch_block_t b){dispatch_once_f(o,(void*)b,callB);}void dispatch_source_set_event_handler(dispatch_source_t s,dispatch_block_t b){s->x=_Block_copy((void*)b);s->f=callB;}
typedef struct{_Atomic size_t next,done;_Atomic int refs;size_t n;void(^b)(size_t);struct Ds e;}Apply;static void applyDrop(Apply *a){if(atomic_fetch_sub(&a->refs,1)==1){dark(&a->e);free(a);}}
static void applyRun(void *p){Apply *a=p;for(size_t i;(i=atomic_fetch_add(&a->next,1))<a->n;){a->b(i);if(atomic_fetch_add(&a->done,1)+1==a->n)dispatch_semaphore_signal(&a->e);}applyDrop(a);}
void dispatch_apply(size_t n,dispatch_queue_t q,void(^b)(size_t)){if(!n)return;if(n==1){b(0);return;}const int k=n<8?(int)n:8;Apply *a=calloc(1,sizeof *a);a->n=n;a->b=b;atomic_store(&a->refs,k+1);lamp(&a->e,0);for(int i=1;i<k;i++)dispatch_async_f(&pool,a,applyRun);applyRun(a);dispatch_semaphore_wait(&a->e,DISPATCH_TIME_FOREVER);applyDrop(a);}      // 自己也动手，没轮上的帮手来晚了直接走
#endif
// ---------- SHA-256 ----------
typedef struct{uint32_t h[8];uint64_t n;uint8_t b[64];}Sha;static uint32_t K_[64],H_[8];static pthread_once_t shaOnce=PTHREAD_ONCE_INIT;
static uint32_t frac(int p,int cube){                      // 常数就是头 64 个质数的立方根、头 8 个的平方根的小数部分：整数现算，不抄表
    const int bits=32;__uint128_t lo=0,hi=(__uint128_t)20<<bits;while(hi-lo>1){const __uint128_t m=(lo+hi)/2;__uint128_t v=m*m;const int over=cube?(v>>bits)*m>((__uint128_t)p<<(2*bits))||((v>>bits)*m+(((v&0xffffffffu)*m)>>bits))>((__uint128_t)p<<(2*bits)):v>((__uint128_t)p<<(2*bits));if(over)hi=m;else lo=m;}return (uint32_t)lo;}
static void shaUp(void){int n=0;for(int p=2;n<64;p++){int k=2;while(k*k<=p&&p%k)k++;if(k*k<=p)continue;K_[n]=frac(p,1);if(n<8)H_[n]=frac(p,0);n++;}}
#define R(x,n) ((x)>>(n)|(x)<<(32-(n)))
#ifdef __aarch64__
#include <arm_neon.h>
#include <sys/auxv.h>
#ifndef HWCAP_SHA2
#define HWCAP_SHA2 (1<<6)
#endif
// 芯片自带的散列指令，快十倍上下：导入资源包要核近三 GB
__attribute__((target("sha2"))) static void shaHw(Sha *s,const uint8_t *p){uint32x4_t a=vld1q_u32(s->h),e=vld1q_u32(s->h+4),a0=a,e0=e,m[4];for(int i=0;i<4;i++)m[i]=vreinterpretq_u32_u8(vrev32q_u8(vld1q_u8(p+16*i)));
    for(int i=0;i<16;i++){const uint32x4_t k=vaddq_u32(m[i&3],vld1q_u32(K_+4*i)),t=a;a=vsha256hq_u32(a,e,k);e=vsha256h2q_u32(e,t,k);if(i<12)m[i&3]=vsha256su1q_u32(vsha256su0q_u32(m[i&3],m[(i+1)&3]),m[(i+2)&3],m[(i+3)&3]);}
    vst1q_u32(s->h,vaddq_u32(a,a0));vst1q_u32(s->h+4,vaddq_u32(e,e0));}
#endif
static void shaB(Sha *s,const uint8_t *p){
#ifdef __aarch64__
    static int hw=-1;if(hw<0)hw=(getauxval(AT_HWCAP)&HWCAP_SHA2)!=0;if(hw){shaHw(s,p);return;}
#endif
    uint32_t w[64],v[8];for(int i=0;i<16;i++)w[i]=(uint32_t)p[4*i]<<24|p[4*i+1]<<16|p[4*i+2]<<8|p[4*i+3];for(int i=16;i<64;i++)w[i]=w[i-16]+w[i-7]+(R(w[i-15],7)^R(w[i-15],18)^w[i-15]>>3)+(R(w[i-2],17)^R(w[i-2],19)^w[i-2]>>10);memcpy(v,s->h,32);
    for(int i=0;i<64;i++){const uint32_t a=v[7]+(R(v[4],6)^R(v[4],11)^R(v[4],25))+((v[4]&v[5])^(~v[4]&v[6]))+K_[i]+w[i],b=(R(v[0],2)^R(v[0],13)^R(v[0],22))+((v[0]&v[1])^(v[0]&v[2])^(v[1]&v[2]));memmove(v+1,v,28);v[4]+=a;v[0]=a+b;}for(int i=0;i<8;i++)s->h[i]+=v[i];}
int CC_SHA256_Init(CC_SHA256_CTX *c){pthread_once(&shaOnce,shaUp);Sha *s=calloc(1,sizeof *s);memcpy(s->h,H_,32);c->h=s;return 1;}
int CC_SHA256_Update(CC_SHA256_CTX *c,const void *p,CC_LONG n){Sha *s=c->h;const uint8_t *q=p;while(n){const unsigned at=s->n&63,k=64-at<n?64-at:n;memcpy(s->b+at,q,k);s->n+=k;q+=k;n-=k;if(!(s->n&63))shaB(s,s->b);}return 1;}
int CC_SHA256_Final(unsigned char *o,CC_SHA256_CTX *c){Sha *s=c->h;const uint64_t bits=s->n*8;uint8_t one=0x80,z=0;CC_SHA256_Update(c,&one,1);while((s->n&63)!=56)CC_SHA256_Update(c,&z,1);uint8_t t[8];for(int i=0;i<8;i++)t[i]=(uint8_t)(bits>>(56-8*i));CC_SHA256_Update(c,t,8);for(int i=0;i<32;i++)o[i]=(uint8_t)(s->h[i/4]>>(24-8*(i%4)));free(s);c->h=0;return 1;}
unsigned char *CC_SHA256(const void *p,CC_LONG n,unsigned char *o){CC_SHA256_CTX c;CC_SHA256_Init(&c);CC_SHA256_Update(&c,p,n);CC_SHA256_Final(o,&c);return o;}
