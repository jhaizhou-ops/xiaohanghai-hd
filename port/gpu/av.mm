// AVFAudio 的替身：引擎、放音节点、源节点、放音器、读声音文件。混音的规矩（音量怎么渐变、单声道怎么摆、变采样率用什么核）都照苹果实测的来，见 avtest/sound.mm。
// 出声那条线程上不加锁、不分配、不放东西：控制这边把话写在条子上推过去（av.h 的 Belt），用完的东西推回来由后台那条线程放掉
#define AV_INSIDE
#include "av.h"
#include <memory>
#include <mutex>
#include <condition_variable>
#include <set>
#include <string>
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
}
#include "av_in.h"
#include <dispatch/dispatch.h>
#pragma clang diagnostic ignored "-Weverything"
using namespace av;
extern "C" id objc_retain(id);extern "C" void objc_release(id);
#undef CFRetain
#undef CFRelease
CFTypeRef av_retain(CFTypeRef x){if(x)objc_retain((__bridge id)x);return x;}void av_release(CFTypeRef x){if(!x)return;if(*(const uint64_t*)x==0x53744331)CFRelease(x);else objc_release((__bridge id)x);}      // 头八个字节是 port/win/apple.c 里字符串的记号
// ---------- 读声音文件：m4a、wav ----------
struct Deck{
 AVFormatContext *f=0;AVCodecContext *c=0;AVPacket *p=av_packet_alloc();AVFrame *r=av_frame_alloc();double rate=0;int ch=0;int64_t lead=0,len=0,at=-1;bool aac=false;      // lead：开头编码器垫的那一截；at：下一个解出来的样本在文件里排第几，-1 不知道
 ~Deck(){av_frame_free(&r);av_packet_free(&p);avcodec_free_context(&c);avShut(&f);}
 static uint32_t b4(const uint8_t *p){return uint32_t(p[0])<<24|p[1]<<16|p[2]<<8|p[3];}
 // 真正有几个样本：剪辑表（elst）或 iTunes 那行记录（iTunSMPB）说了算，和苹果一样
 void trim(const char *path){const int h=::open(path,O_RDONLY|O_CLOEXEC);if(h<0)return;uint8_t k[16];int64_t o=0;std::vector<uint8_t> v;while(pread(h,k,16,o)==16){int64_t n=b4(k);if(n==1)n=int64_t(b4(k+8))<<32|b4(k+12);if(n<8)break;if(!memcmp(k+4,"moov",4)&&n<64<<20){v.resize(n);if(pread(h,v.data(),n,o)!=n)v.clear();break;}o+=n;}::close(h);
  double unit=0;const auto find=[&](const char *t,size_t from){for(size_t i=from;i+8<v.size();i++)if(!memcmp(&v[i],t,4))return i;return size_t(0);};if(const size_t i=find("mvhd",4))unit=b4(&v[i+4+(v[i+4]?20:12)]);
  if(const size_t i=find("elst",4);i&&unit&&!v[i+4]){for(uint32_t e=0;e<b4(&v[i+8])&&i+24+12*e<=v.size();e++){const int32_t from=int32_t(b4(&v[i+16+12*e]));if(from>=0){lead=from;len=llround(b4(&v[i+12+12*e])*rate/unit);return;}}}
  for(size_t i=8;i+60<v.size();i++)if(!memcmp(&v[i],"iTunSMPB",8)){for(size_t j=i+8;j+60<v.size()&&j<i+64;j++)if(!memcmp(&v[j]," 00000000 ",10)){unsigned a=0,b=0;unsigned long long n=0;if(sscanf((const char*)&v[j]," 00000000 %x %x %llx",&a,&b,&n)==3)lead=a,len=int64_t(n);return;}}}
 bool open(const char *path){static std::once_flag o;std::call_once(o,[]{av_log_set_level(AV_LOG_ERROR);});
  AVDictionary *d=0;av_dict_set(&d,"ignore_editlist","1",0);const int e=avOpen(&f,path,&d);av_dict_free(&d);if(e<0)return false;int s=-1;for(unsigned i=0;i<f->nb_streams;i++)if(f->streams[i]->codecpar->codec_type==AVMEDIA_TYPE_AUDIO)s=int(i);else f->streams[i]->discard=AVDISCARD_ALL;if(s)return false;      // 只有一路声音的文件
  auto q=f->streams[0]->codecpar;const AVCodec *k=avcodec_find_decoder(q->codec_id);if(!k)return false;c=avcodec_alloc_context3(k);avcodec_parameters_to_context(c,q);c->pkt_timebase=f->streams[0]->time_base;c->flags2|=AV_CODEC_FLAG2_SKIP_MANUAL;if(avcodec_open2(c,k,0)<0)return false;
  rate=q->sample_rate;ch=q->ch_layout.nb_channels;aac=q->codec_id==AV_CODEC_ID_AAC;if(ch<1||ch>2||f->streams[0]->time_base.den!=int(rate)||f->streams[0]->time_base.num!=1)return false;len=f->streams[0]->duration;if(aac)trim(path);return len>0;}
 template<class F>bool next(F put){for(;;){int e=avcodec_receive_frame(c,r);if(e==0){if(at<0)at=r->pts;put(at,r);at+=r->nb_samples;return true;}if(e!=AVERROR(EAGAIN))return false;e=av_read_frame(f,p);if(e<0)avcodec_send_packet(c,0);else{avcodec_send_packet(c,p);av_packet_unref(p);}}}
 // 从第 from 个样本起读 n 个，各声道分开放；回真读到几个
 int64_t read(int64_t from,int64_t n,float *const *to){
  n=from<0?0:n<len-from?n:len-from;if(n<=0)return 0;const int64_t a=lead+from,b=a+n;if(at<0||at>a||at<a-int64_t(rate)){avcodec_flush_buffers(c);at=-1;const int64_t want=a-(aac?3072:0);if(av_seek_frame(f,0,want>0?want:0,AVSEEK_FLAG_BACKWARD)<0)return 0;}
  int64_t got=0;while(got<n&&next([&](int64_t s,AVFrame *r){const int64_t i=s>a?s:a,j=s+r->nb_samples<b?s+r->nb_samples:b;if(j<=i)return;const int k=r->ch_layout.nb_channels;for(int q=0;q<ch;q++){float *o=to[q]+(i-a);const int64_t x=i-s,m=j-i;const int z=q<k?q:0;switch(r->format){
    case AV_SAMPLE_FMT_FLTP:memcpy(o,(float*)r->extended_data[z]+x,m*4);break;case AV_SAMPLE_FMT_S16:for(int64_t w=0;w<m;w++)o[w]=((int16_t*)r->data[0])[(x+w)*k+z]*(1/32768.f);break;case AV_SAMPLE_FMT_S32:for(int64_t w=0;w<m;w++)o[w]=float(((int32_t*)r->data[0])[(x+w)*k+z]*(1/2147483648.));break;case AV_SAMPLE_FMT_FLT:for(int64_t w=0;w<m;w++)o[w]=((float*)r->data[0])[(x+w)*k+z];break;default:fprintf(stderr,"[声音] 没见过的样本格式 %d\n",r->format);abort();}}got=j-a;}));
  if(got<n&&got>0&&n-got<=1024&&aac){for(int q=0;q<ch;q++)memset(to[q]+got,0,(n-got)*4);got=n;}return got;}      // 末尾差不到一帧的补静音，长度照文件说的
};
static NSError *grumble(NSString *what,NSURL *u){return [NSError say:[NSString stringWithFormat:@"%@ %@",what,u.path]];}
// ---------- 格式、缓冲、文件、时刻 ----------
@implementation AVAudioFormat{double r;AVAudioChannelCount c;}-(instancetype)initStandardFormatWithSampleRate:(double)a channels:(AVAudioChannelCount)b{r=a;c=b;return self;}-(double)sampleRate{return r;}-(AVAudioChannelCount)channelCount{return c;}@end
@implementation AVAudioPCMBuffer{@public AVAudioFormat *f;AVAudioFrameCount room,n;std::vector<float> d;float *ch[8];}-(instancetype)initWithPCMFormat:(AVAudioFormat*)a frameCapacity:(AVAudioFrameCount)k{f=a;room=k;d.resize(size_t(k)*a.channelCount);for(unsigned i=0;i<a.channelCount&&i<8;i++)ch[i]=d.data()+size_t(k)*i;return self;}-(AVAudioFormat*)format{return f;}-(AVAudioFrameCount)frameCapacity{return room;}-(AVAudioFrameCount)frameLength{return n;}-(void)setFrameLength:(AVAudioFrameCount)k{n=k<room?k:room;}-(float*const*)floatChannelData{return ch;}@end
@implementation AVAudioFile{std::unique_ptr<Deck> k;std::mutex g;AVAudioFormat *f;AVAudioFramePosition at;}-(instancetype)initForReading:(NSURL*)u error:(NSError**)e{k=std::make_unique<Deck>();if(!k->open(u.path.fileSystemRepresentation)){if(e)*e=grumble(@"声音读不出来",u);return nil;}f=[[AVAudioFormat alloc]initStandardFormatWithSampleRate:k->rate channels:k->ch];return self;}
-(AVAudioFormat*)processingFormat{return f;}-(AVAudioFramePosition)length{return k->len;}-(AVAudioFramePosition)framePosition{return at;}-(void)setFramePosition:(AVAudioFramePosition)p{at=p;}
-(BOOL)readIntoBuffer:(AVAudioPCMBuffer*)b error:(NSError**)e{return [self readIntoBuffer:b frameCount:b.frameCapacity error:e];}
-(BOOL)readIntoBuffer:(AVAudioPCMBuffer*)b frameCount:(AVAudioFrameCount)n error:(NSError**)e{std::lock_guard<std::mutex> l(g);const int64_t m=k->read(at,n<b.frameCapacity?n:b.frameCapacity,b.floatChannelData);b.frameLength=AVAudioFrameCount(m);at+=m;if(m<=0&&e)*e=[NSError say:@"读到头了"];return m>0;}@end
@implementation AVAudioTime{int64_t s;double r;uint64_t h;}+(instancetype)timeWithSampleTime:(AVAudioFramePosition)s atRate:(double)r{AVAudioTime *t=[self new];t->s=s;t->r=r;return t;}+(instancetype)timeWithHostTime:(uint64_t)h{AVAudioTime *t=[self new];t->h=h;return t;}+(uint64_t)hostTimeForSeconds:(NSTimeInterval)s{return uint64_t(s*1e9);}+(NSTimeInterval)secondsForHostTime:(uint64_t)t{return t*1e-9;}-(AVAudioFramePosition)sampleTime{return s;}-(double)sampleRate{return r;}-(uint64_t)hostTime{return h;}-(BOOL)hostTimeValid{return !r;}-(BOOL)sampleTimeValid{return r!=0;}@end
// ---------- 用完的东西交给后台 ----------
static Belt spent;static std::mutex tapesGate;struct Tape;static std::set<Tape*> tapes;static void sweep();
static void tidy(){static std::once_flag o;std::call_once(o,[]{chore(sweep);});}
// ---------- 引擎 ----------
struct Feed{double rate=RATE;int ch=2;std::atomic<float> vol{1},pan{0};virtual ~Feed(){}virtual bool fill(float *const to[2],unsigned n,uint64_t host,int64_t at)=0;};      // 回假：这段没声。at：引擎走到第几格（按节点自己的采样率）
struct Port{Feed *f=0;Src src;Ramp g[2];float own[2]={},all=1;bool fresh=true,panned=false,even=false;};
struct Graph:Source{
 std::atomic<Port*> port[64]={};std::atomic<float> vol{1};double rate=RATE;std::atomic<int64_t> at{0};float a[2][MOST];
 void pull(float *l,float *r,unsigned n,uint64_t host)override{const float master=vol,step=1.f/int(.025*rate);
  for(auto &q:port){Port *p=q.load();if(!p)continue;Feed *f=p->f;float *to[2]={a[0],a[1]};const double k=f->rate/rate;int64_t s=int64_t(at*k);
   const bool any=p->src.plain()?f->fill(to,n,host,s):p->src.run(to,n,f->ch,[&](float *const *w,unsigned m){const bool z=f->fill(w,m,host,s);s+=m;host+=uint64_t(m*1e9/f->rate);return z;});if(!any)continue;      // 没声时音量也停在原处不走，和苹果一样
   const float v=f->vol.load(),x=f->pan;float t[2]={v,v};if(x!=0)p->panned=true;if(f->ch==1){if(p->panned)t[0]*=cosf((x+1)*float(M_PI_4)),t[1]*=sinf((x+1)*float(M_PI_4));}else if(x!=0)t[x>0?0:1]*=1-fabsf(x);      // 单声道摆正中：没动过声像是原样，动过再摆回来是 0.707，苹果就是这样
   if(t[0]!=p->own[0]||t[1]!=p->own[1])p->even=false;else if(master!=p->all&&p->g[0].now==p->own[0]*p->all&&p->g[1].now==p->own[1]*p->all)p->even=true;p->own[0]=t[0];p->own[1]=t[1];p->all=master;
   for(int c=0;c<2;c++){Ramp &z=p->g[c];const float goal=t[c]*master;if(p->fresh)z.now=goal;float from,by;z.go(goal,step,n,p->even,from,by);const float *w=a[f->ch==1?0:c];float *o=c?r:l;unsigned i=0;if(by)for(;i<unsigned(z.left);i++)o[i]+=w[i]*(from+by*i);if(const float e=z.now;e!=0)for(;i<n;i++)o[i]+=w[i]*e;}p->fresh=false;}
  at+=n;}
};
@interface AVAudioNode(){@public Port *port;__unsafe_unretained AVAudioEngine *home;}-(Feed*)feed;@end
@implementation AVAudioNode -(Feed*)feed{return nullptr;}@end
@interface AVAudioMixerNode(){@public Graph *g;}@end
@implementation AVAudioMixerNode -(float)outputVolume{return g->vol;}-(void)setOutputVolume:(float)v{g->vol=v;}@end
struct Block:Feed{AVAudioSourceNodeRenderBlock b;struct{UInt32 n;AudioBuffer b[2];}list;double at=0;
 bool fill(float *const to[2],unsigned n,uint64_t host,int64_t)override{BOOL quiet=NO;AudioTimeStamp s={};s.mSampleTime=at;s.mHostTime=host;s.mRateScalar=1;s.mFlags=3;at+=n;list.n=ch;for(int c=0;c<ch;c++)list.b[c]={1,n*4,to[c]};const OSStatus e=b(&quiet,&s,n,(AudioBufferList*)&list);return !e&&!quiet;}};
@implementation AVAudioSourceNode{Block k;}-(instancetype)initWithFormat:(AVAudioFormat*)f renderBlock:(AVAudioSourceNodeRenderBlock)b{k.rate=f.sampleRate;k.ch=f.channelCount;k.b=[b copy];return self;}-(Feed*)feed{return &k;}-(float)volume{return k.vol;}-(void)setVolume:(float)v{k.vol=v;}-(float)pan{return k.pan;}-(void)setPan:(float)v{k.pan=v;}@end
// ---------- 放音节点 ----------
enum{SCHED,PLAY,PAUSE,STOP};
struct Note:Link{int kind=SCHED;AVAudioPCMBuffer *b=nil;AVAudioNodeCompletionHandler done=nil;float *const *d=0;int ch=0;int64_t n=0,pos=0,when=-1;bool loop=false,cut=false,edge=false;uint64_t host=0;Note *after=0;~Note(){if(done)done();}};      // when：排在放音开始后的第几格，-1 接着上一段
struct Deckhand:Feed{      // 出声线程这头的状态，只有它碰
 Belt slips;Note *head=0,**tail=&head;bool playing=false;int64_t t=0;uint64_t host=0;int64_t from=-1;std::atomic<bool> want{false};
 ~Deckhand(){obey(0);clear();while(Link *l=slips.pop())delete l;}
 void drop(Note *n){spent.push(n);poke();}void shift(){Note *n=head;head=n->after;if(!head)tail=&head;drop(n);}void clear(){while(head)shift();}
 void obey(int64_t){while(Link *l=slips.pop()){auto n=(Note*)l;switch(n->kind){case SCHED:if(n->cut&&!n->edge)clear();n->after=0;*tail=n;tail=&n->after;continue;case PLAY:playing=true;host=n->host;from=n->when;break;case PAUSE:playing=false;break;case STOP:playing=false;t=0;host=0;from=-1;clear();break;}drop(n);}}
 bool fill(float *const to[2],unsigned n,uint64_t now,int64_t at)override{
  obey(at);if(!playing)return false;unsigned i=0;if(host||from>=0){const int64_t lead=host?(host>now?int64_t((host-now)*rate/1e9+.5):0):from-at;if(lead>=int64_t(n))return false;host=0;from=-1;i=lead>0?unsigned(lead):0;for(int c=0;c<ch;c++)memset(to[c],0,i*4);}
  bool any=false;while(i<n){Note *b=head;if(!b)break;int64_t k=n-i;if(b->when>t){k=k<b->when-t?k:b->when-t;for(int c=0;c<ch;c++)memset(to[c]+i,0,k*4);i+=k;t+=k;continue;}b->when=-1;
   const int64_t left=b->n-b->pos;k=k<left?k:left;for(int c=0;c<ch;c++)memcpy(to[c]+i,b->d[c<b->ch?c:0]+b->pos,k*4);any=any||k>0;i+=k;t+=k;b->pos+=k;if(b->pos==b->n){if(b->loop&&b->n&&!(b->after&&b->after->edge))b->pos=0;else shift();}}
  if(i<n){for(int c=0;c<ch;c++)memset(to[c]+i,0,(n-i)*4);t+=n-i;}return any;}
};
@implementation AVAudioPlayerNode{Deckhand k;}
-(Feed*)feed{return &k;}-(float)volume{return k.vol;}-(void)setVolume:(float)v{k.vol=v;}-(float)pan{return k.pan;}-(void)setPan:(float)v{k.pan=v;}-(BOOL)isPlaying{return k.want;}
-(void)say:(int)w at:(AVAudioTime*)t{tidy();auto n=new Note;n->kind=w;if(t){if(t.sampleTimeValid)n->when=int64_t(t.sampleTime*(k.rate/t.sampleRate));else n->host=t.hostTime;}k.want=w==PLAY;k.slips.push(n);}
-(void)play{[self say:PLAY at:nil];}-(void)playAtTime:(AVAudioTime*)t{[self say:PLAY at:t];}-(void)pause{[self say:PAUSE at:nil];}-(void)stop{[self say:STOP at:nil];}
-(void)scheduleBuffer:(AVAudioPCMBuffer*)b completionHandler:(AVAudioNodeCompletionHandler)h{[self scheduleBuffer:b atTime:nil options:0 completionHandler:h];}
-(void)scheduleBuffer:(AVAudioPCMBuffer*)b atTime:(AVAudioTime*)t options:(AVAudioPlayerNodeBufferOptions)o completionHandler:(AVAudioNodeCompletionHandler)h{tidy();auto n=new Note;n->b=b;n->done=[h copy];n->d=b.floatChannelData;n->ch=b.format.channelCount;n->n=b.frameLength;n->loop=o&AVAudioPlayerNodeBufferLoops;n->edge=o&AVAudioPlayerNodeBufferInterruptsAtLoop;n->cut=o&AVAudioPlayerNodeBufferInterrupts;if(t)n->when=t.sampleTime;k.slips.push(n);}      // 苹果不理会 atRate，直接当节点自己的格数
-(void)scheduleSegment:(AVAudioFile*)f startingFrame:(AVAudioFramePosition)s frameCount:(AVAudioFrameCount)n atTime:(AVAudioTime*)t completionHandler:(AVAudioNodeCompletionHandler)h{AVAudioPCMBuffer *b=[[AVAudioPCMBuffer alloc]initWithPCMFormat:f.processingFormat frameCapacity:n];const auto was=f.framePosition;f.framePosition=s;[f readIntoBuffer:b error:nil];f.framePosition=was;[self scheduleBuffer:b atTime:t options:0 completionHandler:h];}
-(void)scheduleFile:(AVAudioFile*)f atTime:(AVAudioTime*)t completionHandler:(AVAudioNodeCompletionHandler)h{[self scheduleSegment:f startingFrame:0 frameCount:AVAudioFrameCount(f.length) atTime:t completionHandler:h];}
@end
NSString *const AVAudioEngineConfigurationChangeNotification=@"AVAudioEngineConfigurationChangeNotification";
@implementation AVAudioEngine{Graph g;AVAudioMixerNode *mix;NSMutableArray *nodes;AVAudioFormat *manual;bool on,held;std::mutex m;}
-(instancetype)init{nodes=[NSMutableArray new];mix=[AVAudioMixerNode new];mix->g=&g;tidy();return self;}-(void)dealloc{[self stop];for(AVAudioNode *n in nodes)[self unplug:n];}
-(AVAudioMixerNode*)mainMixerNode{return mix;}-(BOOL)isRunning{return on;}-(void)prepare{}
-(void)attachNode:(AVAudioNode*)n{std::lock_guard<std::mutex> l(m);if(![nodes containsObject:n])[nodes addObject:n];n->home=self;}
-(void)settle{if(on&&!manual){leave(&g);enter(&g);}}      // 等出声线程这一趟走完
-(void)unplug:(AVAudioNode*)n{Port *p=n->port;if(!p)return;for(auto &q:g.port){Port *x=p;q.compare_exchange_strong(x,nullptr);}[self settle];n->port=0;delete p;}
-(void)detachNode:(AVAudioNode*)n{std::lock_guard<std::mutex> l(m);[self unplug:n];n->home=nil;[nodes removeObject:n];}
-(BOOL)connect:(AVAudioNode*)a to:(AVAudioNode*)b format:(AVAudioFormat*)f error:(NSError**)e{std::lock_guard<std::mutex> l(m);Feed *k=a.feed;if(!k||b!=mix||a->home!=self){if(e)*e=[NSError say:@"只接得上总混音，接之前先 attachNode"];return NO;}[self unplug:a];if(f)k->rate=f.sampleRate,k->ch=f.channelCount;auto p=new Port;p->f=k;p->src.set(k->rate,g.rate);a->port=p;for(auto &q:g.port){Port *none=nullptr;if(q.compare_exchange_strong(none,p))return YES;}if(e)*e=[NSError say:@"接的节点太多"];return NO;}
-(void)connect:(AVAudioNode*)a to:(AVAudioNode*)b format:(AVAudioFormat*)f{NSError *e=nil;if(![self connect:a to:b format:f error:&e])NSLog(@"[声音] %@",e);}
-(BOOL)startAndReturnError:(NSError**)e{std::lock_guard<std::mutex> l(m);if(on)return YES;on=true;if(!held)for(AVAudioNode *n in nodes)if(n->port)n->port->fresh=true;held=false;if(!manual)enter(&g);return YES;}
-(void)pause{std::lock_guard<std::mutex> l(m);if(on&&!manual)leave(&g);on=false;held=true;}-(void)stop{std::lock_guard<std::mutex> l(m);if(on&&!manual)leave(&g);on=false;held=false;}
-(BOOL)enableManualRenderingMode:(AVAudioEngineManualRenderingMode)w format:(AVAudioFormat*)f maximumFrameCount:(AVAudioFrameCount)n error:(NSError**)e{std::lock_guard<std::mutex> l(m);if(on||f.channelCount!=2||n>unsigned(MOST)){if(e)*e=[NSError say:@"停着才能改成自己取；只出两声道，一回最多 4096 格"];return NO;}manual=f;g.rate=f.sampleRate;g.at=0;for(AVAudioNode *a in nodes)if(a->port)a->port->src.set(a->port->f->rate,g.rate);return YES;}
-(AVAudioFormat*)manualRenderingFormat{return manual;}
-(AVAudioEngineManualRenderingStatus)renderOffline:(AVAudioFrameCount)n toBuffer:(AVAudioPCMBuffer*)b error:(NSError**)e{if(!on||!manual||n>b.frameCapacity||n>unsigned(MOST)){if(e)*e=[NSError say:@"引擎没开，或要得太多"];return AVAudioEngineManualRenderingStatusError;}float *const *d=b.floatChannelData;memset(d[0],0,n*4);memset(d[1],0,n*4);g.pull(d[0],d[1],n,uint64_t(g.at*1e9/g.rate));b.frameLength=n;return AVAudioEngineManualRenderingStatusSuccess;}
@end
// ---------- 放音器 ----------
struct Pcm{Deck k;std::vector<float> d;float *ch[2];std::atomic<int64_t> ready{0};std::atomic<bool> going{false};std::mutex g;std::condition_variable c;};      // 一边解一边放：ready 之前的都解好了
static void unroll(std::shared_ptr<Pcm> p){if(p->going.exchange(true))return;p->d.resize(size_t(p->k.len)*p->k.ch);for(int i=0;i<p->k.ch;i++)p->ch[i]=p->d.data()+p->k.len*i;if(p->k.ch==1)p->ch[1]=p->ch[0];
 dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{for(int64_t a=0;a<p->k.len;){float *to[2]={p->ch[0]+a,p->ch[1]+a};const int64_t m=p->k.read(a,16384,to);a=m>0?a+m:p->k.len;{std::lock_guard<std::mutex> l(p->g);p->ready=a;}p->c.notify_all();}});}
enum{T_PLAY,T_PAUSE,T_STOP,T_SEEK,T_VOL,T_LOOP};
struct Slip:Link{int kind;double a=0,b=0;Slip(int k,double x=0,double y=0):kind(k),a(x),b(y){}};
struct Tape:Source{
 std::shared_ptr<Pcm> p=std::make_shared<Pcm>();Belt slips;std::mutex m;bool in=false;      // 控制这边：m 管着它们
 bool playing=false;int64_t pos=0,loops=0,left=0,rest=0;uint64_t host=0;float vol=1,to=1,by=0;Src src;float a[2][512];      // 出声线程这头
 std::atomic<int64_t> at{0};std::atomic<bool> live{false};std::atomic<unsigned> heard{0};unsigned said=0;bool hope=false;int64_t spot=0;      // heard 追上 said 之前，以控制这边刚说的为准
 void obey(){while(Link *l=slips.pop()){auto s=(Slip*)l;switch(s->kind){case T_PLAY:if(!playing){playing=true;src.reset();rest=0;}host=uint64_t(s->a*1e9);break;case T_PAUSE:case T_STOP:playing=false;host=0;break;case T_SEEK:pos=int64_t(s->a);src.reset();rest=0;break;case T_LOOP:loops=int64_t(s->a);break;
   case T_VOL:to=float(s->a);if(s->b>0)left=int64_t(s->b*RATE),by=(to-vol)/fmaxf(1,left);else if(playing)by=(to<vol?-1:1)/1200.f,left=int64_t(fabsf(to-vol)*1200)+1;else vol=to,left=0;if(!left)vol=to;break;}
   spent.push(s);heard++;}at=pos;live=playing;}
 bool feed(float *const w[2],unsigned n){const int64_t len=p->k.len;unsigned i=0;while(i<n){if(pos>=len){if(loops){pos=0;if(loops>0)loops--;continue;}break;}const int64_t r=p->ready,k0=(r<len?r:len)-pos;if(k0<=0){memset(w[0]+i,0,(n-i)*4);memset(w[1]+i,0,(n-i)*4);return i>0;}const int64_t k=k0<int64_t(n-i)?k0:n-i;memcpy(w[0]+i,p->ch[0]+pos,k*4);memcpy(w[1]+i,p->ch[1]+pos,k*4);pos+=k;i+=k;}
  if(i<n){rest+=n-i;memset(w[0]+i,0,(n-i)*4);memset(w[1]+i,0,(n-i)*4);}return i>0;}
 void pull(float *l,float *r,unsigned n,uint64_t now)override{obey();if(!playing)return;unsigned m=0;if(host){const int64_t lead=host>now?int64_t((host-now)*(RATE/1e9)+.5):0;if(lead>=int64_t(n)){fade(n);return;}host=0;m=unsigned(lead);fade(m);}
  while(m<n&&playing){const unsigned k=n-m<512?n-m:512;float *w[2]={a[0],a[1]};if(src.plain())feed(w,k);else src.run(w,k,2,[&](float *const *x,unsigned c){return feed(x,c);});
   for(unsigned i=0;i<k;i++){l[m+i]+=a[0][i]*vol;r[m+i]+=a[1][i]*vol;if(left)vol=--left?vol+by:to;}m+=k;if(rest>=(src.plain()?1:32)){playing=false;pos=0;rest=0;poke();}}
  at=pos;live=playing;if(!playing)poke();}
 void fade(unsigned n){for(;n&&left;n--)vol=--left?vol+by:to;}
 // 以下控制这边用，都拿着 m
 void say(Slip *s){said++;slips.push(s);if(!in)obey();}
 bool on(){return heard==said?live.load():hope;}int64_t where(){return heard==said?at.load():spot;}
};
static void sweep(){while(Link *l=spent.pop())delete l;std::lock_guard<std::mutex> g(tapesGate);for(Tape *t:tapes)if(std::unique_lock<std::mutex> l(t->m,std::try_to_lock);l){if(t->in&&t->heard==t->said&&!t->live){leave(t);t->in=false;}}}      // 放完的从总线上摘下来
@implementation AVAudioPlayer{Tape t;double rate;NSInteger loops;float vol;}
-(instancetype)initWithContentsOfURL:(NSURL*)u error:(NSError**)e{vol=1;if(!t.p->k.open(u.path.fileSystemRepresentation)){if(e)*e=grumble(@"声音读不出来",u);return nil;}rate=t.p->k.rate;t.src.set(rate,RATE);tidy();std::lock_guard<std::mutex> l(tapesGate);tapes.insert(&t);return self;}
-(void)dealloc{{std::lock_guard<std::mutex> l(tapesGate);tapes.erase(&t);}if(t.in)leave(&t);while(Link *l=t.slips.pop())delete l;}
-(BOOL)prepareToPlay{unroll(t.p);const int64_t want=fmin(t.p->k.len,rate*.3);std::unique_lock<std::mutex> l(t.p->g);t.p->c.wait(l,[&]{return t.p->ready>=want;});return YES;}
-(BOOL)playAtTime:(NSTimeInterval)when{[self prepareToPlay];std::lock_guard<std::mutex> l(t.m);const bool was=t.on();if(t.where()>=t.p->k.len)t.say(new Slip(T_SEEK,0)),t.spot=0;t.spot=t.where();t.hope=true;t.say(new Slip(T_PLAY,when>0?when:0));if(!was)for(;;){if(t.in)break;t.in=true;enter(&t);}return YES;}
-(BOOL)play{std::unique_lock<std::mutex> l(t.m);if(t.on())return YES;l.unlock();return [self playAtTime:0];}
-(void)halt:(int)k{std::lock_guard<std::mutex> l(t.m);t.spot=t.where();t.hope=false;t.say(new Slip(k));}-(void)pause{[self halt:T_PAUSE];}-(void)stop{[self halt:T_STOP];}
-(BOOL)isPlaying{std::lock_guard<std::mutex> l(t.m);return t.on();}-(NSUInteger)numberOfChannels{return t.p->k.ch;}-(NSTimeInterval)duration{return t.p->k.len/rate;}-(NSTimeInterval)deviceCurrentTime{return av::now()*1e-9;}
-(NSTimeInterval)currentTime{std::lock_guard<std::mutex> l(t.m);return t.where()/rate;}-(void)setCurrentTime:(NSTimeInterval)s{std::lock_guard<std::mutex> l(t.m);const bool on=t.on();const int64_t len=t.p->k.len,x=llround(s*rate);t.spot=x<0?0:x>len?len:x;t.hope=on;t.say(new Slip(T_SEEK,double(t.spot)));}
-(NSInteger)numberOfLoops{return loops;}-(void)setNumberOfLoops:(NSInteger)n{std::lock_guard<std::mutex> l(t.m);loops=n;t.spot=t.where();t.hope=t.on();t.say(new Slip(T_LOOP,double(n)));}
-(float)volume{return vol;}-(void)setVolume:(float)v{[self setVolume:v fadeDuration:0];}-(void)setVolume:(float)v fadeDuration:(NSTimeInterval)d{std::lock_guard<std::mutex> l(t.m);vol=v;t.spot=t.where();t.hope=t.on();t.say(new Slip(T_VOL,v,d));}
@end
// ---------- 整段读进来换成要的格式（单挑的配音） ----------
struct AvExt{Deck k;AudioStreamBasicDescription want;int64_t at=0;Src src;std::vector<float> d[2];};
OSStatus ExtAudioFileOpenURL(CFURLRef u,ExtAudioFileRef *f){auto x=std::make_unique<AvExt>();if(!x->k.open(((__bridge NSURL*)u).path.fileSystemRepresentation)){*f=0;return -43;}x->want={x->k.rate,kAudioFormatLinearPCM,kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked,4u*x->k.ch,1,4u*x->k.ch,UInt32(x->k.ch),32,0};*f=x.release();return 0;}
OSStatus ExtAudioFileSetProperty(ExtAudioFileRef f,UInt32 p,UInt32 n,const void *d){if(p!=kExtAudioFileProperty_ClientDataFormat||n<sizeof f->want)return -1;AudioStreamBasicDescription w;memcpy(&w,d,sizeof w);if(w.mFormatID!=kAudioFormatLinearPCM||!(w.mFormatFlags&kAudioFormatFlagIsFloat)||w.mBitsPerChannel!=32||w.mBytesPerFrame!=4*w.mChannelsPerFrame||w.mChannelsPerFrame>2||w.mSampleRate!=f->k.rate){NSLog(@"[声音] 读文件时要换成 %.0f 赫 %u 路，没做（文件是 %.0f 赫）",w.mSampleRate,w.mChannelsPerFrame,f->k.rate);return kAudioUnitErr_FormatNotSupported;}f->want=w;return 0;}
OSStatus ExtAudioFileRead(ExtAudioFileRef f,UInt32 *n,AudioBufferList *b){const int c=int(f->want.mChannelsPerFrame);const UInt32 room=b->mBuffers[0].mDataByteSize/(4*c),m=*n<room?*n:room;for(auto &d:f->d)if(d.size()<m)d.resize(m);float *to[2]={f->d[0].data(),f->d[1].data()};const int64_t k=f->k.read(f->at,m,to);f->at+=k;auto o=(float*)b->mBuffers[0].mData;for(int64_t i=0;i<k;i++)for(int s=0;s<c;s++)o[i*c+s]=to[s<f->k.ch?s:0][i];*n=UInt32(k);b->mBuffers[0].mDataByteSize=UInt32(k*4*c);return 0;}
OSStatus ExtAudioFileDispose(ExtAudioFileRef f){delete f;return 0;}
