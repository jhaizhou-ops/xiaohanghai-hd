// 把 iPhone 的触摸、外接键盘、淡入淡出接到画面代码用的那套写法（../view.h）
#import "../view.h"
#include "../link.h"
#include "../input.h"
#import <objc/runtime.h>
@implementation StageEvent
+(instancetype)keyEventWithType:(NSEventType)t location:(CGPoint)p modifierFlags:(NSEventModifierFlags)m timestamp:(NSTimeInterval)s windowNumber:(NSInteger)n context:(id)c characters:(NSString*)a charactersIgnoringModifiers:(NSString*)b isARepeat:(BOOL)r keyCode:(unsigned short)k{
    StageEvent *e=[self new];e.type=t;e.locationInWindow=p;e.modifierFlags=m;e.characters=a;e.charactersIgnoringModifiers=b;e.ARepeat=r;e.keyCode=k;e.timestamp=s;return e;
}
+(instancetype)mouseEventWithType:(NSEventType)t location:(CGPoint)p modifierFlags:(NSEventModifierFlags)m timestamp:(NSTimeInterval)s windowNumber:(NSInteger)n context:(id)c eventNumber:(NSInteger)i clickCount:(NSInteger)k pressure:(float)f{
    StageEvent *e=[self new];e.type=t;e.locationInWindow=p;e.modifierFlags=m;e.timestamp=s;e.clickCount=k;return e;
}
@end
// 单指就是鼠标。两指捏合是远近，两指一起拖是滚轮，动出八个点才认定是哪一种，中途不换；第二根手指一落下，第一根的拖动先收住，也不算点了一下。
// 例外：头一根正推着舵轮、转着帆（stageSteering），第二根干自己的，两根各管各的；头一根先抬，第二根接着算
static __weak UITouch *lead,*beside;static CGFloat span;static CGPoint mid;static BOOL pair;static int joint;
// 画面代码照 Mac 的规矩：拿 [自己 convertPoint: fromView:nil] 得到的点从左下角算起。图层翻过的视图（下面 setWantsLayer），系统换算时自己会再翻一遍，给它原样的点；
// 没翻过的在画面自己里头翻：键盘出来时整个画面往上推，照窗口翻会点偏
static CGPoint low(UIView *v,CGPoint p){if(v.layer.geometryFlipped)return p;const CGPoint q=[v convertPoint:p fromView:nil];return [v convertPoint:CGPointMake(q.x,v.bounds.size.height-q.y) toView:nil];}
static void send(UIView *v,SEL s,NSEventType t,CGPoint at,NSInteger taps){if([v respondsToSelector:s])((void(*)(id,SEL,id))[v methodForSelector:s])(v,s,[StageEvent mouseEventWithType:t location:low(v,at) modifierFlags:0 timestamp:0 windowNumber:0 context:nil eventNumber:0 clickCount:taps pressure:1]);}
// 画纹章：一笔一笔要跟手，系统攒下的中间点也要。开页那一下还没抬起来的手指不算
static BOOL pen(UIView *v,NSSet<UITouch*> *set,UIEvent *ev,int kind){
    static __weak UITouch *held[10];const CGSize z=v.bounds.size;if(!core_pen(0,0,0,0,0,0)){for(int i=0;i<10;i++)held[i]=nil;return NO;}
    for(UITouch *t in set){
        int k=-1;for(int i=0;i<10;i++)if(held[i]==t)k=i;if(kind==1&&k<0)for(int i=0;i<10&&k<0;i++)if(!held[i])held[k=i]=t;if(k<0)continue;
        for(UITouch *q in kind==2?[ev coalescedTouchesForTouch:t]?:@[t]:@[t]){const CGPoint p=[q preciseLocationInView:v];core_pen(k,kind,p.x/z.width,p.y/z.height,q.type==UITouchTypePencil&&q.maximumPossibleForce>0?q.force/q.maximumPossibleForce:0,q.timestamp);}
        if(kind>=3)held[k]=nil;
    }
    return YES;
}
void stage_touch(UIView *v,NSSet<UITouch*> *set,UIEvent *ev,int kind){
    if(pen(v,set,ev,kind)){if(lead&&[v respondsToSelector:@selector(stageLet)])[v stageLet];lead=nil;pair=NO;return;}      // 点开画架的那根手指，抬起时已经归画架了：替底下那页收住，不然它一直当还按着，回来头一下点不动
    if(kind==5)kind=3;                                     // 别的页：收走就当抬起
    if(kind==1)hand_used(HAND_TOUCH);
    NSArray<UITouch*> *on=[[ev touchesForView:v].allObjects filteredArrayUsingPredicate:[NSPredicate predicateWithBlock:^BOOL(UITouch *t,id _){return t.phase!=UITouchPhaseEnded&&t.phase!=UITouchPhaseCancelled;}]];
    if(!on.count)beside=nil;
    if(lead&&[v respondsToSelector:@selector(stageSteering)]&&[v stageSteering]){
        for(UITouch *t in set)if(t!=lead){if(kind==1&&!beside)beside=t;if(t!=beside)continue;send(v,@selector(stageBeside:),kind==1?NSEventTypeLeftMouseDown:kind==2?NSEventTypeLeftMouseDragged:NSEventTypeLeftMouseUp,[t locationInView:nil],1);if(kind==3)beside=nil;}
        if(![set containsObject:lead])return;
    }else if(on.count>=2){
        const CGPoint a=[on[0] locationInView:nil],b=[on[1] locationInView:nil],m=CGPointMake((a.x+b.x)/2,(a.y+b.y)/2);const CGFloat d=hypot(a.x-b.x,a.y-b.y);
        if(!pair){if(lead){if([v respondsToSelector:@selector(stageLet)])[v stageLet];else send(v,@selector(mouseUp:),NSEventTypeLeftMouseUp,[lead locationInView:nil],lead.tapCount);}lead=nil;pair=YES;joint=0;span=d;mid=m;}
        else if(!joint){const CGFloat open=fabs(d-span),slide=hypot(m.x-mid.x,m.y-mid.y);if(MAX(open,slide)<8)return;joint=open>slide?1:2;span=d;mid=m;}
        else if(span>1){
            StageEvent *e=[StageEvent new];e.locationInWindow=low(v,m);e.magnification=d/span-1;e.scrollingDeltaX=m.x-mid.x;e.scrollingDeltaY=m.y-mid.y;e.hasPreciseScrollingDeltas=YES;e.phase=NSEventPhaseChanged;const SEL to=joint==1?@selector(magnifyWithEvent:):@selector(scrollWheel:);if([v respondsToSelector:to]){if(joint==1)[v magnifyWithEvent:e];else [v scrollWheel:e];}
            span=d;mid=m;}
        return;}
    if(pair){if(!on.count)pair=NO;return;}                  // 捏完要全抬起来才重新算单指
    if(kind==1){lead=set.anyObject;send(v,@selector(mouseDown:),NSEventTypeLeftMouseDown,[lead locationInView:nil],lead.tapCount);}
    else if(lead&&[set containsObject:lead]){
        if(kind==2)send(v,@selector(mouseDragged:),NSEventTypeLeftMouseDragged,[lead locationInView:nil],lead.tapCount);
        else{UITouch *t=lead;lead=nil;send(v,@selector(mouseUp:),NSEventTypeLeftMouseUp,[t locationInView:nil],t.tapCount);if(beside&&[v respondsToSelector:@selector(stageSteering)]&&[v stageSteering]){lead=beside;beside=nil;}}}
}
// 外接键盘：HID 编号换成画面代码认的 Mac 编号
static int macCode(UIKeyboardHIDUsage u){
    static const unsigned char az[26]={0,11,8,2,14,3,5,4,34,38,40,37,46,45,31,35,12,15,1,17,32,9,13,7,16,6},num[10]={18,19,20,21,23,22,26,28,25,29};
    if(u>=UIKeyboardHIDUsageKeyboardA&&u<=UIKeyboardHIDUsageKeyboardZ)return az[u-UIKeyboardHIDUsageKeyboardA];if(u>=UIKeyboardHIDUsageKeyboard1&&u<=UIKeyboardHIDUsageKeyboard0)return num[u-UIKeyboardHIDUsageKeyboard1];
    switch(u){case UIKeyboardHIDUsageKeyboardReturnOrEnter:return 36;case UIKeyboardHIDUsageKeyboardEscape:return 53;case UIKeyboardHIDUsageKeyboardDeleteOrBackspace:return 51;case UIKeyboardHIDUsageKeyboardTab:return 48;case UIKeyboardHIDUsageKeyboardSpacebar:return 49;
        case UIKeyboardHIDUsageKeyboardLeftArrow:return 123;case UIKeyboardHIDUsageKeyboardRightArrow:return 124;case UIKeyboardHIDUsageKeyboardDownArrow:return 125;case UIKeyboardHIDUsageKeyboardUpArrow:return 126;default:return -1;}
}
void stage_press(UIView *v,NSSet<UIPress*> *set,int down){
    if(down)hand_used(HAND_KEYS);
    for(UIPress *p in set){UIKey *k=p.key;const int c=k?hand_key(macCode(k.keyCode),down,!(k.modifierFlags&(UIKeyModifierShift|UIKeyModifierCommand|UIKeyModifierControl|UIKeyModifierAlternate))):-1;if(c<0)continue;NSString *s=k.charactersIgnoringModifiers;if(c>=123&&c<=126)s=@[@"\uF702",@"\uF703",@"\uF701",@"\uF700"][c-123];else if(c==53)s=@"\033";else if(c==36)s=@"\r";      // 系统给的是 UIKeyInputUpArrow 这类长名字，换成 Mac 那套字符
        const SEL to=down?@selector(keyDown:):@selector(keyUp:);if(![v respondsToSelector:to])continue;
        const NSEventModifierFlags m=(k.modifierFlags&UIKeyModifierShift?NSEventModifierFlagShift:0)|(k.modifierFlags&UIKeyModifierCommand?NSEventModifierFlagCommand:0);
        StageEvent *e=[StageEvent keyEventWithType:down?NSEventTypeKeyDown:NSEventTypeKeyUp location:CGPointZero modifierFlags:m timestamp:0 windowNumber:0 context:nil characters:c==53||c==36||c>122?s:k.characters charactersIgnoringModifiers:s isARepeat:NO keyCode:c];if(down)[v keyDown:e];else [v keyUp:e];}
}
@implementation StageCursor
+(instancetype)arrowCursor{return nil;}+(instancetype)pointingHandCursor{return nil;}+(instancetype)openHandCursor{return nil;}+(instancetype)closedHandCursor{return nil;}+(instancetype)crosshairCursor{return nil;}+(instancetype)resizeLeftRightCursor{return nil;}+(instancetype)resizeUpDownCursor{return nil;}
-(void)set{}+(void)setHiddenUntilMouseMoves:(BOOL)b{}
@end
// 先空走一遍问出时长（这一遍 animator 是空的，改动不生效），再真做
static BOOL asking;
@implementation StageFade
+(void)runAnimationGroup:(void(NS_NOESCAPE ^)(StageFade*))act completionHandler:(void(^)(void))done{
    StageFade *c=[self new];c.duration=.25;asking=YES;act(c);asking=NO;[UIView animateWithDuration:c.duration delay:0 options:UIViewAnimationOptionCurveEaseInOut|UIViewAnimationOptionAllowUserInteraction animations:^{act(c);} completion:^(BOOL _){if(done)done();}];
}
@end
#if TARGET_OS_SIMULATOR
@interface NSObject(StageSim)
@end
@implementation NSObject(StageSim)
-(double)presentedTime{return 0;}-(void)addPresentedHandler:(void(^)(id))act{}
@end
#endif
@implementation StageApp
+(StageApp*)one{static StageApp *a;static dispatch_once_t o;dispatch_once(&o,^{a=[self new];});return a;}
-(BOOL)isActive{return UIApplication.sharedApplication.applicationState==UIApplicationStateActive;}
-(void)terminate:(id)who{[NSNotificationCenter.defaultCenter postNotificationName:NSApplicationWillTerminateNotification object:UIApplication.sharedApplication];if(getenv("WORLD_TEST")||getenv("TOWN_TEST"))exit(0);}
-(void)deactivate{}
@end
@implementation UIView(Stage)
-(CGFloat)alphaValue{return self.alpha;}-(void)setAlphaValue:(CGFloat)a{self.alpha=a;}
-(UIView*)animator{return asking?nil:self;}
-(BOOL)needsDisplay{return NO;}-(void)setNeedsDisplay:(BOOL)on{if(on)[self.layer setNeedsDisplay];}      // 直接叫图层：没写 drawRect 的面板，UIKit 自己那个是空操作
-(BOOL)wantsLayer{return YES;}-(void)setWantsLayer:(BOOL)on{self.layer.geometryFlipped=YES;}      // 里头一件件摆的位置都从左下角算
@end
@implementation UIWindow(Stage)
-(NSString*)title{return objc_getAssociatedObject(self,_cmd)?:@"";}-(void)setTitle:(NSString*)s{objc_setAssociatedObject(self,@selector(title),s,OBJC_ASSOCIATION_COPY_NONATOMIC);}
-(NSString*)subtitle{return objc_getAssociatedObject(self,_cmd)?:@"";}-(void)setSubtitle:(NSString*)s{objc_setAssociatedObject(self,@selector(subtitle),s,OBJC_ASSOCIATION_COPY_NONATOMIC);}
-(CGFloat)backingScaleFactor{return self.screen.nativeScale;}
-(NSUInteger)occlusionState{return UIApplication.sharedApplication.applicationState==UIApplicationStateBackground?0:NSWindowOcclusionStateVisible;}
-(NSUInteger)styleMask{return NSWindowStyleMaskFullScreen;}-(NSInteger)windowNumber{return 1;}-(UIView*)contentView{return self.rootViewController.view;}
-(UIResponder*)firstResponder{return objc_getAssociatedObject(self,_cmd);}
-(BOOL)makeFirstResponder:(UIResponder*)r{                   // 点击归手指底下那个画面；这里只管外接键盘，顺便让换下去的知道
    UIResponder *was=self.firstResponder;if(was!=r)[was resignFirstResponder];objc_setAssociatedObject(self,@selector(firstResponder),r,OBJC_ASSOCIATION_ASSIGN);return r?[r becomeFirstResponder]:YES;
}
-(void)toggleFullScreen:(id)who{}
@end
@implementation UIColor(Stage)
+(UIColor*)colorWithSRGBRed:(CGFloat)r green:(CGFloat)g blue:(CGFloat)b alpha:(CGFloat)a{return [UIColor colorWithRed:r green:g blue:b alpha:a];}
@end
