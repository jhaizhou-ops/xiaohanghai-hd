// 出声口：一块声卡、一条总线（48 千赫两声道浮点），谁要出声就挂上来。底下直接走 WASAPI 共享模式；拔耳机、换默认声卡、改格式都自己重开，没有声卡时照样按钟点往下走。
// 另有 AudioUnit 那几个 C 接口，规则内核（hle_audio.c）的原版音乐音效从那里出来。这份不碰 Objective-C，内核单独也能链。
#define AV_INSIDE
#ifdef _WIN32
#define AV_SYS "av_win.inc"
#else
#define AV_SYS "../android/av_and.inc"
#endif
#define AV_PART 1
#include AV_SYS
#undef AV_PART
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <numeric>
#include <mutex>
#include <thread>
#include "av.h"
#include <mach/mach_time.h>
#include <dispatch/dispatch.h>
namespace av{
// ---------- 总线 ----------
static std::atomic<Source*> slot[96];static std::atomic<uint32_t> beat;static std::atomic<bool> up{false};static bool off;static std::atomic<uint64_t> tape{0};
static void mix(float *l,float *r,unsigned n,uint64_t at){beat.fetch_add(1);for(auto &s:slot)if(Source *p=s.load())p->pull(l,r,n,at);beat.fetch_add(1);}
static void run();
void enter(Source *s){static std::once_flag o;if(!off)std::call_once(o,[]{std::thread(run).detach();});for(auto &k:slot){Source *none=nullptr;if(k.compare_exchange_strong(none,s))return;}fprintf(stderr,"[声音] 同时出声的超过 %d 路，这一路没挂上\n",int(std::size(slot)));}
void leave(Source *s){for(auto &k:slot){Source *p=s;k.compare_exchange_strong(p,nullptr);}const uint32_t b=beat.load();if(b&1)while(beat.load()==b)std::this_thread::yield();}
extern "C" uint64_t port_ns(void);      // 纳秒。mach_absolute_time 照苹果芯片给的是 24 兆赫的格
uint64_t now(){return off?tape.load()*1000000000ull/RATE:port_ns();}
// ---------- 后台杂活 ----------
static void(*jobs[8])();static std::atomic<int> njobs;
void poke(){sys_poke();}
void chore(void(*f)()){static std::once_flag o;jobs[njobs.fetch_add(1)]=f;std::call_once(o,[]{std::thread([]{sys_name("声音杂活");for(;;){sys_heed();for(int i=0;i<njobs;i++)if(jobs[i])jobs[i]();}}).detach();});}
// ---------- 变采样率 ----------
static double bessel(double x){double s=1,t=1;for(int k=1;k<60;k++){t*=x/2/k;s+=t*t;}return s;}
void Src::set(double from,double to){const int64_t a=llround(from),b=llround(to),g=std::gcd(a,b);up=int(b/g);down=int(a/g);if(plain())return;const double w=.9*fmin(1,to/from),beta=8.9627;tab.resize(size_t(up)*32);
 for(int p=0;p<up;p++)for(int j=0;j<32;j++){const double t=31-j+double(p)/up-16,u=1-t*t/256,z=M_PI*w*t;tab[size_t(p)*32+j]=float(u<=0?0:w*(fabs(z)<1e-12?1:sin(z)/z)*bessel(beta*sqrt(u))/bessel(beta));}
 cap=128+int(ceil(512.*down/up));for(auto &b:buf)b.assign(cap,0);reset();}
void Src::reset(){for(auto &b:buf)std::fill(b.begin(),b.end(),0.f);q=have=31;ph=0;quiet=32;}
// ---------- 声卡 ----------
static std::atomic<int> period{0};static std::mutex named;static char title[256];static std::atomic<uint32_t> serial{0};static void told();
#define AV_PART 2
#include AV_SYS
#undef AV_PART
}
using namespace av;
extern "C" void av_offline(void){off=true;period=512;up=true;}
extern "C" void av_render(float *l,float *r,unsigned n){memset(l,0,n*4);memset(r,0,n*4);for(unsigned i=0;i<n;i+=MOST){const unsigned k=n-i<unsigned(MOST)?n-i:MOST;mix(l+i,r+i,k,now());tape+=k;}}
extern "C" int av_device(char *s,int n){if(s&&n>0){std::lock_guard<std::mutex> g(named);snprintf(s,n,"%s",title);}return up?period.load():0;}
// ---------- AudioUnit ----------
template<class F>struct Ear{F f;void *c;UInt32 p;};static std::mutex eg;static std::vector<Ear<AudioObjectPropertyListenerProc>> ears;
struct AvUnit:Source{
 AudioStreamBasicDescription in={RATE,kAudioFormatLinearPCM,kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked,8,1,8,2,32,0};AURenderCallbackStruct cb={};std::atomic<bool> on{false};bool ready=false;Src src;std::vector<uint8_t> raw;std::vector<float> two[2];double at=0;
 bool feed(float*const to[2],unsigned n,uint64_t t){      // 叫它给 n 格，摊成两路浮点
  AudioTimeStamp s={};s.mSampleTime=at;s.mHostTime=t;s.mRateScalar=1;s.mFlags=3;at+=n;AudioUnitRenderActionFlags f=0;AudioBufferList b={1,{{in.mChannelsPerFrame,n*in.mBytesPerFrame,raw.data()}}};memset(raw.data(),0,size_t(n)*in.mBytesPerFrame);if(cb.inputProc(cb.inputProcRefCon,&f,&s,0,n,&b)){memset(to[0],0,n*4);memset(to[1],0,n*4);return false;}
  const int ch=int(in.mChannelsPerFrame),k=ch>1;if(in.mFormatFlags&kAudioFormatFlagIsFloat){auto p=(const float*)raw.data();for(unsigned i=0;i<n;i++)to[0][i]=p[i*ch],to[1][i]=p[i*ch+k];}else{auto p=(const int16_t*)raw.data();for(unsigned i=0;i<n;i++)to[0][i]=p[i*ch]*(1/32768.f),to[1][i]=p[i*ch+k]*(1/32768.f);}return true;}
 void pull(float *l,float *r,unsigned n,uint64_t t)override{for(unsigned m=0;m<n;){const unsigned k=n-m<512?n-m:512;float *to[2]={two[0].data(),two[1].data()};if(src.plain())feed(to,k,t);else src.run(to,k,2,[&](float*const *w,unsigned c){return feed(w,c,t);});for(unsigned i=0;i<k;i++)l[m+i]+=to[0][i],r[m+i]+=to[1][i];m+=k;t+=k*1000000000ull/RATE;}}};
namespace av{static void told(){if(serial<2)return;dispatch_async_f(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),0,[](void*){std::vector<Ear<AudioObjectPropertyListenerProc>> v;{std::lock_guard<std::mutex> g(eg);v=ears;}for(auto &e:v){AudioObjectPropertyAddress a={e.p,kAudioObjectPropertyScopeGlobal,0};e.f(1,1,&a,e.c);}});}}
#define DEV 100u
static AvUnit *const kind=(AvUnit*)1;
static int span(){static std::once_flag o;if(!off)std::call_once(o,[]{static struct:Source{void pull(float*,float*,unsigned,uint64_t)override{}}none;enter(&none);leave(&none);});for(int i=0;i<100&&!up;i++)std::this_thread::sleep_for(std::chrono::milliseconds(10));const int p=period;return p?p:480;}      // 头一回问就把声卡开起来，好知道它一次要多少
AudioComponent AudioComponentFindNext(AudioComponent c,const AudioComponentDescription *d){return !c&&d->componentType==kAudioUnitType_Output?kind:nullptr;}
OSStatus AudioComponentInstanceNew(AudioComponent c,AudioUnit *u){*u=new AvUnit;return 0;}OSStatus AudioComponentInstanceDispose(AudioUnit u){AudioOutputUnitStop(u);delete u;return 0;}
OSStatus AudioUnitInitialize(AudioUnit u){const auto &f=u->in;const bool real=f.mFormatFlags&kAudioFormatFlagIsFloat;if(f.mFormatID!=kAudioFormatLinearPCM||!(f.mSampleRate>=8000&&f.mSampleRate<=192000)||f.mChannelsPerFrame<1||f.mChannelsPerFrame>2||f.mBitsPerChannel!=(real?32u:16u)||f.mBytesPerFrame!=f.mChannelsPerFrame*f.mBitsPerChannel/8||!u->cb.inputProc)return kAudioUnitErr_FormatNotSupported;
 u->src.set(f.mSampleRate,RATE);u->raw.resize(size_t(MOST)*f.mBytesPerFrame);for(auto &b:u->two)b.resize(512);u->ready=true;return 0;}
OSStatus AudioUnitUninitialize(AudioUnit u){AudioOutputUnitStop(u);u->ready=false;return 0;}
OSStatus AudioOutputUnitStart(AudioUnit u){if(!u->ready)return kAudioUnitErr_FailedInitialization;if(!u->on.exchange(true)){u->src.reset();enter(u);}return 0;}OSStatus AudioOutputUnitStop(AudioUnit u){if(u->on.exchange(false))leave(u);return 0;}
template<class T>static OSStatus give(void *d,UInt32 *n,const T &v){if(*n<sizeof v)return kAudioUnitErr_InvalidProperty;memcpy(d,&v,sizeof v);*n=sizeof v;return 0;}
static const AudioStreamBasicDescription bus={RATE,kAudioFormatLinearPCM,kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked,8,1,8,2,32,0};
OSStatus AudioUnitGetProperty(AudioUnit u,UInt32 p,UInt32 s,UInt32 e,void *d,UInt32 *n){switch(p){case kAudioOutputUnitProperty_CurrentDevice:return give(d,n,AudioDeviceID(DEV));case kAudioUnitProperty_StreamFormat:return give(d,n,s==kAudioUnitScope_Output?bus:u->in);case kAudioDevicePropertyBufferFrameSize:return give(d,n,UInt32(span()));case kAudioDevicePropertyBufferFrameSizeRange:{const double k=span();return give(d,n,AudioValueRange{k,k});}}return kAudioUnitErr_InvalidProperty;}
OSStatus AudioUnitSetProperty(AudioUnit u,UInt32 p,UInt32 s,UInt32 e,const void *d,UInt32 n){switch(p){case kAudioUnitProperty_StreamFormat:if(n<sizeof u->in||u->ready)return kAudioUnitErr_InvalidProperty;memcpy(&u->in,d,sizeof u->in);return 0;case kAudioUnitProperty_SetRenderCallback:memcpy(&u->cb,d,sizeof u->cb);return 0;case kAudioDevicePropertyBufferFrameSize:return *(const UInt32*)d==UInt32(span())?0:kAudioUnitErr_InvalidProperty;case kAudioOutputUnitProperty_CurrentDevice:return *(const AudioDeviceID*)d==DEV?0:kAudioUnitErr_InvalidProperty;}return kAudioUnitErr_InvalidProperty;}
OSStatus AudioUnitAddPropertyListener(AudioUnit,UInt32,AudioUnitPropertyListenerProc,void*){return 0;}OSStatus AudioUnitRemovePropertyListenerWithUserData(AudioUnit,UInt32,AudioUnitPropertyListenerProc,void*){return 0;}      // 总线的格式永远不变，没有什么要通知
OSStatus AudioObjectGetPropertyDataSize(AudioObjectID o,const AudioObjectPropertyAddress *a,UInt32,const void*,UInt32 *n){switch(a->mSelector){case kAudioHardwarePropertyDevices:case kAudioHardwarePropertyDefaultOutputDevice:*n=4;return 0;case kAudioObjectPropertyName:*n=sizeof(CFStringRef);return 0;case kAudioDevicePropertyStreamFormat:*n=sizeof bus;return 0;}return kAudioHardwareUnknownPropertyError;}
OSStatus AudioObjectGetPropertyData(AudioObjectID o,const AudioObjectPropertyAddress *a,UInt32,const void*,UInt32 *n,void *d){switch(a->mSelector){case kAudioHardwarePropertyDevices:case kAudioHardwarePropertyDefaultOutputDevice:span();return give(d,n,AudioDeviceID(DEV));case kAudioDevicePropertyStreamFormat:return give(d,n,bus);
 case kAudioObjectPropertyName:{char s[256];av_device(s,sizeof s);return give(d,n,CFStringCreateWithCString(0,*s?s:"没有声卡",kCFStringEncodingUTF8));}}return kAudioHardwareUnknownPropertyError;}
OSStatus AudioObjectAddPropertyListener(AudioObjectID,const AudioObjectPropertyAddress *a,AudioObjectPropertyListenerProc f,void *c){if(a->mSelector==kAudioDevicePropertyPreferredChannelLayout)return kAudioHardwareUnknownPropertyError;std::lock_guard<std::mutex> g(eg);if(a->mSelector==kAudioHardwarePropertyDefaultOutputDevice)ears.push_back({f,c,a->mSelector});return 0;}
OSStatus AudioObjectRemovePropertyListener(AudioObjectID,const AudioObjectPropertyAddress *a,AudioObjectPropertyListenerProc f,void *c){std::lock_guard<std::mutex> g(eg);for(size_t i=0;i<ears.size();i++)if(ears[i].f==f&&ears[i].c==c&&ears[i].p==a->mSelector){ears.erase(ears.begin()+i);break;}return 0;}
