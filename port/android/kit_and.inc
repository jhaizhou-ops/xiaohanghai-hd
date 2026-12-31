// kit.mm 里只属于安卓的那一份，按段包含进去；Windows 的在 port/gpu/kit_win.inc，两边同名。
// 线程：安卓自己的主线程只收系统的消息，收到就排进 mail；这边的“主线程”是我们自己的一条（装载这个库的那条，见 java/…/Sea.java），一件件办。
#if KIT_PART==1
#define SYS_PHONE 1
#include <android/native_window.h>
#include <android/performance_hint.h>
#include <android/thermal.h>
#include <sched.h>
#include <pthread.h>
#include <sys/resource.h>
#include <unistd.h>
#include "../android/shell.h"
#import "../android/inc/UIKit/UIKit.h"
typedef ANativeWindow *HWND;
#elif KIT_PART==2
void stage_until(double t){if(t<=now_())return;struct timespec s={time_t(t),long((t-floor(t))*1e9)};while(clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&s,0)==EINTR);}
// 画完一张告诉系统花了多久：过了 33 毫秒，系统才知道该把处理器提起来（Android 13 起的性能提示）。不报的话，它看着显卡闲、线程睡睡醒醒，会把频率降下去：
// 骁龙 8 至尊上同样的船队、同样的海，有几段每张 28 毫秒，有几段 60（2026-12-29 内测 某位玩家）。只报到每秒 30 张够用，不逼它一直全速，省得发热。NO_HINT=1 不报，对照用
// 每分钟记一行：发热几档、还有多少余量、画面这条线程在哪个核、那个核跑多快
static void toil(double s){
 static APerformanceHintSession *ask=nullptr;static bool once=false;static double sum=0,from=0,most=0;static int n=0;
 if(!once){once=true;const int32_t me=gettid();if(!getenv("NO_HINT"))if(auto m=APerformanceHint_getManager())ask=APerformanceHint_createSession(m,&me,1,33333333);fprintf(stderr,"[提速] 跟系统说每张花多久：%s\n",ask?"能":"这台不收");}
 if(ask&&s>1e-4)APerformanceHint_reportActualWorkDuration(ask,int64_t(s*1e9));
 const double now=now_();if(!from)from=now;sum+=s;n++;most=std::max(most,s);if(now-from<60)return;
 static AThermalManager *heat=AThermal_acquireManager();const int core=sched_getcpu();auto read=[&](const char *f){char p[90];long v=0;snprintf(p,sizeof p,"/sys/devices/system/cpu/cpu%d/cpufreq/%s",core,f);if(FILE *q=fopen(p,"r")){if(fscanf(q,"%ld",&v)!=1)v=0;fclose(q);}return v/1000;};
 fprintf(stderr,"[发热] 第 %d 档，余量用了 %.2f（到 1 系统就要降速）｜画面在 %d 号核，%ld 兆赫，最高 %ld｜这一分钟 %d 张，每张处理器 %.1f 毫秒，最久 %.0f\n",heat?int(AThermal_getCurrentThermalStatus(heat)):-1,heat?AThermal_getThermalHeadroom(heat,0):-1.f,core,read("scaling_cur_freq"),read("cpuinfo_max_freq"),n,sum/n*1e3,most*1e3);from=now;sum=most=0;n=0;}
static const pthread_t mainID=pthread_self();static bool onMain(){return pthread_equal(pthread_self(),mainID);}
#elif KIT_PART==3
static float edgesPx[4];static void measure(){}      // 上左下右，像素：系统先报边距后报屏幕倍数，用的时候再换算
@implementation NSScreen
+(NSScreen*)mainScreen{static NSScreen *s;static dispatch_once_t o;dispatch_once(&o,^{s=[NSScreen new];});return s;}+(NSArray*)screens{return @[self.mainScreen];}-(CGFloat)backingScaleFactor{return scale;}-(CGFloat)nativeScale{return scale;}-(NSInteger)maximumFramesPerSecond{return 60;}      // 屏幕再快也按 60 画，见 forge
-(CGRect)frame{return CGRectMake(0,0,W/scale,H/scale);}-(CGRect)visibleFrame{return self.frame;}-(CGRect)bounds{return self.frame;}
@end
@implementation NSCursor
#define CUR(N) +(NSCursor*)N{return nil;}
CUR(arrowCursor)CUR(pointingHandCursor)CUR(openHandCursor)CUR(closedHandCursor)CUR(crosshairCursor)CUR(IBeamCursor)CUR(resizeUpDownCursor)CUR(resizeLeftRightCursor)
-(void)set{}+(void)setHiddenUntilMouseMoves:(BOOL)b{}+(void)hide{}+(void)unhide{}
@end
static NSEventModifierFlags sys_mods(){return 0;}static BOOL sys_open(NSString*){return NO;}static void sys_copy(NSString*){}static NSString *sys_paste(){return nil;}static void sys_unmark(){}
// ---------- 系统来的消息 ----------
static struct{std::mutex g;std::condition_variable c;std::deque<ShellMsg> q;bool rung=false;}mail;static void hear(const ShellMsg&);
void shell_post(const ShellMsg &m){{std::lock_guard<std::mutex> l(mail.g);mail.q.push_back(m);}mail.c.notify_all();}
static void ring(){{std::lock_guard<std::mutex> l(mail.g);mail.rung=true;}mail.c.notify_all();}
static void sys_pump(double secs){std::unique_lock<std::mutex> l(mail.g);mail.c.wait_for(l,std::chrono::duration<double>(secs),[]{return mail.rung||!mail.q.empty();});mail.rung=false;std::deque<ShellMsg> q;q.swap(mail.q);l.unlock();for(auto &m:q)hear(m);}
// 窗口要被收走：安卓的规矩是这个函数一回去，那块窗口就不许再碰。在系统的线程上叫，等合成线程画完手上这一张
extern "C" void stage_unglass(void);extern "C" bool stage_away(void){return away;}
void shell_pane(ANativeWindow *w,int x,int y){
 if(!w){away=true;std::lock_guard<std::mutex> g(paneGate);if(hwnd){stage_unglass();ANativeWindow_release(hwnd);hwnd=nullptr;}return;}
 {std::lock_guard<std::mutex> g(paneGate);if(hwnd!=w){if(hwnd){stage_unglass();ANativeWindow_release(hwnd);}hwnd=w;ANativeWindow_acquire(w);}W=x;H=y;away=false;dirty=true;}
 ShellMsg m{SHELL_SIZE};m.a=x;m.b=y;shell_post(m);
}
void shell_size(int *x,int *y){*x=W;*y=H;}
void shell_screen(double k,double rate){hz=rate>1?rate:60;if(k==scale)return;scale=k;ShellMsg m{SHELL_SIZE};shell_post(m);}      // 折叠屏里外两块屏的倍数可以不一样
#elif KIT_PART==4
// ---------- 窗口：只有一个，就是整块屏 ----------
static bool active;
@interface NSWindow(){@public NSView *content;NSResponder *first;UIViewController *root;NSString *ti,*sub;}@end
@interface NSTextView(){@public bool caretOn;}-(BOOL)kitKey:(NSEvent*)e;-(void)kitChar:(NSString*)s;-(void)kitMark:(NSString*)s;-(NSPoint)kitCaret;@end
@implementation UIViewController @synthesize view;@end
static void say(NSString *n){[NSNotificationCenter.defaultCenter postNotificationName:n object:nil];}
static void everyone(NSView *v,void(^f)(NSView*)){f(v);for(NSView *s in v.subviews)everyone(s,f);}
extern "C" void shell_fingers(NSWindow*,const ShellMsg&);extern "C" void shell_words(const ShellMsg&);extern "C" void core_away(bool);
static void hear(const ShellMsg &m){@autoreleasepool{NSWindow *w=stageWin;switch(m.kind){
 case SHELL_SIZE:if(w&&W>1&&H>1){static double kept=0;const bool turned=kept&&kept!=scale;kept=scale;fprintf(stderr,"[窗口] %d×%d，%.2f 倍\n",int(W),int(H),double(scale));w->content.frame=NSMakeRect(0,0,W/scale,H/scale);if(turned)everyone(w->content,^(NSView *v){[v viewDidChangeBackingProperties];LAID(v);});dirty=true;}break;
 case SHELL_EDGES:edgesPx[0]=m.f[1];edgesPx[1]=m.f[0];edgesPx[2]=m.f[3];edgesPx[3]=m.f[2];if(w)everyone(w->content,^(NSView *v){[v safeAreaInsetsDidChange];});break;
 case SHELL_TOUCH:if(w)shell_fingers(w,m);break;case SHELL_WORDS:case SHELL_KEYBOARD:shell_words(m);break;
 case SHELL_ACTIVE:if(active!=(m.a!=0)){active=m.a;say(active?UIApplicationDidBecomeActiveNotification:UIApplicationWillResignActiveNotification);}break;
 case SHELL_KEEP:say(@"该存档了");break;      // 只存，不停画、不停声：弹个权限框、选文件也走这儿
 case SHELL_AWAY:if(m.a){say(@"该存档了");core_away(true);}else core_away(false);if(m.done){{std::lock_guard<std::mutex> l(m.done->g);m.done->over=true;}m.done->c.notify_all();}break;      // 先存档，再停声、停画、停钟。和 app/ios/main.mm 一样
 case SHELL_BACK:shell_back(w);break;}}}
@implementation NSWindow @synthesize delegate,styleMask,contentMinSize,contentAspectRatio,minSize,level,animationBehavior,releasedWhenClosed,hidesOnDeactivate,ignoresMouseEvents,acceptsMouseMovedEvents,titlebarAppearsTransparent,movableByWindowBackground,alphaValue,collectionBehavior,backgroundColor;
-(instancetype)initWithContentRect:(NSRect)r styleMask:(NSWindowStyleMask)m backing:(NSUInteger)b defer:(BOOL)d{if(stageWin){fprintf(stderr,"[窗口] 只备了一个\n");abort();}alphaValue=1;stageWin=self;root=[UIViewController new];remote_open((HWND)1);self.contentView=[[NSView alloc]initWithFrame:NSMakeRect(0,0,W/scale,H/scale)];return self;}
-(NSString*)title{return ti;}-(void)setTitle:(NSString*)s{ti=[s copy];}-(NSString*)subtitle{return sub;}-(void)setSubtitle:(NSString*)s{sub=[s copy];}
-(NSView*)contentView{return content;}-(void)setContentView:(NSView*)v{Ink k;[content into:nil];content=v;root.view=v;v.nextResponder=self;v.frame=NSMakeRect(0,0,W/scale,H/scale);(void)v.layer;[v into:self];}-(UIViewController*)rootViewController{return root;}
-(CGFloat)backingScaleFactor{return scale;}-(NSUInteger)occlusionState{return away?0:NSWindowOcclusionStateVisible;}-(NSInteger)windowNumber{return 1;}-(NSScreen*)screen{return NSScreen.mainScreen;}-(NSResponder*)firstResponder{return first?:self;}-(NSResponder*)stageResponder{return self.firstResponder;}-(BOOL)isKeyWindow{return active;}-(BOOL)isVisible{return YES;}-(NSRect)frame{return NSMakeRect(0,0,W/scale,H/scale);}-(CGRect)bounds{return self.frame;}-(NSWindowStyleMask)styleMask{return NSWindowStyleMaskFullScreen;}-(UIEdgeInsets)safeAreaInsets{const double k=scale;return {edgesPx[0]/k,edgesPx[1]/k,edgesPx[2]/k,edgesPx[3]/k};}
-(BOOL)makeFirstResponder:(NSResponder*)r{if(r==first)return YES;NSResponder *was=first;first=nil;if(was)[was resignFirstResponder];first=r;return r?[r becomeFirstResponder]:YES;}
-(void)makeKeyAndOrderFront:(id)s{}-(void)orderFrontRegardless{}-(void)orderFront:(id)s{}-(void)orderOut:(id)s{}-(void)makeKeyWindow{}-(void)center{}-(void)setFrameTopLeftPoint:(NSPoint)p{}-(void)setContentSize:(NSSize)z{}-(void)toggleFullScreen:(id)s{}-(void)displayIfNeeded{showAll();}-(void)close{}-(void)miniaturize:(id)s{}-(void)deminiaturize:(id)s{}-(NSRect)convertRectToScreen:(NSRect)r{return r;}-(void)setFrame:(NSRect)r display:(BOOL)d{}-(void*)kitHandle{return hwnd;}-(void)keyDown:(NSEvent*)e{}-(void)sendEvent:(NSEvent*)e{}
@end
@implementation NSPanel @synthesize becomesKeyOnlyIfNeeded;@end
// ---------- 应用 ----------
extern "C" void dispatch_main_wake(void(*)(void));
#undef NSApp
NSApplication *NSApp;
@implementation NSApplication{bool over;} @synthesize delegate,mainMenu;
+(void)load{bells=new std::remove_pointer_t<decltype(bells)>();stage_glass();dispatch_main_wake(ring);}
+(NSApplication*)sharedApplication{if(!NSApp)NSApp=[NSApplication new];return NSApp;}
-(BOOL)isActive{return active;}-(NSWindow*)keyWindow{return stageWin;}-(NSWindow*)mainWindow{return stageWin;}-(NSArray*)windows{return stageWin?@[stageWin]:@[];}-(NSEvent*)currentEvent{return nil;}-(BOOL)setActivationPolicy:(NSApplicationActivationPolicy)p{return YES;}-(void)finishLaunching{}-(void)activateIgnoringOtherApps:(BOOL)b{}-(void)deactivate{}-(void)sendEvent:(NSEvent*)e{}-(void)postEvent:(NSEvent*)e atStart:(BOOL)b{}-(void)stop:(id)s{over=true;}
-(void)run{smith=[[NSThread alloc]initWithBlock:^{pthread_setname_np("合成");setpriority(PRIO_PROCESS,gettid(),-8);forge();}];[smith start];while(!over)[NSRunLoop.mainRunLoop spin:1];}
-(void)terminate:(id)s{say(@"该存档了");}
@end
#endif
