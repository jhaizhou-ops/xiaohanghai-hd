// 苹果 AppKit、QuartzCore、MetalKit 的一小份替身：窗口、视图、按键鼠标、图层和动画、把几层画面叠成一张上屏。只收 main/ 真用到的；实现在 kit.mm。
// 坐标照苹果电脑的：点为单位，左下角是原点。视图、图层归主线程改；合成线程按节拍读一份快照去画。
#pragma once
#include "mtl.h"
#if __has_include("cg.h")
#include "cg.h"
#endif
#ifdef __OBJC__
@class NSWindow,NSView,NSEvent,NSScreen,NSColor,NSFont,CALayer,CAAnimation,NSTrackingArea,NSTextView,NSMenu,NSAnimationContext;
@protocol CAMetalDrawable;
// ---------- 图层 ----------
typedef struct CATransform3D{CGFloat m11,m12,m13,m14,m21,m22,m23,m24,m31,m32,m33,m34,m41,m42,m43,m44;}CATransform3D;
static const CATransform3D CATransform3DIdentity={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
#ifdef __cplusplus
extern "C" {
#endif
CATransform3D CATransform3DMakeRotation(CGFloat a,CGFloat x,CGFloat y,CGFloat z);CATransform3D CATransform3DMakeScale(CGFloat x,CGFloat y,CGFloat z);CATransform3D CATransform3DMakeTranslation(CGFloat x,CGFloat y,CGFloat z);
CATransform3D CATransform3DScale(CATransform3D t,CGFloat x,CGFloat y,CGFloat z);CATransform3D CATransform3DRotate(CATransform3D t,CGFloat a,CGFloat x,CGFloat y,CGFloat z);CATransform3D CATransform3DTranslate(CATransform3D t,CGFloat x,CGFloat y,CGFloat z);CATransform3D CATransform3DConcat(CATransform3D a,CATransform3D b);CATransform3D CATransform3DMakeAffineTransform(CGAffineTransform m);
#ifdef __cplusplus
}
#endif
typedef NSString *CAMediaTimingFunctionName,*CAMediaTimingFillMode,*CALayerContentsGravity,*CAAnimationCalculationMode,*CATransitionType,*CAGradientLayerType,*CALayerContentsFilter;
#define kCAMediaTimingFunctionLinear @"linear"
#define kCAMediaTimingFunctionEaseIn @"easeIn"
#define kCAMediaTimingFunctionEaseOut @"easeOut"
#define kCAMediaTimingFunctionEaseInEaseOut @"easeInEaseOut"
#define kCAMediaTimingFunctionDefault @"default"
#define kCAFillModeForwards @"forwards"
#define kCAFillModeBackwards @"backwards"
#define kCAFillModeBoth @"both"
#define kCAFillModeRemoved @"removed"
#define kCAAnimationDiscrete @"discrete"
#define kCAAnimationLinear @"linear"
#define kCATransitionFade @"fade"
#define kCAGradientLayerRadial @"radial"
#define kCAGradientLayerAxial @"axial"
#define kCAGravityResize @"resize"
#define kCAGravityResizeAspect @"resizeAspect"
#define kCAGravityResizeAspectFill @"resizeAspectFill"
#define kCAFilterLinear @"linear"
#define kCAFilterNearest @"nearest"
#define kCAFilterTrilinear @"trilinear"
@protocol CALayerDelegate @end @protocol CAAnimationDelegate @end
@interface CAMediaTimingFunction:NSObject{@public float c[4];} +(instancetype)functionWithName:(NSString*)n;+(instancetype)functionWithControlPoints:(float)a :(float)b :(float)c :(float)d;@end
@interface CAAnimation:NSObject{@public double born;void(^over)(BOOL);} +(instancetype)animation;@property CFTimeInterval beginTime,duration,timeOffset;@property float repeatCount,speed;@property BOOL autoreverses,removedOnCompletion;@property(copy) NSString *fillMode;@property(strong) CAMediaTimingFunction *timingFunction;@property(strong) id delegate;@end
@interface CAPropertyAnimation:CAAnimation +(instancetype)animationWithKeyPath:(NSString*)k;@property(copy) NSString *keyPath;@property BOOL additive;@end
@interface CABasicAnimation:CAPropertyAnimation @property(strong) id fromValue,toValue,byValue;@end
@interface CAKeyframeAnimation:CAPropertyAnimation @property(copy) NSArray *values,*keyTimes,*timingFunctions;@property CGPathRef path;@property(copy) NSString *calculationMode;@end
@interface CATransition:CAAnimation @property(copy) NSString *type,*subtype;@end
@interface CAAnimationGroup:CAAnimation @property(copy) NSArray *animations;@end
@interface CATransaction:NSObject +(void)begin;+(void)commit;+(void)flush;+(void)setDisableActions:(BOOL)b;+(BOOL)disableActions;+(void)setAnimationDuration:(CFTimeInterval)d;+(void)setAnimationTimingFunction:(CAMediaTimingFunction*)f;+(void)setCompletionBlock:(void(^)(void))b;@end
@interface CALayer:NSObject
+(instancetype)layer;
@property CGRect bounds,frame;@property CGPoint position,anchorPoint;@property CGFloat zPosition;@property CATransform3D transform;@property float opacity,shadowOpacity;@property BOOL hidden,masksToBounds,opaque,geometryFlipped,doubleSided,allowsEdgeAntialiasing,needsDisplayOnBoundsChange,allowsGroupOpacity,drawsAsynchronously;
@property(getter=isHidden,readonly) BOOL hiddenNow;
@property CGColorRef backgroundColor,borderColor,shadowColor;@property CGFloat cornerRadius,borderWidth,shadowRadius,contentsScale;@property CGSize shadowOffset;@property CGPathRef shadowPath;
@property(strong) id contents,compositingFilter;@property(copy) NSString *contentsGravity,*magnificationFilter,*minificationFilter,*name;@property CGRect contentsRect;@property(strong) CALayer *mask;
@property float speed;@property CFTimeInterval timeOffset,beginTime;-(void)renderInContext:(CGContextRef)c;@property(weak) id delegate;@property(readonly,weak) CALayer *superlayer;@property(copy) NSArray<CALayer*> *sublayers;@property(copy) NSDictionary *actions;
-(void)addSublayer:(CALayer*)l;-(void)insertSublayer:(CALayer*)l atIndex:(unsigned)i;-(void)insertSublayer:(CALayer*)l below:(CALayer*)o;-(void)insertSublayer:(CALayer*)l above:(CALayer*)o;-(void)removeFromSuperlayer;
-(void)addAnimation:(CAAnimation*)a forKey:(NSString*)k;-(void)removeAnimationForKey:(NSString*)k;-(void)removeAllAnimations;-(CAAnimation*)animationForKey:(NSString*)k;-(NSArray*)animationKeys;
-(CFTimeInterval)convertTime:(CFTimeInterval)t fromLayer:(CALayer*)l;-(CFTimeInterval)convertTime:(CFTimeInterval)t toLayer:(CALayer*)l;-(CGPoint)convertPoint:(CGPoint)p fromLayer:(CALayer*)l;-(instancetype)presentationLayer;-(void)setNeedsDisplay;-(void)setNeedsLayout;-(void)displayIfNeeded;-(void)display;-(void)layoutIfNeeded;-(void)setAffineTransform:(CGAffineTransform)m;-(CGAffineTransform)affineTransform;
@end
@interface CAGradientLayer:CALayer @property(copy) NSArray *colors;@property(copy) NSArray *locations;@property CGPoint startPoint,endPoint;@property(copy) NSString *type;@end
@interface CATextLayer:CALayer @end @interface CAShapeLayer:CALayer @property CGPathRef path;@property CGColorRef fillColor,strokeColor;@property CGFloat lineWidth,strokeEnd;@property(copy) NSArray *lineDashPattern;@end
@protocol CAMetalDrawable<MTLDrawable> @property(readonly) id<MTLTexture> texture;@property(readonly) CALayer *layer;@end
@interface CAMetalLayer:CALayer @property(strong) id<MTLDevice> device;@property MTLPixelFormat pixelFormat;@property CGSize drawableSize;@property BOOL framebufferOnly,presentsWithTransaction,displaySyncEnabled,allowsNextDrawableTimeout,wantsExtendedDynamicRangeContent;@property NSUInteger maximumDrawableCount;@property CGColorSpaceRef colorspace;-(id<CAMetalDrawable>)nextDrawable;@end
typedef struct{float minimum,maximum,preferred;}CAFrameRateRange;static inline CAFrameRateRange CAFrameRateRangeMake(float a,float b,float c){CAFrameRateRange r={a,b,c};return r;}
@class NSRunLoop;
@interface CAMetalDisplayLinkUpdate:NSObject @property(readonly) id<CAMetalDrawable> drawable;@property(readonly) CFTimeInterval targetTimestamp,targetPresentationTimestamp;@end
@class CAMetalDisplayLink;
@protocol CAMetalDisplayLinkDelegate<NSObject> -(void)metalDisplayLink:(CAMetalDisplayLink*)l needsUpdate:(CAMetalDisplayLinkUpdate*)u;@end
@interface CAMetalDisplayLink:NSObject -(instancetype)initWithMetalLayer:(CAMetalLayer*)l;@property(weak) id delegate;@property CAFrameRateRange preferredFrameRateRange;@property float preferredFrameLatency;@property BOOL paused;-(void)addToRunLoop:(NSRunLoop*)r forMode:(NSString*)m;-(void)removeFromRunLoop:(NSRunLoop*)r forMode:(NSString*)m;-(void)invalidate;@end
@interface CADisplayLink:NSObject +(instancetype)displayLinkWithTarget:(id)t selector:(SEL)s;@property(readonly) CFTimeInterval timestamp,targetTimestamp,duration;@property CAFrameRateRange preferredFrameRateRange;@property BOOL paused;-(void)addToRunLoop:(NSRunLoop*)r forMode:(NSString*)m;-(void)invalidate;@end
// ---------- 颜色、屏幕、事件 ----------
@interface NSColor:NSObject +(NSColor*)colorWithSRGBRed:(CGFloat)r green:(CGFloat)g blue:(CGFloat)b alpha:(CGFloat)a;+(NSColor*)colorWithWhite:(CGFloat)w alpha:(CGFloat)a;@property(class,readonly) NSColor *blackColor,*whiteColor,*clearColor;-(NSColor*)colorWithAlphaComponent:(CGFloat)a;@property(readonly) CGColorRef CGColor;@property(readonly) CGFloat redComponent,greenComponent,blueComponent,alphaComponent;@end
@interface NSScreen:NSObject @property(class,readonly) NSScreen *mainScreen;@property(class,readonly) NSArray<NSScreen*> *screens;@property(readonly) CGFloat backingScaleFactor;@property(readonly) NSInteger maximumFramesPerSecond;@property(readonly) CGRect frame,visibleFrame;@property(readonly) NSEdgeInsets safeAreaInsets;@end
#if !TARGET_OS_IPHONE||defined(KIT_SELF)      // 手机上 main/app/view.h 自己有一套同名的
typedef NS_ENUM(NSUInteger,NSEventType){NSEventTypeLeftMouseDown=1,NSEventTypeLeftMouseUp,NSEventTypeRightMouseDown,NSEventTypeRightMouseUp,NSEventTypeMouseMoved,NSEventTypeLeftMouseDragged,NSEventTypeRightMouseDragged,NSEventTypeKeyDown=10,NSEventTypeKeyUp,NSEventTypeFlagsChanged,NSEventTypeScrollWheel=22};
typedef NS_OPTIONS(NSUInteger,NSEventModifierFlags){NSEventModifierFlagCapsLock=1<<16,NSEventModifierFlagShift=1<<17,NSEventModifierFlagControl=1<<18,NSEventModifierFlagOption=1<<19,NSEventModifierFlagCommand=1<<20};
typedef NS_ENUM(NSUInteger,NSEventPhase){NSEventPhaseNone=0,NSEventPhaseBegan=1,NSEventPhaseStationary=2,NSEventPhaseChanged=4,NSEventPhaseEnded=8,NSEventPhaseCancelled=16,NSEventPhaseMayBegin=32};
typedef NSUInteger NSEventMask;enum{NSEventMaskLeftMouseDown=1<<1,NSEventMaskLeftMouseUp=1<<2,NSEventMaskRightMouseDown=1<<3,NSEventMaskRightMouseUp=1<<4,NSEventMaskLeftMouseDragged=1<<6,NSEventMaskKeyDown=1<<10,NSEventMaskScrollWheel=1<<22,NSEventMaskAny=~0ull};
@interface NSEvent:NSObject @property NSEventType type;@property NSPoint locationInWindow;@property unsigned short keyCode;@property(copy) NSString *characters,*charactersIgnoringModifiers;@property NSEventModifierFlags modifierFlags;@property(getter=isARepeat) BOOL ARepeat;@property NSEventPhase phase,momentumPhase;@property CGFloat scrollingDeltaX,scrollingDeltaY,deltaY,magnification;@property BOOL hasPreciseScrollingDeltas;@property NSInteger clickCount,windowNumber,buttonNumber;@property NSTimeInterval timestamp;@property float pressure;@property(weak) NSWindow *window;
+(NSEvent*)keyEventWithType:(NSEventType)t location:(NSPoint)p modifierFlags:(NSEventModifierFlags)m timestamp:(NSTimeInterval)s windowNumber:(NSInteger)n context:(id)c characters:(NSString*)a charactersIgnoringModifiers:(NSString*)b isARepeat:(BOOL)r keyCode:(unsigned short)k;
+(NSEvent*)mouseEventWithType:(NSEventType)t location:(NSPoint)p modifierFlags:(NSEventModifierFlags)m timestamp:(NSTimeInterval)s windowNumber:(NSInteger)n context:(id)c eventNumber:(NSInteger)e clickCount:(NSInteger)k pressure:(float)f;
+(NSEvent*)eventWithCGEvent:(void*)e;+(id)addLocalMonitorForEventsMatchingMask:(NSEventMask)m handler:(NSEvent*(^)(NSEvent*))b;@property(class,readonly) NSEventModifierFlags modifierFlags;@property(class,readonly) NSPoint mouseLocation;@end
#endif
typedef struct KitWheel *CGEventRef;enum{kCGScrollEventUnitPixel=0};
#ifdef __cplusplus
extern "C"
#endif
CGEventRef CGEventCreateScrollWheelEvent(void *s,int unit,int n,int d,...);
@interface NSCursor:NSObject @property(class,readonly) NSCursor *arrowCursor,*pointingHandCursor,*openHandCursor,*closedHandCursor,*crosshairCursor,*IBeamCursor,*resizeUpDownCursor,*resizeLeftRightCursor;-(void)set;+(void)setHiddenUntilMouseMoves:(BOOL)b;+(void)hide;+(void)unhide;@end
// ---------- 视图、窗口 ----------
@interface NSResponder:NSObject @property(weak) NSResponder *nextResponder;-(BOOL)acceptsFirstResponder;-(BOOL)becomeFirstResponder;-(BOOL)resignFirstResponder;-(void)keyDown:(NSEvent*)e;-(void)keyUp:(NSEvent*)e;-(void)flagsChanged:(NSEvent*)e;-(void)mouseDown:(NSEvent*)e;-(void)mouseUp:(NSEvent*)e;-(void)mouseDragged:(NSEvent*)e;-(void)mouseMoved:(NSEvent*)e;-(void)rightMouseDown:(NSEvent*)e;-(void)rightMouseUp:(NSEvent*)e;-(void)scrollWheel:(NSEvent*)e;-(void)magnifyWithEvent:(NSEvent*)e;-(void)pressureChangeWithEvent:(NSEvent*)e;-(void)cancelOperation:(id)s;-(void)selectAll:(id)s;-(void)insertNewline:(id)s;-(void)insertTab:(id)s;-(void)insertBacktab:(id)s;@end
typedef NSUInteger NSAutoresizingMaskOptions;enum{NSViewWidthSizable=2,NSViewHeightSizable=16};typedef NSInteger NSWindowOrderingMode;enum{NSWindowAbove=1,NSWindowBelow=-1};
@interface NSView:NSResponder
-(instancetype)initWithFrame:(NSRect)r;@property NSRect frame,bounds;@property(readonly,weak) NSView *superview;@property(readonly) NSArray<NSView*> *subviews;@property(readonly,weak) NSWindow *window;@property(strong) CALayer *layer;@property BOOL wantsLayer,needsDisplay,needsLayout,postsFrameChangedNotifications,translatesAutoresizingMaskIntoConstraints;@property(getter=isHidden) BOOL hidden;@property CGFloat alphaValue;@property NSAutoresizingMaskOptions autoresizingMask;@property(readonly) NSEdgeInsets safeAreaInsets;@property(readonly) BOOL inLiveResize,wantsUpdateLayer,isFlipped,isHiddenOrHasHiddenAncestor;@property(readonly) NSArray *trackingAreas;@property(copy) NSString *identifier,*toolTip;
-(void)addSubview:(NSView*)v;-(void)addSubview:(NSView*)v positioned:(NSWindowOrderingMode)m relativeTo:(NSView*)o;-(void)removeFromSuperview;-(void)setFrameSize:(NSSize)z;-(void)setFrameOrigin:(NSPoint)p;-(CALayer*)makeBackingLayer;-(void)updateLayer;-(void)drawRect:(NSRect)r;-(void)displayIfNeeded;-(void)display;-(void)layout;-(void)layoutSubtreeIfNeeded;-(void)viewDidMoveToWindow;-(void)viewWillMoveToWindow:(NSWindow*)w;-(void)viewDidMoveToSuperview;-(void)viewDidChangeBackingProperties;-(void)viewDidHide;-(void)viewDidUnhide;-(void)viewDidEndLiveResize;-(void)viewWillStartLiveResize;-(NSView*)hitTest:(NSPoint)p;-(NSPoint)convertPoint:(NSPoint)p fromView:(NSView*)v;-(NSPoint)convertPoint:(NSPoint)p toView:(NSView*)v;-(NSRect)convertRect:(NSRect)r toView:(NSView*)v;-(NSRect)convertRect:(NSRect)r fromView:(NSView*)v;-(void)updateTrackingAreas;-(void)addTrackingArea:(NSTrackingArea*)a;-(void)removeTrackingArea:(NSTrackingArea*)a;-(instancetype)animator;-(BOOL)isDescendantOf:(NSView*)v;-(BOOL)acceptsFirstMouse:(NSEvent*)e;-(BOOL)mouseDownCanMoveWindow;-(void)resetCursorRects;-(void)addCursorRect:(NSRect)r cursor:(NSCursor*)c;-(CADisplayLink*)displayLinkWithTarget:(id)t selector:(SEL)s;-(NSView*)viewWithTag:(NSInteger)t;
@end
enum{NSTrackingMouseEnteredAndExited=1,NSTrackingMouseMoved=2,NSTrackingActiveInKeyWindow=32,NSTrackingActiveAlways=128,NSTrackingInVisibleRect=512};
@interface NSTrackingArea:NSObject -(instancetype)initWithRect:(NSRect)r options:(NSUInteger)o owner:(id)w userInfo:(NSDictionary*)u;@property(readonly,weak) id owner;@end
@protocol NSWindowDelegate<NSObject> @end
typedef NSUInteger NSWindowStyleMask;
enum{NSWindowStyleMaskTitled=1,NSWindowStyleMaskClosable=2,NSWindowStyleMaskMiniaturizable=4,NSWindowStyleMaskResizable=8,NSWindowStyleMaskNonactivatingPanel=128,NSWindowStyleMaskBorderless=0};enum{NSBackingStoreBuffered=2};enum{NSWindowAnimationBehaviorNone=2};enum{NSFloatingWindowLevel=3,NSNormalWindowLevel=0};typedef NSUInteger NSWindowCollectionBehavior;enum{NSWindowCollectionBehaviorFullScreenPrimary=1<<7,NSWindowCollectionBehaviorCanJoinAllSpaces=1,NSWindowCollectionBehaviorFullScreenAuxiliary=1<<8};
#if !TARGET_OS_IPHONE||defined(KIT_SELF)      // 同上
enum{NSWindowStyleMaskFullScreen=1<<14,NSWindowOcclusionStateVisible=2};
#endif
@interface NSWindow:NSResponder -(instancetype)initWithContentRect:(NSRect)r styleMask:(NSWindowStyleMask)m backing:(NSUInteger)b defer:(BOOL)d;
@property(copy) NSString *title,*subtitle;@property(strong) NSView *contentView;@property(weak) id delegate;@property NSWindowStyleMask styleMask;@property NSSize contentMinSize,contentAspectRatio,minSize;@property NSInteger level,animationBehavior;@property BOOL releasedWhenClosed,hidesOnDeactivate,ignoresMouseEvents,acceptsMouseMovedEvents,titlebarAppearsTransparent,movableByWindowBackground;@property CGFloat alphaValue;@property NSWindowCollectionBehavior collectionBehavior;@property(strong) NSColor *backgroundColor;@property(readonly) CGFloat backingScaleFactor;@property(readonly) NSUInteger occlusionState;@property(readonly) NSInteger windowNumber;@property(readonly) NSScreen *screen;@property(readonly) NSResponder *firstResponder;@property(readonly,getter=isKeyWindow) BOOL keyWindow;@property(readonly,getter=isVisible) BOOL visible;@property(readonly) NSRect frame;
-(BOOL)makeFirstResponder:(NSResponder*)r;-(void)makeKeyAndOrderFront:(id)s;-(void)orderFrontRegardless;-(void)orderFront:(id)s;-(void)orderOut:(id)s;-(void)center;-(void)setFrameTopLeftPoint:(NSPoint)p;-(void)setContentSize:(NSSize)z;-(BOOL)setFrameAutosaveName:(NSString*)n;-(void)toggleFullScreen:(id)s;-(void)displayIfNeeded;-(void)close;-(void)miniaturize:(id)s;-(void)deminiaturize:(id)s;-(void)sendEvent:(NSEvent*)e;-(NSRect)convertRectToScreen:(NSRect)r;-(void)setFrame:(NSRect)r display:(BOOL)d;-(void)makeKeyWindow;-(void*)kitHandle;
@end
@interface NSPanel:NSWindow @property BOOL becomesKeyOnlyIfNeeded;@end
@interface NSAnimationContext:NSObject @property NSTimeInterval duration;@property BOOL allowsImplicitAnimation;@property(strong) CAMediaTimingFunction *timingFunction;@property(class,readonly) NSAnimationContext *currentContext;+(void)runAnimationGroup:(void(^)(NSAnimationContext*))b completionHandler:(void(^)(void))c;+(void)beginGrouping;+(void)endGrouping;@end
@interface MTKView:NSView -(instancetype)initWithFrame:(CGRect)r device:(id<MTLDevice>)d;@property(weak) id delegate;@property(strong) id<MTLDevice> device;@property(readonly) id<CAMetalDrawable> currentDrawable;@property(readonly) MTLRenderPassDescriptor *currentRenderPassDescriptor;@property MTLPixelFormat colorPixelFormat,depthStencilPixelFormat;@property MTLClearColor clearColor;@property NSUInteger sampleCount;@property NSInteger preferredFramesPerSecond;@property BOOL paused,enableSetNeedsDisplay,framebufferOnly,autoResizeDrawable;@property CGSize drawableSize;-(void)draw;@end
@protocol MTKViewDelegate<NSObject> -(void)mtkView:(MTKView*)v drawableSizeWillChange:(CGSize)z;-(void)drawInMTKView:(MTKView*)v;@end
// ---------- 菜单：Windows 上不摆，记着就行 ----------
typedef NSInteger NSControlStateValue;enum{NSControlStateValueOff=0,NSControlStateValueOn=1};
@interface NSMenuItem:NSObject -(instancetype)initWithTitle:(NSString*)t action:(SEL)a keyEquivalent:(NSString*)k;+(instancetype)separatorItem;@property(copy) NSString *title,*keyEquivalent;@property SEL action;@property(weak) id target;@property(strong) NSMenu *submenu;@property NSControlStateValue state;@property NSInteger tag;@property(getter=isEnabled) BOOL enabled;@property BOOL hidden;@property NSUInteger keyEquivalentModifierMask;@property(strong) id representedObject;@end
@interface NSMenu:NSObject -(instancetype)initWithTitle:(NSString*)t;@property(copy) NSString *title;@property(readonly) NSArray<NSMenuItem*> *itemArray;@property BOOL autoenablesItems;-(NSMenuItem*)addItemWithTitle:(NSString*)t action:(SEL)a keyEquivalent:(NSString*)k;-(void)addItem:(NSMenuItem*)i;-(NSMenuItem*)itemWithTag:(NSInteger)t;-(void)removeAllItems;@end
// ---------- 应用 ----------
typedef NSInteger NSApplicationActivationPolicy;enum{NSApplicationActivationPolicyRegular=0,NSApplicationActivationPolicyAccessory=1};
@protocol NSApplicationDelegate<NSObject> @end
@interface NSApplication:NSResponder @property(class,readonly) NSApplication *sharedApplication;@property(weak) id delegate;@property(strong) NSMenu *mainMenu;@property(readonly,getter=isActive) BOOL active;@property(readonly) NSWindow *keyWindow,*mainWindow;@property(readonly) NSArray<NSWindow*> *windows;@property(readonly) NSEvent *currentEvent;-(BOOL)setActivationPolicy:(NSApplicationActivationPolicy)p;-(void)finishLaunching;-(void)run;-(void)terminate:(id)s;-(void)activateIgnoringOtherApps:(BOOL)b;-(void)deactivate;-(void)sendEvent:(NSEvent*)e;-(void)postEvent:(NSEvent*)e atStart:(BOOL)b;-(void)stop:(id)s;@end
extern NSApplication *NSApp;
#define NSApplicationWillTerminateNotification @"NSApplicationWillTerminate"
#define NSApplicationDidBecomeActiveNotification @"NSApplicationDidBecomeActive"
#define NSApplicationDidResignActiveNotification @"NSApplicationDidResignActive"
#define NSWindowDidResignKeyNotification @"NSWindowDidResignKey"
#define NSWindowDidBecomeKeyNotification @"NSWindowDidBecomeKey"
#define NSWindowDidChangeOcclusionStateNotification @"NSWindowDidChangeOcclusionState"
#define NSWindowWillCloseNotification @"NSWindowWillClose"
#define NSWindowDidResizeNotification @"NSWindowDidResize"
#define NSViewFrameDidChangeNotification @"NSViewFrameDidChange"
@interface NSWorkspace:NSObject @property(class,readonly) NSWorkspace *sharedWorkspace;-(BOOL)openURL:(NSURL*)u;@end
enum{NSHapticFeedbackPatternGeneric=0,NSHapticFeedbackPatternAlignment,NSHapticFeedbackPatternLevelChange,NSHapticFeedbackPerformanceTimeDefault=0,NSHapticFeedbackPerformanceTimeNow};
@interface NSHapticFeedbackManager:NSObject +(id)defaultPerformer;-(void)performFeedbackPattern:(NSInteger)p performanceTime:(NSUInteger)t;@end
// ---------- 输入框：起名用，见 ui/logbook/pen.m ----------
typedef NSInteger NSTextAlignment;enum{NSTextAlignmentLeft=0,NSTextAlignmentRight=1,NSTextAlignmentCenter=2};enum{NSFocusRingTypeNone=1};
@interface NSFont:NSObject @end
@interface NSTextInputContext:NSObject -(void)discardMarkedText;@end
@interface NSTextFieldCell:NSObject @property BOOL scrollable,wraps;@end
@class NSTextField;
@interface NSTextView:NSResponder{@public __weak NSTextField *box;NSRange pick;NSString *mark;} @property NSRange selectedRange;@property(readonly) NSRange markedRange;@property(readonly) BOOL hasMarkedText;@property(strong) NSColor *insertionPointColor;@property(copy) NSDictionary *markedTextAttributes;@property(readonly) NSTextInputContext *inputContext;@property(copy) NSString *string;-(void)insertText:(id)s replacementRange:(NSRange)r;-(void)unmarkText;@end
@interface NSControl:NSView @end
@interface NSTextField:NSControl +(instancetype)textFieldWithString:(NSString*)s;@property(copy) NSString *stringValue;@property(strong) id font;@property(strong) NSColor *textColor;@property NSTextAlignment alignment;@property BOOL bordered,bezeled,drawsBackground,usesSingleLineMode;@property NSInteger focusRingType;@property(weak) id delegate;@property(readonly) NSTextFieldCell *cell;@property(readonly) NSTextView *currentEditor;@property(copy) NSAttributedString *placeholderAttributedString;@property(readonly) CGFloat firstBaselineOffsetFromTop;@property(readonly) NSSize intrinsicContentSize;@end
@protocol NSTextFieldDelegate<NSObject> @end
#endif
