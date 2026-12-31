// 赌场接进游戏：一张桌子从坐下到散场。牌桌本身在 table.inc、parlor.inc 和各城的 .inc，和试玩程序是同一份。接口见 room.h。
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>
#import <CoreMedia/CoreMedia.h>
#include <pthread.h>
#include <stdatomic.h>
#include <mach-o/dyld.h>
#include "room.h"
#include "../../app/link.h"
static NSString *place(void){                               // main/play/casino 在哪：从程序往上找到 main，写法同 ui/logbook/canvas.h 的 near()
#if TARGET_OS_IPHONE
    NSString *at=NSFileManager.defaultManager.currentDirectoryPath;
#else
    char b[2048];uint32_t n=sizeof b;_NSGetExecutablePath(b,&n);const char *tree=getenv("HAILU_TREE");NSString *at=tree?@(tree):[[@(b) stringByResolvingSymlinksInPath] stringByDeletingLastPathComponent];
#endif
    while(at.length>1&&![NSFileManager.defaultManager fileExistsAtPath:[at stringByAppendingPathComponent:@"towns/navigation/fonts"]])at=at.stringByDeletingLastPathComponent;return [at stringByAppendingPathComponent:@"play/casino"];
}
static CasinoSeat seat;
static const char *home_name(void){return seat.home?seat.homeName:NULL;}      // 大本营那三个口子：坐下时抄一份，答应来家里的散场再记
static int home_guest(int who){return seat.guests>>who&1;}
static int home_invite(int who){if(!seat.home)return 0;seat.guests|=1ull<<who;seat.invited=who;return 1;}
#include "table.inc"
#include "parlor.inc"
#include "cities.inc"
static pthread_mutex_t door=PTHREAD_MUTEX_INITIALIZER;static _Atomic int showing,over,wantOut;static int tableNo,seated;static double t0_,lastAt,leaveAt;static id<MTLTexture> held_,away;static int need;      // held_ 屏幕上那一张；away 散场化开时另借一张；need 这一帧得重画
int casino_showing(void){return atomic_load(&showing);}
static _Atomic int whole;int casino_full(void){return atomic_load(&showing)==1&&atomic_load(&whole);}
int casino_over(void){return atomic_load(&over);}
void casino_leave(void){atomic_store(&wantOut,1);}
static _Atomic unsigned keyHits,keyHeld;
void casino_keys(unsigned hits,unsigned held){atomic_store(&keyHeld,held);if(hits)atomic_fetch_or(&keyHits,hits);}
// ---------- 声音：真录音，48 千赫单声道，一包 ----------
enum{EV=64,VOICES=20};static int16_t *pcm[NOISES*8];static uint32_t pcmLong[NOISES*8];static void *pcmAll;static struct{int k;float loud;}ev[EV];static _Atomic unsigned evs;
typedef struct{unsigned next;struct{const int16_t *s;uint32_t n,at;float g;}v[VOICES];}Mouth;static Mouth mouth[2];
static _Atomic double hushTill;static float tuneK=1;
static void hear(int k,int take,float loud){const unsigned n=atomic_load(&evs);ev[n%EV]=(typeof(ev[0])){k*8+take,loud};atomic_store(&evs,n+1);if(k==N_ROLL||k==N_GEM)atomic_store(&hushTill,clock_+1.8);}
static void soundsOpen(void){                              // 开过一次就留着：四兆多，散场时声音还没放完
    if(pcmAll)return;size_t n=0;pcmAll=pack_bytes([home stringByAppendingString:@"/art/sounds.pack"].fileSystemRepresentation,&n);if(!pcmAll){NSLog(@"[RED] 赌场缺素材 %@，这处会空着",@"art/sounds.pack");return;}const uint32_t *h=pcmAll;int16_t *p=(int16_t*)(h+NOISES*8);for(int i=0;i<NOISES*8;i++){pcm[i]=p;pcmLong[i]=h[i];p+=h[i];}
}
void casino_mix(int live,int16_t *to,unsigned n,unsigned ch,float gain){
    Mouth *q=mouth+!!live;const unsigned end=atomic_load(&evs);if(end-q->next>EV)q->next=end;for(;q->next!=end;q->next++){const typeof(ev[0]) e=ev[q->next%EV];if(!pcmLong[e.k])continue;int k=0;for(int i=0;i<VOICES;i++)if(!q->v[i].s){k=i;break;}q->v[k]=(typeof(q->v[0])){pcm[e.k],pcmLong[e.k],0,e.loud};}
    for(int k=0;k<VOICES;k++){typeof(q->v[0]) *v=q->v+k;if(!v->s)continue;for(unsigned i=0;i<n;i++){if(v->at>=v->n){v->s=NULL;break;}const float s=v->s[v->at++]*v->g*gain;for(unsigned c=0;c<ch&&c<2;c++){const float x=to[i*ch+c]+s;to[i*ch+c]=x>32767?32767:x<-32768?-32768:x;}}}
}
float casino_music(void){return atomic_load(&showing)!=1?1:tuneK*(clock_<atomic_load(&hushTill)?.4f:1);}   // 七首原来就响得不一样，都压到桌上的声音底下；揭晓前后再让一让
static const float TUNE[GAMBLERS+1]={[HAVANA]=.284f,[LONDON]=.174f,[VENICE]=.241f,[ELMINA]=.228f,[CALICUT]=.245f,[JAKARTA]=.19f,[OSAKA]=.239f,[GAMBLERS]=.24f};
// ---------- 坐下、散场 ----------
void casino_open(int table,const CasinoSeat *s){
    pthread_mutex_lock(&door);seat=*s;seat.invited=-1;tableNo=table;seated=0;gold=s->gold;month_=s->month;luck_=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);tuneK=TUNE[table];heard=hear;nNoise=0;atomic_store(&over,0);atomic_store(&wantOut,0);atomic_store(&keyHits,0);atomic_store(&keyHeld,0);keysHeld=0;atomic_store(&hushTill,0);atomic_store(&whole,0);atomic_store(&showing,1);pthread_mutex_unlock(&door);
}
void casino_shut(CasinoSeat *s){pthread_mutex_lock(&door);seat.gold=gold;if(tableNo!=CASINO_LAST&&seated&&!paid_&&him->state==GB_BETTING)him->month=sat0_?sat0_:-1;      // 只看了规矩、试打一把，没押过钱：这个月不算赌过
    if(tableNo==CASINO_LAST)seat.met=lsMet;*s=seat;atomic_store(&showing,2);leaveAt=0;pthread_mutex_unlock(&door);}
static float marginOf(const Screen *s){return fmaxf(s->w<2100?60:100,s->left+10);}
static float brimOf(const Screen *s){return s->strip?fmaxf(marginOf(s),s->right+8):marginOf(s);}      // 靠上的纸条、规矩那张纸右边让多少：折叠机展开，系统时间压着右上角的，让开它
static void sitDown(Screen s){                                  // 装画面、字体、声音，对手开口。几张大图加字体要二三十毫秒，不在上屏线程上等
    static NSString *const SITE[]={@"narvik",@"karibib",@"cod",@"montevideo",@"tahiti",@"hainan"};soundsOpen();
    if(tableNo==CASINO_LAST){lsHome=SITE[seat.site<0||seat.site>5?2:seat.site];lsHave=seat.have;lsMet=seat.met;sc.tall=2340;sc.top=520;tableSize(s.w,s.h);safe=marginOf(&s);brim=brimOf(&s);lsOpen();}else{clock_=since=until_=0;sc=CITIES[tableNo]->scene;tableSize(s.w,s.h);safe=marginOf(&s);brim=brimOf(&s);sit(CITIES[tableNo]);}
    if(tableNo==CASINO_LAST)ruleFit(LS_RULES,5,MIN(cW-2*safe,1560));else ruleFit(rules(),6,cW-brim-ruleLeft());
}
static _Atomic int laying;                                  // 摆桌子：1 后台正装着，2 装好了。装的时候这桌的东西只有后台碰，屏幕上还是酒馆
static void clean(void){atomic_store(&laying,0);shed(&held_,1);shed(&away,1);sceneShut();paperShut();}
static id<MTLTexture> sheet(int w,int h){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:PIX width:w height:h mipmapped:NO];d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;d.storageMode=MTLStorageModePrivate;return [dev newTextureWithDescriptor:d];}
static _Atomic int gpuMicro;
// 走一步：手指、牌局、他的动作，再看要画的和屏幕上那张一不一样
static void walk(const Screen *s,double now_,uint64_t pen,uint64_t tap_){
    const double b0=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)*1e-6;static int wasDown;static uint64_t wasAt;static double sawDown=-9;const float dt=lastAt?fmin(.05,now_-lastAt):1/60.f;if(!lastAt)wasDown=2;lastAt=now_;
    const double t=now_-t0_;veil=fmax(0,1-t/.45);if(veil<=0)shed(&tVeil,1);veil=easeS(veil);
    static float ww,hh,ll;if(ww!=s->w||hh!=s->h||ll!=s->left||sc.tall!=0||cW!=s->w){ww=s->w;hh=s->h;ll=s->left;if(cW!=s->w||cH!=s->h||!tLeaf)dirty_=1;tableSize(s->w,s->h);safe=marginOf(s);brim=brimOf(s);if(tableNo!=CASINO_LAST)piles();}
    if(!quit_){                                            // 说完再见、游戏线程还没来收的这几帧，只画不走
    // 手指：上屏线程自己看按没按着，快快点一下、两帧之间就抬起来的，由 tap 补；手指抬起来以后 tap 也会来一次，刚认过的那下不再算
    {const int d=pen>>63;const uint64_t at=pen&0xffffffff;const float x=(at>>16)/65535.f*s->w,y=(at&0xffff)/65535.f*s->h;if(wasDown==2){if(!d)wasDown=0;}      // 坐下以前就按着的那根手指不算
        else{if(d&&!wasDown){sawDown=t;touch(0,x,y,t);}else if(d&&at!=wasAt)touch(1,x,y,t);else if(!d&&wasDown)touch(2,x,y,t);if(!d&&tap_>>63&&t-sawDown>.6){const float a=(tap_>>16&0xffff)/65535.f*s->w,b=(tap_&0xffff)/65535.f*s->h;touch(0,a,b,t);touch(2,a,b,t);}wasDown=d;}wasAt=at;}
    if(atomic_exchange(&wantOut,0)){if(tableNo==CASINO_LAST)lsPress(asking_?K_STAY:K_LEAVE);else press(asking_?K_STAY:K_LEAVE);}
    {static int turns=-1;const int n=hand_turns();if(n!=turns){turns=n;pick=0;dirty_=1;}const unsigned b=atomic_exchange(&keyHits,0);keysHeld=atomic_load(&keyHeld);if(b&&keyed()&&!dirty_)key(b);}      // 换了用手的法子：提示重写，先不认选中了什么
    if(tableNo==CASINO_LAST)lsStep(t+.5,dt);else step(t,dt);
    }if(quit_)atomic_store(&over,1);
    static double laid;static int lays;if(dirty_){dirty_=0;const double a=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)*1e-6;paperDraw(0);laid+=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)*1e-6-a;lays++;}paperTake();      // 这里只排版，落笔在全应用共用的那支笔后头：两条线程同时画会互相染色
    const int fresh_=tableReady(t+(tableNo==CASINO_LAST?.5:0),0);need|=fresh_;
    static double cpu,most;static int frames,drawn;const double one=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)*1e-6-b0;cpu+=one;most=fmax(most,one);drawn+=need;if(++frames==300){pthread_mutex_lock(&leafLock);const double ink_=inkSpent;const int inks=inkCount;inkSpent=inkCount=0;pthread_mutex_unlock(&leafLock);NSLog(@"[赌场] 300 帧里重画 %d 帧，画一帧显卡 %.2f 毫秒；处理器每帧 %.2f 毫秒、最长 %.1f；排版 %d 回，一回 %.1f 毫秒；后台落笔 %d 回，一回 %.1f 毫秒",drawn,atomic_exchange(&gpuMicro,0)/1e3/fmax(1,drawn),cpu/300,most,lays,lays?laid/lays:0,inks,inks?ink_/inks:0);frames=lays=drawn=0;cpu=laid=most=0;}
}
int casino_still(const Screen *s,float density,double now_,uint64_t pen,uint64_t tap_){
    pthread_mutex_lock(&door);int still=0;if(atomic_load(&showing)==1&&seated&&held_&&(int)held_.width==(int)lroundf(s->w*density)&&(int)held_.height==(int)lroundf(s->h*density)){walk(s,now_,pen,tap_);still=!need;}else need=2;pthread_mutex_unlock(&door);return still;      // 2：这一步还没走，casino_draw 里补
}
id<MTLTexture> casino_draw(id<MTLCommandQueue> q,id<MTLLibrary> (^lib)(void),const Screen *s,float density,double now_,uint64_t pen,uint64_t tap_,id<MTLTexture> under){@autoreleasepool{
    if(!atomic_load(&showing))return under;pthread_mutex_lock(&door);
    static int kit;static id<MTLLibrary> kitLib;if(!kit){PIX=MTLPixelFormatRGBA8Unorm;home=place();brushQ=core_brush("casino");id<MTLLibrary> l=lib();if(l){kitLib=l;dev=q.device;queue=q;kit=1;tableSpent=^(id<MTLCommandBuffer> b){if(b.error)NSLog(@"[RED] 赌场画错 %@",b.error);atomic_fetch_add(&gpuMicro,(int)((b.GPUEndTime-b.GPUStartTime)*1e6));};}else{atomic_store(&showing,0);atomic_store(&over,1);pthread_mutex_unlock(&door);return under;}}
    const int w=lroundf(s->w*density),h=lroundf(s->h*density);
    if(atomic_load(&laying)==1){pthread_mutex_unlock(&door);return under;}
    if(atomic_load(&showing)==2){                          // 散场：最后一屏在酒馆上头化掉
        if(!leaveAt)leaveAt=now_;const float a=1-(now_-leaveAt)/.45f;if(a<=0||!held_){clean();atomic_store(&showing,0);pthread_mutex_unlock(&door);return under;}if(!away||(int)away.width!=w||(int)away.height!=h)away=sheet(w,h);
        id<MTLCommandBuffer> cb=[q commandBuffer];MTLRenderPassDescriptor *d=[MTLRenderPassDescriptor new];if(!tFat||(int)tFat.width!=w||(int)tFat.height!=h){tFat=target(w,h,PIX,1);tDeep=target(w,h,MTLPixelFormatDepth32Float,1);}d.colorAttachments[0].texture=tFat;d.colorAttachments[0].resolveTexture=away;d.colorAttachments[0].loadAction=MTLLoadActionDontCare;d.colorAttachments[0].storeAction=MTLStoreActionMultisampleResolve;d.depthAttachment.texture=tDeep;d.depthAttachment.loadAction=MTLLoadActionClear;d.depthAttachment.storeAction=MTLStoreActionDontCare;
        id<MTLRenderCommandEncoder> e=[cb renderCommandEncoderWithDescriptor:d];[e setDepthStencilState:dOff];[e setRenderPipelineState:pFade];const float one=1,k=easeS(a);[e setFragmentTexture:under atIndex:0];[e setFragmentBytes:&one length:4 atIndex:1];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];[e setFragmentTexture:held_ atIndex:0];[e setFragmentBytes:&k length:4 atIndex:1];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];[e endEncoding];[cb commit];pthread_mutex_unlock(&door);return away;
    }
    if(!seated){if(!atomic_load(&laying)){atomic_store(&laying,1);id<MTLLibrary> l=kitLib;kitLib=nil;const Screen at=*s;dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{@autoreleasepool{if(l)tableKit(dev,queue,l);sitDown(at);}atomic_store(&laying,2);});pthread_mutex_unlock(&door);return under;}
        atomic_store(&laying,0);t0_=now_;lastAt=0;seated=1;held_=nil;need=2;if(under){tVeil=target((int)under.width,(int)under.height,under.pixelFormat,0);id<MTLCommandBuffer> cb=[q commandBuffer];id<MTLBlitCommandEncoder> b=[cb blitCommandEncoder];[b copyFromTexture:under toTexture:tVeil];[b endEncoding];[cb commit];}}
    if(!held_||(int)held_.width!=w||(int)held_.height!=h){held_=sheet(w,h);need|=1;}      // 只要一张：同一条队列，下一张会等上一张送完屏
    if(need&2)walk(s,now_,pen,tap_);if(need){tableShow(held_,0);need=0;}atomic_store(&whole,1);
    id<MTLTexture> to=held_;pthread_mutex_unlock(&door);return to;
}}
