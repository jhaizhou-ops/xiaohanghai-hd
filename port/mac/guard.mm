// “装成 Intel 显卡”（INTEL=1，只给测试用）：在苹果芯片上按 Intel、AMD 的规矩查每一笔，犯了就停。贴图那几样在 plain.mm 里查，这里查命令。
// 规矩出自苹果的 Metal Feature Set Tables（Mac2 一栏）：拷缓冲、填缓冲要按 4 字节对齐；线程组内存 16 字节一格；一次最多绑多少。
// 常量缓冲的起点要按 32 字节对齐，可接口上看不出一块缓冲着色器拿它当常量还是当普通内存，没对齐的先记下来报名字，人去看着色器。
#import <Metal/Metal.h>
#import <objc/runtime.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <set>
#include <string>
#include <dlfcn.h>
#include <execinfo.h>
static void stop(const char *what,unsigned long a,unsigned long b){fprintf(stderr,"[装成 Intel] %s：%lu %lu\n",what,a,b);void *at[24];backtrace_symbols_fd(at,backtrace(at,24),2);abort();}
static void odd(const char *stage,unsigned long index,unsigned long offset,void *from){
 if(!(offset&31))return;static const char *const fine[]={"drawRows","projectBlocks","shadeBatteries104","drawSections","drawHome","reach107"};      // 看过着色器：这几处都是普通内存（device const），不用对齐
 static std::mutex gate;static std::set<std::string> seen;Dl_info i{};dladdr(from,&i);char s[400];snprintf(s,sizeof s,"[装成 Intel] %s %lu 号起点 %% 32 不是 0，叫的是 %s",stage,index,i.dli_sname?:"?");for(auto f:fine)if(i.dli_sname&&strstr(i.dli_sname,f))return;std::lock_guard<std::mutex> l(gate);if(seen.insert(s).second)fprintf(stderr,"%s（起点 %lu）\n",s,offset);}
template<class F> static F take(id thing,SEL s,F to){Method m=class_getInstanceMethod(object_getClass(thing),s);if(!m){fprintf(stderr,"[装成 Intel] 没有这个口子 %s\n",sel_getName(s));abort();}const IMP was=method_getImplementation(m);if(!class_addMethod(object_getClass(thing),s,(IMP)to,method_getTypeEncoding(m)))method_setImplementation(m,(IMP)to);return (F)was;}
typedef void (*Bind)(id,SEL,id,NSUInteger,NSUInteger);typedef void (*Shift)(id,SEL,NSUInteger,NSUInteger);
#define BIND(n,name) static Bind n##_;static void n(id e,SEL s,id b,NSUInteger o,NSUInteger i){odd(name,i,o,__builtin_return_address(0));n##_(e,s,b,o,i);}
#define SHIFT(n,name) static Shift n##_;static void n(id e,SEL s,NSUInteger o,NSUInteger i){odd(name,i,o,__builtin_return_address(0));n##_(e,s,o,i);}
BIND(vb,"顶点缓冲")BIND(fb,"像素缓冲")BIND(kb,"计算缓冲")SHIFT(vo,"顶点缓冲")SHIFT(fo,"像素缓冲")SHIFT(ko,"计算缓冲")
static void (*fill_)(id,SEL,id,NSRange,uint8_t);static void fill(id e,SEL s,id b,NSRange r,uint8_t v){if((r.location|r.length)&3)stop("填缓冲没按 4 字节对齐",r.location,r.length);fill_(e,s,b,r,v);}
static void (*copy_)(id,SEL,id,NSUInteger,id,NSUInteger,NSUInteger);static void copy(id e,SEL s,id a,NSUInteger ao,id b,NSUInteger bo,NSUInteger n){if((ao|bo|n)&3)stop("拷缓冲没按 4 字节对齐",ao|bo,n);copy_(e,s,a,ao,b,bo,n);}
static void (*room_)(id,SEL,NSUInteger,NSUInteger);static void room(id e,SEL s,NSUInteger n,NSUInteger i){if(n&15||n>32768)stop("线程组内存",n,i);room_(e,s,n,i);}
static void (*go_)(id,SEL,MTLSize,MTLSize);static void go(id e,SEL s,MTLSize a,MTLSize b){if(b.width*b.height*b.depth>1024)stop("一组太多线程",b.width,b.height);go_(e,s,a,b);}
// 数一数抄了几回画布：帆影剥第二层、奥义换景。走查完报一次，免得那条路其实没走到
static std::atomic<int> blits[2];static void (*whole_)(id,SEL,id,id);static void whole(id e,SEL s,id a,id b){blits[[a pixelFormat]==MTLPixelFormatRGBA16Float?0:1]++;whole_(e,s,a,b);}
void guard_hang(id<MTLDevice> dev){
 auto cb=[[dev newCommandQueue] commandBuffer];MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:8 height:8 mipmapped:NO];d.usage=MTLTextureUsageRenderTarget;d.storageMode=MTLStorageModePrivate;
 auto p=[MTLRenderPassDescriptor new];p.colorAttachments[0].texture=[dev newTextureWithDescriptor:d];p.colorAttachments[0].loadAction=MTLLoadActionClear;
 id r=[cb renderCommandEncoderWithDescriptor:p];vb_=take(r,@selector(setVertexBuffer:offset:atIndex:),vb);fb_=take(r,@selector(setFragmentBuffer:offset:atIndex:),fb);vo_=take(r,@selector(setVertexBufferOffset:atIndex:),vo);fo_=take(r,@selector(setFragmentBufferOffset:atIndex:),fo);[r endEncoding];
 id k=[cb computeCommandEncoder];kb_=take(k,@selector(setBuffer:offset:atIndex:),kb);ko_=take(k,@selector(setBufferOffset:atIndex:),ko);room_=take(k,@selector(setThreadgroupMemoryLength:atIndex:),room);go_=take(k,@selector(dispatchThreadgroups:threadsPerThreadgroup:),go);[k endEncoding];
 id b=[cb blitCommandEncoder];fill_=take(b,@selector(fillBuffer:range:value:),fill);copy_=take(b,@selector(copyFromBuffer:sourceOffset:toBuffer:destinationOffset:size:),copy);whole_=take(b,@selector(copyFromTexture:toTexture:),whole);[b endEncoding];[cb commit];atexit([]{fprintf(stderr,"[装成 Intel] 收尾：帆影剥第二层 %d 回，奥义抄画布 %d 回\n",blits[0].load(),blits[1].load());});
 // 显卡那份占了多少：老核显最多给 1.5 GB，每高出 50 MB 说一声
 static dispatch_source_t tick=dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER,0,0,dispatch_get_global_queue(QOS_CLASS_UTILITY,0));dispatch_source_set_timer(tick,DISPATCH_TIME_NOW,NSEC_PER_SEC/4,0);dispatch_source_set_event_handler(tick,^{static size_t top;const size_t n=dev.currentAllocatedSize;if(n>top+50000000)top=n,fprintf(stderr,"[装成 Intel] 显卡占用到了 %zu MB\n",n/1000000);});dispatch_resume(tick);
 fprintf(stderr,"[装成 Intel] 开着：%s 按 Intel、AMD 显卡的规矩查\n",dev.name.UTF8String);
}
