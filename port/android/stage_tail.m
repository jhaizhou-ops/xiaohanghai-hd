// 接在 main/app/ios/view.m 的手势那半截后面一起编（gpu.py）：那半截和 iPhone 同一份，这里是安卓自己的光标、渐变、应用
void stage_press(UIView *v,NSSet<UIPress*> *set,int down){}      // 外接键盘还没接
void shell_leave(void);
// 返回键当成 Esc 递给眼下收键的那一层，和左上角的返回走同一条路
void shell_escape(UIWindow *w,int down){UIResponder *r=w.firstResponder;const SEL s=down?@selector(keyDown:):@selector(keyUp:);if(![r respondsToSelector:s])return;StageEvent *e=[StageEvent keyEventWithType:down?NSEventTypeKeyDown:NSEventTypeKeyUp location:CGPointZero modifierFlags:0 timestamp:0 windowNumber:0 context:nil characters:@"\033" charactersIgnoringModifiers:@"\033" isARepeat:NO keyCode:53];if(down)[r keyDown:e];else [r keyUp:e];}
@implementation StageCursor
+(instancetype)arrowCursor{return nil;}+(instancetype)pointingHandCursor{return nil;}+(instancetype)openHandCursor{return nil;}+(instancetype)closedHandCursor{return nil;}+(instancetype)crosshairCursor{return nil;}+(instancetype)resizeLeftRightCursor{return nil;}+(instancetype)resizeUpDownCursor{return nil;}-(void)set{}+(void)setHiddenUntilMouseMoves:(BOOL)b{}
@end
#undef NSAnimationContext
@implementation StageFade{__strong NSAnimationContext *on;}
-(NSTimeInterval)duration{return on.duration;}-(void)setDuration:(NSTimeInterval)s{on.duration=s;}
+(void)runAnimationGroup:(void(NS_NOESCAPE ^)(StageFade*))act completionHandler:(void(^)(void))done{[NSAnimationContext runAnimationGroup:^(NSAnimationContext *c){StageFade *f=[StageFade new];f->on=c;act(f);} completionHandler:done];}
@end
@implementation StageApp
+(StageApp*)one{static StageApp *a;static dispatch_once_t o;dispatch_once(&o,^{a=[self new];});return a;}-(BOOL)isActive{return NSApplication.sharedApplication.isActive;}-(void)terminate:(id)who{[NSNotificationCenter.defaultCenter postNotificationName:NSApplicationWillTerminateNotification object:nil];if(getenv("WORLD_TEST")||getenv("TOWN_TEST"))_exit(0);shell_leave();}      // 手机上不自己关，存了档退到桌面-(void)deactivate{}
@end
