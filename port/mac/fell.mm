// 画着玩家捏的船时显卡停过（命令缓冲报错、被系统判超时），记一笔：往后海上、海战照底下那条船画，图纸一个字不动。只编进 Intel Mac 版。
// 停的那一回当场就退，不等重开：系统把显卡重置以后，这个程序还能接着画，下一张起就没有捏的船。
// 记号认的是这块显卡和这版系统（驱动跟着系统走）：换了哪样都不作数。玩家在台子上点“再试一回”也擦掉。
// 停在台子上的记 1：台子自己就画捏的船，再进去还要停。别处记 2：台子照样能进。
#import <Metal/Metal.h>
#import <AppKit/AppKit.h>
#import <objc/runtime.h>
#import <QuartzCore/QuartzCore.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>
#define CURED "1"      // 治好了根子就加一，从前的记号全不作数
static std::atomic<int> lost{0},told{0},just{0},after{0};static std::atomic<double> drew{-9};static std::atomic<int> where{2};static id<MTLDevice> card;int (*own_table)(void);      // 是不是正开着捏船台（own.cpp 接上）
static NSString *file(void){const char *t=getenv("HAILU_HOME");return [(t&&*t?@(t):[NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory,NSUserDomainMask,YES)[0] stringByAppendingPathComponent:@"小航海时代"]) stringByAppendingPathComponent:@"显卡停过.txt"];}
static NSString *mine(void){return [NSString stringWithFormat:@"%s｜%@｜%@",CURED,card.name,NSProcessInfo.processInfo.operatingSystemVersionString];}
// 这三样和 Windows、安卓同名（port/gpu/mtl.mm），own.cpp 不分是谁
extern "C" int kit_own_lost(void){return lost;}
extern "C" int kit_own_tell(void){return told.exchange(0);}
extern "C" int kit_own_shut(void){return 0;}      // 整个关着捏船是手机联发科的事，这里没有
extern "C" int mac_own_just(void){return just.exchange(0);}
extern "C" void kit_own_again(void){if(lost!=2)return;fprintf(stderr,"[捏船] 玩家要再试一回，记号擦掉\n");lost=0;after=0;[NSFileManager.defaultManager removeItemAtPath:file() error:nil];}
extern "C" void mac_own_drew(void){where=own_table&&own_table()?1:2;drew=CACurrentMediaTime();}      // own.inc 每用一回捏船的画法就说一声。在台子上还是海上当场记：等报错时再看，刚离开台子那一下会算到海上去
// 显卡停过以后系统可能再不收这个程序的活：退成底船了还一连停，就存盘退出，别留一张死画面
static void leave(void){static std::atomic<bool> once{false};if(once.exchange(true))return;fprintf(stderr,"[显卡] 退成底船还是画不出来，存盘退出\n");dispatch_async(dispatch_get_main_queue(),^{
 NSAlert *a=[NSAlert new];a.messageText=@"小航海时代";a.informativeText=@"显卡停了，游戏要关掉重开。进度会先存好。";[a addButtonWithTitle:@"关掉"];if(!getenv("SILENT"))[a runModal];[NSApp terminate:nil];});}
static void fell(id<MTLCommandBuffer> c,int at){
 NSError *e=c.error;fprintf(stderr,"[RED] 显卡停了一下：%s（%ld），这一笔 %.0f 毫秒，%s\n",e.localizedDescription.UTF8String?:"没说",(long)e.code,1e3*(c.GPUEndTime-c.GPUStartTime),at==1?"捏船台上":at==2?"画着捏的船":"没画捏的船");
 if(!at){if(lost&&++after>=60)leave();return;}
 int was=0;if(!lost.compare_exchange_strong(was,at))return;just=at==2;NSString *f=file();NSString *old=[NSString stringWithContentsOfFile:f encoding:NSUTF8StringEncoding error:nil];NSArray *L=[old componentsSeparatedByString:@"\n"];NSString *past=L.count>2?[[L subarrayWithRange:NSMakeRange(2,MIN(L.count-2,12ul))] componentsJoinedByString:@"\n"]:@"";
 NSError *no=nil;[NSFileManager.defaultManager createDirectoryAtPath:f.stringByDeletingLastPathComponent withIntermediateDirectories:YES attributes:nil error:nil];
 if(![[NSString stringWithFormat:@"%@\n%d\n%@ %@（%ld）\n%@",mine(),at,NSDate.date,e.localizedDescription,(long)e.code,past] writeToFile:f atomically:YES encoding:NSUTF8StringEncoding error:&no])fprintf(stderr,"[捏船] 记不下来：%s\n",no.localizedDescription.UTF8String);
 fprintf(stderr,"[捏船] 往后照底下那条船画，记在 %s\n",f.UTF8String);
}
static void (*commit_)(id,SEL);
static void commit(id<MTLCommandBuffer> c,SEL s){
 const int at=CACurrentMediaTime()-drew<.5&&!lost?where.load():0;      // 一停，前后脚交的几笔都会报错，都算它头上
 if(at||lost)[c addCompletedHandler:^(id<MTLCommandBuffer> d){if(d.status==MTLCommandBufferStatusError)fell(d,at);else if(lost)after=0;}];commit_(c,s);
}
void fell_hang(id<MTLDevice> dev){
 card=dev;const Class k=object_getClass([[dev newCommandQueue] commandBuffer]);Method m=class_getInstanceMethod(k,@selector(commit));if(!m){fprintf(stderr,"[捏船] 交活的口子没接上\n");abort();}
 commit_=(decltype(commit_))method_getImplementation(m);if(!class_addMethod(k,@selector(commit),(IMP)commit,method_getTypeEncoding(m)))method_setImplementation(m,(IMP)commit);
 NSArray *L=[[NSString stringWithContentsOfFile:file() encoding:NSUTF8StringEncoding error:nil] componentsSeparatedByString:@"\n"];if(L.count<2)return;
 if(![L[0] isEqual:mine()]){fprintf(stderr,"[捏船] 从前停过（%s），显卡或系统换过了，不作数\n",[L[0] UTF8String]);return;}
 lost=[L[1] intValue]==1?1:2;told=1;fprintf(stderr,"[捏船] 这台从前画着它停过，照底下那条船画：%s\n",L.count>2?[L[2] UTF8String]:"");
}
