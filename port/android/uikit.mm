// UIKit 的一小份替身，见 inc/UIKit/UIKit.h。触点怎么派、动画怎么滑照苹果的规矩；坐标和 kit.mm 一样左下角起，手指的位置照苹果左上角起
#import "inc/UIKit/UIKit.h"
#include "shell.h"
#include <map>
#include <vector>
#include <objc/runtime.h>
#include <objc/message.h>
#include <CoreText/CoreText.h>
#undef viewDidMoveToWindow
@implementation NSValue(Phone) -(CGRect)CGRectValue{return self.rectValue;}@end
@implementation NSObject(PhoneMore) -(IMP)methodForSelector:(SEL)s{return objc_msg_lookup(self,s);}@end
// ---------- 触点 ----------
@interface UITouch(){@public __strong UIView *on;}@property UITouchPhase phase;@property NSUInteger tapCount;@property CGFloat force;@property NSTimeInterval timestamp;@end
@implementation UITouch @synthesize phase,tapCount,force,timestamp;-(UITouchType)type{return UITouchTypeDirect;}-(CGFloat)maximumPossibleForce{return 0;}-(UIView*)view{return on;}      // 手指的压力安卓报得五花八门，不当真
-(CGPoint)locationInView:(UIView*)v{if(!v)return at;const CGFloat H=v.window.bounds.size.height;const CGPoint p=[v convertPoint:CGPointMake(at.x,H-at.y) fromView:nil];return CGPointMake(p.x,v.bounds.size.height-p.y);}-(CGPoint)preciseLocationInView:(UIView*)v{return [self locationInView:v];}@end
@implementation UIEvent -(NSSet*)allTouches{return all;}-(NSSet*)touchesForView:(UIView*)v{NSMutableSet *s=[NSMutableSet set];for(UITouch *t in all)if(t.view==v)[s addObject:t];return s;}-(NSArray*)coalescedTouchesForTouch:(UITouch*)t{return @[t];}@end
@implementation UIPress @end @implementation UIPressesEvent @end
@implementation UIResponder(Phone)
-(BOOL)isFirstResponder{UIWindow *w=[self isKindOfClass:UIView.class]?((UIView*)self).window:nil;return w&&w.firstResponder==self;}-(BOOL)canBecomeFirstResponder{return NO;}
#define PASS(S) -(void)S:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e{[self.nextResponder S:t withEvent:e];}
PASS(touchesBegan)PASS(touchesMoved)PASS(touchesEnded)PASS(touchesCancelled)
-(void)pressesBegan:(NSSet<UIPress*>*)p withEvent:(UIPressesEvent*)e{[self.nextResponder pressesBegan:p withEvent:e];}-(void)pressesEnded:(NSSet<UIPress*>*)p withEvent:(UIPressesEvent*)e{[self.nextResponder pressesEnded:p withEvent:e];}
@end
static std::map<int,UITouch*> *down;static double lastUp;static CGPoint lastAt;static NSUInteger taps;
extern "C" void shell_fingers(UIWindow *w,const ShellMsg &m){
 if(!down)down=new std::map<int,UITouch*>;const double k=w.backingScaleFactor;NSMutableSet *mine=[NSMutableSet set];
 for(int i=0;i<m.n;i++){auto f=down->find(m.id[i]);const CGPoint p=CGPointMake(m.x[i]/k,m.y[i]/k);
  if(m.a==1&&m.id[i]==m.b){
   UIView *all=w.contentView,*on=[all hitTest:CGPointMake(p.x,w.bounds.size.height-p.y) withEvent:nil];if(!on)continue;
   if(!on.multipleTouchEnabled){bool busy=false;for(auto &e:*down)busy|=e.second->on==on;if(busy)continue;}      // 没开多点的视图，按着一根时别的不理
   UITouch *t=[UITouch new];t->finger=m.id[i];t->on=on;t.phase=UITouchPhaseBegan;taps=m.t-lastUp<.3&&hypot(p.x-lastAt.x,p.y-lastAt.y)<30?taps+1:1;t.tapCount=taps;t->at=p;(*down)[m.id[i]]=t;[mine addObject:t];}
  else if(f!=down->end()){UITouch *t=f->second;const bool moved=t->at.x!=p.x||t->at.y!=p.y;t->at=p;const bool it=m.a==5||m.a==2?true:m.id[i]==m.b;if(m.a==3&&it){t.phase=UITouchPhaseEnded;lastUp=m.t;lastAt=p;}else if(m.a==5)t.phase=UITouchPhaseCancelled;else t.phase=moved?UITouchPhaseMoved:UITouchPhaseStationary;if((m.a==2&&moved)||(m.a!=2&&it&&m.a!=1))[mine addObject:t];}
  if(auto g=down->find(m.id[i]);g!=down->end())g->second.timestamp=m.t;}
 UIEvent *e=[UIEvent new];NSMutableSet *all=[NSMutableSet set];for(auto &x:*down)[all addObject:x.second];e->all=all;
 NSMutableArray<UIView*> *views=[NSMutableArray array];for(UITouch *t in mine)if(![views containsObject:t.view])[views addObject:t.view];
 for(UIView *v in views){NSMutableSet *s=[NSMutableSet set];for(UITouch *t in mine)if(t.view==v)[s addObject:t];
  if(m.a==1)[v touchesBegan:s withEvent:e];else if(m.a==2)[v touchesMoved:s withEvent:e];else if(m.a==3)[v touchesEnded:s withEvent:e];else [v touchesCancelled:s withEvent:e];}
 for(auto i=down->begin();i!=down->end();)i=i->second.phase>=UITouchPhaseEnded?down->erase(i):std::next(i);
}
// ---------- 视图、窗口 ----------
extern bool sliding;static char kMulti,kDeaf,kBack;
@implementation UIView(Phone)
-(BOOL)multipleTouchEnabled{return objc_getAssociatedObject(self,&kMulti)!=nil;}-(void)setMultipleTouchEnabled:(BOOL)b{objc_setAssociatedObject(self,&kMulti,b?@1:nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);}-(BOOL)userInteractionEnabled{return objc_getAssociatedObject(self,&kDeaf)==nil;}-(void)setUserInteractionEnabled:(BOOL)b{objc_setAssociatedObject(self,&kDeaf,b?nil:@1,OBJC_ASSOCIATION_RETAIN_NONATOMIC);}
-(CGFloat)alpha{return self.alphaValue;}-(void)setAlpha:(CGFloat)a{self.alphaValue=a;}-(CGAffineTransform)transform{return self.layer.affineTransform;}-(void)setTransform:(CGAffineTransform)m{m.ty=-m.ty;m.b=-m.b;m.c=-m.c;self.layer.affineTransform=m;}      // 苹果往下是正，这边往上是正
-(UIColor*)backgroundColor{return objc_getAssociatedObject(self,&kBack);}-(void)setBackgroundColor:(UIColor*)c{objc_setAssociatedObject(self,&kBack,c,OBJC_ASSOCIATION_RETAIN_NONATOMIC);self.layer.backgroundColor=c.CGColor;}
-(void)safeAreaInsetsDidChange{}-(void)setNeedsLayout{}
-(UIView*)hitTest:(CGPoint)p withEvent:(UIEvent*)e{const CGRect b=self.bounds;if(self.hidden||self.alphaValue<.01||!self.userInteractionEnabled||p.x<0||p.y<0||p.x>=b.size.width||p.y>=b.size.height)return nil;NSArray *s=self.subviews;for(NSInteger i=NSInteger(s.count)-1;i>=0;i--){UIView *v=s[i];const CGPoint o=v.frame.origin;if(UIView *h=[v hitTest:CGPointMake(p.x-o.x,p.y-o.y) withEvent:e])return h;}return self;}
-(void)insertSubview:(UIView*)v belowSubview:(UIView*)o{[self addSubview:v positioned:NSWindowBelow relativeTo:o];}-(void)insertSubview:(UIView*)v aboveSubview:(UIView*)o{[self addSubview:v positioned:NSWindowAbove relativeTo:o];}-(void)bringSubviewToFront:(UIView*)v{[self addSubview:v positioned:NSWindowAbove relativeTo:nil];}
+(void)animateWithDuration:(NSTimeInterval)s animations:(void(^)(void))a completion:(void(^)(BOOL))c{[CATransaction begin];[CATransaction setAnimationDuration:s];[CATransaction setDisableActions:NO];sliding=true;a();sliding=false;[CATransaction commit];if(c)dispatch_after(dispatch_time(DISPATCH_TIME_NOW,int64_t(s*1e9)),dispatch_get_main_queue(),^{c(YES);});}+(void)animateWithDuration:(NSTimeInterval)s animations:(void(^)(void))a{[self animateWithDuration:s animations:a completion:nil];}
@end
@implementation UIColor(Phone) +(UIColor*)colorWithRed:(CGFloat)r green:(CGFloat)g blue:(CGFloat)b alpha:(CGFloat)a{return [self colorWithSRGBRed:r green:g blue:b alpha:a];}@end
@implementation UIImage{id m_;} +(UIImage*)imageWithCGImage:(CGImageRef)m{UIImage *i=[self new];i->m_=(__bridge id)m;return i;}-(CGImageRef)CGImage{return (__bridge CGImageRef)m_;}@end
NSData *UIImagePNGRepresentation(UIImage *m){return [[[NSBitmapImageRep alloc]initWithCGImage:m.CGImage] representationUsingType:NSBitmapImageFileTypePNG properties:@{}];}
@implementation UIImpactFeedbackGenerator{UIImpactFeedbackStyle s_;} -(instancetype)initWithStyle:(UIImpactFeedbackStyle)s{s_=s;return self;}-(void)prepare{}-(void)impactOccurred{shell_buzz(int(s_));}@end
@implementation AVAudioSession +(AVAudioSession*)sharedInstance{static AVAudioSession *s;static dispatch_once_t o;dispatch_once(&o,^{s=[self new];});return s;}-(BOOL)setCategory:(NSString*)c error:(NSError**)e{return YES;}-(BOOL)setPreferredSampleRate:(double)r error:(NSError**)e{return YES;}-(BOOL)setPreferredIOBufferDuration:(NSTimeInterval)s error:(NSError**)e{return YES;}-(BOOL)setActive:(BOOL)b error:(NSError**)e{return YES;}-(double)sampleRate{return 48000;}-(NSTimeInterval)IOBufferDuration{return .005;}@end
// ---------- 输入框 ----------
@implementation NSObject(PhoneFont) -(CGFloat)ascender{return CTFontGetAscent((__bridge CTFontRef)self);}-(CGFloat)lineHeight{return CTFontGetAscent((__bridge CTFontRef)self)+CTFontGetDescent((__bridge CTFontRef)self)+CTFontGetLeading((__bridge CTFontRef)self);}@end
@implementation UITextPosition @end @implementation UITextRange -(UITextPosition*)start{UITextPosition *p=[UITextPosition new];p->n=a;return p;}-(UITextPosition*)end{UITextPosition *p=[UITextPosition new];p->n=b;return p;}@end
static UITextRange *span(NSInteger a,NSInteger b){UITextRange *r=[UITextRange new];r->a=a;r->b=b;return r;}
static void rise(UIWindow *w,double px){if(!w)return;const double k=w.backingScaleFactor,H=w.bounds.size.height,up=px/k;[NSNotificationCenter.defaultCenter postNotificationName:UIKeyboardWillChangeFrameNotification object:nil userInfo:@{UIKeyboardFrameEndUserInfoKey:[NSValue valueWithRect:CGRectMake(0,H-up,w.bounds.size.width,up)],UIKeyboardAnimationDurationUserInfoKey:@.25}];}      // 键盘占到多高：画面跟着让
static __weak UITextField *typing;static int heard;             // 收到键盘递来几回，和 Sea.java 的 said 对着数
@implementation UITextField{NSString *t_;NSInteger a_,b_,m0,m1;__weak id who;SEL what;NSTimer *blink;bool lit;} @synthesize font,textColor,tintColor,textAlignment,attributedPlaceholder,delegate,borderStyle,returnKeyType,autocorrectionType;
-(instancetype)initWithFrame:(CGRect)r{self=[super initWithFrame:r];t_=@"";m0=m1=-1;return self;}
-(NSString*)text{return t_;}/* 字没变就别去动键盘：它那边可能已经又打了几个 */-(void)setText:(NSString*)s{if(!s)s=@"";if([s isEqualToString:t_])return;t_=[s copy];a_=b_=t_.length;m0=m1=-1;[self tell];}-(void)tell{if(typing==self)shell_keyboard(true,t_.UTF8String,int(a_),int(b_),heard);[self redraw];}
-(UITextRange*)markedTextRange{return m0>=0&&m1>m0?span(m0,m1):nil;}-(void)unmarkText{m0=m1=-1;[self tell];}-(UITextRange*)selectedTextRange{return span(a_,b_);}-(void)setSelectedTextRange:(UITextRange*)r{const NSInteger n=t_.length;a_=MIN(MAX(r->a,0),n);b_=MIN(MAX(r->b,a_),n);[self tell];}
-(UITextPosition*)endOfDocument{UITextPosition *p=[UITextPosition new];p->n=t_.length;return p;}-(NSInteger)offsetFromPosition:(UITextPosition*)a toPosition:(UITextPosition*)b{return b->n-a->n;}-(UITextPosition*)positionFromPosition:(UITextPosition*)p offset:(NSInteger)n{const NSInteger v=p->n+n;if(v<0||v>NSInteger(t_.length))return nil;UITextPosition *q=[UITextPosition new];q->n=v;return q;}-(UITextRange*)textRangeFromPosition:(UITextPosition*)a toPosition:(UITextPosition*)b{return span(a->n,b->n);}
-(void)replaceRange:(UITextRange*)r withText:(NSString*)s{t_=[t_ stringByReplacingCharactersInRange:NSMakeRange(r->a,r->b-r->a) withString:s];a_=b_=r->a+s.length;m0=m1=-1;[self tell];}
-(void)addTarget:(id)t action:(SEL)a forControlEvents:(NSUInteger)e{who=t;what=a;}
-(BOOL)canBecomeFirstResponder{return YES;}-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)becomeFirstResponder{typing=self;lit=true;if(self.window.firstResponder!=self)[self.window makeFirstResponder:self];__weak UITextField *me=self;[blink invalidate];blink=[NSTimer scheduledTimerWithTimeInterval:.53 repeats:YES block:^(NSTimer *t){UITextField *f=me;if(!f){[t invalidate];return;}f->lit=!f->lit;[f redraw];}];[self tell];return YES;}
-(BOOL)resignFirstResponder{if(typing==self){typing=nil;shell_keyboard(false,"",0,0,heard);rise(self.window,0);}[blink invalidate];blink=nil;lit=false;[self redraw];return YES;}
-(void)setFrame:(CGRect)r{                                  // pen.m 照苹果左上角起给的位置，这里换成左下角起
 UIView *u=self.superview;if(u)r.origin.y=u.bounds.size.height-r.origin.y-r.size.height;[super setFrame:r];[self redraw];}-(CGRect)frame{CGRect r=super.frame;UIView *u=self.superview;if(u)r.origin.y=u.bounds.size.height-r.origin.y-r.size.height;return r;}      // 问的时候也按苹果的说：键盘挡没挡住，pen.m 拿它算
-(void)touchesEnded:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e{[self becomeFirstResponder];}
-(void)words:(const ShellMsg&)m{NSString *s=@(m.s.c_str());const NSInteger n=s.length;t_=s;a_=MIN(MAX(m.a,0),n);b_=MIN(MAX(m.b,0),n);m0=m.n;m1=m.m;lit=true;[self redraw];id w=who;if(w&&what)((void(*)(id,SEL))objc_msg_lookup(w,what))(w,what);}
-(void)redraw{                                              // 字、没选定的拼音（下划线）、光标
 const double k=UIScreen.mainScreen.backingScaleFactor,w=self.bounds.size.width,h=self.bounds.size.height;if(w<1||h<1||!font||!self.window)return;CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(NULL,size_t(ceil(w*k)),size_t(ceil(h*k)),8,0,s,CGBitmapInfo(kCGImageAlphaPremultipliedFirst)|kCGBitmapByteOrder32Little);CGColorSpaceRelease(s);CGContextScaleCTM(c,k,k);
 const bool any=t_.length>0;NSAttributedString *o=any||!attributedPlaceholder?[[NSAttributedString alloc]initWithString:t_ attributes:@{(__bridge id)kCTFontAttributeName:font,(__bridge id)kCTForegroundColorAttributeName:(__bridge id)textColor.CGColor}]:attributedPlaceholder;CTLineRef l=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)o);
 const double wide=CTLineGetTypographicBounds(l,NULL,NULL,NULL),y=h-[font ascender],at=any?CTLineGetOffsetForStringIndex(l,b_,NULL):0;double x=textAlignment==NSTextAlignmentCenter?(w-wide)/2:0;if(any&&x+at>w-2)x=w-2-at;CGContextSetTextPosition(c,x,y);CTLineDraw(l,c);CGContextSetFillColorWithColor(c,(tintColor?:textColor).CGColor);
 if(any&&m0>=0&&m1>m0){const double p=CTLineGetOffsetForStringIndex(l,m0,NULL),q=CTLineGetOffsetForStringIndex(l,m1,NULL);CGContextFillRect(c,CGRectMake(x+p,y-3,q-p,1));}if(lit&&typing==self)CGContextFillRect(c,CGRectMake(any?x+at:textAlignment==NSTextAlignmentCenter?w/2:0,1,1.5,h-2));
 CGImageRef im=CGBitmapContextCreateImage(c);[CATransaction begin];[CATransaction setDisableActions:YES];self.layer.contents=(__bridge id)im;[CATransaction commit];CGImageRelease(im);CGContextRelease(c);CFRelease(l);
}
@end
extern "C" void shell_words(const ShellMsg &m){
 UITextField *f=typing;if(m.kind==SHELL_WORDS){heard++;/* 只记几个字、光标在哪、没选定的拼音在哪，不记写了什么（2026-12-30 内测 某位玩家：名字只进得去一个字） */static int told=0;if(told++<400)fprintf(stderr,"[键盘] 第 %d 回：%d 个字，光标 %d,%d，拼音 %d,%d%s\n",heard,int(@(m.s.c_str()).length),m.a,m.b,m.n,m.m,f?"":"，这时没在写");[f words:m];return;}
 if(m.b){id d=f.delegate;if([d respondsToSelector:@selector(textFieldShouldReturn:)])[d textFieldShouldReturn:f];return;}
 rise(f.window,m.a);
}
