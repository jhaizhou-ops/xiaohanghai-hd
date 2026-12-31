// 窗口、按键、点击、动画：Mac 用系统的 AppKit；iPhone 上把用到的那几十种接到 UIKit，写法两边一样。实现在 ios/view.m。
// 坐标也一样：左下角是原点。加了别的 AppKit 用法，在这里补一条，不要在画面代码里分两套写。
#pragma once
#include <TargetConditionals.h>
#import <QuartzCore/QuartzCore.h>
// 放音的引擎，建、拆、停了重开都排在这一条队伍上，主线程不等：手机上系统开一次声卡要 64 毫秒，系统的声音服务忙的时候拆一次等过十几秒（2026-12-25）。
// 一件一件来，所以上一仗的没拆完，下一仗的不会响
#ifdef __cplusplus
inline dispatch_queue_t sound_line(){static const dispatch_queue_t q=dispatch_queue_create("放音的引擎",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INITIATED,0));return q;}
#endif
#if !TARGET_OS_IPHONE
#import <AppKit/AppKit.h>
#define STAGE_TOUCH
#define STAGE_FINGER 0                                       // 用手指的机器：排法大一号，不写按键字母
#define STAGE_LAYER
#define STAGE_SCREEN NSScreen.mainScreen
#define stage_engine(e) ((void)(e))                            // 只有手机要管
#define STAGE_AWAY NSWindowDidResignKeyNotification             // 玩家去看别的了
#define STAGE_DRAGGING(v) (v).inLiveResize                   // 正拖着窗口边改大小
static inline CGFloat stage_scale(NSView *v){return v.window?v.window.backingScaleFactor:NSScreen.mainScreen.backingScaleFactor;}      // 一个点合几个屏幕像素
static inline NSData *stage_png(CGImageRef m){return [[[NSBitmapImageRep alloc]initWithCGImage:m] representationUsingType:NSBitmapImageFileTypePNG properties:@{}];}
static inline NSEvent *stage_wheel(double dy){CGEventRef c=CGEventCreateScrollWheelEvent(NULL,kCGScrollEventUnitPixel,1,(int)dy);NSEvent *e=[NSEvent eventWithCGEvent:c];CFRelease(c);return e;}      // 自检用的一下滚轮
static inline void stage_open(NSString *path){[NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:path]];}
#else
#import <UIKit/UIKit.h>
#import <MetalKit/MetalKit.h>
#import <AVFAudio/AVFAudio.h>
#ifdef __cplusplus
extern "C" {
#endif
#define NSView UIView
#define NSWindow UIWindow
#define NSColor UIColor
#define NSFont UIFont
#define NSPoint CGPoint
#define NSSize CGSize
#define NSRect CGRect
#define NSEdgeInsets UIEdgeInsets
#define NSMakePoint CGPointMake
#define NSMakeSize CGSizeMake
#define NSMakeRect CGRectMake
#define NSZeroPoint CGPointZero
#define NSZeroRect CGRectZero
#define NSPointInRect(p,r) CGRectContainsPoint(r,p)
#define NSViewWidthSizable UIViewAutoresizingFlexibleWidth
#define NSViewHeightSizable UIViewAutoresizingFlexibleHeight
#define NSApplicationWillTerminateNotification @"该存档了"      // 手机上程序多半是在后台被收走的，等不到退出那一声：一退到后台就存（main.mm）
#define NSWindowDidChangeOcclusionStateNotification UIApplicationDidBecomeActiveNotification
#define STAGE_SCREEN UIScreen.mainScreen
#define STAGE_FINGER 1
#define STAGE_AWAY UIApplicationWillResignActiveNotification
#define STAGE_DRAGGING(v) NO
#define viewDidMoveToWindow didMoveToWindow
#define NSWindowDelegate NSObject
#define NSEvent StageEvent
#define NSCursor StageCursor
#define NSAnimationContext StageFade
#define NSApp StageApp.one
// ---------- 按键和点击 ----------
typedef NS_ENUM(NSInteger,NSEventType){NSEventTypeLeftMouseDown=1,NSEventTypeLeftMouseUp,NSEventTypeMouseMoved=5,NSEventTypeLeftMouseDragged,NSEventTypeKeyDown=10,NSEventTypeKeyUp};
typedef NS_OPTIONS(NSUInteger,NSEventModifierFlags){NSEventModifierFlagShift=1<<17,NSEventModifierFlagControl=1<<18,NSEventModifierFlagOption=1<<19,NSEventModifierFlagCommand=1<<20};
typedef NS_ENUM(NSInteger,NSEventPhase){NSEventPhaseNone=0,NSEventPhaseBegan=1,NSEventPhaseChanged=4,NSEventPhaseEnded=8};
@interface StageEvent:NSObject
@property NSEventType type;@property CGPoint locationInWindow;@property unsigned short keyCode;@property(copy) NSString *characters,*charactersIgnoringModifiers;
@property NSEventModifierFlags modifierFlags;@property(getter=isARepeat) BOOL ARepeat;@property NSEventPhase phase,momentumPhase;@property CGFloat scrollingDeltaX,scrollingDeltaY,magnification;@property BOOL hasPreciseScrollingDeltas;@property NSInteger clickCount;@property NSTimeInterval timestamp;
+(instancetype)keyEventWithType:(NSEventType)t location:(CGPoint)p modifierFlags:(NSEventModifierFlags)m timestamp:(NSTimeInterval)s windowNumber:(NSInteger)n context:(id)c characters:(NSString*)a charactersIgnoringModifiers:(NSString*)b isARepeat:(BOOL)r keyCode:(unsigned short)k;
+(instancetype)mouseEventWithType:(NSEventType)t location:(CGPoint)p modifierFlags:(NSEventModifierFlags)m timestamp:(NSTimeInterval)s windowNumber:(NSInteger)n context:(id)c eventNumber:(NSInteger)e clickCount:(NSInteger)k pressure:(float)f;
@end
@interface NSObject(Stage)                                   // 画面自己实现要用的那几个，别的收到了不理
-(void)mouseDown:(StageEvent*)e;-(void)mouseDragged:(StageEvent*)e;-(void)mouseUp:(StageEvent*)e;-(void)scrollWheel:(StageEvent*)e;-(void)magnifyWithEvent:(StageEvent*)e;-(BOOL)stageSteering;-(void)stageBeside:(StageEvent*)e;-(void)stageLet;-(void)keyDown:(StageEvent*)e;-(void)keyUp:(StageEvent*)e;
@end
void stage_touch(UIView *v,NSSet<UITouch*> *t,UIEvent *e,int kind);      // 1 按下 2 移动 3 抬起 5 被系统收走（来电、划出控制中心）
void stage_press(UIView *v,NSSet<UIPress*> *p,int down);                 // 外接键盘
// 每个收点击的画面在 @implementation 里写一行。外接键盘的键：自己不是焦点就是有人在打字，交还给系统
#define STAGE_TOUCH \
 -(void)touchesBegan:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e{stage_touch(self,t,e,1);} \
 -(void)touchesMoved:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e{stage_touch(self,t,e,2);} \
 -(void)touchesEnded:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e{stage_touch(self,t,e,3);} \
 -(void)touchesCancelled:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e{stage_touch(self,t,e,5);} \
 -(void)pressesBegan:(NSSet<UIPress*>*)p withEvent:(UIPressesEvent*)e{if(self.isFirstResponder)stage_press(self,p,1);else [super pressesBegan:p withEvent:e];} \
 -(void)pressesEnded:(NSSet<UIPress*>*)p withEvent:(UIPressesEvent*)e{if(self.isFirstResponder)stage_press(self,p,0);else [super pressesEnded:p withEvent:e];} \
 -(BOOL)canBecomeFirstResponder{return YES;}
// 自己摆图层的面板写一行；点击穿过去，归底下的画面。屏幕换了大小（折叠屏折上、展开）要自己喊一声重画：停着不动的页没人催，会把旧的那张按原样留在新屏幕上
#define STAGE_LAYER -(void)displayLayer:(CALayer*)l{[self updateLayer];} \
 -(void)layoutSubviews{[super layoutSubviews];self.needsDisplay=YES;} \
 -(void)safeAreaInsetsDidChange{[super safeAreaInsetsDidChange];self.needsDisplay=YES;}
static inline CGFloat stage_scale(UIView *v){return (v.window?v.window.screen:UIScreen.mainScreen).nativeScale;}
static inline NSData *stage_png(CGImageRef m){return UIImagePNGRepresentation([UIImage imageWithCGImage:m]);}
static inline void stage_open(NSString *path){(void)path;}
#ifdef __cplusplus
static inline void stage_engine(AVAudioEngine *e){              // 切出去、来电、换耳机以后，放音的引擎会自己停，回来重新开。已经排去拆的，轮到这句时早没了，不会又响起来
 __weak AVAudioEngine *w=e;for(NSString *n in @[UIApplicationDidBecomeActiveNotification,AVAudioEngineConfigurationChangeNotification])[NSNotificationCenter.defaultCenter addObserverForName:n object:nil queue:nil usingBlock:^(NSNotification *_){dispatch_async(sound_line(),^{AVAudioEngine *q=w;if(q&&!q.running)[q startAndReturnError:nil];});}];
}
#endif
static inline StageEvent *stage_wheel(double dy){StageEvent *e=[StageEvent new];e.scrollingDeltaY=dy;e.hasPreciseScrollingDeltas=YES;return e;}
// ---------- 光标、动画、程序 ----------
@interface StageCursor:NSObject                              // 手机上没有光标
+(instancetype)arrowCursor;+(instancetype)pointingHandCursor;+(instancetype)openHandCursor;+(instancetype)closedHandCursor;+(instancetype)crosshairCursor;+(instancetype)resizeLeftRightCursor;+(instancetype)resizeUpDownCursor;-(void)set;+(void)setHiddenUntilMouseMoves:(BOOL)b;
@end
@interface StageFade:NSObject
@property NSTimeInterval duration;
+(void)runAnimationGroup:(void(NS_NOESCAPE ^)(StageFade *c))act completionHandler:(void(^)(void))done;
@end
@interface StageApp:NSObject                                 // 手机上程序不自己退出，退出那一下只存档
@property(class,readonly) StageApp *one;@property(readonly,getter=isActive) BOOL active;-(void)terminate:(id)who;-(void)deactivate;
@end
@interface UIView(Stage)
@property CGFloat alphaValue;@property(readonly) UIView *animator;@property BOOL needsDisplay,wantsLayer;
@end
enum{NSWindowOcclusionStateVisible=2,NSWindowStyleMaskFullScreen=1<<14};
#define firstResponder stageResponder                       // UIKit 自己有个没公开的 -[UIWindow firstResponder]，盖掉它键盘就再也不出来（2026-12-24 在模拟器上查实），我们这份另取名
@interface UIWindow(Stage)
@property(copy) NSString *title,*subtitle;@property(readonly) CGFloat backingScaleFactor;@property(readonly) NSUInteger occlusionState,styleMask;@property(readonly) NSInteger windowNumber;@property(readonly) UIView *contentView;@property(readonly) UIResponder *firstResponder;
-(void)toggleFullScreen:(id)who;-(BOOL)makeFirstResponder:(UIResponder*)r;
@end
@interface UIColor(Stage)
+(UIColor*)colorWithSRGBRed:(CGFloat)r green:(CGFloat)g blue:(CGFloat)b alpha:(CGFloat)a;
@end
#ifdef __cplusplus
}
#endif
#endif
// 片子和自检里演示手势：手指在哪儿画一个淡圈，at 是这一层自己的坐标
static inline void stage_dot(CALayer *over,CGPoint at,BOOL on){
    static CALayer *dot;if(!dot){if(!on)return;dot=[CALayer layer];dot.bounds=CGRectMake(0,0,34,34);dot.cornerRadius=17;const CGFloat ink[4]={1,1,1,.42},rim[4]={1,1,1,.9};CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGColorRef c=CGColorCreate(s,ink),e=CGColorCreate(s,rim);dot.backgroundColor=c;dot.borderColor=e;dot.borderWidth=1.5;CGColorRelease(c);CGColorRelease(e);CGColorSpaceRelease(s);}
    if(dot.superlayer!=over)[over addSublayer:dot];[CATransaction begin];[CATransaction setDisableActions:YES];if(on)dot.position=at;dot.opacity=on;[CATransaction commit];
}
