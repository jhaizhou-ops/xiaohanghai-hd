// 原程序的线程、锁、条件变量、事件：主机内核里管这些的二十来个系统调用。号码、参数、错误值照 switchbrew 的 SVC 页，架子出自 d2r-mobile 头一版（46578a2b5）。
// 原程序一条线程就是一条系统线程，真的同时跑，不绑核。先后只在“同一样东西先叫醒谁”上讲究：优先级的数小的先，同级先来的先。
//
// 锁只有一把 G，护着句柄表、线程的账、等待链、事件、系统事件的登记，也护着我们这边对锁字和条件键的改动（sdk 不进内核时也在改那几个字，所以还得用原子操作）。
//   拿着 G 不打日志、不叫 sdk、不去拿别的锁，所以绕不成圈；停机和“现场”除外。等的时候 G 总是放开的。
//   要叫醒谁先记在 due 里，放开 G 再真叫：拿着就叫，那条一醒便撞在 G 上又睡回去。真叫的时候它也许早已自己醒了、退了，所以线程的账用完不还给系统，留给下一条。
//   不归 G 管的：lazy 只有那条线程自己碰；svc、from 它自己写、现场来读，用原子。
#include "hle.h"
#include <mach/mach.h>
#include <sched.h>
#include <stdatomic.h>
#include <time.h>
enum{NO_THREAD=0xCE01,BAD_HANDLE=0xE401,TIMED_OUT=0xEA01,CANCELLED=0xEC01,TOO_MANY=0xEE01,BAD_STATE=0xFA01};
enum{WAITERS=0x40000000,MANY_MAX=64};static const uint32_t MYSELF=0xFFFF8000;      // 锁字里“有人在等”那一位；一次最多等几样；“自己这条线程”的句柄
typedef struct sig{int set,refs;struct thr *of;}sig;         // 能等的东西：事件，或者一条线程“退了没有”（of 指着它）。refs：几个句柄、几条在等的还用着
enum{AWAKE,LOCK,COND,MANY};
typedef struct thr{
    pthread_cond_t cv;                                       // 排头一个：账转给下一条时它留着，别的清零
    sig end;struct thr *all,*next;                           // 全部线程一条链；next 是等待链，账闲着时是空账链
    uint32_t handle;mach_port_t port;uint64_t id,entry,obj,top,mask;int prio,core,ours;
    int go;                                                  // 0 还没开，1 开了，-1 没开就关了
    int kind,woke,owed;uint64_t lock,key;uint32_t tag,result,index;      // 在等什么；等到了没有；欠着一次叫停；锁和条件的地址；拿到锁写什么；答什么、第几个
    sig **list;uint32_t n;                                   // 多路等待等的那一排
    uint64_t lazy;_Atomic uint64_t from;_Atomic int svc;     // 从几点起一直在让核；最近一次系统调用从哪叫的、几号，出来了是负的
}thr;
static pthread_mutex_t G=PTHREAD_MUTEX_INITIALIZER;
static thr *threads,*spare,*waiting,**tail=&waiting;static uint64_t ids=0x51;      // 等待链按先来后到排
static __thread thr *me;static __thread struct{thr *who[16];int n;}due;
static void on(void){pthread_mutex_lock(&G);dm_chaos(1);}
static void off(void){
    const int n=due.n;due.n=0;pthread_mutex_unlock(&G);dm_chaos(2);
    for(int i=0;i<n;i++){dm_chaos(3);pthread_cond_signal(&due.who[i]->cv);}
}
static void call(thr *t){if(due.n<16)due.who[due.n++]=t;else pthread_cond_signal(&t->cv);}      // 要叫醒哪条线程，都只从这儿走
// 从这儿往下，没写 on() 的函数都要拿着 G 叫

// ---------- 句柄 ----------
enum{FREE,THREAD,WRITER,READER,LENT};enum{SLOTS=4096};
static struct{int type;sig *obj;}slot[SLOTS];                // 句柄＝0x1000＋格号，0 号格不用。主线程头一个登记，所以总是 0x1001，崩溃记录和长跑脚本这么认
static struct{const void *at;sig *e;}bound[64];static int nBound;      // 系统事件：原程序的对象在哪、它的内核事件
static uint32_t slot_new(int type,sig *s){
    for(uint32_t i=1;i<SLOTS;i++)if(!slot[i].type){slot[i].type=type;slot[i].obj=s;return 0x1000+i;}
    return 0;
}
static uint32_t must(uint32_t h){if(!h)die("句柄用光了");return h;}
static sig *slot_get(uint32_t h,int type){const uint32_t i=h-0x1000;return i<SLOTS&&slot[i].type==type?slot[i].obj:NULL;}
static void drop(sig *s){
    if(--s->refs)return;thr *t=s->of;if(!t){free(s);return;}
    thr **p=&threads;while(*p!=t)p=&(*p)->all;*p=t->all;t->next=spare;spare=t;
}
static void slot_shut(uint32_t h){
    const uint32_t i=h-0x1000;if(i>=SLOTS||!slot[i].type)return;
    const int type=slot[i].type;sig *s=slot[i].obj;slot[i].type=FREE;
    if(type==WRITER)for(int k=0;k<nBound;k++)if(bound[k].e==s)bound[k--]=bound[--nBound];      // 再也发不了了；同一个地址再绑就是新的事件
    if(type==THREAD&&!s->of->go)s->of->go=-1,call(s->of);    // 没开就不要了：叫起来让它自己收掉
    if(type!=LENT)drop(s);
}
uint32_t hle_new_transfer_memory(hle_transfer_memory m){(void)m;on();const uint32_t h=slot_new(LENT,NULL);off();return h;}      // 没人来问里头是什么，占个号就够
uint32_t hle_dup_readable_handle(uint32_t h){on();sig *s=slot_get(h,READER);const uint32_t twin=s?must(slot_new(READER,s)):0;if(s)s->refs++;off();return twin;}

// ---------- 等 ----------
static void line_up(thr *t,int kind){t->kind=kind;t->woke=0;t->next=NULL;*tail=t;tail=&t->next;}
static void step_out(thr *t){thr **p=&waiting;while(*p!=t)p=&(*p)->next;if(!(*p=t->next))tail=p;t->kind=AWAKE;}
static void wake(thr *t,uint32_t result){step_out(t);t->woke=1;t->result=result;call(t);}      // 等到了什么当场定下，它真跑起来之前世道再变也不算
static thr *first(int kind,uint64_t a){                      // 等这把锁（这个条件）的，该轮到谁
    thr *b=NULL;for(thr *t=waiting;t;t=t->next)if(t->kind==kind&&(kind==LOCK?t->lock:t->key)==a&&(!b||t->prio<b->prio))b=t;
    return b;
}
static uint32_t doze(thr *t,int64_t ns){                     // 挂好了再来
    const uint64_t start=now_ns();if(due.n){off();on();}     // 自己要睡了，先把该叫的叫了
    while(!t->woke){                                         // 先看等到没有，再看到点没有：锁可能已经写成它的名字了，这时答超时就没人放这把锁
        if(ns<0||t->kind==LOCK)pthread_cond_wait(&t->cv,&G); // 从条件转来等锁的不再看时间：叫它的那一声已经算在它头上了
        else{
            const uint64_t gone=now_ns()-start;if(gone>=(uint64_t)ns){step_out(t);return TIMED_OUT;}
            const uint64_t left=(uint64_t)ns-gone;const struct timespec d={(time_t)(left/1000000000),(long)(left%1000000000)};pthread_cond_timedwait_relative_np(&t->cv,&G,&d);
        }
        dm_chaos(4);
    }
    return t->result;
}
static void post(sig *s){                                    // 置上，等它的全叫醒
    s->set=1;
    for(thr *t=waiting,*n;t;t=n){
        n=t->next;if(t->kind!=MANY)continue;
        for(uint32_t i=0;i<t->n;i++)if(t->list[i]==s){t->index=i;wake(t,0);break;}
    }
}
static uint32_t wait_many(thr *t,const uint32_t *h,uint32_t n,int64_t ns,uint64_t *index){
    sig *s[MANY_MAX];if(n>MANY_MAX)return TOO_MANY;
    for(uint32_t i=0;i<n;i++)if(!(s[i]=slot_get(h[i],READER))&&!(s[i]=slot_get(h[i],THREAD)))return BAD_HANDLE;
    for(uint32_t i=0;i<n;i++)if(s[i]->set){*index=i;return 0;}
    if(!ns)return TIMED_OUT;
    if(t->owed){t->owed=0;return CANCELLED;}
    for(uint32_t i=0;i<n;i++)s[i]->refs++;                   // 等的是这几样东西，不是这几个号：等着的时候句柄关了、号给了别人都不碍事
    t->list=s;t->n=n;line_up(t,MANY);const uint32_t r=doze(t,ns);if(!r)*index=t->index;
    for(uint32_t i=0;i<n;i++)drop(s[i]);
    return r;
}

// ---------- 锁和条件变量 ----------
static inline uint32_t ld32(uint64_t a){return __atomic_load_n((uint32_t *)a,__ATOMIC_SEQ_CST);}
static inline void st32(uint64_t a,uint32_t v){__atomic_store_n((uint32_t *)a,v,__ATOMIC_SEQ_CST);}
static inline int cas32(uint64_t a,uint32_t *was,uint32_t v){return __atomic_compare_exchange_n((uint32_t *)a,was,v,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);}
static void lock_handoff(uint64_t a){                        // 直接写成下一位的名字，中间没有空着的一刻，别人插不进来
    thr *w=first(LOCK,a);if(!w){st32(a,0);return;}
    wake(w,0);st32(a,w->tag|(first(LOCK,a)?WAITERS:0));
}
static void lock_acquire_for(thr *t){                        // 条件叫到它了：锁空着就替它占上、叫醒；有人占着就原地改成等锁，不用白醒一回
    for(uint32_t v=ld32(t->lock);;){
        if(!v){if(cas32(t->lock,&v,t->tag)){wake(t,0);return;}}
        else if(cas32(t->lock,&v,v|WAITERS)){step_out(t);line_up(t,LOCK);return;}
    }
}
static uint32_t lock_wait(thr *t,uint32_t owner,uint64_t a,uint32_t tag,uint64_t from){
    const uint32_t v=ld32(a);if(v!=(owner|WAITERS))return 0; // 进来的工夫锁已经换手了，回去再抢
    if(!slot_get(owner,THREAD))die("等一把没主的锁：%#llx 上写着 %#x，从 %#llx 叫的",(unsigned long long)a,v,(unsigned long long)from);
    t->lock=a;t->tag=tag;line_up(t,LOCK);return doze(t,-1);
}
static uint32_t cond_wait(thr *t,uint64_t lock,uint64_t key,uint32_t tag,int64_t ns){
    t->lock=lock;t->key=key;t->tag=tag;
    // 先写键再放锁，不能对调：sdk 叫人之前先看键，是 0 就不进来了。锁一放，别人不进内核就能抢到、改完、看键；那时键还是 0，这条就睡死了
    st32(key,1);
    lock_handoff(lock);dm_chaos(7);
    line_up(t,COND);return doze(t,ns);                       // 到点的不带锁，sdk 自己再抢
}
static void cond_wake(uint64_t key,int count){               // 小于等于 0 是全部
    thr *w;for(int i=0;(count<=0||i<count)&&(w=first(COND,key));i++)lock_acquire_for(w);
    if(!first(COND,key))st32(key,0);
}

// ---------- 线程 ----------
void crash_thread_init(void);
static int peek(uint64_t a,void *to,size_t n){vm_size_t got=0;return a>>12&&!vm_read_overwrite(mach_task_self(),a,n,(vm_address_t)to,&got)&&got==n;}      // 读不到就算了，不会崩
static const char *thr_name(const thr *t,char *b,size_t n){  // 原程序起的名字，指针在线程对象 +0x1a0。不知道多长，一个字一个字读
    uint64_t at=0;size_t i=0;if(!t->obj)return "主线程";
    if(peek(t->obj+0x1a0,&at,8))while(i<n-1&&peek(at+i,b+i,1)&&b[i])i++;
    b[i]=0;return i?b:"没名字";
}
static thr *thr_new(void){
    thr *t=spare;if(t){spare=t->next;memset((char *)t+sizeof t->cv,0,sizeof *t-sizeof t->cv);}
    else if(!(t=calloc(1,sizeof *t)))die("线程的账开不出来");
    else pthread_cond_init(&t->cv,NULL);
    t->end.of=t;return t;
}
static void thr_enroll(thr *t){t->end.refs=2;t->handle=must(slot_new(THREAD,&t->end));t->id=ids++;t->all=threads;threads=t;}      // 句柄算一个，它自己还没退算一个
static _Noreturn void thr_exit(thr *t){                      // 记成退了以后，原程序的栈随时会被收走：到这儿必须已经在系统线程自己的栈上
    on();post(&t->end);dm_chaos(5);me=NULL;drop(&t->end);off();pthread_exit(NULL);
}
static void *thr_main(void *p){
    thr *t=me=p;char name[32];crash_thread_init();guest_thread_init();
    on();t->port=pthread_mach_thread_np(pthread_self());while(!t->go)pthread_cond_wait(&t->cv,&G);const int go=t->go;off();
    if(go<0)thr_exit(t);
    pthread_setname_np(thr_name(t,name,sizeof name));
    dm_thread_enter(t->entry,t->obj,t->top);return NULL;     // 主机上新线程照抄开它那条的 fpcr，这里不抄：原程序没有一处改它，开线程时量过全是 0，系统的新线程也从 0 开始
}
void dm_thread_returned(void){die("线程的入口函数自己回来了：该叫 ExitThread 才对");}
static uint32_t thr_open(uint64_t *r){
    on();thr *t=thr_new();off();pthread_attr_t a;pthread_t id;const int core=(int)r[5];
    t->entry=r[1];t->obj=r[2];t->top=r[3]&~15ull;t->prio=(int)r[4];t->core=core==-2?0:core;t->mask=1ull<<t->core;      // -2：用进程默认的，那是 0 号核
#ifdef __x86_64__
    const size_t stack=8<<20;                                // 译文的帧也在这上头
#else
    const size_t stack=1<<20;
#endif
    pthread_attr_init(&a);pthread_attr_setstacksize(&a,stack);pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED);
    const int bad=pthread_create(&id,&a,thr_main,t);pthread_attr_destroy(&a);
    on();if(bad)t->next=spare,spare=t;else thr_enroll(t),r[1]=t->handle;off();
    if(bad)LOG("系统开不出线程：%s",strerror(bad));
    return bad?NO_THREAD:0;                                  // sdk 见到这个会歇 10 毫秒再试，别的错它当场停机
}
uint32_t svc_thread_main_init(void){on();thr *t=me=thr_new();t->go=1;t->prio=44;t->mask=1;t->port=pthread_mach_thread_np(pthread_self());thr_enroll(t);off();return t->handle;}
void dm_thread_ours(void){on();me->ours=1;off();}
int thr_limit_used(void){int n=0;on();for(thr *t=threads;t;t=t->all)n+=!t->end.set&&!t->ours;off();return n;}
void thr_counts(int *handles,int *live,int *objs){
    *handles=*live=*objs=0;on();
    for(int i=1;i<SLOTS;i++)*handles+=slot[i].type!=FREE;
    for(thr *t=threads;t;t=t->all)++*objs,*live+=t->go>0&&!t->end.set;
    off();
}
static uint32_t about_thread(int num,uint64_t *r){           // 拿一条线程的句柄来问、来改的那几个；句柄在哪个寄存器各不一样
    const uint32_t h=(uint32_t)r[num==0x0C||num==0x25?1:num==0x0E?2:0];sig *s=slot_get(h,THREAD);thr *t=s?s->of:h==MYSELF&&num!=0x09&&num!=0x19?me:NULL;if(!t)return BAD_HANDLE;
    switch(num){
    case 0x09:t->go=1;call(t);break;                         // StartThread
    case 0x0C:r[1]=(uint32_t)t->prio;break;                  // GetThreadPriority
    case 0x0D:t->prio=(int)r[1];break;                       // SetThreadPriority
    case 0x0E:r[1]=(uint32_t)t->core;r[2]=t->mask;break;     // GetThreadCoreMask
    case 0x0F:{                                              // SetThreadCoreMask：-1、-3 是理想核不改，-2 是改回默认的
        const int core=(int)r[1];if(core>=0)t->core=core;else if(core==-2)t->core=0;
        if(r[2])t->mask=r[2];if(!(t->mask>>t->core&1))t->core=__builtin_ctzll(t->mask);break;
    }
    case 0x19:if(t->kind==MANY)wake(t,CANCELLED);else t->owed=1;break;      // CancelSynchronization：没在睡就欠着，SaveLoad 靠它看见新来的活，丢不得
    case 0x25:r[1]=t->id;break;                              // GetThreadId
    }
    return 0;
}

// ---------- 睡、让 ----------
static void rest(uint64_t ns){const struct timespec d={(time_t)(ns/1000000000),(long)(ns%1000000000)};nanosleep(&d,NULL);}
static void nap(uint64_t ns){                                // 系统会晚醒，最多晚四分之一：每回只睡剩下的四分之三，剩不到 20 微秒才一口气睡完。睡过头，一拍画面就长了
    for(uint64_t end=now_ns()+ns,t;(t=now_ns())<end;)rest(end-t<20000?end-t:(end-t)/4*3);
}
static void yield(thr *t){                                   // 主线程等素材是一圈圈“看一眼、让核”：头 2 毫秒真让，再往后边歇边让，越歇越长，免得一个核干转
    const uint64_t now=now_ns();if(!t->lazy)t->lazy=now;
    const uint64_t over=now-t->lazy;if(over<2000000){sched_yield();return;}
    const uint64_t n=(over-2000000)/8;rest(n<10000?10000:n>250000?250000:n);
}
void dm_spin_wait(uint64_t gate,uint64_t site){(void)site;if(!me)die("不是原程序的线程在原地等");me->from=gate;me->svc=0;yield(me);}

// ---------- 事件 ----------
static uint32_t event(int num,uint32_t h){                   // 0x11 发，只收写端；0x12 清，两端都收；0x17 清，只收读端，本来没置上要说一声，sdk 见了会接着等
    sig *s=num==0x17?NULL:slot_get(h,WRITER);if(!s&&num!=0x11)s=slot_get(h,READER);if(!s)return BAD_HANDLE;
    if(num==0x11){post(s);return 0;}
    if(num==0x17&&!s->set)return BAD_STATE;
    s->set=0;return 0;
}
static void event_new(uint64_t *r){
    sig *s=calloc(1,sizeof *s);if(!s)die("事件开不出来");s->refs=2;on();r[1]=must(slot_new(WRITER,s));r[2]=must(slot_new(READER,s));off();
}
// 服务那层的 SystemEvent：主机上是服务把读端交给游戏。这里叫 sdk 自己开一个，写端我们记着，之后哪条线程都能发
static int spot(const void *g){for(int i=0;i<nBound;i++)if(bound[i].at==g)return i;return -1;}
void hle_clear_system_event(void *g){on();const int i=spot(g);if(i>=0)bound[i].e->set=0;off();}
void hle_bind_system_event(void *g,int autoclear){           // 里头要跑 sdk 的代码，它会再进内核：只能在原程序的线程上、一把锁也不拿着时叫
    on();const int had=spot(g)>=0;off();if(had)return;
    if(!me)die("不是原程序的线程，绑不了系统事件");
    uint32_t (*create)(void *,int,int)=guest_sym("_ZN2nn2os17CreateSystemEventEPNS0_15SystemEventTypeENS0_14EventClearModeEb");
    uint32_t (*writer)(const void *)=guest_sym("_ZN2nn2os30GetWritableHandleOfSystemEventEPKNS0_15SystemEventTypeE");
    const uint32_t bad=create(g,autoclear,1);if(bad)die("系统事件开不出来 %#x",bad);
    const uint32_t h=writer(g);on();sig *e=slot_get(h,WRITER);
    if(!e||nBound==sizeof bound/sizeof *bound)die("系统事件记不下：写端 %#x，已有 %d 个",h,nBound);
    bound[nBound].at=g;bound[nBound].e=e;nBound++;off();
}

// ---------- 分派 ----------
int svc_thread(int num,uint64_t *r){                         // 认领了返回 1，结果写回 r[0..2]
    thr *t=me;uint32_t v=0;int known=1;if(!t)die("不是原程序的线程叫了系统调用 %#x",num);
    t->from=r[30];t->svc=num;if(num!=0x0B||(int64_t)r[0]>0)t->lazy=0;
    if(g_flag.thr&&num!=0x0B)LOG("[%#x] 系统调用 %#x：%#llx %#llx %#llx %#llx",t->handle,num,(unsigned long long)r[0],(unsigned long long)r[1],(unsigned long long)r[2],(unsigned long long)r[3]);
    switch(num){
    case 0x08:v=thr_open(r);break;
    case 0x0A:thr_exit(t);
    case 0x0B:if((int64_t)r[0]>0)nap(r[0]);else yield(t);break;      // 按真时间睡，钟停着也照睡
    case 0x09:case 0x0C:case 0x0D:case 0x0E:case 0x0F:case 0x19:case 0x25:on();v=about_thread(num,r);off();break;
    case 0x10:on();v=(uint32_t)t->core;off();break;          // GetCurrentProcessorNumber
    case 0x11:case 0x12:case 0x17:on();v=event(num,(uint32_t)r[0]);off();break;
    case 0x16:dm_chaos(6);on();slot_shut((uint32_t)r[0]);off();break;
    case 0x18:on();v=wait_many(t,(const uint32_t *)r[1],(uint32_t)r[2],(int64_t)r[3],&r[1]);off();break;
    case 0x1A:on();v=lock_wait(t,(uint32_t)r[0],r[1],(uint32_t)r[2],r[30]);off();break;
    case 0x1B:on();lock_handoff(r[0]);off();break;
    case 0x1C:on();v=cond_wait(t,r[0],r[1],(uint32_t)r[2],(int64_t)r[3]);off();break;
    case 0x1D:on();cond_wake(r[0],(int)r[1]);off();break;
    case 0x45:event_new(r);break;
    case 0x32:case 0x33:case 0x34:case 0x35:die("系统调用 %#x 没写：查过原程序的机器码，没有谁会叫它。从 %#llx 叫的",num,(unsigned long long)r[30]);
    default:known=0;
    }
    if(v==BAD_HANDLE)LOG("系统调用 %#x 拿来的句柄不对：%#llx %#llx",num,(unsigned long long)r[0],(unsigned long long)r[1]);
    if(known)r[0]=v;
    t->svc=-num;return known;                                // 出口只有这一处
}

// ---------- 现场 ----------
// 崩了，或者十秒没出一张画时叫。拿不到 G 照样往下看：账从不还给系统，顶多看到半新不旧的
static int climb(mach_port_t p,uint64_t *pc,int most){       // 停住它这一小会儿只读寄存器和内存：分配内存、打日志、查名字的锁可能正攥在它手里
    int n=0;
#ifndef __x86_64__                                           // x86 上原程序的寄存器不在真寄存器里，走不了
    if(!p||thread_suspend(p))return 0;
    arm_thread_state64_t s;mach_msg_type_number_t k=ARM_THREAD_STATE64_COUNT;
    if(!thread_get_state(p,ARM_THREAD_STATE64,(thread_state_t)&s,&k)){
        uint64_t f[2]={__darwin_arm_thread_state64_get_fp(s),__darwin_arm_thread_state64_get_lr(s)};pc[n++]=__darwin_arm_thread_state64_get_pc(s);
        do pc[n++]=f[1];while(n<most&&peek(f[0],f,sizeof f));
    }
    thread_resume(p);
#endif
    return n;
}
static int place(char *b,size_t n,uint64_t pc){const module_t *m=module_of((void *)pc);return m?snprintf(b,n," %s+%#llx",m->name,(unsigned long long)(pc-(uint64_t)m->base)):snprintf(b,n," %#llx",(unsigned long long)pc);}
void svc_thread_dump(void){
    static const char *const what[]={"没在等","等锁","等条件","等事件或线程"};const int got=!pthread_mutex_trylock(&G);if(!got)LOG("大锁有人拿着，下面的可能对不齐");
    for(thr *t=threads;t;t=t->all){
        char name[32],at[64],line[1400];const int kind=t->kind,svc=t->svc;uint32_t v=0;int k;place(at,sizeof at,t->from);
        k=snprintf(line,sizeof line,"线程 %#x「%s」优先级 %d %s",t->handle,thr_name(t,name,sizeof name),t->prio,t->end.set?"退了":t->go<=0?"还没开":svc==0x0B&&!kind?"在睡":what[kind]);
        if(kind==LOCK||kind==COND)peek(t->lock,&v,4),k+=snprintf(line+k,sizeof line-k,"，锁 %#llx 在 %#x 手里",(unsigned long long)t->lock,v&~WAITERS);
        if(kind==COND)k+=snprintf(line+k,sizeof line-k,"，条件 %#llx",(unsigned long long)t->key);
        if(kind==MANY)k+=snprintf(line+k,sizeof line-k,"，等 %u 样",t->n);
        k+=snprintf(line+k,sizeof line-k,"，最近一次系统调用 %#x 从%s",svc<0?-svc:svc,at);
        if(!kind&&t!=me&&!t->end.set&&t->go>0){uint64_t pc[16];const int n=climb(t->port,pc,16);if(n)k+=snprintf(line+k,sizeof line-k,"，路上");for(int i=0;i<n;i++)k+=place(line+k,sizeof line-k,pc[i]);}
        LOG("%s",line);
    }
    if(got)pthread_mutex_unlock(&G);
}
