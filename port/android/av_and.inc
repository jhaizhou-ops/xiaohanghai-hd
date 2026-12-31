// av_out.cpp 里只属于安卓的那一份（AAudio，低延迟）；Windows 的在 port/gpu/av_win.inc，两边同名
#if AV_PART==1
#include <aaudio/AAudio.h>
#include <condition_variable>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static struct{std::mutex g;std::condition_variable c;bool rung=false;}bell;
static void sys_poke(){{std::lock_guard<std::mutex> l(bell.g);bell.rung=true;}bell.c.notify_one();}static void sys_heed(){std::unique_lock<std::mutex> l(bell.g);bell.c.wait(l,[]{return bell.rung;});bell.rung=false;}
static void sys_name(const char *n){extern int a_thread_name(const char*) __asm__("pthread_setname_1");a_thread_name(n);}
#elif AV_PART==2
// 系统来要多少就现混多少，在它给的那条高优先级线程上。拔耳机、连蓝牙、别的程序抢走，流会断：重开一条。没有声卡时照样按钟点往下走
static std::atomic<bool> lost{false};static bool hush;static FILE *tape_;
static aaudio_data_callback_result_t want(AAudioStream *s,void*,void *to,int32_t n){
 static float l[MOST],r[MOST];auto f=(float*)to;int64_t at=0,when=0;const int64_t wrote=AAudioStream_getFramesWritten(s);uint64_t t=port_ns();if(AAudioStream_getTimestamp(s,CLOCK_MONOTONIC,&at,&when)==AAUDIO_OK)t=std::max<int64_t>(t,when+(wrote-at)*1000000000ll/RATE);      // 这一段第一格几时从喇叭里出来
 for(int k=0;k<n;k+=MOST){const unsigned m=std::min(n-k,int(MOST));memset(l,0,m*4);memset(r,0,m*4);mix(l,r,m,t+k*1000000000ull/RATE);if(tape_)for(unsigned i=0;i<m;i++){const short q[2]={short(fmax(-1,fmin(1,l[i]))*32767),short(fmax(-1,fmin(1,r[i]))*32767)};fwrite(q,4,1,tape_);}if(hush)memset(f+2*k,0,m*8);else for(unsigned i=0;i<m;i++)f[2*(k+i)]=l[i],f[2*(k+i)+1]=r[i];}
 return AAUDIO_CALLBACK_RESULT_CONTINUE;}
static void broke(AAudioStream*,void*,aaudio_result_t e){fprintf(stderr,"[声音] 出声口断了：%s\n",AAudio_convertResultToText(e));lost=true;}
static AAudioStream *open(){
 AAudioStreamBuilder *b=0;if(AAudio_createStreamBuilder(&b)!=AAUDIO_OK)return 0;AAudioStreamBuilder_setDirection(b,AAUDIO_DIRECTION_OUTPUT);AAudioStreamBuilder_setSharingMode(b,AAUDIO_SHARING_MODE_SHARED);AAudioStreamBuilder_setPerformanceMode(b,AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);AAudioStreamBuilder_setUsage(b,AAUDIO_USAGE_GAME);
 AAudioStreamBuilder_setFormat(b,AAUDIO_FORMAT_PCM_FLOAT);AAudioStreamBuilder_setChannelCount(b,2);AAudioStreamBuilder_setSampleRate(b,RATE);AAudioStreamBuilder_setDataCallback(b,want,0);AAudioStreamBuilder_setErrorCallback(b,broke,0);AAudioStream *s=0;const auto e=AAudioStreamBuilder_openStream(b,&s);AAudioStreamBuilder_delete(b);if(e!=AAUDIO_OK){static int told;if(!told++)fprintf(stderr,"[声音] 打不开出声口：%s\n",AAudio_convertResultToText(e));return 0;}
 const int g=AAudioStream_getFramesPerBurst(s);AAudioStream_setBufferSizeInFrames(s,g*2);period=g;return s;}
static void run(){
 sys_name("出声");hush=getenv("SILENT")||getenv("HUSH");tape_=hush&&getenv("TAPE")?fopen(getenv("TAPE"),"wb"):nullptr;static float l[MOST],r[MOST];
 for(;;){lost=false;AAudioStream *s=open();if(!s)period=480;serial++;up=true;told();
  if(s&&AAudioStream_requestStart(s)==AAUDIO_OK){int late=0;while(!lost){usleep(500000);const int x=AAudioStream_getXRunCount(s);if(x>late){late=x;const int g=AAudioStream_getFramesPerBurst(s),c=AAudioStream_getBufferSizeInFrames(s);if(c<g*6)AAudioStream_setBufferSizeInFrames(s,c+g);}}}      // 断过一次就多备一段
  else{uint64_t t=port_ns();for(int i=0;i<100;i++){memset(l,0,480*4);memset(r,0,480*4);mix(l,r,480,t);t+=10000000;const uint64_t n=port_ns();if(t>n)usleep((t-n)/1000);}}
  if(s)AAudioStream_close(s);usleep(50000);}
}
#endif
