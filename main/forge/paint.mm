#include "paint.h"
#include <CoreText/CoreText.h>
#include <Foundation/Foundation.h>
#include <cstring>
#include <cmath>
NSString *shell_path(NSString *asset);                    // main 目录，见 sea.h
namespace forge {
static void tone(CGContextRef c,uint32_t k){CGContextSetRGBFillColor(c,(k>>16&255)/255.,(k>>8&255)/255.,(k&255)/255.,1);CGContextSetRGBStrokeColor(c,(k>>16&255)/255.,(k>>8&255)/255.,(k&255)/255.,1);}
static void trace(CGContextRef c,const char *d){double v[6];char now='M';CGPoint at{};while(*d){while(*d==' ')d++;if(!*d)break;if(strchr("MLHVCZ",*d))now=*d++;if(now=='Z'){CGContextClosePath(c);continue;}const int n=now=='C'?6:now=='H'||now=='V'?1:2;for(int i=0;i<n;i++){char *e;v[i]=strtod(d,&e);if(e==d)return;d=e;}
  if(now=='M')CGContextMoveToPoint(c,v[0],v[1]),at={v[0],v[1]},now='L';else if(now=='L')CGContextAddLineToPoint(c,v[0],v[1]),at={v[0],v[1]};else if(now=='H')CGContextAddLineToPoint(c,at.x=v[0],at.y);else if(now=='V')CGContextAddLineToPoint(c,at.x,at.y=v[0]);else CGContextAddCurveToPoint(c,v[0],v[1],v[2],v[3],v[4],v[5]),at={v[4],v[5]};}}
void sketch(CGContextRef c,const char *d){trace(c,d);}
void drawStamp(CGContextRef c,const char *w,CGRect r,uint32_t ink){
  int k=0;while(k<STAMP&&strcmp(STAMPS[k],w))k++;if(k==STAMP)return;CGContextSaveGState(c);CGContextTranslateCTM(c,r.origin.x,r.origin.y);CGContextScaleCTM(c,r.size.width/100,r.size.height/100);tone(c,ink);CGContextSetLineCap(c,kCGLineCapRound);CGContextSetLineJoin(c,kCGLineJoinRound);
  auto fill=[&](const char *d,bool odd=false){trace(c,d);odd?CGContextEOFillPath(c):CGContextFillPath(c);};auto line=[&](const char *d,double t){CGContextSetLineWidth(c,t);trace(c,d);CGContextStrokePath(c);};
  if(k==0){line("M14 72 L86 96 M86 72 L14 96",7);for(auto [x,y]:{std::pair{11,68},{8,75},{89,68},{92,75},{11,99},{8,92},{89,99},{92,92}})CGContextFillEllipseInRect(c,CGRectMake(x-5.5,y-5.5,11,11));
    CGContextSaveGState(c);CGContextSetBlendMode(c,kCGBlendModeClear);line("M50 6 C24 6 14 22 15 40 C15 52 21 57 29 61 L31 76 H69 L71 61 C79 57 85 52 85 40 C86 22 76 6 50 6 Z",7);CGContextRestoreGState(c);
    fill("M50 4 C24 4 13 21 14 39 C14 51 21 57 29 61 L31 76 H69 L71 61 C79 57 86 51 86 39 C87 21 76 4 50 4 Z M34 33 C25 33 21 41 24 48 C28 55 43 54 45 47 C46 39 42 33 34 33 Z M66 33 C58 33 54 39 55 47 C57 54 72 55 76 48 C79 41 75 33 66 33 Z M50 51 L43 62 H57 Z M39 66 H41.5 V76 H39 Z M48.7 66 H51.3 V76 H48.7 Z M58.5 66 H61 V76 H58.5 Z",true);}
  if(k==1||k==6){const int n=k==1?5:12;const double R=48,q=k==1?.40:.66;for(int i=0;i<2*n;i++){const double a=M_PI*i/n-M_PI/2,l=i&1?R*q:R;const CGPoint p={50+l*cos(a),50+l*sin(a)};i?CGContextAddLineToPoint(c,p.x,p.y):CGContextMoveToPoint(c,p.x,p.y);}CGContextClosePath(c);CGContextFillPath(c);if(k==6){CGContextSaveGState(c);CGContextSetBlendMode(c,kCGBlendModeClear);CGContextSetLineWidth(c,3.4);CGContextStrokeEllipseInRect(c,CGRectMake(24,24,52,52));CGContextRestoreGState(c);}}
  if(k==2)fill("M62 6 C34 8 14 28 14 51 C14 76 35 95 60 95 C71 95 80 91 87 85 C62 86 42 70 42 47 C42 29 50 14 62 6 Z");
  if(k==3){line("M50 26 V88 M32 36 H68",8);line("M14 58 C16 80 32 90 50 92 C68 90 84 80 86 58",8);CGContextSetLineWidth(c,7);CGContextStrokeEllipseInRect(c,CGRectMake(41,6,18,18));fill("M4 66 L13 46 L27 62 Z M96 66 L87 46 L73 62 Z");}
  if(k==4)fill("M50 93 C18 66 6 48 6 31 C6 14 18 7 29 7 C40 7 47 14 50 23 C53 14 60 7 71 7 C82 7 94 14 94 31 C94 48 82 66 50 93 Z");
  if(k==5){fill("M9 30 L30 54 L50 14 L70 54 L91 30 L83 74 H17 Z M17 80 H83 V90 H17 Z");for(auto [x,y]:{std::pair{9,26},{50,10},{91,26}})CGContextFillEllipseInRect(c,CGRectMake(x-6,y-6,12,12));}
  if(k==7)fill("M50 50 L32 5 L50 14 L68 5 Z M50 50 L95 32 L86 50 L95 68 Z M50 50 L68 95 L50 86 L32 95 Z M50 50 L5 68 L14 50 L5 32 Z");
  CGContextRestoreGState(c);}
static CTFontRef brush(CGFloat z){                        // 游戏里是界面那份马善政，小船厂 app 自己带一份，两份一样。都没有就不写，别拿系统的字顶：五个平台要一个样
  static CTFontDescriptorRef d;if(!d)for(NSString *f in @[@"towns/navigation/fonts/MaShanZheng-Regular.ttf",@"forge/art/brush.ttf"]){NSArray *a=CFBridgingRelease(CTFontManagerCreateFontDescriptorsFromURL((__bridge CFURLRef)[NSURL fileURLWithPath:shell_path(f)]));if(a.count){d=(CTFontDescriptorRef)CFBridgingRetain(a[0]);break;}}
  return d?CTFontCreateWithFontDescriptor(d,z,nullptr):nullptr;}
void draw(CGContextRef c,const Art &a,float z){
  CGContextSaveGState(c);CGContextSetLineCap(c,kCGLineCapRound);CGContextSetLineJoin(c,kCGLineJoinRound);
  for(auto &m:a.marks){if(m.at.empty())continue;tone(c,m.ink);const auto P=[&](size_t i){return CGPointMake(m.at[i].first*z,m.at[i].second*z);};
    if(m.kind<2){CGContextSetBlendMode(c,m.kind?kCGBlendModeClear:kCGBlendModeNormal);CGContextSetLineWidth(c,m.wide*z);CGContextMoveToPoint(c,P(0).x,P(0).y);if(m.at.size()==1)CGContextAddLineToPoint(c,P(0).x+.01,P(0).y);for(size_t i=1;i<m.at.size();i++){const CGPoint p=P(i-1),q=P(i);if(i+1<m.at.size())CGContextAddQuadCurveToPoint(c,i==1?p.x:p.x,p.y,(p.x+q.x)/2,(p.y+q.y)/2);else CGContextAddQuadCurveToPoint(c,p.x,p.y,q.x,q.y);}CGContextStrokePath(c);CGContextSetBlendMode(c,kCGBlendModeNormal);}
    else if(m.kind==2){CGContextBeginTransparencyLayer(c,nullptr);drawStamp(c,m.word.c_str(),CGRectMake(P(0).x-m.wide*z/2,P(0).y-m.wide*z/2,m.wide*z,m.wide*z),m.ink);CGContextEndTransparencyLayer(c);}
    else @autoreleasepool{NSString *s=[NSString stringWithUTF8String:m.word.c_str()];if(!s.length)continue;CTFontRef f=brush(m.wide*z);if(!f)continue;CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);const CGFloat v[]={(m.ink>>16&255)/255.,(m.ink>>8&255)/255.,(m.ink&255)/255.,1};CGColorRef k=CGColorCreate(cs,v);NSAttributedString *t=[[NSAttributedString alloc]initWithString:s attributes:@{(id)kCTFontAttributeName:(__bridge id)f,(id)kCTForegroundColorAttributeName:(__bridge id)k}];CTLineRef l=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)t);
      CGFloat up,down,lead;const double w=CTLineGetTypographicBounds(l,&up,&down,&lead);CGContextSaveGState(c);CGContextTranslateCTM(c,P(0).x-w/2,P(0).y+(up-down)/2);CGContextScaleCTM(c,1,-1);CGContextSetTextMatrix(c,CGAffineTransformIdentity);CGContextSetTextPosition(c,0,0);CTLineDraw(l,c);CGContextRestoreGState(c);CFRelease(l);CFRelease(f);CGColorRelease(k);CGColorSpaceRelease(cs);}}
  CGContextRestoreGState(c);}
id<MTLTexture> picture(id<MTLDevice> d,id<MTLCommandQueue> queue,const Art &a){
  if(a.marks.empty())return nil;const int Z=1024;NSMutableData *px=[NSMutableData dataWithLength:Z*Z*4];CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef c=CGBitmapContextCreate(px.mutableBytes,Z,Z,8,Z*4,cs,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGContextTranslateCTM(c,0,Z);CGContextScaleCTM(c,1,-1);draw(c,a,Z);CGContextRelease(c);CGColorSpaceRelease(cs);
  auto *td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:Z height:Z mipmapped:YES];td.usage=MTLTextureUsageShaderRead;td.storageMode=MTLStorageModeShared;id<MTLTexture> t=[d newTextureWithDescriptor:td];[t replaceRegion:MTLRegionMake2D(0,0,Z,Z) mipmapLevel:0 withBytes:px.bytes bytesPerRow:Z*4];auto b=[queue commandBuffer];auto e=[b blitCommandEncoder];[e generateMipmapsForTexture:t];[e endEncoding];[b commit];return t;}
}
