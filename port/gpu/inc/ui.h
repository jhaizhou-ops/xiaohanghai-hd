// 窗口、动画、声音那几类：海面出帧用不到，只留个名字让声明编得过。真要开窗口时在这里接
#pragma once
#include "mtl.h"
#ifdef PORT_GAME
#include "../kit.h"
#else
#ifdef __OBJC__
typedef struct CGImage *CGImageRef;typedef struct CGColorSpace *CGColorSpaceRef;typedef struct CGColor *CGColorRef;typedef struct CGContext *CGContextRef;typedef struct CGImageDestination *CGImageDestinationRef;typedef uint32_t CGBitmapInfo;
enum{kCGImageAlphaPremultipliedFirst=2,kCGImageAlphaNoneSkipFirst=6,kCGBitmapByteOrder32Little=2<<12};
// 存图片、画圆点：自检和拍片用的，这里一律“没有”
#define kCGColorSpaceSRGB CFSTR("srgb")
#define kCGImageDestinationLossyCompressionQuality @"quality"
static inline CGColorSpaceRef CGColorSpaceCreateWithName(CFStringRef n){return 0;}static inline CGColorSpaceRef CGColorSpaceCreateDeviceRGB(void){return 0;}static inline void CGColorSpaceRelease(CGColorSpaceRef s){}static inline CGColorRef CGColorCreate(CGColorSpaceRef s,const CGFloat *c){return 0;}static inline void CGColorRelease(CGColorRef c){}
static inline CGContextRef CGBitmapContextCreate(void *p,size_t w,size_t h,size_t b,size_t r,CGColorSpaceRef s,uint32_t i){return 0;}static inline CGImageRef CGBitmapContextCreateImage(CGContextRef c){return 0;}static inline void CGContextRelease(CGContextRef c){}static inline void CGImageRelease(CGImageRef m){}
static inline CGImageDestinationRef CGImageDestinationCreateWithURL(CFURLRef u,CFStringRef t,size_t n,CFDictionaryRef o){return 0;}static inline void CGImageDestinationAddImage(CGImageDestinationRef d,CGImageRef m,CFDictionaryRef o){}static inline bool CGImageDestinationFinalize(CGImageDestinationRef d){return false;}
@class NSWindow,NSScreen,NSColor,NSFont,CAMetalDisplayLink,AVAudioEngine;@protocol CAMetalDrawable<MTLDrawable> @property(readonly) id<MTLTexture> texture;@end
@interface CALayer:NSObject +(instancetype)layer;@property CGRect bounds;@property CGFloat cornerRadius,borderWidth;@property CGColorRef backgroundColor,borderColor;@property CGPoint position;@property float opacity;@property(readonly) CALayer *superlayer;-(void)addSublayer:(CALayer*)l;@end
@interface CATransaction:NSObject +(void)begin;+(void)commit;+(void)setDisableActions:(BOOL)b;@end
static id const NSApp=nil;
@interface NSView:NSObject @property(readonly) NSWindow *window;@property(readonly) CGRect bounds;@end
@interface NSWindow:NSObject @property(readonly) CGFloat backingScaleFactor;@property(readonly) NSUInteger occlusionState;@end
@interface NSScreen:NSObject @property(class,readonly) NSScreen *mainScreen;@property(readonly) CGFloat backingScaleFactor;@end
@interface NSEvent:NSObject +(instancetype)eventWithCGEvent:(void*)e;@end
@interface NSBitmapImageRep:NSObject -(instancetype)initWithCGImage:(CGImageRef)m;-(NSData*)representationUsingType:(int)t properties:(NSDictionary*)p;@end
@interface NSWorkspace:NSObject @property(class,readonly) NSWorkspace *sharedWorkspace;-(BOOL)openURL:(NSURL*)u;@end
typedef void *CGEventRef;enum{kCGScrollEventUnitPixel=0,NSBitmapImageFileTypePNG=4};static inline CGEventRef CGEventCreateScrollWheelEvent(void *s,int u,int n,int d){return 0;}
@protocol NSWindowDelegate @end
#endif
#endif
