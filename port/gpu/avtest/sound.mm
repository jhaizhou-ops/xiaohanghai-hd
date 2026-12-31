// 声音对数：同一份源码，Mac 用苹果的 AVFAudio，Windows 用 port/gpu/av*.mm 的替身。引擎都走手动渲染，一格格比；放音器不能离线取，比它报的位置和状态（Mac 上只放一段全零的文件，不出声）。
// sound <落盘目录> <main 目录>。av.py 对音 负责比
#import <AVFoundation/AVFoundation.h>
#import <AudioToolbox/AudioToolbox.h>
#import <Foundation/Foundation.h>
#include <atomic>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include <unistd.h>
#include "melee/ear.h"
#include "melee/foley.h"
extern "C" {
#include "play/crest/sound.h"
}
#ifdef _WIN32
static void nap(double t){float l[480],r[480];for(int i=0;i<int(t*100+.5);i++)av_render(l,r,480);usleep(20000);}
#else
static void nap(double t){[NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:t]];}
#endif
namespace bout{std::array<int,2> marks(const Man&){return {};}}      // 配音那份只在整局排声时用它，这里走不到
static std::string dir,home;static FILE *say;
static void save(const char *n,const std::vector<float> &v){FILE *f=fopen((dir+"/"+n+".f32").c_str(),"wb");fwrite(v.data(),4,v.size(),f);fclose(f);}
static float noise(int i,int c){uint32_t x=uint32_t(i*2+c)*2654435761u+12345;x^=x>>15;x*=2246822519u;x^=x>>13;return float(int32_t(x)/2147483648.*.5);}
typedef float(^Fill)(int c,int i);
static AVAudioPCMBuffer *buf(double r,int ch,int n,Fill f){AVAudioPCMBuffer *b=[[AVAudioPCMBuffer alloc]initWithPCMFormat:[[AVAudioFormat alloc]initStandardFormatWithSampleRate:r channels:ch] frameCapacity:n];b.frameLength=n;for(int c=0;c<ch;c++)for(int i=0;i<n;i++)b.floatChannelData[c][i]=f(c,i);return b;}
static AVAudioFormat *fmt(double r,int c){return [[AVAudioFormat alloc]initStandardFormatWithSampleRate:r channels:c];}
struct Rig{AVAudioEngine *e=[AVAudioEngine new];AVAudioPCMBuffer *o;std::vector<float> v;
 Rig(double sr){NSError *x=nil;if(![e enableManualRenderingMode:AVAudioEngineManualRenderingModeOffline format:fmt(sr,2) maximumFrameCount:4096 error:&x])NSLog(@"%@",x);o=[[AVAudioPCMBuffer alloc]initWithPCMFormat:e.manualRenderingFormat frameCapacity:4096];}
 AVAudioPlayerNode *node(double r,int c){AVAudioPlayerNode *p=[AVAudioPlayerNode new];[e attachNode:p];[e connect:p to:e.mainMixerNode format:fmt(r,c)];return p;}
 void on(){NSError *x=nil;if(![e startAndReturnError:&x])NSLog(@"%@",x);}
 void run(int n,int slice=512){while(n>0){const int k=std::min(n,slice);NSError *x=nil;if([e renderOffline:k toBuffer:o error:&x])NSLog(@"没取出来 %@",x);for(int i=0;i<k;i++)v.push_back(o.floatChannelData[0][i]),v.push_back(o.floatChannelData[1][i]);n-=k;}}};
static std::vector<float> flat(AVAudioPCMBuffer *b){std::vector<float> v;const int c=int(b.format.channelCount);for(unsigned i=0;i<b.frameLength;i++)for(int s=0;s<c;s++)v.push_back(b.floatChannelData[s][i]);return v;}
static NSURL *url(const std::string &p){return [NSURL fileURLWithPath:@(p.c_str())];}
#ifdef _WIN32
#include <thread>
// 真声卡开着（送全零），几条线程同时造、放、停、跳、改音量、扔掉放音器和节点，看崩不崩、卡不卡
static int hammer(){if(!getenv("SILENT")){puts("要带 SILENT=1");return 2;}std::atomic<long> done{0},back{0};std::atomic<bool> stop{false};auto *back_=&back;std::vector<std::thread> all;const double t0=CACurrentMediaTime();static std::atomic<int> slow{0};
 for(int k=0;k<8;k++)all.emplace_back([&,k]{unsigned x=k*7919+1;auto r=[&](int n){x=x*1664525+1013904223;return int(x>>8)%n;};while(!stop)@autoreleasepool{const double a=CACurrentMediaTime();
   if(k<5){AVAudioPlayer *p=[[AVAudioPlayer alloc]initWithContentsOfURL:url(home+(r(2)?"/coasts/sailing/assets/report/horn.wav":"/play/homeport/sound/bell.m4a")) error:nil];p.numberOfLoops=r(3)-1;for(int i=0;i<12;i++){switch(r(7)){case 0:[p play];break;case 1:[p stop];break;case 2:p.currentTime=r(100)*.01;break;case 3:[p setVolume:r(10)*.1 fadeDuration:r(3)*.1];break;case 4:[p playAtTime:p.deviceCurrentTime+r(5)*.01];break;case 5:[p pause];break;default:usleep(r(4000));}(void)p.currentTime;(void)p.playing;}}
   else{AVAudioEngine *e=[AVAudioEngine new];AVAudioPlayerNode *n=[AVAudioPlayerNode new];[e attachNode:n];[e connect:n to:e.mainMixerNode format:fmt(r(2)?48000:44100,2)];[e startAndReturnError:nil];for(int i=0;i<12;i++){switch(r(6)){case 0:[n scheduleBuffer:buf(48000,2,1+r(3000),^float(int,int i){return .1f;}) atTime:nil options:r(3)?0:AVAudioPlayerNodeBufferLoops completionHandler:^{(*back_)++;}];break;case 1:[n play];break;case 2:[n stop];break;case 3:n.volume=r(10)*.1;break;case 4:e.mainMixerNode.outputVolume=r(10)*.1;break;default:usleep(r(4000));}}if(r(2))[e detachNode:n];}
   if(CACurrentMediaTime()-a>.5)slow++;done++;}});
 while(CACurrentMediaTime()-t0<10)usleep(100000);stop=true;for(auto &t:all)t.join();char n[256];printf("乱打 10 秒：声卡 %s，一次 %d 格，%ld 轮，回调 %ld 次，超过半秒的 %d 轮\n",n+0*av_device(n,256),av_device(n,256),done.load(),back.load(),slow.load());return 0;}
#endif
int main(int argc,char **argv){@autoreleasepool{
#ifdef _WIN32
 if(argc==2){home=argv[1];return hammer();}
#endif
 dir=argv[1];home=argv[2];say=fopen((dir+"/say.txt").c_str(),"wb");
#ifdef _WIN32
 av_offline();
#endif
 Fill two=^float(int c,int i){return noise(i,c);};Fill one=^float(int c,int i){return noise(i,0);};
 {Rig g(48000);auto p=g.node(48000,2);g.on();[p scheduleBuffer:buf(48000,2,9000,two) completionHandler:nil];[p play];g.run(10000,480);save("直通",g.v);}
 for(int s:{480,512,100,1024}){Rig g(48000);auto p=g.node(48000,2);g.on();[p scheduleBuffer:buf(48000,2,30000,two) completionHandler:nil];p.volume=.8;[p play];g.run(2000,s);p.volume=.3;g.run(3000,s);p.volume=1.4;g.run(300,s);p.volume=0;g.run(4000,s);g.e.mainMixerNode.outputVolume=.5;p.volume=1;g.run(4000,s);g.e.mainMixerNode.outputVolume=0;g.run(3000,s);save(("音量渐变段长"+std::to_string(s)).c_str(),g.v);}
 {Rig g(44100);auto p=g.node(44100,2);g.on();[p scheduleBuffer:buf(44100,2,9000,two) completionHandler:nil];[p play];g.run(1000);p.volume=.5;g.run(4000);save("音量渐变44100",g.v);}
 for(int c:{1,2}){Rig g(48000);auto p=g.node(48000,c);g.on();[p scheduleBuffer:buf(48000,c,40000,c==1?one:two) completionHandler:nil];[p play];for(float x:{0.f,.25f,-.6f,1.f,-1.f,.01f,0.f}){p.pan=x;g.run(4000);}save(c==1?"声像单声道":"声像立体声",g.v);}
 {Rig g(48000);auto p=g.node(48000,2);g.on();[p scheduleBuffer:buf(48000,2,3001,two) atTime:nil options:0 completionHandler:nil];[p scheduleBuffer:buf(48000,2,1777,^float(int c,int i){return noise(i+9999,c);}) atTime:nil options:AVAudioPlayerNodeBufferLoops completionHandler:nil];[p play];g.run(12000);[p stop];g.run(1000);[p scheduleBuffer:buf(48000,2,500,two) completionHandler:nil];[p play];g.run(2000);save("引子接循环再停再放",g.v);}
 {Rig g(48000);auto p=g.node(48000,2);g.on();[p scheduleBuffer:buf(48000,2,900,two) atTime:[AVAudioTime timeWithSampleTime:1234 atRate:48000] options:0 completionHandler:nil];[p scheduleBuffer:buf(48000,2,900,two) atTime:[AVAudioTime timeWithSampleTime:2500 atRate:24000] options:0 completionHandler:nil];[p play];g.run(8000);[p stop];[p scheduleBuffer:buf(48000,2,700,two) completionHandler:nil];[p playAtTime:[AVAudioTime timeWithSampleTime:9100 atRate:48000]];g.run(3000);save("定点",g.v);}
 {Rig g(48000);auto p=g.node(48000,2);g.on();[p scheduleBuffer:buf(48000,2,5000,two) completionHandler:nil];[p play];g.run(1000,300);[p pause];g.run(700,300);[p play];g.run(5000,300);save("暂停再放",g.v);}
 {Rig g(48000);auto p=g.node(48000,2);g.on();[p scheduleBuffer:buf(48000,2,700,two) atTime:nil options:AVAudioPlayerNodeBufferLoops completionHandler:nil];[p play];g.run(1000);[p scheduleBuffer:buf(48000,2,900,^float(int c,int i){return noise(i+500,c);}) atTime:nil options:AVAudioPlayerNodeBufferInterruptsAtLoop completionHandler:nil];usleep(200000);g.run(3000);save("圈尾打断",g.v);}
 for(auto [a,b]:{std::pair<int,int>{44100,48000},{48000,44100},{22050,48000},{24000,48000}}){Rig g(b);auto p=g.node(a,2);g.on();[p scheduleBuffer:buf(a,2,20000,^float(int c,int i){return noise(i/3,c)*.6f+.3f*sinf(i*(c?.21f:.034f));}) completionHandler:nil];[p play];g.run(24000);save(("变采样率"+std::to_string(a)+"到"+std::to_string(b)).c_str(),g.v);}
 {Rig g(48000);auto p=g.node(48000,2),q=g.node(48000,1),r=g.node(44100,2);g.on();[p scheduleBuffer:buf(48000,2,9000,two) completionHandler:nil];[q scheduleBuffer:buf(48000,1,9000,one) completionHandler:nil];[r scheduleBuffer:buf(44100,2,9000,^float(int c,int i){return .4f*sinf(i*.05f);}) completionHandler:nil];p.volume=.5;q.volume=.3;[p play];[q play];g.run(1000);[r play];q.volume=.9;g.run(12000);save("三路混音",g.v);}
 {Rig g(48000);__block int at=0,mode=0;AVAudioSourceNode *n=[[AVAudioSourceNode alloc]initWithFormat:fmt(48000,2) renderBlock:^OSStatus(BOOL *quiet,const AudioTimeStamp *t,AVAudioFrameCount k,AudioBufferList *b){if(b->mNumberBuffers!=2||b->mBuffers[1].mDataByteSize!=k*4)return -50;for(int c=0;c<2;c++)for(unsigned i=0;i<k;i++)((float*)b->mBuffers[c].mData)[i]=noise(at+i,c);at+=k;*quiet=mode==1;return mode==2?-1:0;}];[g.e attachNode:n];[g.e connect:n to:g.e.mainMixerNode format:fmt(48000,2)];g.on();g.run(2048);mode=1;g.run(1024);mode=0;g.run(1024);g.e.mainMixerNode.outputVolume=.25;g.run(2048);save("源节点",g.v);}
 {static std::atomic<int> n{0};Rig g(48000);auto p=g.node(48000,2);g.on();for(int k=0;k<5;k++)[p scheduleBuffer:buf(48000,2,400,two) completionHandler:^{n++;}];[p play];g.run(1000);usleep(200000);fprintf(say,"放到第 1000 格时叫了几回 %d\n",n.load());[p stop];g.run(512);usleep(200000);fprintf(say,"停了以后共叫几回 %d\n",n.load());}
 // 真文件
 for(const char *f:{"model/battle19.m4a","play/homeport/sound/bell.m4a","play/homeport/sound/work.m4a","melee/spell/sound/manuel0.clean.m4a","figure/art/gain.m4a","figure/art/rite.m4a","play/lantern/art/rain.m4a","figure/art/relic/bamboo.m4a","coasts/sailing/assets/report/horn.wav","play/lantern/art/step.wav","melee/sfx/sea.wav"}){NSError *e=nil;AVAudioFile *a=[[AVAudioFile alloc]initForReading:url(home+"/"+f) error:&e];if(!a){fprintf(say,"%s 打不开\n",f);continue;}AVAudioPCMBuffer *b=[[AVAudioPCMBuffer alloc]initWithPCMFormat:a.processingFormat frameCapacity:unsigned(a.length)];[a readIntoBuffer:b error:nil];std::string n=f;n=n.substr(n.rfind('/')+1);fprintf(say,"%s 长 %lld 读到 %u %.0f 赫 %u 路\n",n.c_str(),(long long)a.length,b.frameLength,a.processingFormat.sampleRate,a.processingFormat.channelCount);save(("解码 "+n).c_str(),flat(b));}
 {AVAudioFile *f=[[AVAudioFile alloc]initForReading:url(home+"/model/battle19.m4a") error:nil];const int from=545626,to=2832807;AVAudioPCMBuffer *ring=[[AVAudioPCMBuffer alloc]initWithPCMFormat:f.processingFormat frameCapacity:to-from];f.framePosition=from;fprintf(say,"读循环段 %d",int([f readIntoBuffer:ring error:nil]));fprintf(say," %u 之后停在 %lld\n",ring.frameLength,(long long)f.framePosition);AVAudioPCMBuffer *end=buf(48000,2,3000,^float(int c,int i){return ring.floatChannelData[c][ring.frameLength-3000+i];});
  Rig g(48000);auto p=g.node(48000,2);p.volume=.5;g.on();[p scheduleSegment:f startingFrame:from-6000 frameCount:6000 atTime:nil completionHandler:nil];[p scheduleBuffer:end atTime:nil options:0 completionHandler:nil];[p scheduleBuffer:ring atTime:nil options:AVAudioPlayerNodeBufferLoops completionHandler:nil];[p play];g.run(30000);save("海战曲引子接循环",g.v);}
 {ExtAudioFileRef f=nullptr;std::vector<float> o;const int e=ExtAudioFileOpenURL((__bridge CFURLRef)url(home+"/melee/spell/sound/lihua1.clean.m4a"),&f);AudioStreamBasicDescription d{48000,kAudioFormatLinearPCM,kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked,8,1,8,2,32,0};if(!e){ExtAudioFileSetProperty(f,kExtAudioFileProperty_ClientDataFormat,sizeof d,&d);for(;;){const size_t at=o.size();o.resize(at+65536);UInt32 n=32768;AudioBufferList b{1,{{2,65536*4,o.data()+at}}};if(ExtAudioFileRead(f,&n,&b))n=0;o.resize(at+n*2);if(!n)break;}ExtAudioFileDispose(f);}fprintf(say,"奥义配音 %d %zu\n",e,o.size());save("奥义配音",o);fprintf(say,"缺文件报错 %d\n",ExtAudioFileOpenURL((__bridge CFURLRef)url(home+"/没有.m4a"),&f)!=0);}
 // 单挑的混音、画布页的混音：游戏源码原样编进来
 {std::string why;const bool ok=foley::open(home+"/melee/sfx",&why);fprintf(say,"单挑素材 %d %s\n",ok,why.c_str());auto e=ear_open(false);std::vector<spar::Sound> s;s.push_back({.05,foley::swing('A',-.3,false,11),false});s.push_back({.30,foley::hit("clash",'B',.2,1,12),true});s.push_back({.62,foley::foot("lunge",.1,false,13),false});s.push_back({.80,foley::kneel(true,0,14),false});e->play(s);std::vector<float> v(2*96000);for(int i=0;i<96000;i+=480)e->pull(v.data()+2*i,480);save("单挑混音",v);
  }
 {crest_sounds((home+"/play/crest/art/sounds.pack").c_str());crest_sea(.4);std::vector<float> v;int16_t t[480*2];for(int i=0;i<200;i++){if(i==5)crest_sound(CS_FOLD,.8,1);if(i==30)crest_sound(CS_THUD,1,.9);if(i==50)crest_rub(.6,1);if(i==90)crest_rub(0,1);if(i==100)crest_sound(CS_CLOTH,.7,1.1);memset(t,0,sizeof t);crest_mix(0,t,480,2,.8f);for(auto x:t)v.push_back(x/32768.f);}crest_hush();save("画布页混音",v);}
 // 放音器
 {std::string z=dir+"/z.wav",y=dir+"/y.wav";for(int k=0;k<2;k++){FILE *f=fopen((k?y:z).c_str(),"wb");const uint32_t n=(k?24000:48000)*4,r=48000,br=r*4,tot=n+36,sz=16;const uint16_t h[]={1,2},b[]={4,16};fwrite("RIFF",1,4,f);fwrite(&tot,4,1,f);fwrite("WAVEfmt ",1,8,f);fwrite(&sz,4,1,f);fwrite(h,2,2,f);fwrite(&r,4,1,f);fwrite(&br,4,1,f);fwrite(b,2,2,f);fwrite("data",1,4,f);fwrite(&n,4,1,f);std::vector<char> q(n);fwrite(q.data(),1,n,f);fclose(f);}
  NSError *e=nil;AVAudioPlayer *n=[[AVAudioPlayer alloc]initWithContentsOfURL:url(dir+"/没有.wav") error:&e];fprintf(say,"缺文件 %d 有说法 %d\n",n==nil,e.localizedDescription!=nil);AVAudioPlayer *p=[[AVAudioPlayer alloc]initWithContentsOfURL:url(z) error:nil];
#define S(w) fprintf(say,"%s：在放 %d 位置 %.1f\n",w,int(p.playing),p.currentTime+.03)
  fprintf(say,"初：时长 %.3f 位置 %.3f 在放 %d 音量 %.2f 圈 %ld 路 %lu\n",p.duration,p.currentTime,int(p.playing),p.volume,long(p.numberOfLoops),(unsigned long)p.numberOfChannels);fprintf(say,"prepare %d ",int([p prepareToPlay]));S("");fprintf(say,"play %d ",int([p play]));fprintf(say,"在放 %d\n",int(p.playing));nap(.4);S("放了 .4");[p pause];S("暂停");nap(.2);S("暂停 .2 后");[p play];nap(.2);S("接着放 .2");[p stop];S("stop");[p play];nap(.1);S("再 play .1");p.currentTime=.8;fprintf(say,"设 .8 → %.2f 在放 %d\n",p.currentTime,int(p.playing));nap(.5);fprintf(say,"放完：在放 %d 位置 %.3f\n",int(p.playing),p.currentTime);p.currentTime=.3;fprintf(say,"停着设 .3 → %.3f\n",p.currentTime);[p play];nap(.2);S("play .2 后");[p stop];p.currentTime=5;fprintf(say,"设 5 → %.3f\n",p.currentTime);p.currentTime=-1;fprintf(say,"设 -1 → %.3f\n",p.currentTime);
  p.currentTime=0;fprintf(say,"定点 %d\n",int([p playAtTime:p.deviceCurrentTime+.5]));fprintf(say,"刚定完在放 %d\n",int(p.playing));nap(.3);fprintf(say,"到点前：在放 %d 位置 %.3f\n",int(p.playing),p.currentTime);nap(.4);S("到点后 .2");[p stop];
  AVAudioPlayer *q=[[AVAudioPlayer alloc]initWithContentsOfURL:url(y) error:nil];q.numberOfLoops=1;[q play];nap(.7);fprintf(say,"两圈：.7 后在放 %d 位置 %.1f 圈 %ld\n",int(q.playing),q.currentTime+.03,long(q.numberOfLoops));nap(.6);fprintf(say,"两圈放完：在放 %d 位置 %.2f\n",int(q.playing),q.currentTime);q.numberOfLoops=-1;[q play];nap(1.7);fprintf(say,"无限圈：1.7 后在放 %d\n",int(q.playing));q.volume=0;[q setVolume:.8 fadeDuration:.4];fprintf(say,"渐强刚起读音量 %.2f\n",q.volume);nap(.5);q.volume=3;fprintf(say,"设 3 → %.2f\n",q.volume);[q stop];}
#ifdef _WIN32
 // 放音器取样：苹果的取不出来，拿算得出的期望比（文件内容 × 音量，渐变是直线）
 {const std::string f=home+"/coasts/sailing/assets/report/horn.wav";AVAudioFile *a=[[AVAudioFile alloc]initForReading:url(f) error:nil];const int n=int(a.length);AVAudioPCMBuffer *b=[[AVAudioPCMBuffer alloc]initWithPCMFormat:a.processingFormat frameCapacity:n];[a readIntoBuffer:b error:nil];nap(.1);AVAudioPlayer *p=[[AVAudioPlayer alloc]initWithContentsOfURL:url(f) error:nil];p.numberOfLoops=1;p.volume=.5;const int N=2*n+4800;std::vector<float> l(N),r(N),want;[p playAtTime:p.deviceCurrentTime+.05];av_render(l.data(),r.data(),24000);[p setVolume:0 fadeDuration:.5];av_render(l.data()+24000,r.data()+24000,24000);p.volume=1;av_render(l.data()+48000,r.data()+48000,N-48000);double worst=0;int bad=0;const int c1=a.processingFormat.channelCount>1;
  for(int i=0;i<N;i++){const int k=i-2400;double g=i<24000?.5:i<48000?.5*(1-(i-24000)/24000.):fmin(1,(i-48000)/1200.);for(int s=0;s<2;s++){const double w=k<0||k>=2*n?0:b.floatChannelData[s&c1][k%n]*g,d=fabs(w-(s?r:l)[i]);worst=fmax(worst,d);bad+=d>1e-5;}}printf("放音器：定点、两圈、渐弱、改音量，共 %d 格，最大差 %.2e，超过 1e-5 的 %d 个；放完在放 %d\n",N,worst,bad,int(p.playing));}
 {setenv("SILENT","1",1);auto e=ear_open(true);std::vector<spar::Sound> s;s.push_back({.0,foley::swing('A',0,false,11),false});e->play(s);float l[4800],r[4800];av_render(l,r,4800);double m=0;for(int i=0;i<4800;i++)m=fmax(m,fabs(l[i]));printf("单挑起引擎：SILENT 时最响 %.4f",m);e.reset();unsetenv("SILENT");e=ear_open(true);s.push_back({.0,foley::swing('A',0,false,11),false});e->play(s);av_render(l,r,4800);m=0;for(int i=0;i<4800;i++)m=fmax(m,fabs(l[i]));printf("，平时最响 %.4f\n",m);}
#endif
 fclose(say);}return 0;}
