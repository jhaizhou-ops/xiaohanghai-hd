// 内核在应用里的前端（app/link.h）：起内核线程、两层画面、按键和点击。窗口是海面的，这里不开窗口，也不碰应用菜单。
// 函数名和说明在 kernel/host/front.h。
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#import "../../app/view.h"
#include "../../app/screen.h"
#include "../../app/input.h"
#if TARGET_OS_IPHONE
#import <AVFAudio/AVFAudio.h>
#endif
#include <pthread.h>
#include "bridge.h"
#include "front.h"
#include "input_map.h"
int dm_main(int,char**);void core_screen(Screen);const Screen *shell_screen(void);
// ---------- 画面 ----------
@interface TownView:NSView{@public CAMetalLayer *metal;}
@end
static TownView *street,*sheet;
void *front_metal_layer(void){return street?(__bridge void*)street->metal:NULL;}
void *front_glass_layer(void){return sheet?(__bridge void*)sheet->metal:NULL;}
static _Atomic int shut=1;                                   // 城里那一层收着：屏幕不来催，内核自己按钟点走
int front_window_covered(void){return atomic_load(&shut);}
int front_screen_max_fps(void){static _Atomic int fps;if(!atomic_load(&fps)){atomic_store(&fps,60);dispatch_async(dispatch_get_main_queue(),^{atomic_store(&fps,(int)MAX(60,STAGE_SCREEN.maximumFramesPerSecond));});}return atomic_load(&fps);}
int front_screen_capable_fps(void){return front_screen_max_fps();}
int front_screen_variable_refresh(void){return 0;}
int front_display_pixels(int *w,int *h){const CGSize z=street?street->metal.drawableSize:CGSizeZero;if(z.width<2)return 0;*w=z.width;*h=z.height;return 1;}
// ---------- 键盘、鼠标、手柄 ----------
static CGRect dueBox;void core_due_box(float x,float y,float w,float h){dueBox=CGRectMake(x,y,w,h);}      // “还没办完的事”那张签，见 link.h
static key_state keys;static key_map map[2];static int finger;   // 键位表，见 keymap
static void push(void){int32_t a,b,c,d;key_state_sticks(keys.held,&a,&b,&c,&d);dm_input_set(key_state_buttons(keys.held),a,b,c,d);}
static NSEvent *soon;                                         // 手机：刚落下、还没报的那根手指
static void letGo(void){soon=nil;key_state_clear(&keys);push();if(finger){finger=0;dm_touch_set(NULL,0);}}   // 换画面、失去焦点：按着的全松开
#if TARGET_OS_IPHONE
#define TYPING 0
#else
#define TYPING [street.window.firstResponder isKindOfClass:NSTextView.class]      // 起名的输入框拿着焦点：手柄照样能定下、放弃
#endif
static void padRead(const HandPad *p){                       // 手柄在 app/input.m 听；画面在城里、或海上正说着话时才归内核
    CoreTitle t;core_title(&t);const int on=t.up||street.window.firstResponder==street||sheet.window.firstResponder==sheet||TYPING;      // 标题的选单画在海面上，按键也归内核
    #define AXIS(v) (on?(int32_t)((v)*DM_STICK_MAX):0)
    dm_pad_set(on?p->down:0,AXIS(p->lx),AXIS(p->ly),AXIS(p->rx),AXIS(p->ry));
}
@implementation TownView
STAGE_TOUCH
#if TARGET_OS_IPHONE
+(Class)layerClass{return CAMetalLayer.class;}
-(instancetype)initWithFrame:(CGRect)r{if((self=[super initWithFrame:r])){self.multipleTouchEnabled=YES;metal=(CAMetalLayer*)self.layer;metal.device=MTLCreateSystemDefaultDevice();metal.pixelFormat=MTLPixelFormatBGRA8Unorm;self.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;}return self;}
-(void)layoutSubviews{[super layoutSubviews];[self fit];}
-(void)safeAreaInsetsDidChange{[super safeAreaInsetsDidChange];[self tell];}
-(void)setHidden:(BOOL)on{if(on==self.hidden)return;[super setHidden:on];if(on)[self folded];else [self opened];}
#else
-(CALayer*)makeBackingLayer{metal=[CAMetalLayer layer];metal.device=MTLCreateSystemDefaultDevice();metal.pixelFormat=MTLPixelFormatBGRA8Unorm;return metal;}
-(instancetype)initWithFrame:(NSRect)r{if((self=[super initWithFrame:r])){self.wantsLayer=YES;(void)self.layer;self.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;}return self;}
-(void)setFrameSize:(NSSize)z{[super setFrameSize:z];[self fit];}
-(void)viewDidChangeBackingProperties{[super viewDidChangeBackingProperties];[self fit];}
-(void)viewDidHide{[super viewDidHide];[self folded];}
-(void)viewDidUnhide{[super viewDidUnhide];[self opened];}
#endif
-(void)tell{                                               // 城里那一层铺满窗口，屏幕多大由它告诉内核。收着的时候也要说：船在海上，对话、日志照样按这块屏幕画
    if(self!=street||!self.window)return;NSView *all=self.superview?:self;const CGSize z=all.bounds.size;const CGFloat k=self.window.backingScaleFactor;if(z.width<2||z.height<2)return;
#if TARGET_OS_IPHONE
    const UIEdgeInsets e=self.window.safeAreaInsets;const int touch=1;      // 窗口的：自己这一层刚摆上去时，系统还没算到它
#else
    const NSEdgeInsets e=self.safeAreaInsets;const int touch=0;
#endif
    core_screen(screen_make(z.width*k,z.height*k,z.width,z.height,e.left,e.top,e.right,e.bottom,touch));
}
-(void)fit{[self tell];if(!self.window||self.hidden)return;const CGFloat k=self.window.backingScaleFactor;metal.contentsScale=k;if(self!=street)return;const NSSize z=self.bounds.size;if(z.width>1&&z.height>1)metal.drawableSize=CGSizeMake(z.width*k,z.height*k);}
-(void)viewDidMoveToWindow{[super viewDidMoveToWindow];[self fit];}
-(void)folded{if(self==street)atomic_store(&shut,1);metal.drawableSize=CGSizeMake(8,8);}     // 收着的一层不占整屏的画布
-(void)opened{[self fit];if(self==street)atomic_store(&shut,0);}
-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)becomeFirstResponder{if(self==street)atomic_store(&shut,0);return YES;}
-(BOOL)resignFirstResponder{letGo();return YES;}
-(void)key:(NSEvent*)e down:(int)on{if(!e.isARepeat&&key_state_event(&keys,&map[self==sheet],e.keyCode,on,(e.modifierFlags&NSEventModifierFlagShift)!=0)){push();if(on)[NSCursor setHiddenUntilMouseMoves:YES];}}
-(void)keyDown:(NSEvent*)e{static const uint8_t N[18]={18,19,20,21,23,22,26,28,25,83,84,85,86,87,88,89,91,92};if(self==street&&!e.isARepeat&&!(e.modifierFlags&(NSEventModifierFlagShift|NSEventModifierFlagControl|NSEventModifierFlagOption|NSEventModifierFlagCommand))){for(int i=0;i<18;i++)if(e.keyCode==N[i]&&town_key(i%9+1))return;if(e.keyCode==11&&dueBox.size.width>0){core_due_open();return;}const int r=e.keyCode==46?1:e.keyCode==32?2:e.keyCode==37?3:e.keyCode==53?5:0;if(r&&town_rack(r))return;}if((e.keyCode==24||e.keyCode==27)&&lb_map_over(0)){lb_map_grow(e.keyCode==24?1.25:.8,-1,0);return;}[self key:e down:1];}      // = - 推拉航线图，和海上一样；数字键直接进店，小键盘的也算
-(void)keyUp:(NSEvent*)e{[self key:e down:0];}
-(void)touch:(NSEvent*)e{                                    // 点在画面的几分之几，左上角起
    if(self==street&&!finger){const CGPoint q=[self spot:e];if(CGRectContainsPoint(dueBox,q)){core_due_open();return;}}
    const NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];const NSSize z=self.bounds.size;if(z.width<1||z.height<1)return;
    const dm_touch t={0,(float)fmin(fmax(p.x/z.width,0),.9999),(float)fmin(fmax(1-p.y/z.height,0),.9999)};finger=1;dm_touch_set(&t,1);
}
#if TARGET_OS_IPHONE
// 两指捏的时候两根手指总有先后，头一根压着牌子会先被当成点了一下。压 0.05 秒再报：第二根落下就作废，提前抬起就马上报
-(void)now{if(!soon)return;NSEvent *e=soon;soon=nil;[self touch:e];}
-(void)mouseDown:(NSEvent*)e{[self.window makeFirstResponder:self];soon=e;dispatch_after(dispatch_time(DISPATCH_TIME_NOW,50*NSEC_PER_MSEC),dispatch_get_main_queue(),^{if(soon==e)[self now];});}
-(void)stageLet{soon=nil;lb_let();[self mouseUp:nil];}
#else
-(void)now{}
-(void)mouseDown:(NSEvent*)e{[self.window makeFirstResponder:self];[self touch:e];}
#endif
-(void)mouseDragged:(NSEvent*)e{if(finger)[self touch:e];}
-(CGPoint)spot:(NSEvent*)e{const NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];const NSSize z=self.bounds.size;return z.width<1||z.height<1?CGPointZero:CGPointMake(p.x/z.width,1-p.y/z.height);}
-(void)magnifyWithEvent:(NSEvent*)e{const CGPoint p=[self spot:e];if(lb_map_over(0))lb_map_grow(fmax(.2,1+e.magnification),p.x,p.y);}      // 两指捏合：页上有张图就推拉它，捏在哪儿都算
-(void)scrollWheel:(NSEvent*)e{                              // 滚轮、触控板：指着图是推拉（两根手指一起划是挪图），别处滚整页里的列表。规矩和海上的航线图一样
    const CGPoint p=[self spot:e];if(lb_map_over(p.x)){const NSSize z=self.bounds.size;if(shell_screen()->tap>0&&e.hasPreciseScrollingDeltas)lb_map_drag(e.scrollingDeltaX/z.width,e.scrollingDeltaY/z.height);else lb_map_grow(CHART_WHEEL(e.scrollingDeltaY,e.hasPreciseScrollingDeltas),p.x,p.y);return;}
    static double left;left+=e.scrollingDeltaY*(e.hasPreciseScrollingDeltas?1:16);const int n=(int)(left/28);if(n){left-=n*28;lb_roll(-n);}
}
-(void)stageBack{lb_back();}
-(void)mouseUp:(NSEvent*)e{[self now];if(finger){finger=0;dm_touch_set(NULL,0);}}
@end
static TownView *lay(int clear){
    TownView *v=[[TownView alloc] initWithFrame:NSMakeRect(0,0,1280,720)];CAMetalLayer *l=v->metal;l.opaque=!clear;l.framebufferOnly=!clear;
#ifdef PORT_GAME
    if(clear)l.pixelFormat=MTLPixelFormatRGBA8Unorm;           // 海上这层是计算程序直接写的（present.inc）。Vulkan 只保证 RGBA 写得进去：华为 Maleoon 上写 BGRA 等于没写，页开着、按得动、有声音，屏上只剩海（内测 某位玩家）。苹果的图层不收 RGBA，也不用改
#endif
    CGColorSpaceRef s=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);l.colorspace=s;CGColorSpaceRelease(s);v.hidden=YES;return v;
}
NSView *core_street(void){if(!street)street=lay(0);return street;}
NSView *core_sheet(void){if(!sheet)sheet=lay(1);return sheet;}
int crest_page_on(void);void crest_page_touch(int finger,int kind,float x,float y,float force,double t);
bool core_pen(int finger,int kind,float x,float y,float force,double t){if(crest_page_on()!=1)return false;if(kind)crest_page_touch(finger,kind,x,y,force,t);return true;}
// 键盘：城里、海上说话都一样。回车、空格是确认，Esc 是取消，Tab 是菜单，退格是放弃，X、Y、Q、E 照画面上写的；其余见 input_map.h
__attribute__((constructor)) static void keymap(void){
    static const signed char K[][2]={{36,0},{76,0},{49,0},{53,1},{7,2},{16,3},{48,10},{51,11}};
    for(int i=0;i<2;i++){key_map_default(map+i);for(int k=0;k<(int)(sizeof K/sizeof *K);k++)map[i].fn[K[k][0]]=K[k][1];}
}
// ---------- 起内核 ----------
void front_run(void (*guest)(void)){guest();}               // 已经在自己的线程上了
static NSString *baked;
static void *run(void *none){(void)none;char *a[]={"kernel",strdup(baked.fileSystemRepresentation),NULL};dm_main(2,a);fprintf(stderr,"[内核] 自己结束了\n");logbook_tell(CORE_QUIT,-1);return NULL;}
static void soundUp(void);
void core_boot(const char *saves,bool title){
    static int once;if(once)return;once=1;[street tell];soundUp();
    NSString *here=[NSFileManager.defaultManager.currentDirectoryPath stringByAppendingPathComponent:@"../.."].stringByStandardizingPath,*towns=[here stringByAppendingPathComponent:@"towns"],*host=[towns stringByAppendingPathComponent:@"host"];
    // 内核自己要写的东西（缓存、临时文件）放系统的缓存目录，不进存档，也不进素材
    NSString *own=[NSSearchPathForDirectoriesInDomains(NSCachesDirectory,NSUserDomainMask,YES)[0] stringByAppendingPathComponent:@"海路"],*temp=[own stringByAppendingPathComponent:@"temp"];
    [NSFileManager.defaultManager createDirectoryAtPath:temp withIntermediateDirectories:YES attributes:nil error:nil];
    NSDictionary *o=@{@"DM_ROOT":own,@"DM_TEMP":temp,@"DM_SAVE":@(saves),@"DM_SAVE_BACKUPS":@"0",@"DM_ROMFS":[here stringByAppendingPathComponent:@"romfs.pack"],   // 原版包和重制素材合好的一份
        @"DM_LANG":@"zh-Hans",/* 写死：箱子里没收别国文字，换语言原程序开机就崩 */@"DM_AUDIO":getenv("DM_AUDIO")?@(getenv("DM_AUDIO")):@"1",/* 并着跑几十份走查时给 0：声音照混、按钟点扔，不开声卡，不然系统的声音服务先被顶满 */@"DM_AUDIO_MUTE":@"1"};
    for(NSString *k in o)setenv(k.UTF8String,[o[k] UTF8String],1);
    logbook_moved(saves);
    baked=[host stringByAppendingPathComponent:@"baked"];title?logbook_title_first():logbook_boot();
    hand_pad_to(padRead);hand_listen();
    [NSNotificationCenter.defaultCenter addObserverForName:STAGE_AWAY object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *n){letGo();}];
    pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,64u<<20);pthread_t t;pthread_create(&t,&a,run,NULL);pthread_detach(t);pthread_attr_destroy(&a);   // 原程序的主线程栈要大
}
// ---------- 手机：声音怎么出、退到后台 ----------
#if TARGET_OS_IPHONE
void dm_audio_suspend(int on);void dm_audio_route_changed(void);void dm_audio_reset(void);void dm_gfx_suspend(int on);void guest_clock_freeze_for(int reason,int on);
static int gone,cut;                                         // 在后台；被电话、闹钟打断
static void session(void){                                   // 四万八千赫兹、5 毫秒一次。只是商量，给多少由系统定；内核按它实际来要的备（hle_audren.c 的 stock）
    AVAudioSession *s=AVAudioSession.sharedInstance;NSError *e=nil;[s setCategory:AVAudioSessionCategoryPlayback error:nil];[s setPreferredSampleRate:48000 error:nil];const char *slice=getenv("SOUND_SLICE");[s setPreferredIOBufferDuration:slice?atof(slice):.005 error:nil];      // SOUND_SLICE：测试用，叫系统一次多要些
    if(![s setActive:YES error:&e])NSLog(@"出声的权限没拿到 %@",e.localizedDescription);NSLog(@"出声：%.0f 赫兹，一次 %.1f 毫秒",s.sampleRate,s.IOBufferDuration*1000);
}
void core_away(bool away){
    if(away==gone)return;gone=away;const int up=street!=nil;
    if(away){dm_audio_suspend(1);if(up){guest_clock_freeze_for(1,1);dm_gfx_suspend(1);}}
    else{if(up){dm_gfx_suspend(0);guest_clock_freeze_for(1,0);}cut=0;session();dm_audio_suspend(0);}
}
static void soundUp(void){                                    // 开机一次。来电、闹钟打断；换耳机；系统的声音服务重启
    session();NSNotificationCenter *c=NSNotificationCenter.defaultCenter;NSOperationQueue *q=NSOperationQueue.mainQueue;
    [c addObserverForName:AVAudioSessionInterruptionNotification object:nil queue:q usingBlock:^(NSNotification *n){cut=[n.userInfo[AVAudioSessionInterruptionTypeKey] unsignedIntegerValue]==AVAudioSessionInterruptionTypeBegan;if(!cut&&!gone)session();dm_audio_suspend(cut||gone);}];
    [c addObserverForName:UIApplicationDidBecomeActiveNotification object:nil queue:q usingBlock:^(NSNotification *n){if(cut&&!gone){cut=0;session();dm_audio_suspend(0);}}];      // 有的打断结束了不通知
    [c addObserverForName:AVAudioSessionRouteChangeNotification object:nil queue:q usingBlock:^(NSNotification *n){if([n.userInfo[AVAudioSessionRouteChangeReasonKey] unsignedIntegerValue]!=AVAudioSessionRouteChangeReasonCategoryChange)dm_audio_route_changed();}];
    [c addObserverForName:AVAudioSessionMediaServicesWereResetNotification object:nil queue:q usingBlock:^(NSNotification *n){session();dm_audio_reset();}];
}
#else
void core_away(bool away){}
static void soundUp(void){}
#endif
// ---------- 存档没写成 ----------
// 盘满之类：内核把这一次整个作废，上一份完好，然后叫这里（hle_save.c，在原程序的线程上，不许停）。记下来，由存盘的那一处告诉玩家（ui/logbook/ledger.h）
void logbook_unsaved(int why);
void front_save_failed(int why){fprintf(stderr,"[RED] 存档没写成，errno %d\n",why);logbook_unsaved(why);}
