// Mac 上能单独拿走的那份应用（app/mac/build.py 出的）：应用里带着 game/，资源包放在应用旁边、上一层，几层夹子里都翻得到，头一次打开解一回。在工作区里跑的 bin/world 没有 game/，这里什么也不做。
// 认包、解包、搭树和 iPhone 是同一份（../parcel.h）。
#import <AppKit/AppKit.h>
#include "../parcel.h"
#include "../play.h"
#include "../carry_apple.inc"
#include <dlfcn.h>
#include "../box_apple.inc"
static void macSay(NSString *words,NSArray<NSString*> *picks,NSModalResponse *got){NSAlert *a=[NSAlert new];a.messageText=@"小航海时代";a.informativeText=words;for(NSString *n in picks)[a addButtonWithTitle:n];[NSApp activateIgnoringOtherApps:YES];const NSModalResponse r=[a runModal];if(got)*got=r;}
// 应用真正放在哪。从网上下的，系统先挪到临时位置再打开，旁边什么也没有：问系统原来在哪；问不出来，moved 是真，改请玩家选
static NSString *macHome(bool &moved){
    NSURL *u=NSBundle.mainBundle.bundleURL;moved=[u.path containsString:@"/AppTranslocation/"];if(moved){void *h=dlopen("/System/Library/Frameworks/Security.framework/Security",RTLD_LAZY);auto ask=h?(CFURLRef(*)(CFURLRef,CFErrorRef*))dlsym(h,"SecTranslocateCreateOriginalPathForURL"):nullptr;
        if(ask)if(NSURL *was=CFBridgingRelease(ask((__bridge CFURLRef)u,nullptr)))if(![was.path containsString:@"/AppTranslocation/"]){u=was;moved=false;}}
    return u.path.stringByDeletingLastPathComponent;}
// 双击存档备份：系统发来一声“打开这个文件”，问要不要恢复。游戏还没开起来的，等标题出来再问
@interface MacOpen:NSObject @end
@implementation MacOpen
-(void)open:(NSAppleEventDescriptor*)e with:(NSAppleEventDescriptor*)r{NSAppleEventDescriptor *L=[e paramDescriptorForKeyword:keyDirectObject];if(L.numberOfItems<1)return;NSURL *u=[NSURL URLWithString:[[NSString alloc]initWithData:[[L descriptorAtIndex:1] coerceToDescriptorType:typeFileURL].data encoding:NSUTF8StringEncoding]?:@""];if(!u.isFileURL)return;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(NSApp.mainWindow?0:4)*NSEC_PER_SEC),dispatch_get_main_queue(),^{carryBring(u,^(NSString *w){if(w)carryAsk(carryApp(),w,@[@"知道了"],^(int){});});});}
@end
static void macListen(void){static MacOpen *m;m=[MacOpen new];[NSNotificationCenter.defaultCenter addObserverForName:NSApplicationWillFinishLaunchingNotification object:nil queue:nil usingBlock:^(NSNotification*){[NSAppleEventManager.sharedAppleEventManager setEventHandler:m andSelector:@selector(open:with:) forEventClass:kCoreEventClass andEventID:kAEOpenDocuments];}];}
// 旁边往里翻三层，再翻上一层；上一层要是主目录，只看它自己那一级：往里走会碰着“下载”“文稿”，系统要弹框问
static Carry::Look macFind(const Carry::Need &need,bool &moved){
    NSString *d=macHome(moved);Carry::Look x;if(moved)return x;Carry::Hunt h;h.depth=3;h.seconds=6;h.roots={d.fileSystemRepresentation};auto v=Carry::hunt(h,need);if(v.empty()||v[0].kind>Carry::OPENED){NSString *up=d.stringByDeletingLastPathComponent;if(up.length>1){h.depth=[up isEqual:NSHomeDirectory()]?0:3;h.seconds=4;h.roots={up.fileSystemRepresentation};const auto w=Carry::hunt(h,need);if(!w.empty()&&(v.empty()||w[0].kind<v[0].kind))v=w;}}
    return v.empty()?x:v[0];}
static void macStart(void){
    NSString *own=[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"game"];if(![NSFileManager.defaultManager fileExistsAtPath:[own stringByAppendingPathComponent:@"res.txt"]])return;
    NSString *all=[NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory,NSUserDomainMask,YES)[0] stringByAppendingPathComponent:@"小航海时代"];const char *else_=getenv("HAILU_HOME");if(else_&&*else_)all=@(else_);      // HAILU_HOME：测试用，另放一处
    Parcel parcel(own,[all stringByAppendingPathComponent:@"res"]);boxApple(all,parcel.need.version);[NSNotificationCenter.defaultCenter addObserverForName:NSApplicationWillTerminateNotification object:nil queue:nil usingBlock:^(NSNotification*){box_state('Q');}];std::string r;auto up=[&]{return parcel.have()&&parcel.tree(r);};const auto need=parcel.want();
    if(getenv("WORLD_TEST")||getenv("TOWN_TEST")){if(!up()){bool moved;const auto x=macFind(need,moved);NSString *no=x.kind==Carry::GOOD||x.kind==Carry::OPENED?parcel.take(x.path,false,nullptr):@(x.ours?Carry::say(x,need).c_str():"旁边没有资源包");if(no||!up()){fprintf(stderr,"[资源包] %s\n",no.UTF8String);exit(1);}}goto ready;}      // 走查：不弹窗
    [NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    if(!up()){
        bool moved=false,wrong=false;NSString *const first=[NSString stringWithFormat:@"还要导入资源包才能开始玩。要用第 %d 版，约 2.9 GB，下载好以后在这里选它。",need.version];NSString *no=nil;Carry::Look x=macFind(need,moved);
        if(x.ours&&x.kind!=Carry::GOOD&&x.kind!=Carry::OPENED){no=@(Carry::say(x,need).c_str());wrong=true;x={};}else if(moved)no=@"系统把刚下载的游戏放在临时位置打开，看不到它旁边的资源包，请在这里选一下。";
        while(!up()){
            NSModalResponse k;
            if(!x.ours){      // 自己找到的直接导，不问
                macSay(no?:first,@[wrong?@"换一个":@"选资源包",@"退出",@"发日志"],&k);no=nil;wrong=false;if(k==NSAlertSecondButtonReturn)exit(0);
                if(k==NSAlertThirdButtonReturn){Carry::Files F;for(auto &q:box::pages())F.push_back({q.name,q.text});const auto b=Carry::logs(F,[NSTemporaryDirectory() stringByAppendingPathComponent:@"日志"].fileSystemRepresentation);if(b.no.empty())[NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:@[[NSURL fileURLWithPath:@(b.path.c_str())]]];no=b.no.empty()?@"日志装好了，已经在访达里替你选中，把它发给我们就行。":@(b.no.c_str());continue;}
                __block NSURL *u=nil;carryChoose(@"选资源包，或者它在的夹子",^(NSURL *q){u=q;});if(!u)continue;const std::string p=u.fileSystemRepresentation;x=Carry::look(p,need);if(x.kind==Carry::ALIEN&&Carry::isdir(p)){Carry::Hunt h;h.roots={p};const auto v=Carry::hunt(h,need);if(v.empty()){no=@(Carry::nothing(need).c_str());wrong=true;x={};continue;}x=v[0];}
                if(x.kind!=Carry::GOOD&&x.kind!=Carry::OPENED){no=@(Carry::say(x,need).c_str());wrong=true;x={};continue;}}
            NSPanel *w=[[NSPanel alloc]initWithContentRect:NSMakeRect(0,0,420,84) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];w.title=@"小航海时代";w.releasedWhenClosed=NO;NSTextField *l=[NSTextField labelWithString:@"正在导入资源包"];l.frame=NSMakeRect(24,48,372,20);
            NSProgressIndicator *b=[[NSProgressIndicator alloc]initWithFrame:NSMakeRect(24,20,372,20)];b.indeterminate=NO;b.maxValue=1;[w.contentView addSubview:l];[w.contentView addSubview:b];[w center];[w makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
            static std::atomic<double> at;static std::atomic<bool> done;at=0;done=false;__block NSString *said=nil;Parcel *q=&parcel;const std::string f=x.path;x={};dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{said=q->take(f,false,[](double d){at=d;});done=true;});
            while(!done){@autoreleasepool{NSEvent *e=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:.03] inMode:NSDefaultRunLoopMode dequeue:YES];if(e)[NSApp sendEvent:e];b.doubleValue=at;l.stringValue=[NSString stringWithFormat:@"正在导入资源包　%d%%",int(at*100+.5)];}}
            [w close];no=said;if(no)continue;if(!up()){no=@"资源包没能装好，请重新导入一次。";continue;}
            macSay(@"资源包导入好了，原来那份用不着了。放进废纸篓再清空，能腾出约 2.9 GB。",@[@"留着",@"放进废纸篓"],&k);if(k==NSAlertSecondButtonReturn)[NSFileManager.defaultManager trashItemAtURL:[NSURL fileURLWithPath:@(f.c_str())] resultingItemURL:nil error:nil];}}
ready:
    if(chdir((r+"/main/coasts/sailing").c_str()))exit(1);setenv("HAILU_TREE",(r+"/main").c_str(),1);NSString *v=[all stringByAppendingPathComponent:@"voyage"];if(Carry::settle(v.fileSystemRepresentation))fprintf(stderr,"[备份] 恢复的存档换上了\n");playSet(v);
    carryDoor(parcel.need.version);extern void (*goods_say)();goods_say=[]{if(getenv("WORLD_TEST")||getenv("TOWN_TEST")){[NSApp terminate:nil];return;}carryAsk(@"读不到素材",@"请看看装着资源包的那块盘是不是断开了。",@[@"退出"],^(int){[NSApp terminate:nil];});};
    if(getenv("WORLD_TEST")||getenv("TOWN_TEST"))return;      // 自动备份：头一回先把夹子建好，系统要问“能不能用文稿”就在这时候问；切到别的程序、退出时各看一眼有没有变化。退出时先叫游戏存一次，它自己存盘的那一声可能排在后头
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,5*NSEC_PER_SEC),dispatch_get_main_queue(),^{carryCrash();});      // 等标题出来
    macListen();dispatch_async(carryLine(),^{carryDir();});[NSNotificationCenter.defaultCenter addObserverForName:NSApplicationDidResignActiveNotification object:nil queue:nil usingBlock:^(NSNotification*){carryAuto(nil);}];
    [NSNotificationCenter.defaultCenter addObserverForName:NSApplicationWillTerminateNotification object:nil queue:nil usingBlock:^(NSNotification*){[NSNotificationCenter.defaultCenter postNotificationName:@"备份前存盘" object:nil];dispatch_semaphore_t s=dispatch_semaphore_create(0);carryAuto(^{dispatch_semaphore_signal(s);});dispatch_semaphore_wait(s,dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC));}];
}
