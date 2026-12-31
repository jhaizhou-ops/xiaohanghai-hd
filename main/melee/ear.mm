#import <AVFoundation/AVFoundation.h>
#include <algorithm>
#include <cmath>
#include <os/lock.h>
#include "ear.h"
#import "../app/view.h"
__asm__(".linker_option \"-framework\", \"AVFoundation\"");  // 用到它的程序不用另写
using namespace std;
namespace{
struct Mixer:Ear{
 struct Voice{vector<float> w;size_t at=0;long wait=0;float gain=1,to=1;bool hush=false;};
 vector<Voice> on,fresh;vector<float> sea;size_t tide=0;float duck=1,level=1,want=1,sink=1;bool gone=false;os_unfair_lock gate=OS_UNFAIR_LOCK_INIT;AVAudioEngine*engine=nil;
 void play(vector<spar::Sound>&s)override{vector<Voice> v;for(auto&q:s)v.push_back({std::move(q.wave),0,lround(q.at*foley::RATE),1,1,q.hush});s.clear();os_unfair_lock_lock(&gate);for(auto&q:v)fresh.push_back(std::move(q));os_unfair_lock_unlock(&gate);}
 void loud(float v)override{want=v;}
 void fade()override{gone=true;}
 void pull(float*o,int n)override{
  if(os_unfair_lock_trylock(&gate)){for(auto&q:fresh)on.push_back(std::move(q));fresh.clear();os_unfair_lock_unlock(&gate);}
  constexpr float R=foley::RATE;const float soft=exp(-1/(R*.012f)),back=1-exp(-1/(R*.35f)),out=exp(-1/(R*.09f));fill(o,o+2*n,0.f);
  for(int i=0;i<n;i++){
   for(size_t j=0;j<on.size();j++){auto&q=on[j];if(q.wait>0){q.wait--;continue;}if(!q.at&&q.hush){for(size_t k=0;k<on.size();k++)if(k!=j&&on[k].at>size_t(R*.1f))on[k].to=min(on[k].to,.3f);duck=.45f;}      // 快打时上一下的余音会糊住下一下，碰上的一刻把它掐下去
    if(q.at+1<q.w.size()){q.gain=q.to+(q.gain-q.to)*soft;o[2*i]+=q.w[q.at]*q.gain;o[2*i+1]+=q.w[q.at+1]*q.gain;q.at+=2;}}
   duck+=(1-duck)*back;level=want+(level-want)*soft;sink=gone?sink*out:1;const float b=duck;o[2*i]+=sea[tide]*b;o[2*i+1]+=sea[tide+1]*b;tide=tide+2<sea.size()?tide+2:0;
   for(int s=0;s<2;s++){float x=o[2*i+s];const float y=x*x;x/=sqrtf(sqrtf(1+y*y));o[2*i+s]=x*level*sink*.95f;}}      // 平时原样，快顶到头才往回收
  on.erase(remove_if(on.begin(),on.end(),[](auto&q){return q.at+1>=q.w.size();}),on.end());}
};
// 拿在演的人手里的一头。放下的时候把混音整个交给那条队伍：引擎先停，再放掉
struct Held:Ear{shared_ptr<Mixer> m;~Held(){auto *last=new shared_ptr<Mixer>(std::move(m));dispatch_async(sound_line(),^{@autoreleasepool{[(*last)->engine stop];(*last)->engine=nil;}delete last;});}
 void play(vector<spar::Sound>&s)override{m->play(s);}void loud(float v)override{m->loud(v);}void fade()override{m->fade();}void pull(float*o,int n)override{m->pull(o,n);}};
}
unique_ptr<Ear> ear_open(bool live,float sea){
 auto h=make_unique<Held>();auto m=h->m=make_shared<Mixer>();m->sea=foley::sea();for(float&x:m->sea)x*=sea;const size_t n=m->sea.size()/2,e=foley::RATE/2;for(size_t i=0;i<e;i++)for(int s=0;s<2;s++){const float u=float(i)/e;m->sea[2*i+s]=m->sea[2*i+s]*u+m->sea[2*(n-e+i)+s]*(1-u);}m->sea.resize(2*(n-e));      // 首尾叠半秒，接得上
 if(live)dispatch_async(sound_line(),^{@autoreleasepool{auto p=m.get();m->engine=[AVAudioEngine new];if(getenv("SILENT"))m->engine.mainMixerNode.outputVolume=0;auto f=[[AVAudioFormat alloc]initStandardFormatWithSampleRate:foley::RATE channels:2];auto node=[[AVAudioSourceNode alloc]initWithFormat:f renderBlock:^OSStatus(BOOL*,const AudioTimeStamp*,AVAudioFrameCount n,AudioBufferList*b){
   static thread_local vector<float> t;t.resize(2*n);p->pull(t.data(),int(n));auto l=(float*)b->mBuffers[0].mData,r=(float*)b->mBuffers[1].mData;for(UInt32 i=0;i<n;i++)l[i]=t[2*i],r[i]=t[2*i+1];return noErr;}];
  [m->engine attachNode:node];NSError*x=nil;[m->engine connect:node to:m->engine.mainMixerNode format:f];if(![m->engine startAndReturnError:&x])NSLog(@"单挑：没有声音 %@",x);stage_engine(m->engine);}});
 return h;}
