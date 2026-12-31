// 出声口：出帧线程（hle_audren.c）把混好的左右两路推进环里，声卡来要的时候从环里拿。48 千赫、16 位、两声道，别的格式都由系统换。
// 声卡是唯一的钟：它一次要多少，这边就跟着备多少。它不来的时候（没有声卡、切到后台）由出帧线程按钟点从环里扔，不然原程序主线程会干等声音走完
#include "hle.h"
#include <AudioToolbox/AudioToolbox.h>
#include <dispatch/dispatch.h>
#include <stdatomic.h>
void town_mix(int live,int16_t *to,unsigned n,unsigned ch);
extern _Atomic unsigned long long dm_ls_pcm;
enum{RATE=48000,FRAME=240,CAP=16384,LEAST=960,MOST=10240,RAMP=384};      // 都按格算。RAMP 是 8 毫秒，停和开都渐变这么长，不然会“啪”一声
#define MS 1000000ull
#define SWAP(v,from,to) ({int was=from;atomic_compare_exchange_strong(&v,&was,to);})

// ---------- 环 ----------
static int16_t ring[CAP][2];static _Atomic uint64_t head,tail;      // 一共进过、出过多少格，只加不减
static _Atomic int taking;                                   // 正有人拿。声卡回调和出帧线程谁先立上谁拿，后来的这一回不拿，谁也不等谁
static unsigned take(int16_t *to,unsigned n){                // to 空着是扔掉
    const uint64_t t=atomic_load(&tail),have=atomic_load(&head)-t;if(n>have)n=(unsigned)have;
    const unsigned at=t%CAP,one=n<CAP-at?n:CAP-at;if(to){memcpy(to,ring[at],one*4);memcpy(to+2*one,ring[0],(n-one)*4);}
    atomic_store(&tail,t+n);return n;
}
static int dump=-1;                                          // DM_AUDIO_DUMP：录音用，静音时存的也是有声的
static int16_t clip(int32_t v){return (int16_t)(v>32767?32767:v<-32768?-32768:v);}
void dm_out_push(const int32_t *l,const int32_t *r,int n){
    const uint64_t h=atomic_load(&head);int16_t pcm[FRAME][2];if(n>FRAME)die("一帧 %d 格，只备了 %d",n,FRAME);
    for(int i=0;i<n;i++)pcm[i][0]=clip(l[i]),pcm[i][1]=clip(r[i]);
    if(h-atomic_load(&tail)+n<=CAP){for(int i=0;i<n;i++)memcpy(ring[(h+i)%CAP],pcm[i],4);atomic_store(&head,h+n);}
    if(dump>=0){town_mix(0,pcm[0],n,2);if(write(dump,pcm,n*4ul)==(ssize_t)(n*4ul))atomic_fetch_add(&dm_ls_pcm,n*4ull);}
}

// ---------- 谁在拿 ----------
// RUN 声卡在拿；FADE 要停，回调正渐到 0；STILL 停好了；COLD 等声卡来接。后两样由出帧线程按钟点扔，声卡头一次来要就接过去，从 0 渐起
enum{RUN,FADE,STILL,COLD};static _Atomic int phase,away,muted=-1;      // away：外头叫停了（后台、来电）；muted 负数是还没人说过，开声卡时看环境变量
static int level;                                            // 音量走到第几格，满是 RAMP。只在立着 taking 时碰
static _Atomic uint64_t fed,routed;                          // 声卡上回来拿、上回换耳机的时刻
static _Atomic unsigned need=FRAME;                          // 声卡一次要多少格
static _Atomic uint64_t calls,shorts,padded;static _Atomic unsigned lo=~0u,hi;
static dispatch_semaphore_t took;static _Atomic(dispatch_queue_t) line;      // took：声卡来过一次；line：声卡单元只在这条队上碰
static uint64_t period(void){return atomic_load(&need)*1000*MS/RATE;}

// ---------- 声卡回调：系统的实时线程，里头不许等锁、要内存、写日志 ----------
static void asked(unsigned n,uint64_t now){                  // 安卓、Windows 一次要得多时拆成 512 一截连着叫，隔不到 1 毫秒的算同一次，最多连着算 10 毫秒
    static uint64_t last,from;static unsigned sum,most,less;const unsigned was=atomic_load(&need);
    if(now-last<MS&&now-from<10*MS)sum+=n;
    else{if(sum>=was)most=less=0;else{if(sum>most)most=sum;if(++less==50)atomic_store(&need,most),most=less=0;}sum=n;from=now;}      // 大了马上跟，小了要连着 50 次才跟
    if(sum>atomic_load(&need))atomic_store(&need,sum),most=less=0;
    last=now;atomic_fetch_add(&calls,1);if(n<atomic_load(&lo))atomic_store(&lo,n);if(n>atomic_load(&hi))atomic_store(&hi,n);
}
static void ramp(int16_t *to,unsigned n,int goal){
    if(level==goal){if(!goal)memset(to,0,n*4ul);return;}     // 满音量原样过，不走乘法
    for(unsigned i=0;i<n;i++){
        level+=(level<goal)-(level>goal);if(level==RAMP)continue;
        const float g=(float)level/RAMP;to[2*i]=(int16_t)(to[2*i]*g);to[2*i+1]=(int16_t)(to[2*i+1]*g);
    }
}
static OSStatus pull(void *x,AudioUnitRenderActionFlags *f,const AudioTimeStamp *t,UInt32 bus,UInt32 n,AudioBufferList *b){
    int16_t *to=b->mBuffers[0].mData;const uint64_t now=now_ns();int sound=0;asked(n,now);
    if(!atomic_exchange(&taking,1)){
        if(SWAP(phase,COLD,RUN))level=0;
        const int p=atomic_load(&phase);
        if(p==RUN||p==FADE){
            sound=1;atomic_store(&fed,now);const unsigned got=take(to,n);if(got<n)memset(to+2*got,0,(n-got)*4ul),atomic_fetch_add(&shorts,1),atomic_fetch_add(&padded,n-got);
            town_mix(1,to,n,2);ramp(to,n,p==RUN&&atomic_load(&muted)<1?RAMP:0);if(p==FADE&&!level)SWAP(phase,FADE,STILL);
        }
        atomic_store(&taking,0);
    }
    if(!sound)memset(to,0,n*4ul);
    dispatch_semaphore_signal(took);return 0;
}

// ---------- 声卡单元：开、停可能卡几秒，都在 line 上一件件办。办之前先看现在要的是什么，连着叫时以最后一次为准 ----------
enum{GO,AGAIN,RESET};static _Atomic int jobs;static _Atomic uint64_t tryAt;static _Atomic unsigned gap=1;      // 声卡不来时几时重开、下回隔几秒
static AudioUnit unit;static int on,real;                   // on：开着；real：这一局出不出声，不出就从头到尾按钟点扔
static void hush(void){                                      // 渐到 0。声卡早就不来了就不等
    if(SWAP(phase,COLD,STILL))return;
    SWAP(phase,RUN,FADE);for(const uint64_t end=now_ns()+60*MS;atomic_load(&phase)==FADE;usleep(500)){const uint64_t now=now_ns(),at=atomic_load(&fed);if(now>end||now>at+200*MS)break;}
    SWAP(phase,FADE,STILL);if(took)dispatch_semaphore_signal(took);      // 叫出帧线程接着扔
}
#if TARGET_OS_IPHONE
enum{KIND=kAudioUnitSubType_RemoteIO};static void slice(void *x){}static void heed(void){}      // 一次多少由 front.m 向系统商量
#else
enum{KIND=kAudioUnitSubType_DefaultOutput};
static void slice(void *x){                                  // 一次 5 毫秒。先读再写：写一次会惊动监听，又绕回这里
    AudioStreamBasicDescription f;AudioValueRange r;UInt32 n=sizeof f,now=0;if(!unit||AudioUnitGetProperty(unit,kAudioUnitProperty_StreamFormat,kAudioUnitScope_Output,0,&f,&n)||f.mSampleRate<8000)return;
    const char *dbg=getenv("DM_DBG_AU_FRAMES");double want=dbg?atof(dbg):f.mSampleRate/200;
    n=sizeof r;if(!AudioUnitGetProperty(unit,kAudioDevicePropertyBufferFrameSizeRange,kAudioUnitScope_Global,0,&r,&n))want=want<r.mMinimum?r.mMinimum:want>r.mMaximum?r.mMaximum:want;
    const UInt32 to=(UInt32)want;n=sizeof now;if(AudioUnitGetProperty(unit,kAudioDevicePropertyBufferFrameSize,kAudioUnitScope_Global,0,&now,&n))return;
    if(now!=to&&!AudioUnitSetProperty(unit,kAudioDevicePropertyBufferFrameSize,kAudioUnitScope_Global,0,&to,sizeof to))now=to;
    const unsigned ours=(unsigned)(now*(double)RATE/f.mSampleRate+.999);if(ours>atomic_load(&need)){atomic_store(&need,ours);dispatch_semaphore_signal(took);}      // 头一次来要之前就备够
}
static void changed(void *x,AudioUnit u,AudioUnitPropertyID p,AudioUnitScope s,AudioUnitElement e){dispatch_async_f(atomic_load(&line),NULL,slice);}
static void heed(void){AudioUnitAddPropertyListener(unit,kAudioOutputUnitProperty_CurrentDevice,changed,NULL);AudioUnitAddPropertyListener(unit,kAudioUnitProperty_StreamFormat,changed,NULL);}
#endif
static OSStatus build(void){
    const AudioComponentDescription d={.componentType=kAudioUnitType_Output,.componentSubType=KIND,.componentManufacturer=kAudioUnitManufacturer_Apple};
    const AudioStreamBasicDescription f={RATE,kAudioFormatLinearPCM,kLinearPCMFormatFlagIsSignedInteger|kLinearPCMFormatFlagIsPacked,4,1,4,2,16};const AURenderCallbackStruct cb={pull,NULL};
    const AudioComponent c=AudioComponentFindNext(NULL,&d);OSStatus e=c?AudioComponentInstanceNew(c,&unit):-1;if(e){unit=NULL;return e;}
    if((e=AudioUnitSetProperty(unit,kAudioUnitProperty_StreamFormat,kAudioUnitScope_Input,0,&f,sizeof f))||(e=AudioUnitSetProperty(unit,kAudioUnitProperty_SetRenderCallback,kAudioUnitScope_Input,0,&cb,sizeof cb))
        ||(e=AudioUnitInitialize(unit))){AudioComponentInstanceDispose(unit);unit=NULL;return e;}
    heed();slice(NULL);return 0;
}
static void settle(void *job){
    static OSStatus said;OSStatus e=0;const int again=(int)(intptr_t)job;
    if(unit&&(again==RESET||(again==AGAIN&&atomic_load(&phase)!=RUN))){hush();AudioOutputUnitStop(unit);AudioUnitUninitialize(unit);AudioComponentInstanceDispose(unit);unit=NULL;on=0;}
    if(!atomic_load(&away)&&!unit)e=build();
    if(atomic_load(&away)){hush();if(on)AudioOutputUnitStop(unit),on=0;}
    else{SWAP(phase,STILL,COLD);if(unit&&!on)e=AudioOutputUnitStart(unit),on=!e;}
    if(e&&e!=said){if(e==0x21706C61)LOG("audio: 在后台，系统不让出声，等回到前台");else LOG("audio: [RED] 声卡开不起来 %d，先按钟点走着，隔一会儿再试",(int)e);}      // '!pla'
    said=e;atomic_store(&tryAt,now_ns()+atomic_load(&gap)*1000*MS);atomic_fetch_sub(&jobs,1);
}
static void post(int job){const dispatch_queue_t q=atomic_load(&line);if(q&&real){atomic_fetch_add(&jobs,1);dispatch_async_f(q,(void *)(intptr_t)job,settle);}}

// ---------- 外头叫的 ----------
void dm_audio_mute_set(int want){atomic_store(&muted,want!=0);}
void dm_audio_suspend(int want){if(atomic_exchange(&away,want!=0)==(want!=0))return;if(want)hush();post(GO);}
void dm_audio_reset(void){post(RESET);}                      // 系统的声音服务重启，旧单元全作废
void dm_audio_route_changed(void){atomic_store(&routed,now_ns());}      // 多数时候系统自己接过去，不用管；真断了由 clock_out 重开

// ---------- 出帧线程叫的 ----------
static uint64_t opened;
int dm_out_open(void){
    if(atomic_load(&line))return 0;
    const char *a=getenv("DM_AUDIO"),*m=getenv("DM_AUDIO_MUTE"),*d=getenv("DM_AUDIO_DUMP");real=a?atoi(a)!=0:TARGET_OS_IPHONE;SWAP(muted,-1,m&&atoi(m));
    if(d&&*d&&(dump=open(d,O_WRONLY|O_CREAT|O_TRUNC,0644))<0)LOG("audio: [RED] 存盘的文件打不开：%s",d);
    level=atomic_load(&muted)?0:RAMP;took=dispatch_semaphore_create(0);opened=now_ns();atomic_store(&fed,opened);if(!real)atomic_store(&phase,COLD);
    atomic_store(&line,dispatch_queue_create("声卡",NULL));if(real)post(GO);return 0;
}
int dm_out_room(void){
    unsigned stock=(atomic_load(&need)+FRAME-1)/FRAME*FRAME+2*FRAME;stock=stock<LEAST?LEAST:stock>MOST?MOST:stock;
    return (int)stock-(int)(atomic_load(&head)-atomic_load(&tail));
}
void dm_out_period(uint64_t *ns){*ns=period();}
static void clock_out(uint64_t now){                         // 该响着却 200 毫秒没来（刚换过耳机是 500），就自己按钟点扔，隔 1、2、4、8 秒重开一次。声卡一来就还回去
    static uint64_t mark;if(atomic_exchange(&taking,1))return;      // mark：扔到了哪个时刻
    const uint64_t at=atomic_load(&fed),swap=atomic_load(&routed);int p=atomic_load(&phase);
    if(p==RUN&&now>at+200*MS&&now>swap+500*MS&&SWAP(phase,RUN,COLD)){atomic_store(&tryAt,now+(swap&&now<swap+1000*MS?0:1000*MS));if(real&&atomic_load(&calls))LOG("audio: 声卡 %d 毫秒没来要，先按钟点走着",(int)((now-at)/MS));}
    p=atomic_load(&phase);static int red;                    // 换一次耳机、喇叭，系统自己就要停两百毫秒上下，不算事；一秒还没回来才报
    if(p==RUN)red=0;else if(p==COLD&&real&&!red&&!atomic_load(&away)&&atomic_load(&calls)&&now>at+1000*MS)red=1,LOG("audio: [RED] 声卡一秒没来要了，正在重开");
    if(p==STILL||p==COLD){
        if(!mark)mark=at+period();
        if(now>mark+100*MS)mark=now;                         // 整个程序被系统停过，不补
        if(now>mark)mark+=take(NULL,(unsigned)((now-mark)*RATE/(1000*MS)))*1000*MS/RATE;
    }else mark=0;
    atomic_store(&taking,0);
    if(p==RUN)atomic_store(&gap,1);
    else if(p==COLD&&real&&!atomic_load(&away)&&!atomic_load(&jobs)&&now>atomic_load(&tryAt)){const unsigned g=atomic_load(&gap);atomic_store(&gap,g<8?2*g:8);post(AGAIN);}
}
static void report(uint64_t now){
    static uint64_t told,seen;const uint64_t s=atomic_load(&shorts);if(!told)told=now;
    if(s!=seen&&now>opened+2000*MS)LOG("audio: [RED] 欠料，一共 %llu 次",(unsigned long long)s);      // 刚开的两秒里环还没备齐，不报
    seen=s;if(now<told+10000*MS)return;static int tens;if(tens++%6==0)dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{dm_room_tell();});
    const unsigned a=atomic_exchange(&lo,~0u),b=atomic_exchange(&hi,0);told=now;if(b)LOG("audio: 回调 %llu 次，一次 %u–%u 格，%llu underruns, %llu ms zero-padded",(unsigned long long)atomic_load(&calls),a,b,(unsigned long long)s,(unsigned long long)(atomic_load(&padded)*1000/RATE));      // 后半句真机的脚本认，别改字
}
int dm_out_wait(int ms){
    const int p=atomic_load(&phase),beat=(int)(period()/MS)+1;if((p==STILL||p==COLD)&&ms>beat)ms=beat;      // 按钟点扔的时候没人叫，自己照声卡的节拍醒
    dispatch_semaphore_wait(took,dispatch_time(DISPATCH_TIME_NOW,ms*(int64_t)MS));while(!dispatch_semaphore_wait(took,DISPATCH_TIME_NOW));
    const uint64_t now=now_ns();clock_out(now);report(now);return dm_out_room();
}
