// CG 替身几个实现文件之间共用的内部声明，外头别用。外头用 cg.h
#pragma once
#include "cg.h"
#undef CFRetain
#undef CFRelease
#include "include/c/sk_types.h"
#include "include/c/sk_canvas.h"
#include "include/c/sk_paint.h"
#include "include/c/sk_path.h"
#include "include/c/sk_pathbuilder.h"
#include "include/c/sk_image.h"
#include "include/c/sk_shader.h"
#include "include/c/sk_patheffect.h"
#include "include/c/sk_pixmap.h"
#include "include/c/sk_codec.h"
#include "include/c/sk_data.h"
#include "include/c/sk_stream.h"
#include <vector>
#include <memory>
#include <mutex>
#include <string>
#include <algorithm>
#include <atomic>
#include <functional>
#define OBJ(T,x) ((__bridge T*)(void*)(x))
#define GIVE(T,o) ((T)(__bridge_retained void*)(o))
typedef std::vector<uint8_t> Bytes;
struct Box{int l=0,t=0,r=0,b=0;int w()const{return r-l;}int h()const{return b-t;}bool none()const{return r<=l||b<=t;}Box operator&(Box o)const{return {std::max(l,o.l),std::max(t,o.t),std::min(r,o.r),std::min(b,o.b)};}Box operator|(Box o)const{return none()?o:o.none()?*this:Box{std::min(l,o.l),std::min(t,o.t),std::max(r,o.r),std::max(b,o.b)};}Box move(int x,int y)const{return {l+x,t+y,r+x,b+y};}Box grow(int n)const{return {l-n,t-n,r+n,b+n};}};
static inline int toInt(double v){return (int)std::clamp(v,-1e8,1e8);}
static inline Box around(CGRect r){return CGRectIsNull(r)?Box{}:Box{toInt(floor(CGRectGetMinX(r)+1e-4)),toInt(floor(CGRectGetMinY(r)+1e-4)),toInt(ceil(CGRectGetMaxX(r)-1e-4)),toInt(ceil(CGRectGetMaxY(r)-1e-4))};}
static inline sk_rect_t skr(CGRect r){return {(float)CGRectGetMinX(r),(float)CGRectGetMinY(r),(float)CGRectGetMaxX(r),(float)CGRectGetMaxY(r)};}
static inline sk_matrix_t skm(CGAffineTransform t){return {(float)t.a,(float)t.c,(float)t.tx,(float)t.b,(float)t.d,(float)t.ty,0,0,1};}
// 路径：一步一个动作，0 起笔、1 直线、2 二次、3 三次、4 闭合
struct Path{std::vector<uint8_t> v;std::vector<CGPoint> p;
    void go(int k,const CGAffineTransform *t,std::initializer_list<CGPoint> q){v.push_back((uint8_t)k);for(CGPoint a:q)p.push_back(t?CGPointApplyAffineTransform(a,*t):a);}
    void rect(const CGAffineTransform*,CGRect),oval(const CGAffineTransform*,CGRect),round(const CGAffineTransform*,CGRect,double,double),arc(const CGAffineTransform*,double x,double y,double r,double a,double b,bool cw),corner(const CGAffineTransform*,double,double,double,double,double r),add(const CGAffineTransform*,const Path&);
    CGRect hull()const,tight()const;sk_path_t *sk(bool eo=false)const;void take(const sk_path_t*);CGPoint last()const;void clear(){v.clear();p.clear();}bool stroke(Path &out,double w,int cap,int join,double miter,const std::vector<double>&dash,double phase)const;void apply(const CGAffineTransform &t){for(auto &q:p)q=CGPointApplyAffineTransform(q,t);}};
struct Ink4{float r=0,g=0,b=0,a=1;};
@interface CG_Space:NSObject{@public int model,n;NSString *name;}@end
@interface CG_Color:NSObject{@public CGFloat c[5];int n;CG_Space *space;}-(Ink4)ink;@end
@interface CG_Gradient:NSObject{@public std::vector<Ink4> c;std::vector<float> at;}@end
@interface CG_Path:NSObject{@public Path p;}@end
@interface CG_Data:NSObject{@public NSData *d;const uint8_t *p;size_t n;void *info;CGDataProviderReleaseDataCallback drop;std::string file;}-(void)open;@end
// 图：像素有三种来路——现成的一块内存（raw）、还没解开的图片（zip）、别的图里的一块（from）
struct Pix{const uint8_t *p=0;size_t row=0;int w=0,h=0;sk_colortype_t ct=BGRA_8888_SK_COLORTYPE;};
@interface CG_Image:NSObject{@public int w,h,bpc,bpp;size_t row;uint32_t info;CG_Space *space;CG_Data *data;NSData *zip;int kind;bool mask,flip;CG_Image *from;int fx,fy;uint64_t stamp;std::mutex lock;std::shared_ptr<Bytes> own,bgra;CG_Image *half[4];}-(Pix)pix;-(CG_Image*)half:(int)k;-(Pix)pix4;@end
CG_Image *cg_picture(std::shared_ptr<Bytes> b,int w,int h,size_t row,uint32_t info,CG_Space *s,int bpp);
// 把图按矩阵 m（图的像素 → 画布像素，y 朝下）摆好，算出 roi 里每个画布像素的颜色。edge：四边没落在整像素上，要按 quad 抗锯齿着裁
struct Tile{std::shared_ptr<Bytes> keep;id hold;Pix p;int x=0,y=0;bool edge=false,slant=false;CGPoint quad[4];};
bool cg_tile(CG_Image *m,CGAffineTransform t,Box roi,CGInterpolationQuality q,Tile &o);
void cg_blur(uint8_t *p,int w,int h,int r,double sigma);      // 单通道、四周已经留好 r 的空
struct GS{CGAffineTransform m=CGAffineTransformIdentity;Ink4 fill,line;double alpha=1,lw=1,miter=10,phase=0,blur=0;int cap=0,join=0,text=0;std::vector<double> dash;CGBlendMode bm=kCGBlendModeNormal;CGInterpolationQuality q=kCGInterpolationDefault;bool shadow=false,aa=true,smooth=true;CGSize off={0,0};Ink4 dark;double space=0;CGRect clip;std::shared_ptr<Bytes> mask;Box maskAt;};
struct Lay{sk_canvas_t *c=0;uint8_t *px=0;size_t row=0;Box at;sk_colortype_t ct=BGRA_8888_SK_COLORTYPE;Box dirty;GS outer;bool own=false;};
@interface CG_Ctx:NSObject{@public std::vector<Lay> L;std::vector<GS> S;GS g;Path cur;CGAffineTransform T;uint32_t info;CG_Space *space;bool gray,own;uint8_t *data;size_t row;int w,h,bpp;}@end
static inline CGAffineTransform cg_dev(CG_Ctx *c){const CGAffineTransform &m=c->g.m;return CGAffineTransformMake(m.a,-m.b,m.c,-m.d,m.tx,c->h-m.ty);}      // 用户坐标 → 画布像素，y 朝下
Box cg_clip(CG_Ctx *c);                                           // 此刻的裁剪框，画布像素
void cg_stencil(CG_Ctx *c,const uint8_t *p,size_t row,Box at,Ink4 ink);      // 按浓淡图上色
void cg_fill(CG_Ctx *c,const Path &p,bool eo,Ink4 ink,bool thin=false);void cg_stroke(CG_Ctx *c,const Path &p,Ink4 ink,double w,int cap,int join,double miter,const std::vector<double>&dash,double phase);
void cg_cover(const Path &p,bool eo,Box at,uint8_t *o,size_t row);      // 路径盖住每个像素的几成，精确面积
float cg_luma(Ink4 c);                                             // 线性亮度 0–1
sk_canvas_t *cg_canvas(void *p,int w,int h,size_t row,sk_colortype_t ct,int x,int y);
Ink4 cg_ink(const void *c);CGPathRef cg_hand(Path &&p);Box cg_reach(CG_Ctx *c);
// 拆账：编时加 -DCG_COST=1，程序退出时报每一样花了多少毫秒
#ifdef CG_COST
#include <chrono>
struct Toll{const char *n;std::atomic<long long> t{0},k{0};Toll(const char *s):n(s){static std::vector<Toll*> *all;if(!all)all=new std::vector<Toll*>,atexit([]{for(Toll *x:*all)printf("  %-10s %8.1f 毫秒 %lld 次\n",x->n,x->t/1e6,(long long)x->k);});all->push_back(this);}};struct Gate{Toll &c;std::chrono::steady_clock::time_point a=std::chrono::steady_clock::now();~Gate(){c.t+=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-a).count();c.k++;}};
#define COST(id,name) static Toll toll_##id(name);Gate gate_##id{toll_##id}
#else
#define COST(id,name)
#endif
