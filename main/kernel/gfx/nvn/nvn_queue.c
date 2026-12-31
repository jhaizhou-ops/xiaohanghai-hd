// 排队、拍子、切后台。原程序那条线程只往队伍里放，另开一条画图线照次序做：两个队列混在一条线上，搬完图马上等它做完，后来的画才看得到新图。
#include <mach/mach.h>
#include <mach/mach_time.h>
#include <stdatomic.h>
#include "dm.h"
#include "nvn_obj.h"
#define RED(...) do{static _Atomic int told;if(!atomic_exchange(&told,1))LOG("[RED] 画图线：" __VA_ARGS__);}while(0)
void *objc_autoreleasePoolPush(void);void objc_autoreleasePoolPop(void*);
void dm_guest_frame_tick(void);
enum{RING=64,OLD=1024};static const uint64_t T=16666666,EVER=UINT64_MAX;
typedef struct{enum{INK,CANVAS,SHOW}what;tape_t *tape;tex_t tex;int i,crop[4];uint64_t frame;}job;
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;static pthread_cond_t bell=PTHREAD_COND_INITIALIZER;
static job ring[RING];static uint64_t posted,done,fences[OLD];static int running;      // 放进去几件、做完几件；每件做完时显卡排到第几批
static uint64_t onScreen[4];                                 // 每张画布最近一回上屏的票，只在画图线上用
static uint64_t frames;static struct{uint64_t at,show,ink,ticket;}beats[4];             // 上过几次屏；最近四格各自的时刻、上屏和最后一批画排在第几、票
static tape_t *spare;
// ---------- 命令带子 ----------
tape_t *tape_take(void){pthread_mutex_lock(&lock);tape_t *t=spare;if(t)spare=t->next;pthread_mutex_unlock(&lock);if(!t&&!(t=calloc(1,sizeof *t)))die("没内存了");return t;}
static void tape_empty(tape_t *t){for(int i=0;i<t->pins;i++)mtl_tex_unpin(t->pin[i]);t->pins=0;t->n=0;}
// ---------- 取画布的那条线程要准点醒 ----------
// 不声明成实时的，系统会把叫醒的时刻往一起凑，一格就忽长忽短。声明了又算太久会被压到最低，所以有一阵没来取画布（读盘、海上值班），由画图线替它改回去
static _Atomic uint64_t asked;static _Atomic int prompt;static mach_port_t sleeper;enum{LAX=250000000};
static uint64_t ticks(uint64_t ns){static mach_timebase_info_data_t b;if(!b.denom)mach_timebase_info(&b);return ns*b.denom/b.numer;}
static void prompter(void){
    atomic_store(&asked,now_ns());if(atomic_load(&prompt))return;sleeper=pthread_mach_thread_np(pthread_self());
    thread_time_constraint_policy_data_t p={.period=(uint32_t)ticks(T),.computation=(uint32_t)ticks(3000000),.constraint=(uint32_t)ticks(T),.preemptible=TRUE};
    if(thread_policy_set(sleeper,THREAD_TIME_CONSTRAINT_POLICY,(thread_policy_t)&p,THREAD_TIME_CONSTRAINT_POLICY_COUNT))RED("取画布的线程没能声明成实时的");
    pthread_mutex_lock(&lock);atomic_store(&prompt,1);pthread_cond_broadcast(&bell);pthread_mutex_unlock(&lock);      // 画图线要是正睡着，叫它改成看着钟睡
}
static void relax(void){
    if(!atomic_load(&prompt)||now_ns()-atomic_load(&asked)<LAX)return;thread_precedence_policy_data_t p={.importance=15};
    thread_policy_set(sleeper,THREAD_STANDARD_POLICY,NULL,0);thread_policy_set(sleeper,THREAD_PRECEDENCE_POLICY,(thread_policy_t)&p,THREAD_PRECEDENCE_POLICY_COUNT);atomic_store(&prompt,0);
}
// ---------- 画图线 ----------
static int shut,want,draining;static const char *stuck;      // 门关着；最后一次要的是关还是开；正在收尾；收到哪一步
static void run(job *j){
    void *pool=objc_autoreleasePoolPush();
    switch(j->what){
        case INK:mtl_set_frame(j->frame);mtl_sub_begin();mtl_exec(j->tape->p);mtl_sub_commit();tape_empty(j->tape);break;
        case CANVAS:mtl_present_wait(onScreen[j->i]);break;      // 不等的话，上屏那条线会读到画了一半的下一格
        case SHOW:mtl_set_frame(j->frame);onScreen[j->i]=beats[j->frame%4].ticket=mtl_present(&j->tex,1/60.0,j->crop,0,NULL);mtl_tex_unpin(j->tex.serial);break;
    }
    objc_autoreleasePoolPop(pool);
}
static void *play(void *x){
    (void)x;pthread_setname_np("NVN queue replay");pthread_mutex_lock(&lock);
    for(;;){
        while(shut||done==posted)if(!atomic_load(&prompt))pthread_cond_wait(&bell,&lock);else{const struct timespec w={0,LAX};pthread_cond_timedwait_relative_np(&bell,&lock,&w);relax();}
        job *j=ring+(done+1)%RING;running=1;stuck=j->what==INK?"画一批":j->what==CANVAS?"等画布送完屏":"上屏";pthread_mutex_unlock(&lock);run(j);
        pthread_mutex_lock(&lock);if(j->what==INK)j->tape->next=spare,spare=j->tape;fences[(done+1)%OLD]=mtl_last_fence();done++;running=0;pthread_cond_broadcast(&bell);
    }
}
static void start(void){pthread_t t;pthread_attr_t a;pthread_attr_init(&a);pthread_attr_set_qos_class_np(&a,QOS_CLASS_USER_INTERACTIVE,0);pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED);if(pthread_create(&t,&a,play,NULL))die("画图线开不起来");}
static uint64_t post(job j){
    static pthread_once_t once=PTHREAD_ONCE_INIT;pthread_once(&once,start);
    pthread_mutex_lock(&lock);while(posted-done>=RING-1)pthread_cond_wait(&bell,&lock);const uint64_t k=++posted;ring[k%RING]=j;pthread_cond_broadcast(&bell);pthread_mutex_unlock(&lock);return k;
}
void line_owner(const char *who){static pthread_t first;if(!first)first=pthread_self();if(!pthread_equal(first,pthread_self()))RED("%s 换了一条线程来叫",who);}
uint64_t line_ink(tape_t *t){return beats[frames%4].ink=post((job){.what=INK,.tape=t,.frame=frames});}
uint64_t line_canvas(int i){return post((job){.what=CANVAS,.i=i});}
uint64_t line_last(void){return posted;}                    // 只有原程序那条线程会加它
int line_done(uint64_t k,uint64_t ns){                      // 等到执行完、显卡也画完
    const uint64_t end=ns==EVER?EVER:now_ns()+ns;pthread_mutex_lock(&lock);
    while(done<k&&ns){if(ns==EVER)pthread_cond_wait(&bell,&lock);else{const struct timespec w={ns/1000000000,ns%1000000000};pthread_cond_timedwait_relative_np(&bell,&lock,&w);const uint64_t t=now_ns();ns=t<end?end-t:0;}}
    const int ok=done>=k,old=done-k>=OLD;const uint64_t f=fences[k%OLD];pthread_mutex_unlock(&lock);
    return ok&&(old||mtl_wait(f,ns));                       // 隔了上千件的，早画完了
}
// ---------- 上屏、拍子 ----------
// 每秒 60 格，由我们的钟掌。每格一个该上屏的时刻，照常就是上一格加一拍；晚了不到一拍，时刻不改、少睡点赶回来；晚得多了从现在重新起步，不追
void line_show(const tex_t *t,int i,const int crop[4]){
    pthread_mutex_lock(&lock);while(shut)pthread_cond_wait(&bell,&lock);pthread_mutex_unlock(&lock);
    job j={.what=SHOW,.tex=*t,.i=i,.frame=frames};memcpy(j.crop,crop,16);mtl_tex_pin(t->serial);const uint64_t k=post(j);
    static uint64_t last;const uint64_t now=now_ns();last=!last||now>=last+2*T?now:last+T;beats[frames%4].at=last;beats[frames%4].show=k;if(!beats[frames%4].ink)beats[frames%4].ink=k;
    frames++;beats[frames%4].ink=0;dm_guest_frame_tick();
}
void line_pace(void){                                       // 要开始第 n+3 格了：第 n 格那一拍走完、送完屏，第 n+1 格显卡画完。原程序最多跑在前头两格，排着的画也就不会超过这么多
    prompter();if(frames<3)return;const uint64_t n=frames-3;line_done(beats[n%4].show,EVER);mtl_present_wait(beats[n%4].ticket);line_done(beats[(n+1)%4].ink,EVER);
    for(uint64_t t=beats[n%4].at+T;now_ns()<t;)mach_wait_until(ticks(t));
}
// ---------- 切后台 ----------
// 关门：画图线不再开始新的一件，原程序走到上屏就停在门口。手上那件做完、屏送空、显卡停下，才算收好；没收好之前门不开，这中间又要开的，收好了自己开。收尾的始终只有一个
static void reopen(void){shut=0;mtl_set_present_suspended(0);pthread_cond_broadcast(&bell);}      // 锁着调
static void *drain(void *x){
    (void)x;pthread_mutex_lock(&lock);while(running)pthread_cond_wait(&bell,&lock);stuck="等屏送空、显卡画完";pthread_mutex_unlock(&lock);
    void *pool=objc_autoreleasePoolPush();mtl_suspend_drain();objc_autoreleasePoolPop(pool);
    pthread_mutex_lock(&lock);draining=0;if(!want)reopen();pthread_cond_broadcast(&bell);pthread_mutex_unlock(&lock);return NULL;
}
void dm_gfx_suspend(int on){
    pthread_mutex_lock(&lock);want=on;
    if(!on){if(shut&&!draining)reopen();pthread_mutex_unlock(&lock);return;}
    if(!shut){shut=draining=1;mtl_set_present_suspended(1);pthread_t t;if(pthread_create(&t,NULL,drain,NULL))die("收尾的线程开不起来");pthread_detach(t);}
    const uint64_t end=now_ns()+3000000000ull;                  // 系统杀后台不等人，三秒没收好也得回去，剩下的接着收
    for(uint64_t t;draining;){if((t=now_ns())>=end){LOG("[RED] 画图线：切后台三秒没收好，卡在%s",stuck);break;}const struct timespec w={(end-t)/1000000000,(end-t)%1000000000};pthread_cond_timedwait_relative_np(&bell,&lock,&w);}
    pthread_mutex_unlock(&lock);
}
