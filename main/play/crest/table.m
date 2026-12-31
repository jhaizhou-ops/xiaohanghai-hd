// 画布页（page.h）。一个场面：帆匠摊子。左边绷着布画，右边桅杆上的帆和旗跟着变。摆法、手势、动画照 交接/试玩/纹章/app.js。
// 长度单位：1080 高的画布，手机另放大，叫“格”。先收手势、走动画，再从远到近画一遍；全部在 desk() 这条队列上。
#import "page.h"
#import "paint.h"
#import "sound.h"
#include "../../app/input.h"
#define lb_tidy crest_tidy                                  // 画布那套是一份头文件，这边存的图由这边自己清（收场时）
#include "../../ui/logbook/canvas.h"
#undef lb_tidy
#import "tidy.h"
#import "post.h"
#import <ImageIO/ImageIO.h>
extern int share_codes(const void *d,size_t n,CGImageRef *to,int most);extern int share_read(const char *path,void (^take)(NSData *d,int *ok));      // main/forge/share.mm：捏船的方块码。读：0 没有 1 收下了 2 是晒船图 3 是纹章，方块没认全
#include "cloth.h"
#include "cells.h"
#include "../../pack/pack.h"
#include <pthread.h>
#include <simd/simd.h>
#include <stdatomic.h>
#define mix tdMix
static double cut(double v){return tdClamp(v,0,1);}
static double io(double t){return t*t*(3-2*t);}
static double even(double t){return t;}
static double soft(double t){return 1-pow(1-t,3);}
static double swell(double u){return u<.5?4*u*u*u:1-pow(-2*u+2,3)/2;}
static const double TURN=M_PI*2,PM=590;                    // PM：油纸半边长，花样自己的坐标
static const int TAPES[4]={0,2,4,6};
static const double BRUSHES[3]={112,54,17};
typedef struct{double x,y;}Pt;
typedef struct{double x,y,z;}P3;
// ---------- 动画：一条条轨，一步接一步 ----------
typedef void (^Go)(double u);
@interface CrestTrack:NSObject{@public NSMutableArray *steps;double t;}@end
@implementation CrestTrack @end
@interface CrestStep:NSObject{@public double ms;double (*ease)(double);Go go;dispatch_block_t then;BOOL (^until)(void);}@end
@implementation CrestStep @end
static NSMutableArray<CrestTrack*> *tracks;
static CrestTrack *begin(void){CrestTrack *k=[CrestTrack new];k->steps=[NSMutableArray new];[tracks addObject:k];return k;}
static void run(CrestTrack *k,double ms,double (*e)(double),Go go){CrestStep *s=[CrestStep new];s->ms=ms;s->ease=e;s->go=go;[k->steps addObject:s];}
static void then(CrestTrack *k,dispatch_block_t b){CrestStep *s=[CrestStep new];s->then=b;[k->steps addObject:s];}
static void hold(CrestTrack *k,BOOL (^b)(void)){CrestStep *s=[CrestStep new];s->until=b;[k->steps addObject:s];}
static void rest(CrestTrack *k,double ms){run(k,ms,even,^(double u){});}
static void once(double ms,double (*e)(double),Go go){run(begin(),ms,e,go);}
static void advance(double ms){
    for(CrestTrack *k in tracks.copy)while(k->steps.count){CrestStep *s=k->steps[0];
        if(s->then){[k->steps removeObjectAtIndex:0];s->then();continue;}
        if(s->until){if(!s->until())break;[k->steps removeObjectAtIndex:0];continue;}
        k->t+=ms;const double u=cut(k->t/s->ms);s->go(s->ease(u));if(u>=1){[k->steps removeObjectAtIndex:0];k->t=0;}break;}
    [tracks filterUsingPredicate:[NSPredicate predicateWithBlock:^BOOL(CrestTrack *k,id _){return k->steps.count>0;}]];
}
// ---------- 记录和画布 ----------
static NSArray<CrestItem*> *items;static CrestDress dress;static unsigned seq;static void (^saver)(NSData*);
@interface CrestPast:NSObject{@public NSArray *items;CrestDress dress;}@end
@implementation CrestPast @end
@interface CrestSnap:NSObject{@public NSArray *items;NSData *z;}@end
@implementation CrestSnap @end
static NSMutableArray<CrestPast*> *past;static NSMutableArray<CrestSnap*> *snaps;static os_unfair_lock snapLock=OS_UNFAIR_LOCK_INIT;
static CrestCloth canvas_;static int coming;static unsigned comingAt,visit;static NSData *comingKey;static CGContextRef damp,sewn;      // coming：从前那幅还在后台画，画到哪儿布上就显到哪儿。这期间布上的不全，不许拿它当画好的留底、交船，也不接动画布的事
static uint8_t *touched;   // 画布；512 见方哪里湿着；缝线；256 见方过画时哪里已经变了
static dispatch_queue_t desk(void){static dispatch_queue_t q;static dispatch_once_t o;dispatch_once(&o,^{q=dispatch_queue_create("crest.page",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INTERACTIVE,0));});return q;}
static dispatch_queue_t shelf(void){static dispatch_queue_t q;static dispatch_once_t o;dispatch_once(&o,^{q=dispatch_queue_create("crest.shelf",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INITIATED,0));});return q;}
enum{RAW=CREST_SIZE*CREST_SIZE*4,SNAPS=9};
// 最近几个样子各留一张底（压过的，一张几十到几百 KB），退一步、加一笔都从最近的那张接着画，不从头来
static void remember(NSArray *now_){
    void *p=pack_room(RAW);memcpy(p,CGBitmapContextGetData(canvas_.c),RAW);
    dispatch_async(shelf(),^{void *o=pack_room(RAW);const size_t n=compression_encode_buffer(o,RAW,p,RAW,NULL,COMPRESSION_LZ4);pack_drop(p);CrestSnap *s=[CrestSnap new];s->items=now_;s->z=n?[NSData dataWithBytes:o length:n]:nil;pack_drop(o);if(!n)return;os_unfair_lock_lock(&snapLock);[snaps addObject:s];if(snaps.count>SNAPS)[snaps removeObjectAtIndex:0];os_unfair_lock_unlock(&snapLock);});
}
static void redraw(NSArray<CrestItem*> *to){
    CrestSnap *best=nil;os_unfair_lock_lock(&snapLock);for(CrestSnap *s in snaps){const NSUInteger n=s->items.count;if(n>to.count||(best&&n<=best->items.count))continue;BOOL same=YES;for(NSUInteger i=0;i<n&&same;i++)same=s->items[i]==to[i];if(same)best=s;}os_unfair_lock_unlock(&snapLock);
    if(!best){crest_render(&canvas_,to);return;}
    compression_decode_buffer(CGBitmapContextGetData(canvas_.c),RAW,best->z.bytes,best->z.length,NULL,COMPRESSION_LZ4);for(NSUInteger i=best->items.count;i<to.count;i++)crest_add(&canvas_,to[i],NULL);
}
@interface CrestOld:NSObject{@public NSArray *items;CrestDress d;NSData *face;NSString *id,*day;id<MTLTexture> tex;int asked;double born;}@end
@implementation CrestOld @end
static NSArray<CrestOld*> *olds;static struct{int on,page,pages;double t,wordAt;NSString *word;}book;static void (^doorPick)(void (^)(NSString*)),(^doorGive)(NSString*,void (^)(NSString*));static int doorBusy;static NSArray<NSDictionary*> *(^oldRead)(void);static void (^oldSpare)(NSData*);static NSData *wornNow;      // 从前画的（old.inc）；wornNow：身上这枚交出去的原文，只在 shelf 上碰
static void keep(void){remember(items);seq++;NSArray *a=items;const CrestDress d=dress;const unsigned n=seq;void (^k)(NSData*)=saver;if(k)dispatch_async(shelf(),^{@autoreleasepool{wornNow=crest_write(a,&d,n);k(wornNow);}});}
static void mark(void){CrestPast *p=[CrestPast new];p->items=items;p->dress=dress;[past addObject:p];if(past.count>80)[past removeObjectAtIndex:0];}
static CGRect smear;                                       // 画布上哪一块还没送给显卡
static void soil(CGRect r){smear=CGRectIsEmpty(smear)?r:CGRectUnion(smear,r);}
static void soilAll(void){smear=CGRectMake(0,0,CREST_SIZE,CREST_SIZE);}
// ---------- 状态 ----------
static int busy,tool,colour,row,dyeing,wetDirty,sewDirty,plateDirty,tip[3];static double wetFor,dryAt,rush=1,now;static uint32_t luck;
static double chance(void){return crest_rnd(&luck);}
static CrestItem *live;static NSArray *liveWas;static double paperZ,liveGrow=1;static CrestPen *wiping;static NSMutableArray *livePens;   // 手上的花样；提起来之前的样子；纸离布多高
static CrestItem *stroke;static NSMutableData *strokeDots;static CrestPen *pen;static double strokeAt,strokeV;static int rubbing;   // rubbing：正擦着花样
static struct{int use;double mix,x,y;int ready;}trans;
static struct{int on,a,side;double t,dent;}sheetFx;
static struct{int on;CrestItem *d;double t;id<MTLTexture> tex;}peel;
static struct{int on;double x,y,r,a;}bone;
static struct{NSString *id;double t;int say;}nag;
static struct{double at,v,nudge;int still;}slab;             // 长案子：滑到哪（-1 花样 0 画具 1 帆布）、多快；头一次自己推的那一下；停稳了
static struct{int on,id,moved;double x0,y0,s0,x,t,v;}push;   // 手指推着案子
static NSString *aim;                                     // 键盘、手柄挑着哪一件
static NSString *press;                                   // 按着哪一件
static double choosing,flagT;                               // 正在挑帆布几成；挑的是旗几成
@interface CrestChalk:NSObject{@public Guide g;double t,a;int snap;}@end
@implementation CrestChalk @end
static NSMutableArray<CrestChalk*> *chalks;
static float tint[3][3];                                   // 帆、旗、边，染着染着慢慢变过去
static struct{int c;double t;}dip;
static struct{int on,end,i,needle,ridge,n,s0,at;double k,ui,fz,z,low,endA,t,gone,foc[3],under[4],wind;Hem pts[HEMS];}fin;
// ---------- 摆法 ----------
static Screen screen_;static double K=1,UW,UH,pxl;static int phone;
static struct{double il,ir,ib,B,U,sw,F,fx,fy,R,band,capT,capB,sy,shh,sx,cx,cy,cs,mx,q,X0,Y0,fh,fw,fy0,yy,sh,sw2,low,home[4],nw,xr,zw,cl,cr,b0,span,narrow;}L;   // 案子：缝上去占多宽、从哪儿起；两头刻字的那格多宽；一段东西从哪到哪；第一支笔多宽；一段到下一段多远
static Cloth sail,flag;
static void arrange(void){
    const Screen *s=&screen_;phone=s->ui>1.25f;K=fmin(s->h/1080.,s->w/1720.)*(phone?1.56:1);UW=s->w/K;UH=s->h/K;
    const double Z=phone?s->ui*.87:1,hx=fmax(40*Z,s->left)/K,hy=fmax(28*Z,s->top)/K,hz=Z/K;L.home[0]=hx;L.home[1]=hy;L.home[2]=hz;L.home[3]=hy+66*hz;
    const double il=s->left/K,ir=s->right/K,it=s->top/K,ib=fmin(34,s->bottom/K*.62),B=phone?122:186,U=UH-B-ib,sw=phone?120:150,F=fmin(U*(phone?1.13:1.04),UW*(phone?.47:UH/UW>.7?.53:.5)),fy=phone?-F*.084:fmax(-F*.03,U-12-F*.955),tagR=hx+(widthOf(@"画纹章",BRUSH,46)+94)*hz,fx=fmax(il+10+sw+(phone?0:8),fy+F*.03<L.home[3]?tagR+8-F*.02:0),narrow=phone?tdClamp(UW/1430,.80,1):1,R=fx+F,band=phone?38:46,sy=L.home[3]-8,capT=phone?51:sw*.54,capB=phone?24:sw*.34;
    L.il=il;L.ir=ir;L.ib=ib;L.B=B;L.U=U;L.sw=sw;L.F=F;L.fx=fx;L.fy=fy;L.R=R;L.band=band;L.capT=capT;L.capB=capB;L.sy=sy;L.shh=fmin(U+12-sy,capT+capB+band+5*sw*(phone?1.02:1.10));L.sx=il+8;L.nw=(phone?124:195)*narrow;L.xr=UW-ir-10-L.nw;L.zw=(phone?70:108)*narrow;L.cl=il+L.zw+4;L.cr=L.xr-L.zw-6;L.b0=(phone?80:122)*narrow;L.span=L.xr-14-L.cl-L.b0/2;L.cx=fx+F*128/1024;L.cy=fy+F*128/1024;L.cs=F*768/1024;
    const double mx=(R+UW-ir)/2,q=fmax(fmax(UH/1024,UW/1536),fmax(mx/1120,(UW-mx)/416)),Y0=phone?-20*q:0,fh=phone?94:fmin(168,U*.17),fy0=fmax(Y0+50*q,it)+(phone?24:40),yy=fy0+fh+(phone?34:62);
    double h=U-yy-(phone?26:54),w=fmin(h*1.46,2*(fmin(mx-R,UW-ir-mx)-16)/1.15);h=fmin(h,w/.98);L.mx=mx;L.q=q;L.X0=mx-1120*q;L.Y0=Y0;L.fh=fh;L.fw=fh*1.6;L.fy0=fy0;L.yy=yy;L.sh=h;L.sw2=w;L.low=fmin(h*.42,UH-yy-h+(phone?12:-10));
    clMake(&sail,23,17,w,h,mx,yy,h/420,0);clMake(&flag,19,9,L.fw,fh,mx+8,fy0,fh/120,1);
    L.narrow=narrow;
}
static Pt onPage(double x,double y){return (Pt){L.cx+x*L.cs/1024,L.cy+y*L.cs/1024};}
static Pt onSheet(double x,double y){return (Pt){(x-L.cx)/L.cs*1024,(y-L.cy)/L.cs*1024};}
static Pt onPlate(const CrestItem *d,double X,double Y){const double a=X-d->x,b=Y-d->y,c=cos(-d->r),s=sin(-d->r),u=(a*c-b*s)/d->s;return (Pt){d->f?-u:u,(a*s+b*c)/d->s};}
// ---------- 显卡 ----------
typedef struct{simd_float4 a[8];}Mat;typedef struct{simd_float4 cam,to,eye;}Cam;typedef struct{simd_float4 b0,b1,b2;}LiveLook;
enum{SPRITE,BLOB,LINE,SHADOW,FRAME,SAIL,ROPE,SHEET,SHADE,SEA,SPUME,PIPES,ROOM=2<<20};
static id<MTLDevice> gpu;static id<MTLCommandQueue> queue;static id<MTLRenderPipelineState> pipes[PIPES];static id<MTLRenderCommandEncoder> E;static id<MTLBuffer> room,rooms[2],sailIdx,flagIdx;static size_t roomAt;
static id<MTLTexture> Tscene,Tframe,Tbits,Tpaint,Tprev,Twet,Tmask,Tsew,Tplate,Tdab,Tweave,Tblank,Tface,Trow[CREST_PLATES],out[3],fat;static NSMutableDictionary *prints;static Cam cam,far_;static int using_;
static id<MTLTexture> blankTex(NSUInteger w,NSUInteger h,MTLPixelFormat f,int mips){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:w height:h mipmapped:mips!=0];d.usage=MTLTextureUsageShaderRead;d.storageMode=MTLStorageModeShared;return [gpu newTextureWithDescriptor:d];}
static void send(id<MTLTexture> t,CGContextRef c,CGRect r){
    r=CGRectIntersection(CGRectIntegral(r),CGRectMake(0,0,t.width,t.height));if(CGRectIsEmpty(r))return;const size_t row_=CGBitmapContextGetBytesPerRow(c),b=CGBitmapContextGetBitsPerPixel(c)/8;
    [t replaceRegion:MTLRegionMake2D(r.origin.x,r.origin.y,r.size.width,r.size.height) mipmapLevel:0 withBytes:(uint8_t*)CGBitmapContextGetData(c)+(size_t)r.origin.y*row_+(size_t)r.origin.x*b bytesPerRow:row_];
}
static CGContextRef easelOf(int w,int h){CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(NULL,w,h,8,w*4,s,(uint32_t)kCGImageAlphaPremultipliedLast);CGColorSpaceRelease(s);CGContextTranslateCTM(c,0,h);CGContextScaleCTM(c,1,-1);CGContextSetShouldSmoothFonts(c,false);return c;}
static NSMutableArray *mipless;                            // 刚送上去、还没做小图的
static id<MTLTexture> printed(int w,int h,int mips,void (^draw)(CGContextRef c)){   // 画一张小的留着反复贴
    CGContextRef c=easelOf(w,h),was=cx;cx=c;draw(c);cx=was;id<MTLTexture> t=blankTex(w,h,MTLPixelFormatRGBA8Unorm,mips);send(t,c,CGRectMake(0,0,w,h));CGContextRelease(c);if(mips)[mipless addObject:t];return t;
}
static CGImageRef picture(NSString *n){static NSCache *c;if(!c)c=larder();id v=[c objectForKey:n];if(!v){CGImageSourceRef s=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:near([@"../play/crest/art/" stringByAppendingString:n])],NULL);if(s){v=CFBridgingRelease(CGImageSourceCreateImageAtIndex(s,0,NULL));CFRelease(s);}if(v)[c setObject:v forKey:n];else NSLog(@"[纹章] 缺图 %@",n);}return v?(CGImageRef)CFAutorelease(CFBridgingRetain(v)):NULL;}      // 缓存随时会清，借出去的先占住
// 布纹：经纬一上一下，每根粗细不同。r 高低，g 深浅不匀，b、a 朝向
static id<MTLTexture> weaveTex(void){
    enum{N=512,T=64,Q=N/T};uint32_t r=9;float wx[T],wy[T],*h=malloc(sizeof(float)*N*N);for(int i=0;i<T;i++)wx[i]=.72+crest_rnd(&r)*.5;for(int i=0;i<T;i++)wy[i]=.72+crest_rnd(&r)*.5;static float a[3][32*32];for(int k=0;k<3;k++)for(int i=0;i<(8<<k)*(8<<k);i++)a[k][i]=crest_rnd(&r);
    uint8_t *d=malloc(N*N*4);for(int y=0;y<N;y++)for(int x=0;x<N;x++){const int i=x/Q,j=y/Q;const float u=(x%Q+.5f)/Q*2-1,v=(y%Q+.5f)/Q*2-1,p=sqrtf(1-u*u)*wx[i],q=sqrtf(1-v*v)*wy[j];h[y*N+x]=(i+j)&1?p*(1-.42f*v*v):q*(1-.42f*u*u);
        float g=0;for(int k=0;k<3;k++){const int n=8<<k;const float X=x*(float)n/N,Y=y*(float)n/N;const int m=X,l=Y;const float s=io(X-m),t=io(Y-l);
            #define AT(e,f) a[k][(l+f)%n*n+(m+e)%n]
            g+=(k?k==1?.3f:.2f:.5f)*mix(mix(AT(0,0),AT(1,0),s),mix(AT(0,1),AT(1,1),s),t);}d[(y*N+x)*4+1]=255*g;}
    #define UP(x,y) h[((y)+N)%N*N+((x)+N)%N]
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){uint8_t *o=d+(y*N+x)*4;o[0]=255*cut(h[y*N+x]*.85);o[2]=128+tdClamp((UP(x-1,y)-UP(x+1,y))*.5,-1,1)*127;o[3]=128+tdClamp((UP(x,y-1)-UP(x,y+1))*.5,-1,1)*127;}
    id<MTLTexture> t=blankTex(N,N,MTLPixelFormatRGBA8Unorm,1);[t replaceRegion:MTLRegionMake2D(0,0,N,N) mipmapLevel:0 withBytes:d bytesPerRow:N*4];free(h);free(d);[mipless addObject:t];return t;
}
static BOOL ready(id<MTLLibrary> (^lib)(void)){
    static int tried;if(tried)return tried>0;tried=-1;NSError *e=nil;id<MTLLibrary> l=lib();static NSString *const F[PIPES]={@"spriteF",@"blobF",@"lineF",@"shadowF",@"frameF",@"sailF",@"ropeF",@"sheetF",@"shadeF",@"seaF",@"spumeF"};
    for(int i=0;i<PIPES;i++){MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[l newFunctionWithName:@"clothV"];d.fragmentFunction=[l newFunctionWithName:F[i]];d.rasterSampleCount=4;MTLRenderPipelineColorAttachmentDescriptor *c=d.colorAttachments[0];c.pixelFormat=MTLPixelFormatRGBA8Unorm;c.blendingEnabled=YES;
        c.sourceRGBBlendFactor=c.sourceAlphaBlendFactor=MTLBlendFactorOne;c.destinationRGBBlendFactor=c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;if(d.fragmentFunction)pipes[i]=[gpu newRenderPipelineStateWithDescriptor:d error:&e];if(!pipes[i]){NSLog(@"[纹章] 着色器 %@ %@",F[i],e);return NO;}}
    tried=1;return YES;
}
static id<MTLBuffer> weft(const Cloth *c){uint16_t *w=malloc(12*(c->N-1)*(c->M-1));int n=0;for(int j=0;j<c->M-1;j++)for(int i=0;i<c->N-1;i++){const int p=j*c->N+i;const uint16_t k[6]={p,p+1,p+c->N,p+1,p+c->N+1,p+c->N};memcpy(w+n,k,12);n+=6;}id<MTLBuffer> b=[gpu newBufferWithBytes:w length:n*2 options:0];free(w);return b;}
static void look(Cam c){cam=c;[E setVertexBytes:&c length:sizeof c atIndex:1];}
static void flatLook(double dx,double dy){look((Cam){{0,0,1,0},{dx,dy,UW,UH},{L.cx+L.cs/2,L.cy+L.cs/2,1500,0}});}
static void with(int p,Mat m){if(p!=using_){[E setRenderPipelineState:pipes[p]];using_=p;}[E setFragmentBytes:&m length:sizeof m atIndex:0];}
static void bind(int at,id<MTLTexture> t){[E setFragmentTexture:t?:Tblank atIndex:at];}
static Vert *lend(int n){if(roomAt+n*sizeof(Vert)>ROOM)return NULL;return (Vert*)((char*)room.contents+roomAt);}
static void spend(int n){if(n<3)return;[E setVertexBuffer:room offset:roomAt atIndex:0];[E drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:n];roomAt+=(n*sizeof(Vert)+255)&~255ul;}
static void clothMesh(const Cloth *c,id<MTLBuffer> idx){const int n=c->N*c->M;Vert *v=lend(n);if(!v)return;memcpy(v,c->v,n*sizeof *v);[E setVertexBuffer:room offset:roomAt atIndex:0];[E drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:idx.length/2 indexType:MTLIndexTypeUInt16 indexBuffer:idx indexBufferOffset:0];roomAt+=(n*sizeof *v+255)&~255ul;}
static void quad(double x,double y,double w,double h,double r,double u0,double v0,double u1,double v1){   // 绕自己正中转 r
    Vert *v=lend(6);if(!v)return;static const float Q[6][2]={{0,0},{1,0},{0,1},{1,0},{1,1},{0,1}};const double c=cos(r),s=sin(r),X=x+w/2,Y=y+h/2;
    for(int i=0;i<6;i++){const double p=(Q[i][0]-.5)*w,q=(Q[i][1]-.5)*h;v[i]=(Vert){{X+p*c-q*s,Y+p*s+q*c,0},{0,0,1},{mix(u0,u1,Q[i][0]),mix(v0,v1,Q[i][1])}};}spend(6);
}
// 图集里的一件。dye：染什么颜色；mask：只染这一件盖住的地方，-1 是整件都染；from、to：只贴上下的一段
typedef struct{double x,y,w,h,r,al,from,to;const float *dye;int mask,shade;}Put;
static void put(int k,Put p){
    if(p.to==0)p.to=1;const float *c=CELL[k];Mat m={0};m.a[0].w=p.al?:1;m.a[1].x=p.shade?4:p.dye?3:0;if(p.dye){m.a[2]=simd_make_float4(p.dye[0],p.dye[1],p.dye[2],1);if(p.mask>=0){m.a[1].z=(CELL[p.mask][0]-c[0])/SHEET_W;m.a[1].w=(CELL[p.mask][1]-c[1])/SHEET_H;}}
    if(p.shade)m.a[2]=simd_make_float4(.10,.043,.008,1);with(SPRITE,m);bind(0,Tbits);quad(p.x,p.y+p.h*p.from,p.w,p.h*(p.to-p.from),p.r,(c[0]+.5)/SHEET_W,(c[1]+c[3]*p.from+.5)/SHEET_H,(c[0]+c[2]-.5)/SHEET_W,(c[1]+c[3]*p.to-.5)/SHEET_H);
}
static double wideOf(int k,double h){return h*CELL[k][2]/CELL[k][3];}
static void centre(int k,double x,double y,double h,double r,double al,const float *dye,int mask){const double w=wideOf(k,h);put(k,(Put){x-w/2,y-h/2,w,h,r,al,0,1,dye,mask});}
static void picTex(id<MTLTexture> t,double x,double y,double w,double h,double r,double al){Mat m={0};m.a[0].w=al;with(SPRITE,m);bind(0,t);quad(x,y,w,h,r,0,0,1,1);}
static void blob(double x,double y,double w,double h,double a,simd_float3 c,double in_){Mat m={0};m.a[0]=simd_make_float4(c,a);m.a[1].x=in_;with(BLOB,m);quad(x-w/2,y-h/2,w,h,0,0,0,1,1);}
static void under(double x,double y,double w,double h,double a){blob(x,y,w,h,a,(simd_float3){.078,.035,.008},0);}
static void glowAt(double x,double y,double r,double a){blob(x,y,r*2,r*2,a,(simd_float3){1,.86,.58},.42);}
static int ribbon(Vert *o,const P3 *p,int n,double w,double off){   // 一串点铺成有粗细的带子
    int k=0;double s=off;for(int i=0;i<n-1;i++){const P3 a=p[i],b=p[i+1],z=p[MAX(0,i-1)],e=p[MIN(n-1,i+2)];const double lm=hypot(b.x-z.x,b.y-z.y)?:1,ln=hypot(e.x-a.x,e.y-a.y)?:1,m[2]={-(b.y-z.y)/lm*w/2,(b.x-z.x)/lm*w/2},q[2]={-(e.y-a.y)/ln*w/2,(e.x-a.x)/ln*w/2},l=hypot(b.x-a.x,b.y-a.y)/w;
        const Vert A={{a.x-m[0],a.y-m[1],a.z},{0,0,1},{0,s}},B={{a.x+m[0],a.y+m[1],a.z},{0,0,1},{1,s}},C={{b.x-q[0],b.y-q[1],b.z},{0,0,1},{0,s+l}},D={{b.x+q[0],b.y+q[1],b.z},{0,0,1},{1,s+l}};const Vert t[6]={A,B,C,B,D,C};memcpy(o+k,t,sizeof t);k+=6;s+=l;}return k;
}
static void strand(int p,const P3 *q,int n,double w,simd_float4 c,double softly,double off){Vert *v=lend(6*n);if(!v||n<2)return;Mat m={0};m.a[0]=c;m.a[1].x=softly;with(p,m);spend(ribbon(v,q,n,w,off));}
static void ropeOf(const P3 *q,int n,double w,double off){strand(ROPE,q,n,w,(simd_float4){.70,.58,.40,1},0,off);}
static void ropeLine(double x0,double y0,double x1,double y1,double sag,double w,double off){P3 p[11];for(int i=0;i<=10;i++){const double u=i/10.;p[i]=(P3){mix(x0,x1,u),mix(y0,y1,u)+sin(u*M_PI)*sag,0};}ropeOf(p,11,w,off);}
// ---------- 字和纸签：写一次留着贴 ----------
typedef struct{__unsafe_unretained id<MTLTexture> t;double w,pad;}Said;
static Said wordOf(NSString *s,int f,double z,unsigned hex,int halo){
    NSString *k=[NSString stringWithFormat:@"%@|%d|%.1f|%x|%d",s,f,z,hex,halo];NSArray *v=prints[k];const double pad=halo?12:3;
    if(!v){const double w=widthOf(s,f,z*pxl)/pxl;id<MTLTexture> t=printed(ceil((w+pad*2)*pxl),ceil((z*1.5+pad*2)*pxl),0,^(CGContextRef c){CGContextScaleCTM(c,pxl,pxl);const CGFloat y=pad+z*1.08;
        if(halo)for(int i=0;i<2;i++){CGContextSaveGState(c);lift(0,(i?3:7)*pxl,i?.8:.9);text(s,pad,y,f,z,HEX(hex,1),L_);CGContextRestoreGState(c);}else text(s,pad,y,f,z,HEX(hex,1),L_);});prints[k]=v=@[t,@(w)];}
    return (Said){v[0],[v[1] doubleValue],pad};
}
static double quiet=1;                                     // 不在眼前那一段的物件，名字淡掉
static void say(NSString *s,double x,double y,int f,double z,unsigned hex,double al){if(quiet*al<.01)return;const Said w=wordOf(s,f,z,hex,1);picTex(w.t,x-w.w/2-w.pad,y-z*1.08-w.pad,w.t.width/pxl,w.t.height/pxl,0,al*quiet);}   // 居中，y 是基线
static double wob(int i){return sin(i*2.17)*.5+sin(i*.83+1.3)*.35+sin(i*5.1+.4)*.35;}
static void slipPath(CGContextRef c,double x,double y,double w,double h){const int nx=MAX(2,w/11),ny=MAX(2,h/11);int i=3;CGContextBeginPath(c);CGContextMoveToPoint(c,x+5,y+2);for(int a=1;a<nx;a++)CGContextAddLineToPoint(c,x+w*a/nx,y+wob(i++));CGContextAddQuadCurveToPoint(c,x+w,y,x+w-1,y+7);for(int a=1;a<ny;a++)CGContextAddLineToPoint(c,x+w+wob(i++),y+h*a/ny);
    CGContextAddQuadCurveToPoint(c,x+w,y+h,x+w-8,y+h-1);for(int a=nx-1;a>0;a--)CGContextAddLineToPoint(c,x+w*a/nx,y+h+wob(i++));CGContextAddQuadCurveToPoint(c,x,y+h,x+1,y+h-8);for(int a=ny-1;a>0;a--)CGContextAddLineToPoint(c,x+wob(i++),y+h*a/ny);CGContextClosePath(c);}
static void tag(NSString *s,double x,double y,double w,double h,double z,int hot,double al){   // 毛边纸签，里头一圈墨线
    NSString *k=[NSString stringWithFormat:@"签%@|%.0f|%.0f|%d",s,w,h,hot];enum{PAD=22};id<MTLTexture> t=prints[k];
    if(!t)prints[k]=t=printed(ceil((w+PAD*2)*pxl),ceil((h+PAD*2)*pxl),0,^(CGContextRef c){CGContextScaleCTM(c,pxl,pxl);CGContextTranslateCTM(c,PAD,PAD);
        CGContextSaveGState(c);lift(6*pxl,16*pxl,.5);slipPath(c,0,0,w,h);fill(HEX(0xe6d2a2,1));CGContextFillPath(c);CGContextRestoreGState(c);CGContextSaveGState(c);slipPath(c,0,0,w,h);CGContextClip(c);image(picture(@"leaf.jpg"),CGRectMake(-40,-30,592,254));fill(HEX(0xeedcb0,.70));CGContextFillRect(c,CGRectMake(-9,-9,w+18,h+18));ramp(CGRectMake(-9,-9,w+18,h+18),HEX(0xfffae8,.20),HEX(0x9a6d3a,.32),0);CGContextRestoreGState(c);
        rim(CGRectMake(7,7,w-14,h-14),6,HEX(0x6e441d,.55),3.4);rim(CGRectMake(6.4,6.2,w-12.8,h-12.4),6,HEX(0x3a2110,.7),1.2);text(s,w/2,h/2+z*.35,BRUSH,z,hot?WINE:INK,C_);});
    picTex(t,x-PAD,y-PAD,t.width/pxl,t.height/pxl,0,al);
}
// ---------- 油纸漏版 ----------
static CGPathRef oilPath(int k){                            // 毛边方纸，中间镂空。花样自己的坐标
    CGMutablePathRef p=CGPathCreateMutable();uint32_t r=5;static const int A[4][2]={{-1,-1},{1,-1},{1,1},{-1,1}};for(int i=0;i<4;i++)for(int j=0;j<14;j++){const double t=j/14.,x=mix(A[i][0],A[(i+1)%4][0],t)*PM+(crest_rnd(&r)-.5)*9,y=mix(A[i][1],A[(i+1)%4][1],t)*PM+(crest_rnd(&r)-.5)*9;if(i||j)CGPathAddLineToPoint(p,NULL,x,y);else CGPathMoveToPoint(p,NULL,x,y);}
    CGPathCloseSubpath(p);const CGAffineTransform m=CGAffineTransformMakeTranslation(-500,-500);CGPathAddPath(p,&m,crest_plate(k));return p;
}
static id<MTLTexture> oilPaper(int k,int size,double al,int dark,int dyed_){   // dark：底下衬一层深色，摆在案上时用；dyed_：揭起来的那张，沾了颜料
    return printed(size,size,1,^(CGContextRef c){
        CGContextTranslateCTM(c,size/2.,size/2.);CGContextScaleCTM(c,size/2./PM*.98,size/2./PM*.98);CGPathRef p=oilPath(k);
        if(dark){CGContextSaveGState(c);CGContextTranslateCTM(c,-500,-500);fill(HEX(0x1c0c03,.86));CGContextAddPath(c,crest_plate(k));CGContextEOFillPath(c);CGContextRestoreGState(c);}
        CGContextSaveGState(c);CGContextAddPath(c,p);CGContextEOClip(c);CGContextSetAlpha(c,al);image(picture(@"oil.jpg"),CGRectMake(-PM-10,-PM-10,PM*2+20,PM*2+20));CGContextRestoreGState(c);CGContextSaveGState(c);CGContextSetAlpha(c,fmin(1,al+.25));ink(HEX(0x4a2408,.55),5);CGContextAddPath(c,p);CGContextStrokePath(c);ink(HEX(0xffe2a0,.45),2.4);CGContextTranslateCTM(c,-2.5,-3);CGContextAddPath(c,p);CGContextStrokePath(c);CGContextRestoreGState(c);CGPathRelease(p);
        if(dyed_>=0){const uint8_t *q=CREST_DYE[dyed_];CGContextSaveGState(c);CGContextSetBlendMode(c,kCGBlendModeSourceAtop);CGContextTranslateCTM(c,-500,-500);CGContextSetRGBStrokeColor(c,q[0]/255.,q[1]/255.,q[2]/255.,.5);CGContextSetLineWidth(c,16);CGContextAddPath(c,crest_plate(k));CGContextStrokePath(c);CGContextRestoreGState(c);}});
}
// 手上这张花样印出来是什么样：a 盖住几成，r 边上积的那圈。画在草稿那张上，借用不再另开
static int inked;static void inkPlate(void){
    inked=1;    CGContextRef c=canvas_.tmp;CGContextClearRect(c,CGRectMake(0,0,1024,1024));CGPathRef p=crest_plate(live->plate);CGContextSaveGState(c);CGContextTranslateCTM(c,12,12);CGContextSetRGBFillColor(c,0,0,0,1);CGContextAddPath(c,p);CGContextEOFillPath(c);CGContextSetBlendMode(c,kCGBlendModeSourceAtop);CGContextSetRGBStrokeColor(c,1,1,1,1);CGContextSetLineWidth(c,13);CGContextAddPath(c,p);CGContextStrokePath(c);CGContextRestoreGState(c);
    CGContextSaveGState(c);CGContextTranslateCTM(c,512,512);CrestCloth q={c,NULL,canvas_.n};for(CrestItem *w in live->w)[[[CrestPen alloc]initWith:w] feed:&q wet:NULL done:YES];CGContextRestoreGState(c);plateDirty=1;
}
#include "acts.inc"
#include "drawn.inc"
