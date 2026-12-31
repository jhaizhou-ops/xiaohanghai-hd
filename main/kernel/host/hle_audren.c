// 原程序的混音器（nn::audio 的渲染器）。sdk 里自带一整套能在处理器上跑的混音，这里只管三件事：开的时候拨到“用处理器、手动叫”；
// 声卡腾出地方就叫它算一帧（5 毫秒）；把左右两路交给出声口（hle_audio.c）。
// 要紧的是次序：算一帧 → 原程序更新一次 → 再算下一帧。连算两帧不更新，它自己读写的那几路特效就丢一帧，听得出来
#include "hle.h"
#include <mach/mach.h>
#include <mach/mach_time.h>
#include <mach/thread_policy.h>
#include <stdatomic.h>
void *dm_guest_thread_spawn(void (*fn)(void *),void *arg,int prio,size_t stack);void dm_guest_thread_join(void *t);      // hle_guestthread.c
enum{FRAME=240,RATE=48000,ON_CPU=1,MANUAL=1};
typedef struct{uint32_t rate,frame,mixes,submixes,voices,sinks,effects,perf;uint8_t drop,pad[3];uint32_t splitters,sends,device,mode,revision;}params;      // nn::audio::AudioRendererParameter
_Static_assert(sizeof(params)==0x38&&offsetof(params,splitters)==0x24&&offsetof(params,device)==0x2C,"AudioRendererParameter");
typedef struct{void *a,*b;}handle;                           // AudioRendererHandle：两个指针，按值传

// ---------- 要叫的 sdk 函数 ----------
// 换成我们的那几个也在里头：guest_sym 只在模块里找，拿到的是 sdk 自己那份
#define SYSTEM "_ZNK2nn5audio6server17AudioRenderSystem"
#define LIST "_ZN2nn5audio3dsp20CommandListProcessor"
#define WORK_SIZE "_ZN2nn5audio30GetAudioRendererWorkBufferSizeERKNS0_22AudioRendererParameterE"
#define OPEN_EVENT "_ZN2nn5audio17OpenAudioRendererEPNS0_19AudioRendererHandleEPNS_2os11SystemEventERKNS0_22AudioRendererParameterEPvm"
#define OPEN_PLAIN "_ZN2nn5audio17OpenAudioRendererEPNS0_19AudioRendererHandleERKNS0_22AudioRendererParameterEPvm"
#define CLOSE "_ZN2nn5audio18CloseAudioRendererENS0_19AudioRendererHandleE"
#define UPDATE "_ZN2nn5audio6server17AudioRenderSystem6UpdateEPvmS3_mPKvm"
#define SDK(X) \
    X(workSize,uint64_t,(const params *),WORK_SIZE) \
    X(openEvent,Result,(handle *,void *,const params *,void *,uint64_t),OPEN_EVENT) \
    X(openPlain,Result,(handle *,const params *,void *,uint64_t),OPEN_PLAIN) \
    X(closeIt,void,(handle),CLOSE) \
    X(update,Result,(void *,void *,uint64_t,void *,uint64_t,const void *,uint64_t),UPDATE) \
    X(render,Result,(handle),"_ZN2nn5audio29ExecuteAudioRendererRenderingENS0_19AudioRendererHandleE") \
    X(mode,int,(const void *),SYSTEM "16GetExecutionModeEv") \
    X(device,int,(const void *),SYSTEM "18GetRenderingDeviceEv") \
    X(listAt,void *,(const void *),SYSTEM "26GetCommandBufferWorkBufferEv") \
    X(listRoom,uint64_t,(const void *),SYSTEM "30GetCommandBufferWorkBufferSizeEv") \
    X(listMake,uint64_t,(void *,void *,uint64_t),"_ZN2nn5audio6server17AudioRenderSystem15GenerateCommandEPvm") \
    X(limit,void,(void *,uint32_t),LIST "17SetProcessTimeMaxEj") \
    X(setup,void,(void *,const void *,uint64_t),LIST "5SetupEPKvm") \
    X(process,void,(void *),LIST "7ProcessEv") \
    X(lock,void,(void *),"_ZN2nn2os12SdkMutexType4LockEv") \
    X(unlock,void,(void *),"_ZN2nn2os12SdkMutexType6UnlockEv") \
    X(eventDrop,void,(void *),"_ZN2nn2os18DestroySystemEventEPNS0_15SystemEventTypeE") \
    X(eventRead,uint32_t,(const void *),"_ZN2nn2os30GetReadableHandleOfSystemEventEPKNS0_15SystemEventTypeE") \
    X(eventHang,void,(void *,uint32_t,int,int),"_ZN2nn2os33AttachReadableHandleToSystemEventEPNS0_15SystemEventTypeEjbNS0_14EventClearModeE")
static struct{
#define X(n,r,a,s) r (*n)a;
    SDK(X)
#undef X
}sdk;
static void need(void){                                      // 头一个来的是问工作区多大，那时只有原程序主线程在用声音
    if(sdk.process)return;
#define X(n,r,a,s) if(!(sdk.n=(r (*)a)guest_sym(s)))die("声音：sdk 里没有 %s",s);
    SDK(X)
#undef X
}
static params on_cpu(const params *p){
    if(p->rate!=RATE||p->frame!=FRAME)die("声音：混音器要 %u 赫兹、一帧 %u 格，只会 48000、240",p->rate,p->frame);
    params q=*p;q.device=ON_CPU;q.mode=MANUAL;return q;
}

// ---------- 一帧一次更新 ----------
static pthread_mutex_t mixing=PTHREAD_MUTEX_INITIALIZER;     // “算一帧”和“更新”不能同时
static pthread_mutex_t turnLock=PTHREAD_MUTEX_INITIALIZER;static pthread_cond_t turn=PTHREAD_COND_INITIALIZER;static int updated;      // 上一帧以后它更新过没有
static _Alignas(16) uint8_t frameDone[0x80];                 // 给 sdk 的事件：它每算完一帧往这里发
static handle mixer;static void *worker;static _Atomic int leaving;
static _Atomic uint64_t frames,updates,twice,late,wakes,active;      // 读数，十秒打一行。late：没更新又算了一帧；wakes：安静一毫秒以上又动起来，费电看它
static void stir(void){const uint64_t t=now_ns();if(t-atomic_exchange(&active,t)>1000000)wakes++;}

HLE_FORCE(UPDATE,"更新完清掉上一帧的事件，再告诉出帧线程",Result,audren_update,void *sys,void *out,uint64_t outSize,void *perf,uint64_t perfSize,const void *in,uint64_t inSize){
    pthread_mutex_lock(&mixing);stir();
    const Result r=sdk.update(sys,out,outSize,perf,perfSize,in,inSize);
    if(!r){                                                  // 不清，它醒来还看见旧的，会连着更新两回。记号也在混音锁里立，不然会算到下一帧头上
        hle_clear_system_event(frameDone);updates++;
        pthread_mutex_lock(&turnLock);twice+=updated&&frames;updated=1;pthread_cond_signal(&turn);pthread_mutex_unlock(&turnLock);
    }
    pthread_mutex_unlock(&mixing);return r;
}
static void wait_update(void){                               // 最多等 2 毫秒：读城时它忙不过来，等久了声卡就断粮
    struct timespec left={0,2000000};const uint64_t end=now_ns()+left.tv_nsec;
    pthread_mutex_lock(&turnLock);
    while(!updated&&!leaving){
        const uint64_t t=now_ns();if(t>=end)break;
        left.tv_nsec=end-t;pthread_cond_timedwait_relative_np(&turn,&turnLock,&left);
    }
    pthread_mutex_unlock(&turnLock);
}

// ---------- 算一帧 ----------
static const int32_t none[FRAME];                            // 静音的一帧
// 命令表：头 0x20 字节，后面一条接一条。找出口那条，看左右各是第几个混音缓冲。表是 sdk 现写的，照样条条查：错一个数就会读到表外头去
enum{LIST_HEAD=0x20,SINK=0x13,SINK_MIN=0x138,MOST_MIXES=0x400};static const uint32_t MARK=0xCAFEBABE;
static int frame_lr(const uint8_t *t,uint64_t n,const int32_t *lr[2]){
    if(n<LIST_HEAD)return 0;
    const uint32_t many=*(const uint32_t *)(t+4);const int32_t *mix=*(const int32_t *const *)(t+8);uint64_t at=LIST_HEAD;
    for(uint32_t i=0;i<many;i++){
        if(n-at<8)return 0;
        const uint8_t *c=t+at;const int len=*(const int16_t *)(c+6);
        if(*(const uint32_t *)c!=MARK||len<8||(uint64_t)len>n-at)return 0;
        if(c[4]&&c[5]==SINK){
            if(len<SINK_MIN||*(const uint32_t *)(c+0x130)!=2||!mix)return 0;
            const int16_t *k=(const int16_t *)(c+0x134);if(k[0]<0||k[1]<0||k[0]>=MOST_MIXES||k[1]>=MOST_MIXES)return 0;
            lr[0]=mix+k[0]*FRAME;lr[1]=mix+k[1]*FRAME;return 1;
        }
        at+=len;
    }
    return 0;
}
// sdk 公开的“算一帧”转进这里；我们回 0 以后它自己发事件
HLE_FORCE("_ZN2nn5audio6server24AudioRendererManagerImpl17AudioRendererImpl29ExecuteAudioRendererRenderingEv","它本来交给系统的声音处理器，我们没有：在这儿算",Result,audren_frame,uint8_t *self){
    uint8_t *sys=self+0x60,*guard=sys+0x1D8;static int checked;      // 这两个位置只认这一份 sdk，头一帧核对
    if(!checked){checked=1;if(sdk.mode(sys)!=MANUAL||sdk.device(sys)!=ON_CPU)die("声音：混音器不在“处理器、手动”那一档，多半是 sdk 换了，AudioRenderSystem 的位置要重找");}
    sdk.lock(guard);void *list=sdk.listAt(sys);const uint64_t n=sdk.listMake(sys,list,sdk.listRoom(sys));sdk.unlock(guard);
    _Alignas(16) uint8_t run[0x58]={0};sdk.limit(run,~0u);sdk.setup(run,list,n);sdk.process(run);
    const int32_t *lr[2]={none,none};static int told;
    if(!frame_lr(list,n,lr)&&frames>=20&&!told){told=1;LOG("[RED] audio: 第 %llu 帧的命令表里没有出口，当静音",(unsigned long long)frames);}      // 开头几帧原程序还没更新过，没有是正常的
    dm_out_push(lr[0],lr[1],FRAME);return RES_OK;
}

// ---------- 出帧线程 ----------
static void urgent(uint64_t period){                         // 排成实时线程，跟着声卡的周期走
    static mach_timebase_info_data_t b;if(!b.denom)mach_timebase_info(&b);
#define TICKS(ns) (uint32_t)((ns)*b.denom/b.numer)
    thread_time_constraint_policy_data_t p={TICKS(period),TICKS(1000000ull),TICKS(period/2>5000000?period/2:5000000ull),1};
    const kern_return_t r=thread_policy_set(pthread_mach_thread_np(pthread_self()),THREAD_TIME_CONSTRAINT_POLICY,(thread_policy_t)&p,THREAD_TIME_CONSTRAINT_POLICY_COUNT);
    if(r)LOG("audio: 出帧线程排不成实时的（%d），照走",r);
}
static void work(void *none){
    (void)none;uint64_t period=0,begin=now_ns(),told=begin;
    for(int first=1;!leaving;first=0){
        uint64_t now=0;dm_out_period(&now);if(now&&now!=period)urgent(period=now);
        while(!leaving&&dm_out_room()>0){
            if(!first)wait_update();
            first=0;pthread_mutex_lock(&mixing);stir();late+=frames&&!updated;updated=0;frames++;      // updated 在混音锁里归零：它要更新得先拿到这把锁
            const Result r=sdk.render(mixer);pthread_mutex_unlock(&mixing);
            if(r){static int once;if(!once++)LOG("[RED] audio: 算一帧失败 %#x",r);dm_out_push(none,none,FRAME);}
        }
        now=now_ns();if(now-told>10000000000){told=now;LOG("audio: 出帧 %llu，更新 %llu，连更 %llu，没等到 %llu，醒 %llu，%llu 毫秒",(unsigned long long)frames,(unsigned long long)updates,(unsigned long long)twice,(unsigned long long)late,(unsigned long long)wakes,(unsigned long long)(now-begin)/1000000);}
        dm_out_wait(100);
    }
}

// ---------- 开、关 ----------
HLE_FORCE(WORK_SIZE,"按改过的那一档算要多大，不然打开时不够",uint64_t,audren_work_size,const params *p){need();const params q=on_cpu(p);return sdk.workSize(&q);}
HLE_FORCE(OPEN_EVENT,"拨到处理器、手动，再起出帧线程",Result,audren_open,handle *out,void *event,const params *p,void *room,uint64_t size){
    need();const params q=on_cpu(p);const uint64_t want=sdk.workSize(&q);
    if(size<want)die("声音：工作区给了 %#llx，要 %#llx",(unsigned long long)size,(unsigned long long)want);
    if(worker)die("声音：混音器开了第二个");
    const Result r=sdk.openEvent(out,frameDone,&q,room,size);if(r){LOG("[RED] audio: 混音器打不开 %#x",r);return r;}
    // sdk 建的是只在本进程里用的事件，挂不到原程序那块上。换成内核的：写的一头留给 sdk，读的一头抄给原程序
    sdk.eventDrop(frameDone);memset(frameDone,0,sizeof frameDone);hle_bind_system_event(frameDone,1);
    const uint32_t h=hle_dup_readable_handle(sdk.eventRead(frameDone));if(!h)die("声音：事件的读句柄抄不出来");
    sdk.eventHang(event,h,1,1);
    mixer=*out;atomic_store(&leaving,0);dm_out_open();worker=dm_guest_thread_spawn(work,NULL,9,0x10000);
    LOG("audio: 混音器开了，%u 路混音、%u 个声部，工作区 %#llx",p->mixes,p->voices,(unsigned long long)size);return RES_OK;
}
HLE_FORCE(OPEN_PLAIN,"上面那个在 sdk 里转叫它，直接放行",Result,audren_open_plain,handle *out,const params *p,void *room,uint64_t size){need();return sdk.openPlain(out,p,room,size);}
HLE_FORCE(CLOSE,"先停出帧线程，再让 sdk 拆",void,audren_close,handle h){
    LOG("[RED] audio: 混音器关了，没见过原程序这么做");
    if(worker){atomic_store(&leaving,1);pthread_mutex_lock(&turnLock);pthread_cond_signal(&turn);pthread_mutex_unlock(&turnLock);dm_guest_thread_join(worker);worker=NULL;}
    sdk.closeIt(h);
}
HLE_FORCE("_ZN2nn5audio24GetActiveAudioDeviceNameEPNS0_15AudioDeviceNameE","喇叭叫什么",void,audren_device,char *name){memset(name,0,256);strcpy(name,"AudioBuiltInSpeakerOutput");}
HLE_FORCE("_ZN2nn5audio26SetAudioDeviceOutputVolumeEPKNS0_15AudioDeviceNameEf","喇叭音量归系统管",void,audren_volume,const void *name,float v){(void)name;(void)v;}
HLE_FORCE("_ZN2nn5audio39AcquireAudioDeviceNotificationForOutputEPNS_2os11SystemEventE","换喇叭的通知：只有两声道，从来不响",Result,audren_notify,void *event){hle_bind_system_event(event,0);return RES_OK;}
