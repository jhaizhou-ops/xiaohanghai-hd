// 实现在这里，由 input.m 引入。见 display.h
#include "display.h"
#import <Metal/Metal.h>
#include "options.h"
#ifdef _WIN32
int win_calm(void);int display_calm(void){return win_calm();}
#elif defined(__ANDROID__)
int display_calm(void){const char *c=getenv("CALM");return c&&*c=='1';}      // Sea.java 开机时看一眼系统的动画倍率
#elif defined(__OHOS__)
int display_calm(void){return 0;}
#elif TARGET_OS_IPHONE
int display_calm(void){return UIAccessibilityIsReduceMotionEnabled();}
#else
int display_calm(void){return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;}
#endif
#if TARGET_OS_IPHONE
int display_here(void){return 0;}int display_drag(void){return 1;}void display_drag_flip(void){}int display_full(void){return 1;}void display_full_set(int on){(void)on;}int display_fine(void){return LOOK_FAST;}void display_fine_set(int on){(void)on;}void display_fine_say(char *to,int n){if(n>0)*to=0;}void display_sized(int w,int h){(void)w;(void)h;}unsigned display_turns(void){return 0;}int display_hz(void){return 60;}void display_window(void *w){(void)w;}void display_turned(int on){(void)on;}
#else
static __weak NSWindow *stageWin;static _Atomic int full_,fine_=-1;static _Atomic unsigned dTurns;static double turnAt;      // 几时开始切的，0 是没在切
static BOOL turning(void){return turnAt&&CACurrentMediaTime()-turnAt<5;}      // 系统偶尔切不成又不说，五秒以后就不等它了
int display_here(void){static int k=-1;if(k<0)k=!getenv("HUD_SCREEN");return k;}      // HUD_SCREEN：在电脑上出手机样子的图，也照手机不出这两样
int display_drag(void){return display_here()&&option_get(OPTION_TURN_BACK)?-1:1;}void display_drag_flip(void){option_set(OPTION_TURN_BACK,!option_get(OPTION_TURN_BACK));}

int display_full(void){return atomic_load(&full_);}
unsigned display_turns(void){return atomic_load(&dTurns);}
#ifdef _WIN32
int gpu_tight(void);static int tight(void){return gpu_tight();}      // 四个 G 的独立显卡，1080P 玩久了要不到显存（2026-12-28 内测 某位玩家）
#else
static int tight(void){return 0;}
#endif
static NSString *const LOOK=@"look";static _Atomic int winW=3840,winH=2160;
int display_fine(void){                                      // FINE=0/1/2/3：测试时定死
    int f=atomic_load(&fine_);if(f>=0)return f;const char *e=getenv("FINE");NSNumber *was=e?nil:[NSUserDefaults.standardUserDefaults objectForKey:LOOK];
    f=e?atoi(e):[was isKindOfClass:NSNumber.class]?was.intValue<0?LOOK_OLD:was.intValue:MTLCreateSystemDefaultDevice().lowPower||tight()?LOOK_FAST:LOOK_1080;f=MAX(0,MIN(LOOKS-1,f));atomic_store(&fine_,f);return f;
}
void display_fine_set(int look){
    const int now=display_fine();if(look<0){static const int ring[LOOKS]={LOOK_FAST,LOOK_OLD,LOOK_1080,LOOK_4K};int i=0;while(ring[i]!=now)i++;look=ring[(i+(look==-2?LOOKS-1:1))%LOOKS];}if(look==now||look>=LOOKS)return;atomic_store(&fine_,look);if(!getenv("FINE"))[NSUserDefaults.standardUserDefaults setObject:@(look==LOOK_OLD?-1:look) forKey:LOOK]/* 老电脑记成 -1：换回没有这一档的旧版，读出来是性能模式，不是 4K */;atomic_fetch_add(&dTurns,1);
    dispatch_async(dispatch_get_main_queue(),^{[NSNotificationCenter.defaultCenter postNotificationName:DISPLAY_TURNED object:nil];});
}
int display_hz(void){return display_fine()==LOOK_OLD?30:60;}
void display_sized(int w,int h){if(atomic_exchange(&winW,w)!=w|atomic_exchange(&winH,h)!=h)atomic_fetch_add(&dTurns,1);}
void display_fine_say(char *to,int n){
    const int w=atomic_load(&winW),h=atomic_load(&winH),look=display_fine();
    if(look==LOOK_4K&&w<3840&&h<2160)snprintf(to,n,"4K　眼下只到 %d×%d",w,h);else snprintf(to,n,"%s",look==LOOK_4K?"4K":look==LOOK_1080?"1080P":look==LOOK_OLD?"老电脑　每秒 30 张，浪花少":"性能模式");
}
static BOOL isFull(NSWindow *w){return (w.styleMask&NSWindowStyleMaskFullScreen)!=0;}
void display_full_set(int on){
    dispatch_async(dispatch_get_main_queue(),^{
        NSWindow *w=stageWin?:NSApp.mainWindow;if(!w||turning())return;const int now=isFull(w);if(on<0||on!=now)[w toggleFullScreen:nil];      // 正切着又按一下：不理，切完再说
    });
}
// 走查开的窗口不读也不记：窗口多大、是不是全屏。走查常开小窗、试全屏，记下来以后，这台机器上别的走查、连玩家自己开的那份都跟着变。
// 小窗那回点按全喂不进去（2026-12-28）；全屏那回窗口一开就跑进单独一屏，系统报“盖住”，图解翻不开、按着的舵没人续，查了半夜（2026-12-29）。QA_PLACE 是专门验记不记得住的
static BOOL ownFrame(void){return (!getenv("QA_MONITOR")&&!getenv("IN_FILE"))||getenv("QA_PLACE");}
void display_turned(int on){turnAt=0;atomic_store(&full_,on);if(ownFrame())option_set(OPTION_FULL,on);atomic_fetch_add(&dTurns,1);}
#ifdef _WIN32
void display_window(void *window){stageWin=(__bridge NSWindow*)window;if(ownFrame()&&option_get(OPTION_FULL))display_full_set(1);}      // 窗口多大、在哪，Windows 的外壳自己记（kit_win.inc）
#else
static BOOL placed;static NSString *const FRAME=@"windowFrame";
// 窗口放在哪都得抓得着：挑和它重叠最多的那块屏，大小不超过那块屏，整个收进去。哪块都不沾（外接屏拔了），就摆到主屏正中
static NSRect tucked(NSRect r){
    NSScreen *on=nil;CGFloat most=0;for(NSScreen *s in NSScreen.screens){const NSRect c=NSIntersectionRect(s.visibleFrame,r);const CGFloat a=c.size.width*c.size.height;if(a>most)most=a,on=s;}
    const NSRect v=(on?:NSScreen.screens.firstObject).visibleFrame;if(v.size.width<1)return r;r.size.width=MIN(r.size.width,v.size.width);r.size.height=MIN(r.size.height,v.size.height);
    if(!on){r.origin.x=NSMidX(v)-r.size.width/2;r.origin.y=NSMidY(v)-r.size.height/2;}
    r.origin.x=MAX(NSMinX(v),MIN(r.origin.x,NSMaxX(v)-r.size.width));r.origin.y=MAX(NSMinY(v),MIN(r.origin.y,NSMaxY(v)-r.size.height));return r;
}
static void remember(void){NSWindow *w=stageWin;if(!w||!placed||!ownFrame()||turning()||isFull(w)||w.miniaturized)return;[NSUserDefaults.standardUserDefaults setObject:NSStringFromRect(w.frame) forKey:FRAME];}      // 全屏时不记：退出来还回原来那么大
void display_window(void *window){
    NSWindow *w=(__bridge NSWindow*)window;stageWin=w;w.collectionBehavior|=NSWindowCollectionBehaviorFullScreenPrimary;
    NSNotificationCenter *n=NSNotificationCenter.defaultCenter;NSOperationQueue *q=NSOperationQueue.mainQueue;void (^start)(NSNotification*)=^(NSNotification *x){turnAt=CACurrentMediaTime();};
    [n addObserverForName:NSWindowWillEnterFullScreenNotification object:w queue:nil usingBlock:start];[n addObserverForName:NSWindowWillExitFullScreenNotification object:w queue:nil usingBlock:start];
    [n addObserverForName:NSWindowDidEnterFullScreenNotification object:w queue:nil usingBlock:^(NSNotification *x){display_turned(1);}];
    [n addObserverForName:NSWindowDidExitFullScreenNotification object:w queue:nil usingBlock:^(NSNotification *x){display_turned(0);[w setFrame:tucked(w.frame) display:YES];}];
    for(NSString *k in @[NSWindowDidMoveNotification,NSWindowDidResizeNotification])[n addObserverForName:k object:w queue:nil usingBlock:^(NSNotification *x){remember();}];
    [n addObserverForName:NSApplicationDidChangeScreenParametersNotification object:nil queue:q usingBlock:^(NSNotification *x){NSWindow *s=stageWin;if(s&&!isFull(s)&&!turning()){const NSRect r=tucked(s.frame);if(!NSEqualRects(r,s.frame))[s setFrame:r display:YES];}}];
    NSString *was=[NSUserDefaults.standardUserDefaults stringForKey:FRAME];if(was&&ownFrame()){NSRect r=NSRectFromString(was);if(r.size.width>=320&&r.size.height>=200)[w setFrame:tucked(r) display:NO];}
    const BOOL back=ownFrame()&&option_get(OPTION_FULL);dispatch_async(dispatch_get_main_queue(),^{placed=YES;if(back)display_full_set(1);});
}
#endif
#endif
