// 画布：按 1920×1080 设计，原点在中间那块的左上角。全部界面共用这一套字号、颜色和控件；屏幕不是 16:9 时怎么摆见 layout.h。
#import <objc/runtime.h>
#include "../../app/link.h"
#include <os/lock.h>
#pragma once
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>
#import <ImageIO/ImageIO.h>
#include "../../app/keycap.h"
typedef struct{CGFloat r,g,b,a;}Ink;
#include <mach-o/dyld.h>
static CGContextRef cx;
static NSString *near(NSString *rel){                     // 素材从 main/towns 算起。不管哪个程序、在哪一层，从程序所在的目录往上找到 main 为止，与运行目录无关
    static NSString *base;if(!base){
#if TARGET_OS_IPHONE
        NSString *at=NSFileManager.defaultManager.currentDirectoryPath;      // 手机上程序和素材不在一处，入口（app/ios/main.mm）已经把运行目录定在素材里
#else
        char b[2048];uint32_t n=sizeof b;_NSGetExecutablePath(b,&n);const char *tree=getenv("HAILU_TREE");NSString *at=tree?@(tree):[[@(b) stringByResolvingSymlinksInPath] stringByDeletingLastPathComponent];      // HAILU_TREE：能单独拿走的 Mac 版，素材树在别处，开机时定下（app/mac/start.inc）
#endif
        while(at.length>1&&![NSFileManager.defaultManager fileExistsAtPath:[at stringByAppendingPathComponent:@"towns/navigation/fonts"]])at=at.stringByDeletingLastPathComponent;base=[at stringByAppendingPathComponent:@"towns"];}
    return [[base stringByAppendingPathComponent:rel] stringByStandardizingPath];
}
#include "../../app/date.h"
#define HEX(h,a) ((Ink){((h)>>16&255)/255.,((h)>>8&255)/255.,((h)&255)/255.,(a)})
#define CREAM HEX(0xf3e4c3,1)
#define MUTED HEX(0xbfa379,1)
#define BRASS HEX(0xc89b56,1)
#define GILT HEX(0xf0d29a,1)
#define INK HEX(0x2e1c10,1)
#define SEPIA HEX(0x7a5937,1)
#define HULL HEX(0x3f2415,1)
#define TEAL HEX(0x1f5a57,1)
#define WINE HEX(0x8d2420,1)
#define LEAF HEX(0x3d6d35,1)
// 谁家的：我方一律靛青，跟我交战的朱红，别家用本来的墨色、土黄；和舰队的色块（TIE_INK）、海战的旗号同一个颜色。红框、红字只管“选中”
enum{T_NONE,T_OURS,T_FOE,T_LIT};      // 前三样是 LBTown.tone；T_LIT 势力图上点亮的别家地盘
#define OURS HEX(TIE_INK[1],1)
#define FOES HEX(TIE_INK[0],1)
#define OCHRE HEX(0x9b6d2c,1)
static Ink whose(int own,Ink none){return own==T_OURS?OURS:own==T_FOE?FOES:none;}
enum{KAI,BRUSH,NUM};                                      // 正文楷体、标题行书、数字
enum{L_,C_,R_};
static CGFloat tightK=1,tightY,leastText;                  // 行距收紧（或在高屏上拉开）到几成、从哪一行算起；字最小多大（画布单位）。平时不动
#define SNUG MIN(1,tightK)                                 // 行距收紧时图跟着缩，拉开时不放大
static CGFloat YY(CGFloat y){return tightY+(y-tightY)*tightK;}
static CGRect YR(CGRect r){r.size.height*=tightK;r.origin.y=YY(r.origin.y);return r;}                                       // 行、格、线：跟着行距收
static CGRect YS(CGRect r){if(tightK==1)return r;CGFloat w=r.size.width*SNUG,h=r.size.height*SNUG;return CGRectMake(CGRectGetMidX(r)-w/2,YY(CGRectGetMidY(r))-h/2,w,h);}   // 图：等比缩，不压扁
#define HEADROOM 16                                        // 行距收紧的纸，上头多留这么一条，标题才不贴边
#define RIGID(...) {CGFloat was_=tightK;tightK=1;__VA_ARGS__;tightK=was_;}   // 里面的坐标已经收过了，不再收一次
static CGFloat dens=1;                                     // 一个画布单位画几个像素：平时 1；电脑上选了 4K 那一档，整页按窗口的真实像素画，最多 2（layout.h 的 measure）
static CGAffineTransform unitOf(void){return CGAffineTransformConcat(CGContextGetCTM(cx),CGAffineTransformMakeScale(1/dens,1/dens));}      // 此刻的坐标 → 画布单位，y 朝上。要像素的才直接问 CGContextGetCTM
static CGFloat zoomOf(void){CGAffineTransform t=CGContextGetCTM(cx);return hypot(t.a,t.b);}
static CGFloat legible(CGFloat z){return leastText?MAX(z,leastText/zoomOf()):z;}
static void fill(Ink c){CGContextSetRGBFillColor(cx,c.r,c.g,c.b,c.a);}
static void ink(Ink c,CGFloat w){CGContextSetRGBStrokeColor(cx,c.r,c.g,c.b,c.a);CGContextSetLineWidth(cx,w);}
static Ink fade(Ink c,CGFloat a){c.a*=a;return c;}
static CTFontRef face(int which,CGFloat size){
    static NSMutableDictionary *all;static CGFontRef cg[2];
    if(!all){
        all=[NSMutableDictionary new];NSString *f[2]={@"navigation/fonts/LXGWWenKaiScreen.ttf",@"navigation/fonts/MaShanZheng-Regular.ttf"};
        for(int i=0;i<2;i++){CGDataProviderRef p=CGDataProviderCreateWithFilename(near(f[i]).fileSystemRepresentation);cg[i]=p?CGFontCreateWithDataProvider(p):NULL;if(p)CGDataProviderRelease(p);if(!cg[i])NSLog(@"[日志] 缺字体 %@",f[i]);}
    }
    NSNumber *k=@(which*10000+size*10);id v=all[k];
    if(!v){v=which==NUM?CFBridgingRelease(CTFontCreateWithName(CFSTR("Baskerville-SemiBold"),size,NULL))
        :cg[which]?CFBridgingRelease(CTFontCreateWithGraphicsFont(cg[which],size,NULL,NULL)):CFBridgingRelease(CTFontCreateWithName(CFSTR("STKaiti"),size,NULL));all[k]=v;}
    return (__bridge CTFontRef)v;
}
static NSString *zh(const char *s){                       // 原程序文字是 GBK
    if(!s||!*s)return @"";
    static NSStringEncoding e;if(!e)e=CFStringConvertEncodingToNSStringEncoding(kCFStringEncodingGB_18030_2000);
    for(size_t n=strlen(s),k=0;k<2&&n>k;k++){NSString *t=[[NSString alloc]initWithBytes:s length:n-k encoding:e];if(t)return t;}
    return @"？";
}
static CGFloat widthOf(NSString *s,int f,CGFloat size);
static void cap(NSString *k,CGFloat x,CGFloat y,CGFloat z,CGFloat h);      // kit.h。句子里的键名写在 ⟦ ⟧ 里，见 app/keycap.h
static CGFloat capWide(NSString *k,CGFloat z,CGFloat h){return MAX(h,widthOf(k,KAI,z)+h*.6);}
static CGFloat capHigh(int f,CGFloat size){return size*(f==BRUSH?1.2:1.35);}
static CGFloat capSize(NSString *k,CGFloat h){return h*(k.length>2?.43:k.length>1?.5:.6);}
static CTLineRef line(NSString *s,int f,CGFloat size,Ink c){
    size=legible(size);
    CGFloat v[4]={c.r,c.g,c.b,c.a};static CGColorSpaceRef rgb;if(!rgb)rgb=CGColorSpaceCreateDeviceRGB();
    CGColorRef col=CGColorCreate(rgb,v);
    NSDictionary *how=@{(id)kCTFontAttributeName:(__bridge id)face(f,size),(id)kCTForegroundColorAttributeName:(__bridge id)col};
    NSAttributedString *a=key_in(s)?key_line(s,how,^CGFloat(NSString *k){const CGFloat h=capHigh(f,size);return capWide(k,capSize(k,h),h)+h*.16;}):[[NSAttributedString alloc]initWithString:s?:@"" attributes:how];
    CGColorRelease(col);return CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)a);
}
// 天黑了，画完以后整张盖一层暗的（instruments.m 的 paint）。字不许跟着暗：下笔时先往回提，盖上正好是原来的颜色；太亮、提不上去的（深底上的浅字）记下来，盖完再照原色描一遍
static const Ink NIGHT={.29,.165,.063,1};static CGFloat nightWash;      // 盖的那层什么颜色、多浓，0 是没盖
static struct{CTLineRef l;CGAffineTransform at;CGPoint p;}nightInk[80];static int nNight;
static void (*rowWord)(NSString*,CGRect,CGFloat,Ink),(*rowGroove)(CGRect),(*rowClear)(void);      // 走查用，平时是空的，见 rows.h
static CGFloat text(NSString *s,CGFloat x,CGFloat y,int f,CGFloat size,Ink c,int al){   // y 为基线，返回宽度
    const Ink was=c;int bright=0;if(nightWash>0){CGFloat *v[3]={&c.r,&c.g,&c.b};const CGFloat w[3]={NIGHT.r,NIGHT.g,NIGHT.b};for(int k=0;k<3;k++){const CGFloat q=(*v[k]-w[k]*nightWash)/(1-nightWash);bright|=q>1;*v[k]=MIN(1,MAX(0,q));}}
    CTLineRef l=line(s,f,size,c);CGFloat w=CTLineGetTypographicBounds(l,NULL,NULL,NULL);
    CGContextSetTextMatrix(cx,CGAffineTransformMakeScale(1,-1));x=al==C_?x-w/2:al==R_?x-w:x;CGContextSetTextPosition(cx,x,YY(y));CTLineDraw(l,cx);if(rowWord)rowWord(s,CGRectMake(x,y-size*.8,w,size),size,was);
    if(bright&&nNight<80)nightInk[nNight++]=(__typeof__(*nightInk)){line(s,f,size,was),CGContextGetCTM(cx),CGPointMake(x,YY(y))};
    if(key_in(s)){const CGFloat z=legible(size),h=capHigh(f,z),at=YY(y)-z*.34;key_each(l,^(NSString *k,CGFloat o){RIGID(cap(k,x+o,at,capSize(k,h),h);)});}
    CFRelease(l);return w;
}
static CGFloat widthOf(NSString *s,int f,CGFloat size){CTLineRef l=line(s,f,size,INK);CGFloat w=CTLineGetTypographicBounds(l,NULL,NULL,NULL);CFRelease(l);return w;}
static CGFloat fit(NSString *s,CGFloat x,CGFloat y,int f,CGFloat size,Ink c,int al,CGFloat max){   // 放不下就缩字号，不截字
    CGFloat w=widthOf(s,f,size),keep=leastText;if(w>max){size=floor(legible(size)*max/w*2)/2;leastText=0;}w=text(s,x,y,f,size,c,al);leastText=keep;return w;
}
static CGFloat para(NSString *s,CGFloat x,CGFloat y,CGFloat w,CGFloat h,CGFloat size,CGFloat lead,Ink c){
    size=legible(size);CGFloat at=y+size;lead=MAX(lead,size*1.22/tightK);
    for(NSString *p in [s componentsSeparatedByString:@"\n"]){
        CTLineRef probe=line(p,KAI,size,c);CFRelease(probe);NSUInteger i=0;
        do{
            NSAttributedString *a=[[NSAttributedString alloc]initWithString:p attributes:@{(id)kCTFontAttributeName:(__bridge id)face(KAI,size)}];
            CTTypesetterRef t=CTTypesetterCreateWithAttributedString((__bridge CFAttributedStringRef)a);
            CFIndex n=p.length?CTTypesetterSuggestLineBreak(t,i,w):0;CFRelease(t);if(at>y+h)return at;
            text([p substringWithRange:NSMakeRange(i,n)],x,at,KAI,size,c,L_);at+=lead;i+=n;if(!n)break;
        }while(i<p.length);
    }
    return at;
}
static NSString *num(long long v){static NSNumberFormatter *f;if(!f){f=[NSNumberFormatter new];f.numberStyle=NSNumberFormatterDecimalStyle;f.locale=[NSLocale localeWithLocaleIdentifier:@"en_US"];}return [f stringFromNumber:@(v)];}
static NSString *F(NSString *f,...){va_list a;va_start(a,f);NSString *s=[[NSString alloc]initWithFormat:f arguments:a];va_end(a);return s;}

static NSMutableArray<NSCache*> *larders;static os_unfair_lock larderLock=OS_UNFAIR_LOCK_INIT;
static NSCache *larder(void){NSCache *c=[NSCache new];os_unfair_lock_lock(&larderLock);if(!larders)larders=[NSMutableArray new];[larders addObject:c];os_unfair_lock_unlock(&larderLock);return c;}   // 存解开的图都从这里领，出海时 lb_tidy 一起清
void lb_tidy(void){os_unfair_lock_lock(&larderLock);NSArray *all=[larders copy];os_unfair_lock_unlock(&larderLock);for(NSCache *c in all)[c removeAllObjects];}
// 要一张画布都从这里要。iPhone 上地址会用完，要不到就先把缓存的图都放掉再要一回；还是没有才回空
static CGContextRef freshPad(size_t w,size_t h){for(int k=0;;k++){CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(NULL,w,h,8,w*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGColorSpaceRelease(s);if(c||k)return c;NSLog(@"[日志] 要不到 %zu×%zu 的画布，先把缓存放掉",w,h);lb_tidy();}}
// 缓存里的图随时会被清：lb_tidy、别的线程往里添新的、手机内存告急或退到后台时系统自己清。借出去的先占住，到这一屏画完（自动释放池收的时候）才放
static CGImageRef lent(id v){return v?(CGImageRef)CFAutorelease(CFBridgingRetain(v)):NULL;}
static int warming;                                        // 后台先备着：头一回就留下
static int rough,moving,bakeOnce;                          // 每帧都在动的大图用快的缩放；这一帧还在滑；正在画的底图随后会存成像素，原图用完就放，别再进 art 的柜子
static char artTag;                                        // art 给的图上记着自己的名字，裁出来的一块记着名字加哪一块
// PAGE_LOG=1：走查用，每画一页、每解一张图、每存一块各报几毫秒
static int pageLog(void){static int on=-1;if(on<0)on=getenv("PAGE_LOG")!=NULL;return on;}
static void pageSaid(const char *what,NSString *name,uint64_t t){if(pageLog())fprintf(stderr,"[页账] %s %s %.1f 毫秒\n",what,name.UTF8String,(clock_gettime_nsec_np(CLOCK_UPTIME_RAW)-t)/1e6);}
static id opened(NSString *name){const uint64_t t0=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);CGImageSourceRef s=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:near([@"../ui/logbook/art/" stringByAppendingString:name])],NULL);id v=nil;
    if(s){v=CFBridgingRelease(CGImageSourceCreateImageAtIndex(s,0,(__bridge CFDictionaryRef)@{(id)kCGImageSourceShouldCacheImmediately:@YES}));CFRelease(s);}if(!v)NSLog(@"[日志] 缺图 %@",name);else objc_setAssociatedObject(v,&artTag,name,OBJC_ASSOCIATION_RETAIN);pageSaid("解图",name,t0);return v;}
static CGImageRef art(NSString *name){                    // 用到才解码，最多留 90 张
    static NSCache *c;static dispatch_once_t o;dispatch_once(&o,^{c=larder();c.countLimit=90;});      // 后台也来预备图
    id v=[c objectForKey:name];if(!v&&(v=opened(name)))[c setObject:v forKey:name];return lent(v);
}
// 羊皮纸到处要用，一直留着同一张。系统会把缩好的那条按图记着，最多记 32 条：每趟放掉重解，它就当新图又记一条，白占一百来兆
static CGImageRef paper(void){static CGImageRef m;if(!m)m=CGImageRetain(art(@"paper.jpg"));return m;}
static void imageRaw(CGImageRef m,CGRect r){CGContextSaveGState(cx);CGContextTranslateCTM(cx,r.origin.x,r.origin.y+r.size.height);CGContextScaleCTM(cx,1,-1);CGContextSetInterpolationQuality(cx,rough?kCGInterpolationLow:kCGInterpolationHigh);CGContextDrawImage(cx,CGRectMake(0,0,r.size.width,r.size.height),m);CGContextRestoreGState(cx);}
// 整页重画时总是同样的图、同样大小、同样位置。从大图缩、铺渐变最费时，画好的留着，下回原样贴上去，一个像素对一个像素。太大的、还在动的、一次性的不留
static void kept(NSString *tag,CGRect r,void (^draw)(void)){
    const CGAffineTransform t=CGContextGetCTM(cx);const CGRect d=CGRectApplyAffineTransform(r,t),box=CGRectIntegral(d);const double area=box.size.width*box.size.height;
    if(!tag||rough||moving||bakeOnce||t.b||t.c||area<1024||area>CGBitmapContextGetWidth(cx)*CGBitmapContextGetHeight(cx)/2){draw();return;}
    static NSCache *c;if(!c){c=larder();c.totalCostLimit=64<<20;}NSString *k=[NSString stringWithFormat:@"%@ %.3f %.3f %.3f %.3f",tag,d.origin.x-box.origin.x,d.origin.y-box.origin.y,d.size.width,d.size.height];id v=[c objectForKey:k];
    if(!v){static NSMutableSet *once;if(!once)once=[NSMutableSet new];if(!warming&&![once containsObject:k]){if(once.count>600)[once removeAllObjects];[once addObject:k];const uint64_t t1=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);draw();pageSaid("头一回",tag,t1);return;}      // 头一回照常画，再见到同样的才留：颜色、位置正在变的不白占地方
        CGContextRef keep=cx;const size_t w=box.size.width,h=box.size.height;cx=freshPad(w,h);if(!cx){cx=keep;draw();return;}CGContextTranslateCTM(cx,-box.origin.x,-box.origin.y);CGContextConcatCTM(cx,t);const uint64_t t1=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);bakeOnce=1;draw();bakeOnce=0;pageSaid("存一块",tag,t1);v=CFBridgingRelease(CGBitmapContextCreateImage(cx));CGContextRelease(cx);cx=keep;if(!v){draw();return;}[c setObject:v forKey:k cost:w*h*4];}
    CGContextSaveGState(cx);CGContextConcatCTM(cx,CGAffineTransformInvert(t));CGContextSetInterpolationQuality(cx,kCGInterpolationNone);CGContextDrawImage(cx,box,(__bridge CGImageRef)v);CGContextRestoreGState(cx);
}
static void image(CGImageRef m,CGRect r){if(!m)return;r=YS(r);kept(objc_getAssociatedObject((__bridge id)m,&artTag),r,^{imageRaw(m,r);});}
static void part(CGImageRef m,CGRect from,CGRect r){if(!m)return;CGImageRef p=CGImageCreateWithImageInRect(m,from);if(!p)return;NSString *tag=objc_getAssociatedObject((__bridge id)m,&artTag);if(tag)objc_setAssociatedObject((__bridge id)p,&artTag,[tag stringByAppendingFormat:@"[%.1f %.1f %.1f %.1f]",from.origin.x,from.origin.y,from.size.width,from.size.height],OBJC_ASSOCIATION_RETAIN);image(p,r);CGImageRelease(p);}
static void inside(CGImageRef m,CGRect r){if(!m)return;CGFloat w=CGImageGetWidth(m),h=CGImageGetHeight(m),k=MIN(r.size.width/w,r.size.height/h);image(m,CGRectMake(CGRectGetMidX(r)-w*k/2,CGRectGetMidY(r)-h*k/2,w*k,h*k));}
static void path(CGRect r,CGFloat q){r=YR(r);q=MIN(q,MIN(r.size.width,r.size.height)/2);CGPathRef p=CGPathCreateWithRoundedRect(r,q,q,NULL);CGContextBeginPath(cx);CGContextAddPath(cx,p);CGPathRelease(p);}
static void box(CGRect r,CGFloat q,Ink c){path(r,q);fill(c);CGContextFillPath(cx);}
static void rim(CGRect r,CGFloat q,Ink c,CGFloat w){path(CGRectInset(r,w/2,w/2),q);ink(c,w);CGContextStrokePath(cx);}
static void rule(CGFloat x,CGFloat y,CGFloat x2,CGFloat y2,Ink c,CGFloat w){ink(c,w);CGContextMoveToPoint(cx,x,YY(y));CGContextAddLineToPoint(cx,x2,YY(y2));CGContextStrokePath(cx);}
static void rampRaw(CGRect r,Ink a,Ink b,int across){
    CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGFloat v[8]={a.r,a.g,a.b,a.a,b.r,b.g,b.b,b.a};CGGradientRef g=CGGradientCreateWithColorComponents(s,v,NULL,2);
    CGContextSaveGState(cx);CGContextClipToRect(cx,r);CGContextDrawLinearGradient(cx,g,r.origin,across?CGPointMake(CGRectGetMaxX(r),r.origin.y):CGPointMake(r.origin.x,CGRectGetMaxY(r)),0);CGContextRestoreGState(cx);CGGradientRelease(g);CGColorSpaceRelease(s);
}
static void ramp(CGRect r,Ink a,Ink b,int across){r=YR(r);kept([NSString stringWithFormat:@"渐 %d %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f",across,a.r,a.g,a.b,a.a,b.r,b.g,b.b,b.a],r,^{rampRaw(r,a,b,across);});}
static void chevron(CGRect r,Ink c){                        // 返回的那个尖：城里、海上每一页都是它
    const CGFloat x=CGRectGetMidX(r),y=YY(CGRectGetMidY(r));CGContextSaveGState(cx);CGContextBeginPath(cx);CGContextMoveToPoint(cx,x+7,y-17);CGContextAddLineToPoint(cx,x-9,y);CGContextAddLineToPoint(cx,x+7,y+17);
    CGContextSetLineCap(cx,kCGLineCapRound);CGContextSetLineJoin(cx,kCGLineJoinRound);ink(c,5);CGContextStrokePath(cx);CGContextRestoreGState(cx);
}
static void lift(CGFloat y,CGFloat blur,CGFloat a){CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGFloat v[4]={.05,.02,.0,a};CGColorRef c=CGColorCreate(s,v);CGContextSetShadowWithColor(cx,CGSizeMake(0,-y*dens),blur*dens,c);CGColorRelease(c);CGColorSpaceRelease(s);}
static void meter(CGFloat x,CGFloat y,CGFloat w,CGFloat h,CGFloat v,CGFloat plus,Ink a,Ink track){  // 细条：本身 + 装备加成
    y=YY(y+h/2)-h/2;CGFloat was=tightK;tightK=1;v=MAX(0,MIN(1,v));plus=MAX(0,MIN(1-v,plus));box(CGRectMake(x,y,w,h),h/2,track);
    if(v+plus>0){if(plus>0)box(CGRectMake(x,y,MAX(h,w*(v+plus)),h),h/2,HEX(0x5f9550,1));if(v>0)box(CGRectMake(x,y,MAX(h,w*v),h),h/2,a);}
    tightK=was;
}
#include "kit.h"
// 海图（界面/海图/制图.py）：1920×1080 的设计画面，左右各多画 400、上下各多画 240，长屏、方屏露出来的都是真的海和陆地。没有别的东西垫边
static const CGRect CHART={{-400,-240},{2720,1560}};
static CGImageRef innerChart(NSString *name){                  // 多画过一圈的底图，只要正中那 1920×1080：从里头裁一条石岸、一截柜台来用的，照原来的位置裁
    static NSCache *c;if(!c){c=larder();c.countLimit=3;}id v=[c objectForKey:name];if(!v){CGImageRef m=art(name);if(!m)return NULL;v=CFBridgingRelease(CGImageCreateWithImageInRect(m,CGRectMake(-CHART.origin.x,-CHART.origin.y,1920,1080)));if(!v)return NULL;[c setObject:v forKey:name];}return lent(v);
}
static CGAffineTransform chartOn(CGFloat w,CGFloat h,CGFloat free){   // 画布宽高；free：左边让给海图多宽。港口都落在左边 1378 宽的一块里，右边是说明纸。还回海图 → 画布，保证盖满
    const CGFloat s=MAX(MIN(h/1080,free/1378),MAX(w/CHART.size.width,h/CHART.size.height)),x=MAX(w-CGRectGetMaxX(CHART)*s,MIN(free-1378*s,-CHART.origin.x*s));return CGAffineTransformMake(s,0,0,s,x,(h-1080*s)/2);
}
// 推拉：way 海图 → 画布，w、h 画布多大。放大后的一点＝原来的点×zoom＋(tx,ty)，都是海图上的单位。图要盖满屏幕，不许拖出边
static void chartHold(CGAffineTransform way,CGFloat w,CGFloat h,float *zoom,float *tx,float *ty){
    const CGFloat z=*zoom=MAX(1,MIN(CHART_ZOOM,*zoom)),x0=-way.tx/way.a,y0=-way.ty/way.a,x1=x0+w/way.a,y1=y0+h/way.a;if(z==1){*tx=*ty=0;return;}
    *tx=MIN(x0-CHART.origin.x*z,MAX(x1-CGRectGetMaxX(CHART)*z,*tx));*ty=MIN(y0-CHART.origin.y*z,MAX(y1-CGRectGetMaxY(CHART)*z,*ty));
}
// 画布上 (x,y) 底下那一处不动，放大 by 倍
static void chartGrow(CGAffineTransform way,CGFloat w,CGFloat h,double x,double y,double by,float *zoom,float *tx,float *ty){
    const CGFloat was=*zoom,z=MAX(1,MIN(CHART_ZOOM,was*by)),sx=(x-way.tx)/way.a,sy=(y-way.ty)/way.a;*tx=sx-(sx-*tx)*z/was;*ty=sy-(sy-*ty)*z/was;*zoom=z;chartHold(way,w,h,zoom,tx,ty);
}
static void chartDrag(CGAffineTransform way,CGFloat w,CGFloat h,double dx,double dy,float *zoom,float *tx,float *ty){*tx+=dx/way.a;*ty+=dy/way.a;chartHold(way,w,h,zoom,tx,ty);}
static void chartCorners(void){                            // 四角压暗
    const CGRect r=CGContextGetClipBoundingBox(cx);
    static CGGradientRef g;if(!g){CGFloat c[4*9],at[9];for(int i=0;i<9;i++){const CGFloat t=i/8.;at[i]=(.40+.36*t)/.76;c[i*4]=c[i*4+1]=c[i*4+2]=0;c[i*4+3]=.30*t*t*(3-2*t);}at[8]=1;CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();g=CGGradientCreateWithColorComponents(s,c,at,9);CGColorSpaceRelease(s);}
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,CGRectGetMidX(r),CGRectGetMidY(r));CGContextScaleCTM(cx,r.size.width/1.02,r.size.height/1.08);CGContextDrawRadialGradient(cx,g,CGPointZero,0,CGPointZero,.76,kCGGradientDrawsAfterEndLocation);CGContextRestoreGState(cx);
}
// 世界图左右是接着的：绕一圈 40000（原版世界坐标），合图上 WORLD_SPAN；不转的时候正中是 WORLD_X。底图画了一圈多，只用山脉、林地都齐的左边那一圈，一份份接下去，接缝处叠 96 宽
#define WORLD_X 21400.
#define WORLD_U (30400/1320.)
#define WORLD_SPAN (40000/WORLD_U)
// 海图落点的算式只有这一处：海上的航线图（instruments.m）、到岸那张（play/cheat/arrive.h）、城里翻海图的几页（chart.h、records.h、treasure.h）都走它。坐标是原版的世界坐标，一圈 40000
// 世界是圆的：同一处在图上隔一圈就有一份，取离眼前正中 mid 最近的那份。r：这张图画的是哪一块；turn：世界图往东转了多少，别的图传 0
static const double WHOLE[4]={6200,2000,36600,15000};
static double mapUnit(const double *r){return MAX((r[2]-r[0])/1320,(r[3]-r[1])/860);}      // 图上一点是多少世界坐标
static CGPoint mapPoint(const double *r,double turn,double mid,double x,double y){const double u=mapUnit(r);return CGPointMake(mid+remainder((x-(r[0]+r[2])/2-turn)/u-(mid-700),40000/u),(y-(r[1]+r[3])/2)/u+548);}
static double mapStep(double from,double to){return remainder(to-from,40000);}      // 从 from 到 to 抄近的那边要往东走多少
static void mapJoin(CGPoint *q,int n,int hold,double k,double (^x)(int)){      // 一条线一点挨一点地接，过日期变更线也不断：第 hold 点不动，往两头接。k：一个世界坐标在图上多长，x：第几点的世界坐标
    for(int i=hold-1;i>=0;i--)q[i].x=q[i+1].x+mapStep(x(i+1),x(i))*k;for(int i=hold+1;i<n;i++)q[i].x=q[i-1].x+mapStep(x(i-1),x(i))*k;
}
static double worldTurn(double now,double at,double lo,double hi){      // at+lo 到 at+hi 这一段要摆进世界图：眼下就看得见的不动；欧洲在当中摆得下的摆回去；都不行（横跨太平洋）就把它摆在当中；长得一圈都摆不下的照老样子，线从另一头接着画
    const double mid=remainder(at+(lo+hi)/2-WORLD_X,40000),half=(hi-lo)/2;return half>14400?0:fabs(remainder(mid-now,40000))+half<=14400?now:fabs(mid)+half<=14400?0:mid;
}
static const CGRect ROUND={{-1270,-240},{4460,1560}};      // 世界图的底图照欧洲在当中铺，两边各多半圈：往哪边转、转多少，都在这一张上挪，拖的时候不用重铺。城里、海上同一张
static void worldSheet(CGFloat shift){                      // shift：整张往右挪多少，最多半圈。每份右头多铺 2，让下一份压住：正好接上的话，那一列两边各盖半个像素，会露一道细缝
    CGImageRef m=art(@"chart/7.jpg");for(int k=-2;k<3;k++){const CGFloat o=shift+k*WORLD_SPAN,l=CHART.origin.x+o;if(l>CGRectGetMaxX(ROUND)||l+WORLD_SPAN+96<ROUND.origin.x)continue;
        for(int i=0;i<25;i++){const CGRect r=i<24?CGRectMake(l+i*4,-240,4,1560):CGRectMake(l+96,-240,WORLD_SPAN+2,1560);if(!CGRectIntersectsRect(r,ROUND))continue;CGContextSaveGState(cx);CGContextClipToRect(cx,r);if(i<24)CGContextSetAlpha(cx,(i+1)/25.);imageRaw(m,CGRectOffset(CHART,o,0));CGContextRestoreGState(cx);}}
}
static void chartSheet(int a){                             // 0–6 七片海，7 全世界。四角压暗随屏幕走，不随图走
    image(art([NSString stringWithFormat:@"chart/%d.jpg",a]),CHART);chartCorners();
}
