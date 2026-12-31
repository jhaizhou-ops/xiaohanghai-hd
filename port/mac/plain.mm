// 普通显卡（Intel、AMD）没有、main/ 又在用的几样，都在这一处补：装在造贴图、填贴图的口子上，main/ 不用知道。只编进 Intel Mac 版。
//   ASTC 贴图：显卡不认，加载时解成 RGBA8。占用是原来的 4 到 9 倍，开着 PLAIN_TELL=1 会报实数。
//   只在芯片内存里的画布：换成普通的私有画布。
//   共享的贴图：这类显卡的贴图只有“托管”和“私有”两种，换成托管，填的时候系统自己送过去。
//   映射着文件的内存直接当贴图：不走，调用的地方自己会退回去读文件（watch.inc 的 file_texture）。
// 从画布读回当前颜色那三处换的是写法，在着色器里（PLAIN_GPU）。
// INTEL=1 是测试用的“装成 Intel 显卡”：在苹果芯片上跑也按那类显卡的规矩，漏过来一样就当场停，报是谁。
#import <Metal/Metal.h>
#import <objc/runtime.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <vector>
#include <dlfcn.h>
#include <execinfo.h>
#include <sys/mman.h>
#include "astcenc.h"
#undef MTLCreateSystemDefaultDevice
extern "C" id<MTLDevice> MTLCreateSystemDefaultDevice(void) NS_RETURNS_RETAINED;extern "C" id<MTLDevice> mac_gpu(void) NS_RETURNS_RETAINED;
#include "pick.h"
static id<MTLDevice> chosen;extern "C" id<MTLDevice> mac_gpu(void){return chosen;}
static void choose(){
 NSArray *all=MTLCopyAllDevices();id<MTLDevice> sys=MTLCreateSystemDefaultDevice();NSUserDefaults *u=NSUserDefaults.standardUserDefaults;
 NSString *key=[@"独显没走稳 " stringByAppendingString:NSBundle.mainBundle.infoDictionary[@"CFBundleVersion"]?:@"0"];const int fell=int([u integerForKey:key]);chosen=pickGpu(all,sys,fell,getenv("GPU"));
 if(all.count<2)return;fprintf(stderr,"[显卡] 有 %lu 块，用 %s%s\n",(unsigned long)all.count,chosen.name.UTF8String,fell>=2?"：独立的那块连着两回没走稳":"");
 if(chosen.lowPower)return;[u setInteger:fell+1 forKey:key];[u synchronize];static NSString *const kept=key;const auto fine=^{[NSUserDefaults.standardUserDefaults removeObjectForKey:kept];};
 dispatch_after(dispatch_time(DISPATCH_TIME_NOW,90*NSEC_PER_SEC),dispatch_get_main_queue(),fine);[NSNotificationCenter.defaultCenter addObserverForName:@"NSApplicationWillTerminateNotification" object:nil queue:nil usingBlock:^(NSNotification*){fine();}];      // 自己好好退的也算走稳
}
static bool strict,tell;static std::atomic<long long> loose{0},tight{0};static const char BLOCK=0;      // loose 解开以后占多少，tight 原来多少
static void halt(NSString *what){fprintf(stderr,"[普通显卡] 漏过来了：%s\n",what.UTF8String);void *at[24];backtrace_symbols_fd(at,backtrace(at,24),2);abort();}
static int edge(MTLPixelFormat f){return f==MTLPixelFormatASTC_4x4_LDR?4:f==MTLPixelFormatASTC_5x5_LDR?5:f==MTLPixelFormatASTC_6x6_LDR?6:f==MTLPixelFormatASTC_8x8_LDR?8:0;}
static bool foreign(MTLPixelFormat f){return f>=MTLPixelFormatASTC_4x4_sRGB&&f<=MTLPixelFormatASTC_12x12_HDR||f>=MTLPixelFormatPVRTC_RGB_2BPP&&f<=MTLPixelFormatETC2_RGB8A1_sRGB||f>=MTLPixelFormatB5G6R5Unorm&&f<=MTLPixelFormatBGR5A1Unorm||f==MTLPixelFormatR8Unorm_sRGB||f==MTLPixelFormatRG8Unorm_sRGB;}
// ———— 解 ASTC ————
// 临时的大块直接向系统借，用完就还：malloc 会把放掉的留着，开一回海白占一百多 MB（pack.h 的 pack_room 也是为这个）
struct Room{uint8_t *p;size_t n;explicit Room(size_t k):p(nullptr),n(k){if(k){void *q=mmap(nullptr,k,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);if(q==MAP_FAILED)halt(@"借不到内存");p=(uint8_t*)q;}}~Room(){if(p)munmap(p,n);}Room(const Room&)=delete;};
// 解码器一份十几兆，造一份要几毫秒：装贴图时几条线轮着用，两秒没人用就全放掉
static std::mutex coders;static std::vector<std::pair<int,astcenc_context*>> idle;static unsigned long coderTurn;
static astcenc_context *coder(int b){
 {std::lock_guard<std::mutex> l(coders);coderTurn++;for(size_t i=0;i<idle.size();i++)if(idle[i].first==b){auto x=idle[i].second;idle.erase(idle.begin()+i);return x;}}
 astcenc_context *x=nullptr;astcenc_config c;if(astcenc_config_init(ASTCENC_PRF_LDR,b,b,1,ASTCENC_PRE_FAST,ASTCENC_FLG_DECOMPRESS_ONLY,&c)||astcenc_context_alloc(&c,1,&x))halt(@"贴图解码器起不来");return x;}
static void rest(int b,astcenc_context *x){
 unsigned long turn;{std::lock_guard<std::mutex> l(coders);if(idle.size()>=4){auto old=idle.front().second;idle.erase(idle.begin());astcenc_context_free(old);}idle.push_back({b,x});turn=++coderTurn;}
 dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{std::lock_guard<std::mutex> l(coders);if(turn!=coderTurn)return;for(auto &q:idle)astcenc_context_free(q.second);idle.clear();});}
static void unpack(const uint8_t *p,size_t row,int b,int w,int h,uint8_t *to){
 const size_t across=(w+b-1)/b,down=(h+b-1)/b;static const uint8_t flat[8]={0xfc,0xfd,0xff,0xff,0xff,0xff,0xff,0xff};
 bool same=!memcmp(p,flat,8);for(size_t y=0;y<down&&same;y++)for(size_t x=0;x<across&&same;x++)same=!memcmp(p+y*row+16*x,p,16);      // 整片一个颜色的（先铺一层透明）不必一格格解
 if(same){const uint8_t c[4]={p[9],p[11],p[13],p[15]};for(size_t i=0;i<size_t(w)*h;i++)memcpy(to+4*i,c,4);return;}
 Room own(row!=across*16?across*down*16:0);if(own.p){for(size_t y=0;y<down;y++)memcpy(own.p+y*across*16,p+y*row,across*16);p=own.p;}
 astcenc_context *x=coder(b);
 void *slice=to;astcenc_image im{unsigned(w),unsigned(h),1,ASTCENC_TYPE_U8,&slice};const astcenc_swizzle k{ASTCENC_SWZ_R,ASTCENC_SWZ_G,ASTCENC_SWZ_B,ASTCENC_SWZ_A};
 if(astcenc_decompress_image(x,p,across*down*16,&im,&k,0))halt(@"贴图解不开");astcenc_decompress_reset(x);
 rest(b,x);
}
// ———— 换口子 ————
template<class F> static F swap(Class k,SEL s,F to){Method m=class_getInstanceMethod(k,s);if(!m)return nullptr;const IMP was=method_getImplementation(m);if(was==(IMP)to)return nullptr;      // 方法可能是父类的：在自己这一类上另加一个，不动别人
 if(!class_addMethod(k,s,(IMP)to,method_getTypeEncoding(m)))method_setImplementation(class_getInstanceMethod(k,s),(IMP)to);return (F)was;}
// 贴图可能不止一种类（系统按用途分），哪种类造过压缩贴图就挂哪种，各记各原来的函数
struct Kind{Class k;void (*put)(id,SEL,MTLRegion,NSUInteger,const void*,NSUInteger);void (*put3)(id,SEL,MTLRegion,NSUInteger,NSUInteger,const void*,NSUInteger,NSUInteger);void (*get)(id,SEL,void*,NSUInteger,MTLRegion,NSUInteger);};
static Kind kinds[8];static std::atomic<int> many{0};
static const Kind &kind(id t){const Class k=object_getClass(t);for(int i=0,n=many;i<n;i++)if(kinds[i].k==k)return kinds[i];halt([NSString stringWithFormat:@"没挂过的贴图 %@",k]);return kinds[0];}
static void put3(id t,SEL s,MTLRegion r,NSUInteger level,NSUInteger slice,const void *p,NSUInteger row,NSUInteger image){
 const int b=[objc_getAssociatedObject(t,&BLOCK) intValue];if(!b){kind(t).put3(t,s,r,level,slice,p,row,image);return;}
 const int w=int(r.size.width),h=int(r.size.height);if(r.size.depth!=1)halt(@"立体的压缩贴图");Room to(size_t(w)*h*4);unpack((const uint8_t*)p,row,b,w,h,to.p);
 kind(t).put3(t,s,r,level,slice,to.p,w*4,size_t(w)*4*h);
}
static void put(id t,SEL s,MTLRegion r,NSUInteger level,const void *p,NSUInteger row){
 if(!objc_getAssociatedObject(t,&BLOCK))kind(t).put(t,s,r,level,p,row);else put3(t,@selector(replaceRegion:mipmapLevel:slice:withBytes:bytesPerRow:bytesPerImage:),r,level,0,p,row,0);
}
// 还有人要读原来那一块（pack.h 的 pack_cell，表里一格一个颜色）：照同色块的写法还给它。只有含着左上角那一点的那块是它的，取正中会落到隔壁（城里的人因此只剩半身过，走查全绿，是看图看出来的）
static void get(id t,SEL s,void *to,NSUInteger row,MTLRegion r,NSUInteger level){
 if(!objc_getAssociatedObject(t,&BLOCK)){kind(t).get(t,s,to,row,r,level);return;}
 if(row!=16||r.size.width>8||r.size.height>8)halt(@"整片读压缩贴图");
 uint8_t c[4];kind(t).get(t,s,c,4,MTLRegionMake2D(r.origin.x,r.origin.y,1,1),level);uint8_t z[16]={0xfc,0xfd,0xff,0xff,0xff,0xff,0xff,0xff};for(int i=0;i<4;i++)z[8+2*i]=z[9+2*i]=c[i];memcpy(to,z,16);
}
static void hangTexture(id t){static std::mutex gate;std::lock_guard<std::mutex> l(gate);const Class k=object_getClass(t);int n=many;for(int i=0;i<n;i++)if(kinds[i].k==k)return;if(n==8)halt(@"贴图的种类太多");
 Kind q{k};const auto old=[&](SEL s){return method_getImplementation(class_getInstanceMethod(k,s));};q.put=(decltype(q.put))old(@selector(replaceRegion:mipmapLevel:withBytes:bytesPerRow:));q.put3=(decltype(q.put3))old(@selector(replaceRegion:mipmapLevel:slice:withBytes:bytesPerRow:bytesPerImage:));q.get=(decltype(q.get))old(@selector(getBytes:bytesPerRow:fromRegion:mipmapLevel:));
 kinds[n]=q;many=n+1;      // 先记好原来的再换：别的线程可能正在填别的贴图
 if(!swap(k,@selector(replaceRegion:mipmapLevel:withBytes:bytesPerRow:),put)||!swap(k,@selector(replaceRegion:mipmapLevel:slice:withBytes:bytesPerRow:bytesPerImage:),put3)||!swap(k,@selector(getBytes:bytesPerRow:fromRegion:mipmapLevel:),get))halt(@"贴图的口子没接上");}
static MTLTextureDescriptor *plain(MTLTextureDescriptor *d){
 const int b=edge(d.pixelFormat);const bool shared=d.storageMode==MTLStorageModeShared||d.storageMode==MTLStorageModeMemoryless;if(!b&&!shared){if(strict&&foreign(d.pixelFormat))halt([NSString stringWithFormat:@"贴图格式 %lu",(unsigned long)d.pixelFormat]);return d;}
 const bool depth=d.pixelFormat>=MTLPixelFormatDepth16Unorm&&d.pixelFormat<=MTLPixelFormatX24_Stencil8,ms=d.sampleCount>1;
 d=[d copy];if(b)d.pixelFormat=MTLPixelFormatRGBA8Unorm;else if(foreign(d.pixelFormat))halt([NSString stringWithFormat:@"贴图格式 %lu",(unsigned long)d.pixelFormat]);
 d.storageMode=d.storageMode==MTLStorageModeMemoryless||depth||ms?MTLStorageModePrivate:MTLStorageModeManaged;return d;
}
typedef id (*Make)(id,SEL,MTLTextureDescriptor*) NS_RETURNS_RETAINED;typedef id (*Face)(id,SEL,MTLTextureDescriptor*,IOSurfaceRef,NSUInteger) NS_RETURNS_RETAINED;static Make make_;static Face face_;static BOOL (*family_)(id,SEL,MTLGPUFamily);
static id make(id dev,SEL s,MTLTextureDescriptor *d) NS_RETURNS_RETAINED;
static id make(id dev,SEL s,MTLTextureDescriptor *d){
 const int b=edge(d.pixelFormat);id<MTLTexture> t=make_(dev,s,plain(d));if(!t)return nil;
 if(b){hangTexture(t);objc_setAssociatedObject(t,&BLOCK,@(b),OBJC_ASSOCIATION_RETAIN);
  if(tell){long long n=0;for(NSUInteger m=0;m<d.mipmapLevelCount;m++)n+=(long long)MAX(1,d.width>>m)*MAX(1,d.height>>m)*d.arrayLength;loose+=4*n;tight+=16*n/(b*b);fprintf(stderr,"[普通显卡] 解开一张 %lu×%lu %d×%d，%.1f → %.1f MB；累计 %.0f → %.0f MB\n",(unsigned long)d.width,(unsigned long)d.height,b,b,16.*n/(b*b)/1e6,4e-6*n,tight/1e6,loose/1e6);}}
 return t;
}
static id face(id dev,SEL s,MTLTextureDescriptor *d,IOSurfaceRef from,NSUInteger plane) NS_RETURNS_RETAINED;
static id face(id dev,SEL s,MTLTextureDescriptor *d,IOSurfaceRef from,NSUInteger plane){return face_(dev,s,::plain(d),from,plane);}
// 只在装成 Intel 时换：我们自己的代码来问，答“没有苹果的显卡、也没有 Metal 3”（最老的 Radeon Pro 500 系就没有）；系统的框架来问，照实答，不然它连分层渲染都不肯开
extern "C" const struct mach_header_64 _mh_execute_header;
static __attribute__((noinline)) BOOL family(id dev,SEL s,MTLGPUFamily f){Dl_info i{};dladdr(__builtin_return_address(0),&i);if(i.dli_fbase!=&_mh_execute_header)return family_(dev,s,f);return f==MTLGPUFamilyMac2||f>=MTLGPUFamilyCommon1&&f<=MTLGPUFamilyCommon3;}
static NSUInteger never(id,SEL,MTLPixelFormat){return NSUInteger(1)<<40;}      // 没有哪一行有这么长：调用的地方一除就知道不行
static BOOL yes(id,SEL){return YES;}      // 一律当小显卡：画质默认性能模式，撑不住能一路缩小（display.inc、adaptive.inc 照这个定）。带独立显卡的也这样起步，玩家自己能往上调
void fell_hang(id<MTLDevice> dev);      // fell.mm：画着捏的船停过没有
void guard_hang(id<MTLDevice> dev);      // guard.mm：INTEL=1 才挂
__attribute__((constructor)) static void hang(){@autoreleasepool{
 strict=getenv("INTEL")!=nullptr;tell=getenv("PLAIN_TELL")!=nullptr;
 choose();id<MTLDevice> dev=chosen;if(!dev)return;const Class k=object_getClass(dev);
 make_=swap(k,@selector(newTextureWithDescriptor:),make);face_=swap(k,@selector(newTextureWithDescriptor:iosurface:plane:),face);if(strict)family_=swap(k,@selector(supportsFamily:),family);swap(k,@selector(minimumLinearTextureAlignmentForPixelFormat:),never);
 if(!swap(k,@selector(isLowPower),yes)){fprintf(stderr,"[普通显卡] isLowPower 没接上\n");abort();}
 if(!make_||!face_||(strict&&!family_)){fprintf(stderr,"[普通显卡] 口子没接上：%s\n",class_getName(k));abort();}
 if(strict)guard_hang(dev);
 fell_hang(dev);
}}
