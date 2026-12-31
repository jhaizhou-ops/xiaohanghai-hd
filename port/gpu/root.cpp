// 根类 NSObject 里 ARC 文件写不出来的四个方法。retain、release、autorelease：挂了关联对象的东西头一回 retain 走消息，没有就拿到空；
// dealloc 要真的 object_dispose：内存、C++ 成员、关联对象都靠它放
#include <objc/runtime.h>
#include <atomic>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern "C"{id objc_retain_fast_np(id);void objc_release_fast_np(id);id objc_autorelease(id);}
static id keep(id s,SEL){return objc_retain_fast_np(s);}static void drop(id s,SEL){objc_release_fast_np(s);}static id later(id s,SEL){return objc_autorelease(s);}extern "C" unsigned short RtlCaptureStackBackTrace(unsigned long,unsigned long,void**,unsigned long*);extern "C" void *GetModuleHandleW(const wchar_t*);
// ZOMBIE=类名：这一类放掉时记下是谁放的，回头 root_who(地址) 说出来
struct Dead{const void *p;void *t[14];};static Dead dead[4096];static std::atomic<unsigned> deadN;static const char *grave=getenv("ZOMBIE");
static void end(id s,SEL){if(grave&&!strcmp(object_getClassName(s),grave)){Dead &d=dead[deadN++&4095];d.p=s;for(auto &x:d.t)x=0;RtlCaptureStackBackTrace(1,14,d.t,0);}object_dispose(s);}
extern "C" void root_who(const void *p){const size_t at=(size_t)GetModuleHandleW(0);for(unsigned i=deadN,n=0;i&&n<4096;i--,n++){Dead &d=dead[(i-1)&4095];if(d.p==p){fprintf(stderr,"[崩]");for(auto x:d.t)fprintf(stderr," %zx",x?(size_t)x-at:0);fputc('\n',stderr);return;}}fprintf(stderr,"[根] %p 没记到放过，一共记了 %u\n",p,deadN.load());}
struct Root{Root(){Class k=(Class)objc_getClass("NSObject");class_addMethod(k,sel_registerName("retain"),(IMP)keep,"@@:");class_addMethod(k,sel_registerName("release"),(IMP)drop,"v@:");class_addMethod(k,sel_registerName("autorelease"),(IMP)later,"@@:");class_replaceMethod(k,sel_registerName("dealloc"),(IMP)end,"v@:");}};
#ifdef __ELF__
static Root root;                                          // 靠链接次序排在类登记好以后，见 port/android/first.m
#else
__attribute__((init_priority(60000))) static Root root;
#endif
// 拷贝型属性（@property(copy)）的写入。libobjc2 自带的那几个静态链进来时，里头的 copy 消息号没登记，永远拿到空：存什么都是空。换成自己的
#include <mutex>
extern "C"{id objc_msgSend(id,SEL,...);void objc_release(id);id objc_retain(id);
static id dup(id a){static const SEL s=sel_registerName("copy");return a?((id(*)(id,SEL))objc_msgSend)(a,s):nullptr;}
static std::mutex gates[64];static std::mutex &gateOf(const void *p){return gates[((size_t)p>>4^(size_t)p>>12)&63];}
static void put(id o,ptrdiff_t at,id v){id *p=(id*)((char*)o+at),was;{std::lock_guard<std::mutex> g(gateOf(p));was=*p;*p=v;}objc_release(was);}
void objc_setProperty_atomic_copy(id o,SEL,id a,ptrdiff_t at){put(o,at,dup(a));}void objc_setProperty_nonatomic_copy(id o,SEL,id a,ptrdiff_t at){put(o,at,dup(a));}
void objc_setProperty_atomic(id o,SEL,id a,ptrdiff_t at){put(o,at,objc_retain(a));}void objc_setProperty_nonatomic(id o,SEL,id a,ptrdiff_t at){put(o,at,objc_retain(a));}
id objc_autoreleaseReturnValue(id);
id objc_getProperty(id o,SEL,ptrdiff_t at,bool atomic){if(!o)return nullptr;id *p=(id*)((char*)o+at),v;{std::lock_guard<std::mutex> g(gateOf(p));v=objc_retain(*p);}return objc_autoreleaseReturnValue(v);}
}
