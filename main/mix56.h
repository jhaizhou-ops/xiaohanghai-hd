#pragma once
#import <AVFAudio/AVFAudio.h>
#include "model/atlas41.h"
#include <atomic>
#include <memory>
#include <vector>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include "oak57.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
// Main thread is the sole producer. The CoreAudio callback owns the
// playheads, ramps, filters and delay lines. No allocations in render.
struct Mixer56 {
 static constexpr unsigned Hz=44100,N=55,Capacity=256;
 enum Cue {BowL,BowR,FireA,FireB,Wind,Gun=5,Return=9,Oak=10,Chain=14,Frame,Splash,Wash,Mast,Creak,Split,Founder,Vent,Deck,Prime,Steam,Canvas,Fly,Strain=48,Fracture=50,Clash=52,Steel,Roar};
 static constexpr unsigned gunKey(int gun,int take){const int type=Chart::heft(gun);return (type==0?5:24+4*type)+(take&3);}      // 声音库按炮的大小排
 Oak57 body[2];
 std::atomic<unsigned> hullState[2]{};
 Mixer56(){body[0].setup(false);body[1].setup(true);}
 void structure(int k,float x,float wet,float split){
    auto q=[](float a){return unsigned(std::clamp(a,0.f,1.f)*1023.f+.5f);};
    unsigned pan=unsigned(std::clamp(512.f+x*640.f,0.f,1023.f));
    hullState[k].store(pan|(q(wet)<<10)|(q(split)<<20),std::memory_order_relaxed);
 }
 // 十六位的原样指着文件，用到再换算，数和先换好的一样。锁在内存里：放声音的线程不能等硬盘。要用共享映射，私有的一锁就算进程序占用
 struct Clip {struct{const int16_t *at=nullptr;size_t n=0;float operator[](size_t i)const{return at[i]/32768.f;}size_t size()const{return n;}} pcm;} bank[N];
 void *book=MAP_FAILED;size_t bookSize=0;std::vector<int16_t> spare;
 ~Mixer56(){if(book!=MAP_FAILED)munmap(book,bookSize);}
 Mixer56(const Mixer56&)=delete;
 struct Note {unsigned key,delay;float gain,pan,pitch,brightness;int hull;float send;};
 struct Slot {Note note;float head=0,y=0,left=0,right=0;bool active=false;};
 struct Bed {float l=0,r=0,dl=0,dr=0;unsigned at=0;};
 Slot slots[48]{};
 Bed beds[5]{};
 Note queue[Capacity]{};
 static_assert(std::atomic<unsigned>::is_always_lock_free);
 alignas(64) std::atomic<unsigned> sent{0},read{0},resetAt{0},generation{0},callbacks{0},drops{0};
 std::atomic<unsigned> bed[5]{};
 unsigned seen=0,maxLive=0;
 float tailL[8192]{},tailR[8192]{},envelope=0;unsigned write=0;
 bool silent=false;
 bool load(const char *file="model/duel57.pcm"){
   const int f=open(file,O_RDONLY);if(f<0)return false;
   struct stat s;if(!fstat(f,&s)&&s.st_size>12)book=mmap(nullptr,bookSize=size_t(s.st_size),PROT_READ,MAP_SHARED,f,0);close(f);if(book==MAP_FAILED)return false;
   auto *p=static_cast<const char*>(book);size_t at=12;unsigned h[3];memcpy(h,p,12);if(h[0]!=0x53454138||h[1]!=Hz||h[2]!=N)return false;
   for(auto &c:bank){
      unsigned n;if(at+4>bookSize)return false;memcpy(&n,p+at,4);at+=4;
      if(n<1024||n>Hz*32||at+2*size_t(n)>bookSize)return false;
      c.pcm.at=reinterpret_cast<const int16_t*>(p+at);c.pcm.n=n;at+=2*size_t(n);
   }
   if(at!=bookSize)return false;
   if(mlock(book,bookSize)){                               // 锁不住就抄一份，也只有原来的一半
      spare.resize(bookSize/2);memcpy(spare.data(),p,bookSize);for(auto &c:bank)c.pcm.at=spare.data()+(c.pcm.at-reinterpret_cast<const int16_t*>(p));
      munmap(book,bookSize);book=MAP_FAILED;
   }
   return true;
 }
 void stop(){
    for(auto &b:bed)b.store(0);
    resetAt.store(sent.load());generation.fetch_add(1);
 }
 void ambience(unsigned i,float a,float b){
    auto q=[](float v){return unsigned(std::clamp(v,0.f,1.f)*65535.f+.5f);};
    bed[i].store(q(a)|(q(b)<<16),std::memory_order_relaxed);
 }
 bool play(unsigned key,float gain,float pan,float pitch=1,float delay=0,float bright=.88f,int hull=-1,float send=0.f){
    if(key>=N||hull>1||hull< -1)return false;
    unsigned j=sent.load(std::memory_order_relaxed);
    if(j-read.load(std::memory_order_acquire)>=Capacity){++drops;return false;}
    queue[j%Capacity]={key,unsigned(delay*Hz),gain,std::clamp(pan,-.84f,.84f),pitch,bright,hull,send};
    sent.store(j+1,std::memory_order_release);return true;
 }
 void render(float* left,float* right,unsigned n){
    for(unsigned i=0;i<n;i+=512)block(left+i,right+i,std::min(512u,n-i));
    ++callbacks;
 }
 void block(float* left,float* right,unsigned n){
    float force[2][512]{};bool driven[2]{};

    unsigned end=sent.load(std::memory_order_acquire);
    unsigned serial=generation.load();
    if(seen!=serial){
       seen=serial;read.store(resetAt.load());end=sent.load(std::memory_order_acquire);envelope=0;
       for(auto &s:slots)s.active=false;
       for(auto &b:beds)b=Bed{};
       for(auto &b:body)b.clear();
       std::fill_n(tailL,8192,0.f);std::fill_n(tailR,8192,0.f);
    }
    for(unsigned i=read.load();i!=end;++i){
       auto c=queue[i%Capacity];Slot *v=nullptr;
       for(auto &s:slots)if(!s.active){v=&s;break;}
       if(!v){++drops;continue;}
       *v=Slot{c,0,0,c.gain*sqrtf(1-c.pan),c.gain*sqrtf(1+c.pan),true};
    }
    read.store(end,std::memory_order_release);
    std::fill_n(left,n,0.f);std::fill_n(right,n,0.f);
    unsigned active=0;
    for(auto &v:slots)if(v.active){
       ++active;auto &c=v.note;
       auto &pcm=bank[c.key].pcm;
       unsigned start=std::min(n,c.delay);c.delay-=start;
       float *feed=c.hull<0?nullptr:force[c.hull];
       if(feed && start<n)driven[c.hull]=true;
       for(unsigned j=start;j<n;++j){
          unsigned a=unsigned(v.head);
          if(a+1>=pcm.size()){v.active=false;break;}
          float x=pcm[a]+(pcm[a+1]-pcm[a])*(v.head-a);
          v.head+=c.pitch;v.y+=(x-v.y)*c.brightness;
          if(feed)feed[j]+=v.y*c.send*c.gain;
          left[j]+=v.y*v.left;right[j]+=v.y*v.right;
       }
    }
    for(int k=0;k<2;k++)
       body[k].process(left,right,force[k],n,hullState[k].load(std::memory_order_relaxed),driven[k]);
    maxLive=std::max(active,maxLive);
    for(unsigned k=0;k<5;k++){
       unsigned pair=bed[k].load(std::memory_order_relaxed);
       beds[k].dl=(pair&65535)/65535.f;beds[k].dr=(pair>>16)/65535.f;
    }
    for(unsigned j=0;j<n;j++){
       // Asymmetric first reflections and short diffuse return. Keep the
       // dry transients direct, and leave headroom for a second vent.
       unsigned a=write++&8191;
       float l=left[j],r=right[j];
       float x=tailR[(a-1643)&8191]+.51f*tailL[(a-3861)&8191];
       float y=tailL[(a-2027)&8191]+.48f*tailR[(a-4513)&8191];
       tailL[a]=l+.28f*x;tailR[a]=r+.28f*y;
       l+=.105f*x;r+=.105f*y;
       float peak=std::max(fabsf(l),fabsf(r));
       envelope=std::max(peak,envelope*.99985f);
       float duck=1.f/(1.f+envelope*.93f);
       for(unsigned k=0;k<5;k++){
          auto &b=beds[k];auto &pcm=bank[k].pcm;
          b.l+=.00032f*(b.dl-b.l);b.r+=.00032f*(b.dr-b.r);
          float f=pcm[b.at++]*duck;if(b.at==pcm.size())b.at=0;
          l+=b.l*f;r+=b.r*f;
       }
       float drive=1.04f/sqrtf(1.f+std::max(0.f,envelope-.57f)*.98f);
       auto limit=[&](float v){float t=fabsf(v*drive);
         return silent?0.f:copysignf(t<.66f?t:.66f+.27f*(1.f-.27f/(t-.39f)),v);};
       left[j]=limit(l);right[j]=limit(r);
    }
 }
};
