#pragma once
// 仪表的账。HUD_COST=10：每十秒报一次，每一块重画了几次、每次几毫秒、多大、往上屏传了多少；主线程上每一步每格摊多少处理器。
// 平时不开，只剩一次判断。毫秒都是这条线程真正占处理器的时间，等锁、被别人挤开的不算；“等”另列。
#include <map>
#include <string>
#include <mutex>
#include <atomic>
#include <mach/mach.h>
#include <pthread.h>
#include <time.h>
struct HudCost{
    struct Row{long n=0;double cpu=0,wall=0,most=0,mb=0;int w=0,h=0;};
    std::map<std::string,Row> step,part;std::mutex gate;double began=0,every=0;bool on=false;double mainWas=0;thread_t mainThread=0;
    static double now(clockid_t c){timespec t;clock_gettime(c,&t);return t.tv_sec*1e3+t.tv_nsec*1e-6;}
    static HudCost &it(){static HudCost c;static bool once=[]{if(const char *e=getenv("HUD_COST")){c.every=atof(e)*1e3;c.on=c.every>0;}return true;}();(void)once;return c;}
    static double spent(thread_t t){thread_basic_info_data_t i;mach_msg_type_number_t n=THREAD_BASIC_INFO_COUNT;if(!t||thread_info(t,THREAD_BASIC_INFO,(thread_info_t)&i,&n))return 0;return (i.user_time.seconds+i.system_time.seconds)*1e3+(i.user_time.microseconds+i.system_time.microseconds)*1e-3;}
    void add(std::map<std::string,Row> &m,const char *name,double cpu,double wall,int w=0,int h=0){
        std::lock_guard<std::mutex> g(gate);auto &r=m[name];r.n++;r.cpu+=cpu;r.wall+=wall;r.most=std::max(r.most,cpu);if(w){r.w=w;r.h=h;r.mb+=w*4./1e6*h;}
    }
    void beat(){                                             // 主线程上每一拍叫一次，到点就报
        if(!on)return;const double t=now(CLOCK_MONOTONIC);std::lock_guard<std::mutex> g(gate);if(!began){began=t;mainThread=pthread_mach_thread_np(pthread_self());mainWas=spent(mainThread);return;}
        if(t-began<every)return;const double f=(t-began)*.06,main=spent(mainThread);      // 60 格一秒
        fprintf(stderr,"HUDCOST %.1f 秒 %.0f 格，主线程每格共 %.3f 毫秒\n",(t-began)/1e3,f,(main-mainWas)/f);
        for(auto &[k,r]:step)fprintf(stderr,"HUDCOST   主线程 %-14s %5ld 次，每次 %.3f，最慢 %.2f，每格摊 %.4f，等 %.4f\n",k.c_str(),r.n,r.cpu/r.n,r.most,r.cpu/f,std::max(0.,r.wall-r.cpu)/f);
        double all=0,mb=0;for(auto &[k,r]:part){all+=r.cpu;mb+=r.mb;fprintf(stderr,"HUDCOST   画 %-6s %4ld 次，每次 %.2f，最慢 %.2f，每格摊 %.4f，%dx%d，共传 %.1f MB\n",k.c_str(),r.n,r.cpu/r.n,r.most,r.cpu/f,r.w,r.h,r.mb);}
        fprintf(stderr,"HUDCOST   画的合计每格 %.4f 毫秒，传 %.1f MB\n",all/f,mb);step.clear();part.clear();began=t;mainWas=main;
    }
};
struct HudStep{                                              // 套在一段代码外头
    const char *name;double cpu,wall;bool on;HudStep(const char *n):name(n),on(HudCost::it().on){if(on)cpu=HudCost::now(CLOCK_THREAD_CPUTIME_ID),wall=HudCost::now(CLOCK_MONOTONIC);}
    ~HudStep(){if(on)HudCost::it().add(HudCost::it().step,name,HudCost::now(CLOCK_THREAD_CPUTIME_ID)-cpu,HudCost::now(CLOCK_MONOTONIC)-wall);}
};
template<class F>CGImageRef hudDraw(const char *name,F work){        // 套在画一块的外头
    if(!HudCost::it().on)return work();const double c=HudCost::now(CLOCK_THREAD_CPUTIME_ID),w=HudCost::now(CLOCK_MONOTONIC);CGImageRef m=work();
    HudCost::it().add(HudCost::it().part,name,HudCost::now(CLOCK_THREAD_CPUTIME_ID)-c,HudCost::now(CLOCK_MONOTONIC)-w,m?int(CGImageGetWidth(m)):0,m?int(CGImageGetHeight(m)):0);return m;
}
// 画好的图放进共享内存（IOSurface）再交给图层：上屏那头直接拿去用，主线程提交时不用再拷一遍。在后台画图那条线上叫
#include <IOSurface/IOSurfaceRef.h>
#include <CoreGraphics/CoreGraphics.h>
static id hudShare(CGImageRef m){
    if(!m)return nil;static const bool plain=getenv("HUD_SNAP")!=nullptr;if(plain)return (__bridge id)m;      // renderInContext 画不出共享内存里的图，核对时用原样的
    const size_t w=CGImageGetWidth(m),h=CGImageGetHeight(m),row=IOSurfaceAlignProperty(kIOSurfaceBytesPerRow,w*4);
    NSDictionary *want=@{(id)kIOSurfaceWidth:@(w),(id)kIOSurfaceHeight:@(h),(id)kIOSurfaceBytesPerElement:@4,(id)kIOSurfaceBytesPerRow:@(row),(id)kIOSurfaceAllocSize:@(IOSurfaceAlignProperty(kIOSurfaceAllocSize,row*h)),(id)kIOSurfacePixelFormat:@((uint32_t)'BGRA')};
    IOSurfaceRef s=IOSurfaceCreate((__bridge CFDictionaryRef)want);if(!s)return (__bridge id)m;
    CGColorSpaceRef q=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);if(CFPropertyListRef p=CGColorSpaceCopyPropertyList(q)){IOSurfaceSetValue(s,kIOSurfaceColorSpace,p);CFRelease(p);}
    IOSurfaceLock(s,0,NULL);CGContextRef c=CGBitmapContextCreate(IOSurfaceGetBaseAddress(s),w,h,8,row,q,(CGBitmapInfo)kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);CGColorSpaceRelease(q);
    CGContextSetBlendMode(c,kCGBlendModeCopy);CGContextSetInterpolationQuality(c,kCGInterpolationNone);CGContextDrawImage(c,CGRectMake(0,0,w,h),m);CGContextRelease(c);IOSurfaceUnlock(s,0,NULL);return CFBridgingRelease(s);
}

// 帆转进绿的一段，手上轻轻一顿。航行、海战共用
static void notch(void){
#if TARGET_OS_IPHONE
    static UIImpactFeedbackGenerator *tap;if(!tap)tap=[[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleLight];[tap impactOccurred];[tap prepare];
#else
    [NSHapticFeedbackManager.defaultPerformer performFeedbackPattern:NSHapticFeedbackPatternAlignment performanceTime:NSHapticFeedbackPerformanceTimeNow];
#endif
}
