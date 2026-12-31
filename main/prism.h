// 敌方旗舰头上那枚红棱锥（作者 2026-12-27）：倒着的四棱锥，尖朝下指着她。开战时在后台按屏上的真大小算好转四分之一圈的样子，横着拼成一条，
// 画面上只挪这一条，所以不吃海面那边的显卡，也不被烟、雾、帆和画面缩放动到
#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include <simd/simd.h>
namespace prism{
constexpr int Turn=40;                                        // 四分之一圈几张：四面一样，转过去就接上
constexpr double Wide=1.5,Tall=1.62;                          // 一张多宽多高，按棱锥的高算；四边留给晕
constexpr double Tip=(.34+.966)/Tall;                         // 尖在一张里多高的地方，从上往下
enum{Plain,Gilt,Lit=2};
struct Move{bool on=false,out=false;double t=0,x=0,y=0,a=0,dx=0,dy=0,da=0,thin=0,tx=0,ty=0;};      // 画面上在哪儿、转了多少；d 是还没滑完的那一截                                       // 素朱漆；棱上描金、面上浅浮雕；Lit：炮口正对着她，亮一档
using V=simd_float3;
inline float edge(float a,float b,float x){x=std::clamp((x-a)/(b-a),0.f,1.f);return x*x*(3-2*x);}
// 面上的浮雕：一顶三尖冠。x 往右、y 往下，都按面的高算；里头是负的
inline float crown(float x,float y){
    x=fabsf(x);const float band=std::max(fabsf(y-.40f)-.028f,x-.135f),body=std::max(std::max(y-.355f,x-.135f-.12f*(.355f-y)),std::min(std::max(.20f-y+1.9f*x,x-.075f),std::max(.225f-y+1.9f*fabsf(x-.135f),.055f-x)));
    const float ball=std::min(hypotf(x,y-.185f),hypotf(x-.155f,y-.215f))-.023f;return std::min(std::min(band,body),ball);
}
inline simd_float4 look(float x,float y,float turn,int how){   // x 往右、y 往上，棱锥的高是 1，原点在底面正中
    constexpr float half=.42f,pitch=.26f;const bool gilt=how&Gilt,lit=how&Lit;
    const V d={0,-sinf(pitch),-cosf(pitch)},up={0,cosf(pitch),-sinf(pitch)},o=V{x,0,0}+up*y-d*4;
    V n[5];float w[5];const float slope=1/sqrtf(1+half*half);for(int i=0;i<4;i++){const float a=turn+i*float(M_PI_2);n[i]={cosf(a)*slope,-half*slope,sinf(a)*slope};w[i]=half*slope;}n[4]={0,1,0};w[4]=0;
    float in=-1e9,out=1e9;int hit=-1;for(int i=0;i<5;i++){const float v=simd_dot(n[i],d),s=w[i]-simd_dot(n[i],o);if(v<0){if(s/v>in)in=s/v,hit=i;}else out=std::min(out,s/v);}
    if(hit<0||in>=out)return 0;
    const V p=o+d*in;V N=n[hit];float rim=9;int next=0;for(int i=0;i<5;i++)if(i!=hit){const float s=w[i]-simd_dot(n[i],p);if(s<rim)rim=s,next=i;}
    const V side=hit<4?simd_normalize(simd_cross(V{0,1,0},n[hit])):V{1,0,0};
    if(hit<4)N=simd_normalize(N+side*(simd_dot(p,side)*.95f)-V{0,1,0}*((p.y+.42f)*-.42f));else N=simd_normalize(N+V{p.x,0,p.z}*.35f);      // 面微微鼓着，漆光才会在上头游走，不是一块平的色
    float gold=0;
    if(gilt){                                                 // 棱上一道细金，磨圆了的；侧面当中一顶冠，浅浅凸起
        gold=1-edge(.026f,.034f,rim);const float bend=1-edge(0,.034f,rim);N=simd_normalize(N+n[next]*bend*.9f);
        if(hit<4&&gold<.5f){const float u=simd_dot(p,side),v=-p.y,e=.008f,c=crown(u,v);
            if(c<.03f){const float gx=(crown(u+e,v)-crown(u-e,v))/(2*e),gy=(crown(u,v+e)-crown(u,v-e))/(2*e),lift=edge(.022f,-.004f,c)*edge(-.03f,-.012f,c);N=simd_normalize(N+(side*gx-V{0,1,0}*gy)*lift*.85f);gold=std::max(gold,1-edge(-.004f,.006f,c));}}
    }else{const float bend=1-edge(0,.03f,rim);N=simd_normalize(N+n[next]*bend*.8f);}
    const V key=simd_normalize(V{-.55f,.34f,.76f}),fill=simd_normalize(V{.80f,-.25f,.55f});const V R=d-2*simd_dot(d,N)*N;
    const float day=std::max(0.f,simd_dot(N,key)),back=std::max(0.f,simd_dot(N,fill)),graze=powf(1-std::clamp(-simd_dot(N,d),0.f,1.f),4.f),spark=powf(std::max(0.f,simd_dot(R,key)),46.f);
    const float pane=edge(.30f,.44f,simd_dot(R,simd_normalize(V{-.62f,-.12f,.77f})))*edge(.93f,.80f,simd_dot(R,simd_normalize(V{-.62f,-.12f,.77f})));      // 漆面上映着的一片天
    const V deep={.36f,.012f,.014f},bright={.90f,.105f,.058f};const float lay=edge(.02f,1.02f,.16f+.80f*day+.10f*back);
    V c=deep+(bright-deep)*lay+V{1,.70f,.56f}*(.50f*spark+.13f*pane+.26f*graze);
    const V metal={1.f,.70f,.27f};const V m=metal*(.40f+.66f*day+.20f*back+.30f*pane)+V{1,.93f,.72f}*(.9f*spark+.35f*graze);c+=(m-c)*gold;
    if(hit==4)c*=.86f;if(lit)c=c*1.22f+V{.10f,.05f,.02f};
    return simd_make_float4(simd_clamp(c,0.f,1.f),1);
}
// high：棱锥在屏上高几个真像素。返回 Turn 张横拼
inline CGImageRef strip(double high,int how){
    const int w=int(ceil(high*Wide)),h=int(ceil(high*Tall));std::vector<uint8_t> raw(size_t(w)*h*Turn*4);uint8_t *const to=raw.data();const float px=1/float(high);constexpr int S=4;
    dispatch_apply(Turn,DISPATCH_APPLY_AUTO,^(size_t f){for(int y=0;y<h;y++)for(int x=0;x<w;x++){simd_float4 s=0;
        for(int j=0;j<S;j++)for(int i=0;i<S;i++)s+=look((x+(i+.5f)/S-w*.5f)*px,.34f-(y+(j+.5f)/S)*px,float(f)*float(M_PI_2)/Turn,how);
        s/=S*S;uint8_t *q=to+(size_t(y)*w*Turn+f*w+x)*4;for(int k=0;k<4;k++)q[k]=uint8_t(lround(std::clamp(s[k],0.f,1.f)*255));}});
    CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);const CGBitmapInfo as=CGBitmapInfo(kCGImageAlphaPremultipliedLast)|CGBitmapInfo(kCGBitmapByteOrder32Big);
    CGContextRef a=CGBitmapContextCreate(raw.data(),w*Turn,h,8,size_t(w)*Turn*4,space,as);CGImageRef bare=CGBitmapContextCreateImage(a);CGContextRelease(a);
    CGContextRef b=CGBitmapContextCreate(NULL,w*Turn,h,8,0,space,as);const CGRect all=CGRectMake(0,0,w*Turn,h);
    auto glow=[&](double r,double g,double bl,double al,double blur){const CGFloat c[]={r,g,bl,al};CGColorRef k=CGColorCreate(space,c);CGContextSetShadowWithColor(b,CGSizeZero,blur,k);CGContextDrawImage(b,all,bare);CGColorRelease(k);};
    glow(1,.16,.06,how&Lit?.75:.45,high*.20);glow(.12,.01,0,.85,high*.055);      // 一圈淡红的光，再压一道深色的边：白帆、亮天、黑夜里都跳得出来
    CGImageRef m=CGBitmapContextCreateImage(b);CGContextRelease(b);CGImageRelease(bare);CGColorSpaceRelease(space);return m;
}
// 瞄着她的时候套在尖上的一圈细金边：斜看过去的圆，前头亮、后头暗。high 同上，宽 1.30、高 .52
inline CGImageRef hoop(double high){
    const int w=int(ceil(high*1.30)),h=int(ceil(high*.52));CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef c=CGBitmapContextCreate(NULL,w,h,8,0,space,CGBitmapInfo(kCGImageAlphaPremultipliedLast)|CGBitmapInfo(kCGBitmapByteOrder32Big));
    const CGRect r=CGRectInset(CGRectMake(0,0,w,h),high*.09,high*.09);auto ring=[&](double line,double cr,double cg,double cb,double ca){CGContextSetRGBStrokeColor(c,cr,cg,cb,ca);CGContextSetLineWidth(c,high*line);CGContextStrokeEllipseInRect(c,r);};
    const CGFloat dark[]={.10,.02,0,.8};CGColorRef k=CGColorCreate(space,dark);CGContextSetShadowWithColor(c,CGSizeZero,high*.05,k);ring(.060,.55,.28,.06,1);CGColorRelease(k);CGContextSetShadowWithColor(c,CGSizeZero,0,NULL);
    ring(.045,.98,.70,.28,1);CGContextClipToRect(c,CGRectMake(0,0,w,h*.5));ring(.022,1,.95,.74,1);
    CGImageRef m=CGBitmapContextCreateImage(c);CGContextRelease(c);CGColorSpaceRelease(space);return m;
}
}
