// CoreMedia、CoreVideo、VideoToolbox、AVAssetReader 的替身，解码走 FFmpeg（处理器解，不用显卡）。素材只有 HEVC Main 8 位 4:2:0 一种，船首像那几段带一层透明。
// 对过苹果的：解码逐字节相同；缩一半、转四通道的滤波和舍入照它的结果配，见 avtest/film.mm
#define AV_INSIDE
#include "av.h"
#include <algorithm>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/mem.h>
}
#include "av_in.h"
#pragma clang diagnostic ignored "-Weverything"
extern "C" size_t object_getRetainCount_np(id);
template<class T>static T *as(const void *p){return (__bridge T*)(void*)p;}template<class R>static R own(id x){return (R)(__bridge_retained void*)x;}
#define KEY(k) const CFStringRef k=(__bridge CFStringRef)@#k;
KEY(kCVPixelBufferPixelFormatTypeKey)KEY(kCVPixelBufferWidthKey)KEY(kCVPixelBufferHeightKey)KEY(kCVPixelBufferMetalCompatibilityKey)KEY(kCVPixelBufferIOSurfacePropertiesKey)KEY(kCVMetalTextureUsage)
KEY(kVTCompressionPropertyKey_ProfileLevel)KEY(kVTProfileLevel_HEVC_Main_AutoLevel)KEY(kVTCompressionPropertyKey_AllowFrameReordering)KEY(kVTCompressionPropertyKey_AverageBitRate)KEY(kVTCompressionPropertyKey_MaxKeyFrameInterval)KEY(kVTCompressionPropertyKey_ExpectedFrameRate)KEY(kVTEncodeFrameOptionKey_ForceKeyFrame)
NSString *const AVMediaTypeVideo=@"vide";
// ---------- 一张图：内存一块，双平面或四通道 ----------
struct Shed{std::mutex g;std::vector<uint8_t*> idle;size_t n=0;~Shed(){for(auto p:idle)_aligned_free(p);}      // 同样大小的内存反复用，最多闲放 16 块
 uint8_t *take(){{std::lock_guard<std::mutex> l(g);if(!idle.empty()){auto p=idle.back();idle.pop_back();return p;}}return (uint8_t*)_aligned_malloc(n,64);}void give(uint8_t *p){{std::lock_guard<std::mutex> l(g);if(idle.size()<16){idle.push_back(p);return;}}_aligned_free(p);}void thin(){std::lock_guard<std::mutex> l(g);for(auto p:idle)_aligned_free(p);idle.clear();}};
@interface VPix:NSObject{@public uint32_t kind;int w,h;size_t row,all;uint8_t *mem;bool blank;std::shared_ptr<Shed> shed;id<MTLTexture> drawn[2];}@end      // blank：空白图，内容由显卡画在 drawn 里，要读时才抄回来
@implementation VPix -(void)dealloc{if(mem)shed->give(mem);}@end
static size_t need(uint32_t k,int w,int h,size_t &row){row=(size_t(k==kCVPixelFormatType_32BGRA?w*4:w)+63)&~size_t(63);return k==kCVPixelFormatType_32BGRA?row*h:row*h+row*((h+1)/2);}
static std::shared_ptr<Shed> shedFor(uint32_t k,int w,int h){auto s=std::make_shared<Shed>();size_t r;s->n=need(k,w,h,r)+64;return s;}
static VPix *pix(const std::shared_ptr<Shed> &s,uint32_t k,int w,int h,bool blank){VPix *p=[VPix new];p->kind=k;p->w=w;p->h=h;p->all=need(k,w,h,p->row);p->shed=s;p->blank=blank;if(!blank)p->mem=s->take();return p;}
static uint8_t *plane(VPix *p,int i){return p->mem+(i?p->row*p->h:0);}
static void fetch(VPix *p){if(!p->blank)return;if(!p->mem)p->mem=p->shed->take(),memset(p->mem,0,p->all);for(int i=0;i<2;i++)if(id<MTLTexture> t=p->drawn[i])[t getBytes:plane(p,i) bytesPerRow:p->row fromRegion:MTLRegionMake2D(0,0,t.width,t.height) mipmapLevel:0];}
CVPixelBufferRef CVPixelBufferRetain(CVPixelBufferRef p){return (CVPixelBufferRef)av_retain(p);}void CVPixelBufferRelease(CVPixelBufferRef p){av_release(p);}
CVReturn CVPixelBufferLockBaseAddress(CVPixelBufferRef p,CVPixelBufferLockFlags){fetch(as<VPix>(p));return 0;}CVReturn CVPixelBufferUnlockBaseAddress(CVPixelBufferRef,CVPixelBufferLockFlags){return 0;}
#define P(n,e) size_t n(CVPixelBufferRef b){VPix *p=as<VPix>(b);return e;}
#define Q(n,e) size_t n(CVPixelBufferRef b,size_t i){VPix *p=as<VPix>(b);return e;}
P(CVPixelBufferGetWidth,p->w)P(CVPixelBufferGetHeight,p->h)P(CVPixelBufferGetBytesPerRow,p->row)P(CVPixelBufferGetPlaneCount,p->kind==kCVPixelFormatType_32BGRA?0:2)Q(CVPixelBufferGetWidthOfPlane,i?(p->w+1)/2:p->w)Q(CVPixelBufferGetHeightOfPlane,i?(p->h+1)/2:p->h)Q(CVPixelBufferGetBytesPerRowOfPlane,p->row)
void *CVPixelBufferGetBaseAddress(CVPixelBufferRef b){return as<VPix>(b)->mem;}void *CVPixelBufferGetBaseAddressOfPlane(CVPixelBufferRef b,size_t i){return plane(as<VPix>(b),int(i));}uint32_t CVPixelBufferGetPixelFormatType(CVPixelBufferRef b){return as<VPix>(b)->kind;}
static int ask(CFDictionaryRef d,CFStringRef k,int other){NSNumber *n=((__bridge NSDictionary*)d)[(__bridge id)k];return n?n.intValue:other;}
@interface VPool:NSObject{@public uint32_t kind;int w,h;std::shared_ptr<Shed> shed;}@end @implementation VPool @end
CVReturn CVPixelBufferPoolCreate(CFAllocatorRef,CFDictionaryRef,CFDictionaryRef d,CVPixelBufferPoolRef *o){VPool *p=[VPool new];p->kind=ask(d,kCVPixelBufferPixelFormatTypeKey,0);p->w=ask(d,kCVPixelBufferWidthKey,0);p->h=ask(d,kCVPixelBufferHeightKey,0);if(!p->w||!p->h||(p->kind!=kCVPixelFormatType_420YpCbCr8BiPlanarFullRange&&p->kind!=kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange)){*o=0;return kCVReturnInvalidArgument;}p->shed=shedFor(p->kind,p->w,p->h);*o=own<CVPixelBufferPoolRef>(p);return 0;}
CVReturn CVPixelBufferPoolCreatePixelBuffer(CFAllocatorRef,CVPixelBufferPoolRef c,CVPixelBufferRef *o){VPool *p=as<VPool>(c);@autoreleasepool{*o=own<CVPixelBufferRef>(pix(p->shed,p->kind,p->w,p->h,true));}return 0;}void CVPixelBufferPoolFlush(CVPixelBufferPoolRef p,CVOptionFlags){as<VPool>(p)->shed->thin();}void CVPixelBufferPoolRelease(CVPixelBufferPoolRef p){av_release(p);}
// ---------- 取成显卡的贴图。贴图用完收着给下一格：开一张新的要向驱动借显存，群战里一秒上千张 ----------
struct Rack{std::mutex g;id<MTLDevice> dev;struct One{id<MTLTexture> t;double since;};std::vector<One> idle;
 id<MTLTexture> take(MTLPixelFormat f,size_t w,size_t h,MTLTextureUsage u){std::lock_guard<std::mutex> l(g);for(size_t i=idle.size();i--;){__unsafe_unretained id<MTLTexture> t=idle[i].t;if(t.pixelFormat==f&&t.width==w&&t.height==h&&t.usage==u&&object_getRetainCount_np(t)==1){id<MTLTexture> mine=t;idle.erase(idle.begin()+i);return mine;}}      // 只剩架子上这一份才能再用：显卡那批活没做完，mtl.mm 会一直拿着
  MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:w height:h mipmapped:NO];d.usage=u;return [dev newTextureWithDescriptor:d];}
 void give(id<MTLTexture> t){std::lock_guard<std::mutex> l(g);idle.push_back({t,CACurrentMediaTime()});}
 void thin(){std::vector<One> gone;std::lock_guard<std::mutex> l(g);const double now=CACurrentMediaTime();for(size_t i=0;i<idle.size();)if(now-idle[i].since>1.5){gone.push_back(idle[i]);idle[i]=idle.back();idle.pop_back();}else i++;}};      // 游戏每解一节就叫一次清，真清空就白收了：只放掉一秒半没人要的
@interface VTexCache:NSObject{@public std::shared_ptr<Rack> rack;}@end @implementation VTexCache @end
@interface VTex:NSObject{@public id<MTLTexture> t;std::shared_ptr<Rack> rack;}@end @implementation VTex -(void)dealloc{if(t)rack->give(t);}@end
CVReturn CVMetalTextureCacheCreate(CFAllocatorRef,CFDictionaryRef,id<MTLDevice> d,CFDictionaryRef,CVMetalTextureCacheRef *o){VTexCache *c=[VTexCache new];c->rack=std::make_shared<Rack>();c->rack->dev=d;*o=own<CVMetalTextureCacheRef>(c);return 0;}void CVMetalTextureCacheFlush(CVMetalTextureCacheRef c,CVOptionFlags){as<VTexCache>(c)->rack->thin();}id<MTLTexture> CVMetalTextureGetTexture(CVMetalTextureRef t){return as<VTex>(t)->t;}
CVReturn CVMetalTextureCacheCreateTextureFromImage(CFAllocatorRef,CVMetalTextureCacheRef c,CVImageBufferRef b,CFDictionaryRef a,MTLPixelFormat f,size_t w,size_t h,size_t i,CVMetalTextureRef *o){
 VPix *p=as<VPix>(b);*o=0;const bool four=p->kind==kCVPixelFormatType_32BGRA;if(four?f!=MTLPixelFormatBGRA8Unorm||i:f!=(i?MTLPixelFormatRG8Unorm:MTLPixelFormatR8Unorm)||i>1)return kCVReturnInvalidPixelFormat;if(w!=(i?(p->w+1)/2:p->w)||h!=(i?(p->h+1)/2:p->h))return kCVReturnInvalidArgument;
 VTex *x=[VTex new];x->rack=as<VTexCache>(c)->rack;x->t=x->rack->take(f,w,h,a?MTLTextureUsage(ask(a,kCVMetalTextureUsage,MTLTextureUsageShaderRead)):MTLTextureUsageShaderRead);if(!x->t)return kCVReturnError;
 if(p->blank)p->drawn[i]=x->t;else [x->t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:plane(p,int(i)) bytesPerRow:p->row];*o=own<CVMetalTextureRef>(x);return 0;}
// 直接要一面（pack/plane.h）：共享内存的图在这边就是那一格自己。贴图一开出来就记在架子上，别人都放手了、只剩架子这一份时才给下一格用
IOSurfaceRef CVPixelBufferGetIOSurface(CVPixelBufferRef b){return (IOSurfaceRef)b;}
id<MTLTexture> av_plane(id<MTLDevice> dev,struct __IOSurface *s,int i,MTLTextureUsage u){
 static Rack *rack=new Rack;static std::atomic<unsigned> beat;if(!rack->dev)rack->dev=dev;if(!(++beat&63))rack->thin();VPix *p=as<VPix>((CVPixelBufferRef)s);const size_t w=i?(p->w+1)/2:p->w,h=i?(p->h+1)/2:p->h;id<MTLTexture> t=rack->take(i?MTLPixelFormatRG8Unorm:MTLPixelFormatR8Unorm,w,h,u);if(!t)return nil;
 if(p->blank)p->drawn[i]=t;else [t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:plane(p,i) bytesPerRow:p->row];rack->give(t);return t;}
// ---------- 解出来的一格摆成要的样子 ----------
static void pair(uint8_t *__restrict o,const uint8_t *__restrict u,const uint8_t *__restrict v,int n){for(int i=0;i<n;i++)o[2*i]=u[i],o[2*i+1]=v[i];}
// 缩一半：系数是拿苹果的结果解出来的。输出第 i 点取输入 2i 前后几点，亮度和 2i 对齐，颜色上下居中、左右对齐
static void half(uint8_t *o,size_t row,int step,const uint8_t *s,int stride,int w,int h,bool hue){
 static const float A[7]={-.0615f/.9999f,0,.302f/.9999f,.519f/.9999f,.302f/.9999f,0,-.0615f/.9999f},B[4]={.136f,.364f,.364f,.136f},D[5]={-.036f,.13f,.812f,.13f,-.036f};const float *V=hue?B:A,*H=hue?D:A;const int nv=hue?4:7,ov=hue?-1:-3,nh=hue?5:7,oh=hue?-2:-3,W=w/2;std::vector<float> line(w+16),sum(W);float *q=line.data()+8;
 for(int y=0;y<h/2;y++){std::fill(line.begin(),line.end(),0.f);for(int t=0;t<nv;t++){const float k=V[t];if(!k)continue;int r=2*y+t+ov;r=r<0?0:r>=h?h-1:r;const uint8_t *__restrict p=s+ptrdiff_t(stride)*r;for(int x=0;x<w;x++)q[x]+=k*p[x];}for(int i=1;i<=8;i++)q[-i]=q[0];for(int i=0;i<8;i++)q[w+i]=q[w-1];
  std::fill(sum.begin(),sum.end(),.5f);for(int t=0;t<nh;t++){const float k=H[t];if(!k)continue;const float *__restrict p=q+t+oh;for(int x=0;x<W;x++)sum[x]+=k*p[2*x];}for(int x=0;x<W;x++){const float v=sum[x];o[y*row+x*step]=uint8_t(v<0?0:v>255?255:v);}}}
static uint8_t clip(float v){return uint8_t(v<0?0:v>255?255:v);}
static void bgra(VPix *p,const AVFrame *f){      // 视频范围、BT.709；颜色和左上那点对齐，线性放大；整体少 1/256 是苹果那边的毛病，照着来
 const int w=p->w,h=p->h;const bool clear=f->format==AV_PIX_FMT_YUVA420P;std::vector<float> c[2];for(auto &v:c)v.resize(w+2);
 for(int y=0;y<h;y++){for(int k=0;k<2;k++){const uint8_t *a=f->data[1+k]+ptrdiff_t(f->linesize[1+k])*(y/2),*b=y&1&&y/2+1<(h+1)/2?a+f->linesize[1+k]:a;const int n=(w+1)/2;for(int x=0;x<n;x++){const float m=(a[x]+b[x])*.5f-128,z=x+1<n?(a[x+1]+b[x+1])*.5f-128:m;c[k][2*x]=m;c[k][2*x+1]=(m+z)*.5f;}}
  const uint8_t *Y=f->data[0]+ptrdiff_t(f->linesize[0])*y,*A=clear?f->data[3]+ptrdiff_t(f->linesize[3])*y:0;uint8_t *o=p->mem+p->row*y;const float *u=c[0].data(),*v=c[1].data();
  for(int x=0;x<w;x++){const float l=(Y[x]-16)*1.159825f;o[4*x]=clip(l+2.104156f*u[x]+.22f);o[4*x+1]=clip(l-.212422f*u[x]-.530832f*v[x]+.53f);o[4*x+2]=clip(l+1.785746f*v[x]+.2f);o[4*x+3]=A?clip(A[x]*(255/256.f)+.5f):255;}}}
static VPix *shape(const AVFrame *f,uint32_t kind,int w,int h,const std::shared_ptr<Shed> &s){
 const bool full=f->format==AV_PIX_FMT_YUVJ420P||f->color_range==AVCOL_RANGE_JPEG;if(f->format!=AV_PIX_FMT_YUV420P&&f->format!=AV_PIX_FMT_YUVJ420P&&f->format!=AV_PIX_FMT_YUVA420P){NSLog(@"[片子] 没见过的像素格式 %d",f->format);return nil;}
 if(kind==kCVPixelFormatType_32BGRA){if(w!=f->width||h!=f->height||full){NSLog(@"[片子] 转四通道只做了原尺寸、视频范围的");return nil;}VPix *p=pix(s,kind,w,h,false);bgra(p,f);return p;}
 if(full!=(kind==kCVPixelFormatType_420YpCbCr8BiPlanarFullRange)){NSLog(@"[片子] 要的明暗范围和片子里存的不一样，没做这种换算");return nil;}
 const bool cut=w==f->width/2&&h==f->height/2;if(!cut&&(w!=f->width||h!=f->height)){NSLog(@"[片子] %dx%d 要成 %dx%d，只会原样或缩一半",f->width,f->height,w,h);return nil;}VPix *p=pix(s,kind,w,h,false);uint8_t *c=plane(p,1);
 if(cut){half(p->mem,p->row,1,f->data[0],f->linesize[0],f->width,f->height,false);for(int k=0;k<2;k++)half(c+k,p->row,2,f->data[1+k],f->linesize[1+k],f->width/2,f->height/2,true);return p;}
 for(int y=0;y<h;y++)memcpy(p->mem+p->row*y,f->data[0]+ptrdiff_t(f->linesize[0])*y,w);for(int y=0;y<(h+1)/2;y++)pair(c+p->row*y,f->data[1]+ptrdiff_t(f->linesize[1])*y,f->data[2]+ptrdiff_t(f->linesize[2])*y,(w+1)/2);return p;}
// ---------- 片子的说明、一格压着的内容 ----------
@interface VForm:NSObject{@public AVCodecID codec;std::string extra;int w,h;}@end @implementation VForm @end
@interface VBlock:NSObject{@public const uint8_t *p;size_t n;}@end @implementation VBlock @end
@interface VSample:NSObject{@public VForm *form;VBlock *block;std::string mine;VPix *im;CMTime pts;}@end @implementation VSample @end
// 把序列参数里的“要攒几格才能按次序吐”改成 0：解一格吐一格，照解码次序。不改的话得送“完了”才吐得干净，而那一下会把参考帧也清掉，
// 一节分几回喂的（人物动作）下回就接不上，整节从头重解。只收标准写法，认不出就原样
static std::string eager(const uint8_t *d,size_t n){
 std::string r;for(size_t i=0;i<n;i++){if(i>1&&i+1<n&&d[i]==3&&!d[i-1]&&!d[i-2]&&d[i+1]<4)continue;r+=char(d[i]);}size_t at=0;const size_t all=r.size()*8;std::string o(r.size()+16,0);size_t w=0;
 auto bit=[&]{const int b=at<all?uint8_t(r[at/8])>>(7-at%8)&1:0;at++;return b;};auto put=[&](int b){if(w/8<o.size()&&b)o[w/8]|=char(128>>(w%8));w++;};auto cp=[&](int k){unsigned v=0;while(k--){const int b=bit();put(b);v=v*2+b;}return v;};
 auto ue=[&](bool keep){int z=0;while(at<all&&!bit())z++;unsigned v=1;for(int i=0;i<z;i++)v=v*2+bit();if(!keep)put(1);else{for(int i=0;i<z;i++)put(0);for(int i=z;i>=0;i--)put(v>>i&1);}return v-1;};
 cp(16);cp(4);const unsigned sub=cp(3);cp(1);if(sub)return std::string((const char*)d,n);cp(96);ue(true);if(ue(true)==3)cp(1);ue(true);ue(true);if(cp(1))for(int i=0;i<4;i++)ue(true);ue(true);ue(true);ue(true);cp(1);ue(true);ue(false);ue(false);
 size_t end=all;while(end>at&&!(uint8_t(r[(end-1)/8])>>(7-(end-1)%8)&1))end--;if(at>=end)return std::string((const char*)d,n);while(at<end)put(bit());o.resize((w+7)/8);
 std::string e;int z=0;for(char ch:o){const uint8_t c=ch;if(z>=2&&c<4){e+=char(3);z=0;}e+=ch;z=c?0:z+1;}return e;}
static AVCodecContext *openCodec(AVCodecID id,const std::string &extra,int threads){
 static std::once_flag o;std::call_once(o,[]{av_log_set_level(AV_LOG_ERROR);});const AVCodec *k=avcodec_find_decoder(id);AVCodecContext *c=avcodec_alloc_context3(k);if(!extra.empty()){c->extradata=(uint8_t*)av_mallocz(extra.size()+AV_INPUT_BUFFER_PADDING_SIZE);memcpy(c->extradata,extra.data(),extra.size());c->extradata_size=int(extra.size());}c->thread_count=threads;if(avcodec_open2(c,k,0)<0)avcodec_free_context(&c);return c;}
OSStatus CMVideoFormatDescriptionCreateFromHEVCParameterSets(CFAllocatorRef,size_t n,const uint8_t *const *s,const size_t *len,int nal,CFDictionaryRef,CMVideoFormatDescriptionRef *o){
 *o=0;std::string x(23,0);x[0]=1;x[21]=char(nal-1);x[22]=char(n);for(size_t i=0;i<n;i++){const int t=s[i][0]>>1&63;const std::string b=t==33?eager(s[i],len[i]):std::string((const char*)s[i],len[i]);x+=char(t);x+=char(0);x+=char(1);x+=char(b.size()>>8);x+=char(b.size());x+=b;}
 VForm *f=[VForm new];f->codec=AV_CODEC_ID_HEVC;f->extra=x;static std::mutex g;static auto &seen=*new std::map<std::string,std::pair<int,int>>;std::lock_guard<std::mutex> l(g);auto &q=seen[x];if(!q.first){AVCodecContext *c=openCodec(f->codec,x,1);if(c)q={c->width,c->height},avcodec_free_context(&c);}if(!q.first)return kVTParameterErr;f->w=q.first;f->h=q.second;*o=own<CMVideoFormatDescriptionRef>(f);return 0;}
CMVideoDimensions CMVideoFormatDescriptionGetDimensions(CMVideoFormatDescriptionRef f){VForm *x=as<VForm>(f);return {x->w,x->h};}
OSStatus CMBlockBufferCreateWithMemoryBlock(CFAllocatorRef,void *p,size_t n,CFAllocatorRef who,const void*,size_t from,size_t len,CMBlockBufferFlags,CMBlockBufferRef *o){*o=0;if(!p||who!=kCFAllocatorNull||from+len>n)return -12700;VBlock *b=[VBlock new];b->p=(const uint8_t*)p+from;b->n=len;*o=own<CMBlockBufferRef>(b);return 0;}
OSStatus CMSampleBufferCreateReady(CFAllocatorRef,CMBlockBufferRef b,CMFormatDescriptionRef f,long long samples,long long timings,const CMSampleTimingInfo *t,long long,const size_t*,CMSampleBufferRef *o){*o=0;if(samples!=1||timings!=1)return -12730;VSample *s=[VSample new];s->form=as<VForm>(f);s->block=as<VBlock>(b);s->pts=t->presentationTimeStamp;*o=own<CMSampleBufferRef>(s);return 0;}
CMFormatDescriptionRef CMSampleBufferGetFormatDescription(CMSampleBufferRef s){return (CMFormatDescriptionRef)(__bridge void*)as<VSample>(s)->form;}size_t CMSampleBufferGetTotalSampleSize(CMSampleBufferRef s){VSample *x=as<VSample>(s);return x->block?x->block->n:x->mine.size();}CVImageBufferRef CMSampleBufferGetImageBuffer(CMSampleBufferRef s){return (CVImageBufferRef)(__bridge void*)as<VSample>(s)->im;}CMTime CMSampleBufferGetPresentationTimeStamp(CMSampleBufferRef s){return as<VSample>(s)->pts;}
// ---------- 解码 ----------
@interface VReader:NSObject{@public std::mutex g;AVCodecContext *c;AVPacket *p;AVFrame *r;VForm *form;uint32_t kind;int w,h;std::shared_ptr<Shed> shed;std::map<int64_t,std::pair<CMTime,VTDecompressionOutputHandler>> due;}@end
@implementation VReader -(void)dealloc{[self shut];av_packet_free(&p);av_frame_free(&r);}-(void)shut{avcodec_free_context(&c);}
-(void)drain{while(avcodec_receive_frame(c,r)==0)@autoreleasepool{      /* 每格清一次池：苹果那套不走池，游戏的解码线程一口气解几百格才收工，画面会全攒在池里（单挑攒到 3 GB） */ auto i=due.find(r->pts);if(i!=due.end()){auto [t,f]=i->second;due.erase(i);VPix *x=r->flags&AV_FRAME_FLAG_CORRUPT||r->decode_error_flags?nil:shape(r,kind,w,h,shed);f(x?0:kVTVideoDecoderBadDataErr,0,(CVImageBufferRef)(__bridge void*)x,t,kCMTimeInvalid);}av_frame_unref(r);}}@end
static int THREADS(const VForm *f){if(f->codec==AV_CODEC_ID_MJPEG||f->w*f->h<1200000)return 1;static const int n=std::clamp(int(std::thread::hardware_concurrency())/2,1,6);return n;}      // 人物一路一条线程：三路、几个人本来就各在各的线程上解；奥义背景一格两百多万点，单条线程解不过来，几格一起解
OSStatus VTDecompressionSessionCreate(CFAllocatorRef,CMVideoFormatDescriptionRef f,CFDictionaryRef,CFDictionaryRef want,const VTDecompressionOutputCallbackRecord *cb,VTDecompressionSessionRef *o){*o=0;if(cb)return kVTParameterErr;VForm *k=as<VForm>(f);VReader *s=[VReader new];s->c=openCodec(k->codec,k->extra,THREADS(k));if(!s->c)return kVTVideoDecoderUnsupportedDataFormatErr;s->p=av_packet_alloc();s->r=av_frame_alloc();s->form=k;s->kind=ask(want,kCVPixelBufferPixelFormatTypeKey,kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange);s->w=ask(want,kCVPixelBufferWidthKey,k->w);s->h=ask(want,kCVPixelBufferHeightKey,k->h);s->shed=shedFor(s->kind,s->w,s->h);*o=own<VTDecompressionSessionRef>(s);return 0;}
OSStatus VTDecompressionSessionDecodeFrameWithOutputHandler(VTDecompressionSessionRef z,CMSampleBufferRef b,VTDecodeFrameFlags flags,VTDecodeInfoFlags *info,VTDecompressionOutputHandler f){@autoreleasepool{
 VReader *s=as<VReader>(z);VSample *x=as<VSample>(b);std::lock_guard<std::mutex> l(s->g);if(!s->c)return kVTInvalidSessionErr;if(info)*info=0;const uint8_t *d=x->block?x->block->p:(const uint8_t*)x->mine.data();const size_t n=x->block?x->block->n:x->mine.size();if(av_new_packet(s->p,int(n)))return kVTParameterErr;memcpy(s->p->data,d,n);s->p->pts=s->p->dts=x->pts.value;
 if(x->form!=s->form){if(x->form->extra!=s->form->extra){uint8_t *e=av_packet_new_side_data(s->p,AV_PKT_DATA_NEW_EXTRADATA,x->form->extra.size());memcpy(e,x->form->extra.data(),x->form->extra.size());}s->form=x->form;}      // 换了一段同样大小的片子：参数跟着头一格送进去
 s->due[x->pts.value]={x->pts,[f copy]};int e=avcodec_send_packet(s->c,s->p);if(e==AVERROR(EAGAIN)){[s drain];e=avcodec_send_packet(s->c,s->p);}av_packet_unref(s->p);if(e<0){s->due.erase(x->pts.value);return kVTVideoDecoderBadDataErr;}[s drain];return 0;}}      // HEVC 有前后参照，解码器要攥几格才吐：没吐的等 WaitForAsynchronousFrames
OSStatus VTDecompressionSessionWaitForAsynchronousFrames(VTDecompressionSessionRef z){VReader *s=as<VReader>(z);std::lock_guard<std::mutex> l(s->g);if(!s->c)return kVTInvalidSessionErr;if(s->due.empty())return 0;avcodec_send_packet(s->c,0);[s drain];avcodec_flush_buffers(s->c);auto left=std::move(s->due);s->due.clear();for(auto &[k,v]:left)v.second(kVTVideoDecoderBadDataErr,0,0,v.first,kCMTimeInvalid);return 0;}
void VTDecompressionSessionInvalidate(VTDecompressionSessionRef z){VReader *s=as<VReader>(z);std::lock_guard<std::mutex> l(s->g);[s shut];}
Boolean VTDecompressionSessionCanAcceptFormatDescription(VTDecompressionSessionRef z,CMFormatDescriptionRef f){VReader *s=as<VReader>(z);VForm *k=as<VForm>(f);return k->codec==s->form->codec&&k->w==s->form->w&&k->h==s->form->h;}
// ---------- 压缩：一格一张 MJPEG ----------
@interface VPress:NSObject{@public std::mutex g;AVCodecContext *c;AVFrame *f;AVPacket *p;VForm *form;}@end @implementation VPress -(void)dealloc{avcodec_free_context(&c);av_frame_free(&f);av_packet_free(&p);}@end
OSStatus VTCompressionSessionCreate(CFAllocatorRef,int32_t w,int32_t h,CMVideoCodecType,CFDictionaryRef,CFDictionaryRef,CFAllocatorRef,void *cb,void*,VTCompressionSessionRef *o){*o=0;if(cb)return kVTParameterErr;VPress *s=[VPress new];const AVCodec *k=avcodec_find_encoder(AV_CODEC_ID_MJPEG);auto c=s->c=avcodec_alloc_context3(k);c->width=w;c->height=h;c->pix_fmt=AV_PIX_FMT_YUVJ420P;c->color_range=AVCOL_RANGE_JPEG;c->time_base={1,24};c->flags|=AV_CODEC_FLAG_QSCALE;c->global_quality=2*FF_QP2LAMBDA;c->qmin=1;c->thread_count=1;if(avcodec_open2(c,k,0)<0)return kVTCouldNotFindVideoEncoderErr;
 s->p=av_packet_alloc();s->f=av_frame_alloc();s->f->format=c->pix_fmt;s->f->width=w;s->f->height=h;if(av_frame_get_buffer(s->f,0))return kVTCouldNotFindVideoEncoderErr;s->form=[VForm new];s->form->codec=AV_CODEC_ID_MJPEG;s->form->w=w;s->form->h=h;*o=own<VTCompressionSessionRef>(s);return 0;}
OSStatus VTSessionSetProperty(VTSessionRef,CFStringRef,CFTypeRef){return 0;}OSStatus VTCompressionSessionCompleteFrames(VTCompressionSessionRef,CMTime){return 0;}void VTCompressionSessionInvalidate(VTCompressionSessionRef z){VPress *s=as<VPress>(z);std::lock_guard<std::mutex> l(s->g);avcodec_free_context(&s->c);}
OSStatus VTCompressionSessionEncodeFrameWithOutputHandler(VTCompressionSessionRef z,CVImageBufferRef b,CMTime pts,CMTime,CFDictionaryRef,VTEncodeInfoFlags *info,VTCompressionOutputHandler done){
 VPress *s=as<VPress>(z);VPix *x=as<VPix>(b);std::unique_lock<std::mutex> l(s->g);if(!s->c)return kVTInvalidSessionErr;if(x->w!=s->c->width||x->h!=s->c->height||x->kind!=kCVPixelFormatType_420YpCbCr8BiPlanarFullRange)return kVTParameterErr;if(info)*info=0;fetch(x);if(av_frame_make_writable(s->f))return kVTParameterErr;
 for(int y=0;y<x->h;y++)memcpy(s->f->data[0]+ptrdiff_t(s->f->linesize[0])*y,x->mem+x->row*y,x->w);for(int y=0;y<(x->h+1)/2;y++){const uint8_t *__restrict q=plane(x,1)+x->row*y;uint8_t *__restrict u=s->f->data[1]+ptrdiff_t(s->f->linesize[1])*y,*__restrict v=s->f->data[2]+ptrdiff_t(s->f->linesize[2])*y;for(int i=0;i<(x->w+1)/2;i++)u[i]=q[2*i],v[i]=q[2*i+1];}
 s->f->pts=pts.value;s->f->quality=s->c->global_quality;if(avcodec_send_frame(s->c,s->f)<0||avcodec_receive_packet(s->c,s->p)<0)return kVTParameterErr;VSample *o=[VSample new];o->form=s->form;o->mine.assign((const char*)s->p->data,s->p->size);o->pts=pts;av_packet_unref(s->p);if(x->blank)x->shed->give(x->mem),x->mem=nullptr;      /* 压完了，抄回来的那份就用不着了：图还在显卡那头，再要读再抄。原来攥着，录背景时白占十几格 */ l.unlock();done(0,0,(CMSampleBufferRef)(__bridge void*)o);return 0;}
// ---------- 一格格读片子文件 ----------
@interface AVAssetTrack(){@public NSString *path;int w,h;float rate;}@end @implementation AVAssetTrack -(CGSize)naturalSize{return CGSizeMake(w,h);}-(float)nominalFrameRate{return rate;}@end
@implementation AVAsset -(NSArray*)tracksWithMediaType:(NSString*)t{return @[];}@end
static int film(const char *path,AVFormatContext **f){*f=0;if(avOpen(f,path,0)<0)return -1;int s=-1;for(unsigned i=0;i<(*f)->nb_streams;i++)if(s<0&&(*f)->streams[i]->codecpar->codec_type==AVMEDIA_TYPE_VIDEO)s=int(i);else (*f)->streams[i]->discard=AVDISCARD_ALL;if(s<0||!avcodec_find_decoder((*f)->streams[s]->codecpar->codec_id)){avShut(f);return -1;}return s;}
@implementation AVURLAsset{NSURL *u;}+(instancetype)URLAssetWithURL:(NSURL*)u options:(NSDictionary*)o{AVURLAsset *a=[self new];a->u=u;return a;}-(NSURL*)URL{return u;}
-(NSArray*)tracksWithMediaType:(NSString*)t{AVFormatContext *f;const int s=[t isEqualToString:AVMediaTypeVideo]?film(u.path.fileSystemRepresentation,&f):-1;if(s<0)return @[];AVAssetTrack *k=[AVAssetTrack new];auto q=f->streams[s];k->path=u.path;k->w=q->codecpar->width;k->h=q->codecpar->height;k->rate=q->avg_frame_rate.den?float(av_q2d(q->avg_frame_rate)):0;avShut(&f);return @[k];}@end
@implementation AVAssetReaderTrackOutput{@public std::mutex g;AVAssetTrack *k;uint32_t kind;AVFormatContext *f;AVCodecContext *c;AVPacket *p;AVFrame *r;int s;std::shared_ptr<Shed> shed;bool last;std::atomic<int> state;}@synthesize alwaysCopiesSampleData;
+(instancetype)assetReaderTrackOutputWithTrack:(AVAssetTrack*)t outputSettings:(NSDictionary*)d{AVAssetReaderTrackOutput *o=[self new];o->k=t;o->kind=ask((__bridge CFDictionaryRef)d,kCVPixelBufferPixelFormatTypeKey,kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange);return o;}
-(void)shut{avcodec_free_context(&c);avShut(&f);av_packet_free(&p);av_frame_free(&r);}-(void)dealloc{[self shut];}
-(BOOL)open{std::lock_guard<std::mutex> l(g);s=film(k->path.fileSystemRepresentation,&f);if(s<0){state=AVAssetReaderStatusFailed;return NO;}auto q=f->streams[s]->codecpar;const AVCodec *d=avcodec_find_decoder(q->codec_id);c=avcodec_alloc_context3(d);avcodec_parameters_to_context(c,q);c->pkt_timebase=f->streams[s]->time_base;c->thread_count=2;if(kind==kCVPixelFormatType_32BGRA)c->get_format=[](AVCodecContext*,const AVPixelFormat *f){return f[0];};      // 带透明的片子，解码器把带透明的格式排在头一个，不挑就给不带的
 if(avcodec_open2(c,d,0)<0){[self shut];state=AVAssetReaderStatusFailed;return NO;}p=av_packet_alloc();r=av_frame_alloc();shed=shedFor(kind,k->w,k->h);state=AVAssetReaderStatusReading;return YES;}
-(CMSampleBufferRef)copyNextSampleBuffer{std::lock_guard<std::mutex> l(g);if(state!=AVAssetReaderStatusReading||!c)return 0;for(;;){int e=avcodec_receive_frame(c,r);
  if(e==0){VPix *x=shape(r,kind,k->w,k->h,shed);VSample *o=[VSample new];o->im=x;const auto b=f->streams[s]->time_base;o->pts=CMTimeMake(r->best_effort_timestamp*b.num,b.den);av_frame_unref(r);if(!x){state=AVAssetReaderStatusFailed;return 0;}return own<CMSampleBufferRef>(o);}
  if(e!=AVERROR(EAGAIN)){state=e==AVERROR_EOF?AVAssetReaderStatusCompleted:AVAssetReaderStatusFailed;[self shut];return 0;}if(last){state=AVAssetReaderStatusFailed;return 0;}
  e=av_read_frame(f,p);if(e<0){last=true;avcodec_send_packet(c,0);}else{if(p->stream_index==s)avcodec_send_packet(c,p);av_packet_unref(p);}}}@end
@implementation AVAssetReader{NSMutableArray *outs;}+(instancetype)assetReaderWithAsset:(AVAsset*)a error:(NSError**)e{AVAssetReader *r=[self new];r->outs=[NSMutableArray new];return r;}-(void)addOutput:(AVAssetReaderTrackOutput*)o{[outs addObject:o];}-(BOOL)startReading{for(AVAssetReaderTrackOutput *o in outs)if(![o open])return NO;return outs.count>0;}
-(void)cancelReading{for(AVAssetReaderTrackOutput *o in outs)o->state=AVAssetReaderStatusCancelled;}-(AVAssetReaderStatus)status{AVAssetReaderTrackOutput *o=outs.firstObject;return o?(AVAssetReaderStatus)o->state.load():AVAssetReaderStatusUnknown;}@end
