// 苹果 UIKit 的一小份替身：只收 main/ 手机那半边真用到的。视图、窗口、颜色就是 port/gpu/kit.h 那几类（phone.h 换过名字），这里补触点、键盘、系统通知、输入框。实现在 port/android/uikit.mm
#pragma once
#include "../../../gpu/kit.h"
#ifdef __OBJC__
#define UIEdgeInsetsMake(t,l,b,r) ((UIEdgeInsets){t,l,b,r})
enum{UIViewAutoresizingFlexibleWidth=NSViewWidthSizable,UIViewAutoresizingFlexibleHeight=NSViewHeightSizable};
typedef NS_ENUM(NSInteger,UITouchPhase){UITouchPhaseBegan,UITouchPhaseMoved,UITouchPhaseStationary,UITouchPhaseEnded,UITouchPhaseCancelled};typedef NS_ENUM(NSInteger,UITouchType){UITouchTypeDirect,UITouchTypeIndirect,UITouchTypePencil};
@interface UITouch:NSObject{@public CGPoint at;int finger;} @property(readonly) UITouchPhase phase;@property(readonly) UITouchType type;@property(readonly) NSUInteger tapCount;@property(readonly) CGFloat force,maximumPossibleForce;@property(readonly) NSTimeInterval timestamp;@property(readonly,strong) UIView *view;-(CGPoint)locationInView:(UIView*)v;-(CGPoint)preciseLocationInView:(UIView*)v;@end
@interface UIEvent:NSObject{@public NSSet<UITouch*> *all;} @property(readonly) NSSet<UITouch*> *allTouches;-(NSSet<UITouch*>*)touchesForView:(UIView*)v;-(NSArray<UITouch*>*)coalescedTouchesForTouch:(UITouch*)t;@end
@interface UIPress:NSObject @end @interface UIPressesEvent:UIEvent @end
@interface UIResponder(Phone) @property(readonly) BOOL isFirstResponder;-(BOOL)canBecomeFirstResponder;-(void)touchesBegan:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e;-(void)touchesMoved:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e;-(void)touchesEnded:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e;-(void)touchesCancelled:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e;-(void)pressesBegan:(NSSet<UIPress*>*)p withEvent:(UIPressesEvent*)e;-(void)pressesEnded:(NSSet<UIPress*>*)p withEvent:(UIPressesEvent*)e;@end
@interface UIView(Phone) @property BOOL multipleTouchEnabled,userInteractionEnabled;@property CGFloat alpha;@property CGAffineTransform transform;@property(strong) UIColor *backgroundColor;+(Class)layerClass;-(void)safeAreaInsetsDidChange;-(void)layoutSubviews;-(UIView*)hitTest:(CGPoint)p withEvent:(UIEvent*)e;-(void)insertSubview:(UIView*)v belowSubview:(UIView*)o;-(void)insertSubview:(UIView*)v aboveSubview:(UIView*)o;-(void)bringSubviewToFront:(UIView*)v;-(void)setNeedsLayout;
+(void)animateWithDuration:(NSTimeInterval)s animations:(void(^)(void))a;+(void)animateWithDuration:(NSTimeInterval)s animations:(void(^)(void))a completion:(void(^)(BOOL))c;@end
@interface UIViewController:UIResponder @property(strong) UIView *view;@end
@interface UIWindow(Phone) @property(readonly) UIViewController *rootViewController;@property(readonly) CGRect bounds;@property(readonly) UIEdgeInsets safeAreaInsets;@end
@interface UIScreen(Phone) @property(readonly) CGFloat nativeScale;@end
@interface UIColor(Phone) +(UIColor*)colorWithRed:(CGFloat)r green:(CGFloat)g blue:(CGFloat)b alpha:(CGFloat)a;@end
@interface UIImage:NSObject +(UIImage*)imageWithCGImage:(CGImageRef)m;@property(readonly) CGImageRef CGImage;@end
#ifdef __cplusplus
extern "C"
#endif
NSData *UIImagePNGRepresentation(UIImage *m);
#define UIApplicationDidBecomeActiveNotification @"UIApplicationDidBecomeActive"
#define UIApplicationWillResignActiveNotification @"UIApplicationWillResignActive"
#define UIKeyboardWillChangeFrameNotification @"UIKeyboardWillChangeFrame"
#define UIKeyboardFrameEndUserInfoKey @"frame"
#define UIKeyboardAnimationDurationUserInfoKey @"secs"
typedef NS_ENUM(NSInteger,UIImpactFeedbackStyle){UIImpactFeedbackStyleLight,UIImpactFeedbackStyleMedium,UIImpactFeedbackStyleHeavy,UIImpactFeedbackStyleSoft,UIImpactFeedbackStyleRigid};
@interface UIImpactFeedbackGenerator:NSObject -(instancetype)initWithStyle:(UIImpactFeedbackStyle)s;-(void)prepare;-(void)impactOccurred;@end
@interface NSObject(PhoneMore) -(IMP)methodForSelector:(SEL)s;@end @interface NSValue(Phone) @property(readonly) CGRect CGRectValue;@end
// 起名的输入框，见 ui/logbook/pen.m。字是安卓系统输入法在管，这里照着显示
enum{UITextBorderStyleNone=0,UIReturnKeyDone=9,UITextAutocorrectionTypeNo=1,UIControlEventEditingChanged=1<<17};
@interface UITextPosition:NSObject{@public NSInteger n;}@end @interface UITextRange:NSObject{@public NSInteger a,b;} @property(readonly) UITextPosition *start,*end;@end
@class UITextField;@protocol UITextFieldDelegate<NSObject> @optional -(BOOL)textFieldShouldReturn:(UITextField*)f;@end
@interface UITextField:UIView @property(copy) NSString *text;@property(strong) UIFont *font;@property(strong) UIColor *textColor,*tintColor;@property NSTextAlignment textAlignment;@property(copy) NSAttributedString *attributedPlaceholder;@property(weak) id delegate;@property NSInteger borderStyle,returnKeyType,autocorrectionType;@property(strong) UITextRange *selectedTextRange;@property(readonly) UITextRange *markedTextRange;@property(readonly) UITextPosition *endOfDocument;
-(void)addTarget:(id)t action:(SEL)a forControlEvents:(NSUInteger)e;-(void)unmarkText;-(void)replaceRange:(UITextRange*)r withText:(NSString*)s;-(NSInteger)offsetFromPosition:(UITextPosition*)a toPosition:(UITextPosition*)b;-(UITextPosition*)positionFromPosition:(UITextPosition*)p offset:(NSInteger)n;-(UITextRange*)textRangeFromPosition:(UITextPosition*)a toPosition:(UITextPosition*)b;@end
@interface NSObject(PhoneFont) @property(readonly) CGFloat ascender,lineHeight;@end      // 字体对象上问的两样；CTFont 就是它
// 出声的权限：安卓不用要，回个有
typedef NSString *AVAudioSessionCategory;
#define AVAudioSessionCategoryPlayback @"playback"
#define AVAudioSessionInterruptionNotification @"AVAudioSessionInterruption"
#define AVAudioSessionInterruptionTypeKey @"type"
#define AVAudioSessionRouteChangeNotification @"AVAudioSessionRouteChange"
#define AVAudioSessionRouteChangeReasonKey @"reason"
#define AVAudioSessionMediaServicesWereResetNotification @"AVAudioSessionReset"
enum{AVAudioSessionInterruptionTypeBegan=1,AVAudioSessionRouteChangeReasonCategoryChange=3};
@interface AVAudioSession:NSObject +(AVAudioSession*)sharedInstance;-(BOOL)setCategory:(NSString*)c error:(NSError**)e;-(BOOL)setPreferredSampleRate:(double)r error:(NSError**)e;-(BOOL)setPreferredIOBufferDuration:(NSTimeInterval)s error:(NSError**)e;-(BOOL)setActive:(BOOL)b error:(NSError**)e;@property(readonly) double sampleRate;@property(readonly) NSTimeInterval IOBufferDuration;@end
#endif
