#import "paint.h"
#include "tile.h"
#include <compression.h>
#include <os/lock.h>
#include <pthread.h>
#include <math.h>
#include <dirent.h>
#include <CommonCrypto/CommonDigest.h>
#include "../../app/sidebook.h"
#include "plates.h"
const uint8_t CREST_DYE[CREST_DYES][3]={{154,38,28},{176,98,42},{214,162,48},{44,112,92},{30,62,104},{88,42,74},{38,32,30},{246,240,224}};   // 茜红 赭石 黄木樨 铜绿 靛蓝 苏木紫 烟黑 铅白
const uint8_t CREST_BOLT[CREST_BOLTS][3]={{224,207,172},{243,237,222},{164,54,42},{58,86,118},{78,112,90},{66,61,60}};                     // 生麻 漂白 茜红 靛蓝 暗绿 墨色
const uint8_t CREST_NEAR[CREST_BOLTS]={1<<7,1<<7,1<<0,1<<4,1<<3,1<<4|1<<5|1<<6};     // 白配生麻、漂白；红配红；蓝配蓝；绿配绿；蓝、紫、黑配墨色
static const double TAU=M_PI*2;
static const struct{double size;int n;double run;int flat;}BRUSH[3]={{112,30,3600,1},{54,17,3000,0},{17,6,4200,0}},RAG={118,9,1e9,0};
static double clamp(double v,double a,double b){return fmin(b,fmax(a,v));}
static double unit(double v){return clamp(v,0,1);}
static double mix(double a,double b,double t){return a+(b-a)*t;}
double crest_rnd(uint32_t *s){*s+=0x6D2B79F5u;uint32_t t=(*s^*s>>15)*(1u|*s);t=(t+(t^t>>7)*(61u|t))^t;return (t^t>>14)/4294967296.;}
int crest_plate_of(const char *n){for(int i=0;i<CREST_PLATES;i++)if(n&&!strcmp(n,CREST_PLATE[i]))return i;return -1;}
CGPathRef crest_plate(int i){
    static CGPathRef made[CREST_PLATES];static dispatch_once_t once;
    dispatch_once(&once,^{for(int k=0;k<CREST_PLATES;k++){
        CGMutablePathRef p=CGPathCreateMutable();const char *s=PLATE_PATH[k];char op=0;double v[6];int n=0;
        while(*s){
            if((*s>='A'&&*s<='Z')){op=*s++;n=0;if(op=='Z')CGPathCloseSubpath(p);continue;}
            char *e;const double x=strtod(s,&e);if(e==s){s++;continue;}s=e;v[n++]=x;
            if(op=='M'&&n==2){CGPathMoveToPoint(p,NULL,v[0],v[1]);n=0;op='L';}else if(op=='L'&&n==2){CGPathAddLineToPoint(p,NULL,v[0],v[1]);n=0;}
            else if(op=='C'&&n==6){CGPathAddCurveToPoint(p,NULL,v[0],v[1],v[2],v[3],v[4],v[5]);n=0;}
        }made[k]=p;}});
    return i>=0&&i<CREST_PLATES?made[i]:NULL;
}
@implementation CrestItem
-(CrestItem*)twin{CrestItem *t=[CrestItem new];t->k=k;t->b=b;t->c=c;t->a=a;t->o=o;t->f=f;t->plate=plate;t->e=e;t->z=z;t->x=x;t->y=y;t->s=s;t->r=r;t->p=p;t->w=w;t->map=map;return t;}
-(int)dots{return (int)(p.length/sizeof(CrestDot));}
-(const CrestDot*)dot{return p.bytes;}
@end
// ---------- 记录 ----------
static double num(id v,double other){return [v isKindOfClass:NSNumber.class]&&isfinite([v doubleValue])?[v doubleValue]:other;}
static NSData *dotsIn(id v){
    if(![v isKindOfClass:NSArray.class])return nil;NSMutableData *d=[NSMutableData data];
    for(id q in v){if(![q isKindOfClass:NSArray.class]||[q count]<2)return nil;const CrestDot t={num(q[0],0),num(q[1],0),[q count]>2?num(q[2],1):1};[d appendBytes:&t length:sizeof t];}return d.length?d:nil;
}
static CrestItem *itemIn(id v,int inner){
    if(![v isKindOfClass:NSDictionary.class])return nil;CrestItem *t=[CrestItem new];NSString *k=v[@"k"];t->k=inner?'e':[k isKindOfClass:NSString.class]&&k.length==1?[k characterAtIndex:0]:0;
    t->b=clamp(num(v[@"b"],0),0,2);t->c=clamp(num(v[@"c"],0),0,CREST_DYES-1);t->a=num(v[@"a"],0)!=0;t->o=num(v[@"o"],1)<0?-1:1;t->f=num(v[@"f"],0)!=0;t->e=(unsigned)clamp(num(v[@"e"],0),0,4e9);t->z=num(v[@"z"],0)?:1;
    t->x=num(v[@"x"],0);t->y=num(v[@"y"],0);t->s=num(v[@"s"],1);t->r=num(v[@"r"],0);t->p=dotsIn(v[@"p"]);
    if(t->k=='s'||t->k=='e')return t->p?t:nil;
    if(t->k=='d'){t->plate=[v[@"n"] isKindOfClass:NSString.class]?crest_plate_of([v[@"n"] UTF8String]):-1;if(t->plate<0||t->s<=0)return nil;
        NSMutableArray *w=[NSMutableArray array];if([v[@"w"] isKindOfClass:NSArray.class])for(id q in v[@"w"]){CrestItem *u=itemIn(q,1);if(u)[w addObject:u];}t->w=w;return t;}
    if(t->k=='p'){NSString *b=v[@"d"];t->map=[b isKindOfClass:NSString.class]&&b.length<20000?[[NSData alloc]initWithBase64EncodedString:b options:0]:nil;int g;uint8_t *m=tileOpen(t->map.bytes,t->map.length,&g);free(m);return m?t:nil;}
    return t->k=='f'||t->k=='m'?t:nil;
}
NSArray<CrestItem*> *crest_parse(NSData *json,CrestDress *q){
    id v=json.length?[NSJSONSerialization JSONObjectWithData:json options:0 error:nil]:nil;if(![v isKindOfClass:NSDictionary.class]||num(v[@"v"],0)!=1||![v[@"items"] isKindOfClass:NSArray.class])return nil;
    if(q)*q=(CrestDress){clamp(num(v[@"base"],0),0,CREST_BOLTS-1),clamp(num(v[@"flag"],0),0,CREST_BOLTS-1),clamp(num(v[@"edge"],0),0,CREST_DYES-1),clamp(num(v[@"hem"],1),0,2),num(v[@"lay"],0)!=0};
    NSMutableArray *a=[NSMutableArray array];for(id i in v[@"items"]){CrestItem *t=itemIn(i,0);if(t)[a addObject:t];}return a;
}
static NSDecimalNumber *dec(double v,int places){return [NSDecimalNumber decimalNumberWithString:[NSString stringWithFormat:@"%.*f",places,v]];}
static NSArray *dotsOut(CrestItem *t){NSMutableArray *a=[NSMutableArray array];const CrestDot *p=t.dot;for(int i=0,n=t.dots;i<n;i++)[a addObject:@[dec(p[i].x,1),dec(p[i].y,1),dec(p[i].w,2)]];return a;}
static NSDictionary *itemOut(CrestItem *t,int inner){
    NSString *k=[NSString stringWithFormat:@"%c",t->k];
    if(inner)return @{@"e":@(t->e),@"z":@(t->z),@"p":dotsOut(t)};
    if(t->k=='s')return @{@"k":k,@"b":@(t->b),@"c":@(t->c),@"e":@(t->e),@"p":dotsOut(t)};
    if(t->k=='e')return @{@"k":k,@"e":@(t->e),@"p":dotsOut(t)};
    if(t->k=='p')return @{@"k":k,@"d":[t->map base64EncodedStringWithOptions:0]};
    if(t->k=='f')return @{@"k":k,@"a":@(t->a),@"o":@(t->o)};
    if(t->k=='m')return @{@"k":k,@"x":@(t->x),@"y":@(t->y)};
    NSMutableArray *w=[NSMutableArray array];for(CrestItem *u in t->w)[w addObject:itemOut(u,1)];
    return @{@"k":k,@"n":@(CREST_PLATE[t->plate]),@"x":@(t->x),@"y":@(t->y),@"s":@(t->s),@"r":@(t->r),@"f":@(t->f),@"c":@(t->c),@"e":@(t->e),@"w":w};
}
NSData *crest_write(NSArray<CrestItem*> *items,const CrestDress *q,unsigned seq){
    NSMutableArray *a=[NSMutableArray array];for(CrestItem *t in items)[a addObject:itemOut(t,0)];
    return [NSJSONSerialization dataWithJSONObject:@{@"v":@1,@"seq":@(seq),@"items":a,@"base":@(q->base),@"flag":@(q->flag),@"edge":@(q->edge),@"hem":@(q->hem),@"lay":@(q->lay)} options:NSJSONWritingSortedKeys error:nil];
}
// ---------- 画布 ----------
static CGContextRef sheet(int n){                          // 坐标照 1024，y 向下
    CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(NULL,n,n,8,n*4,s,(uint32_t)kCGImageAlphaPremultipliedLast|(uint32_t)kCGBitmapByteOrder32Big);CGColorSpaceRelease(s);
    CGContextTranslateCTM(c,0,n);CGContextScaleCTM(c,n/1024.,-n/1024.);CGContextSetLineJoin(c,kCGLineJoinMiter);CGContextSetMiterLimit(c,10);CGContextSetInterpolationQuality(c,kCGInterpolationLow);return c;
}
CrestCloth crest_cloth(int n){return (CrestCloth){sheet(n),sheet(n),n};}
void crest_uncloth(CrestCloth *q){CGContextRelease(q->c);CGContextRelease(q->tmp);*q=(CrestCloth){0};}
static void lay(CGContextRef c,CGImageRef m,CGRect r){CGContextSaveGState(c);CGContextTranslateCTM(c,r.origin.x,CGRectGetMaxY(r));CGContextScaleCTM(c,1,-1);CGContextDrawImage(c,CGRectMake(0,0,r.size.width,r.size.height),m);CGContextRestoreGState(c);}
static const CGRect ALL={{0,0},{1024,1024}};
void crest_copy(CGContextRef to,CGContextRef from){CGImageRef m=CGBitmapContextCreateImage(from);CGContextSaveGState(to);CGContextSetBlendMode(to,kCGBlendModeCopy);CGContextSetAlpha(to,1);lay(to,m,ALL);CGContextRestoreGState(to);CGImageRelease(m);}
// 把摆好的路径画下去。半透明的一律先变成裁剪形再铺一层色，不用系统的半透明描边、填充：macOS 27.2.1 上两条线程同时画那种，颜色会互相串
//（纹章在后台印到帆上时，日志页压暗的人像会变红；反过来纹章也会被弄脏）。两条线程一起画就能重现
void crest_ink(CGContextRef c,const double v[3],double a,int stroke){
#ifndef __APPLE__
    // 那个毛病只有苹果有，别家直接画
    if(a<=0){CGContextBeginPath(c);return;}if(stroke){CGContextSetRGBStrokeColor(c,v[0],v[1],v[2],a);CGContextStrokePath(c);}else{CGContextSetRGBFillColor(c,v[0],v[1],v[2],a);CGContextFillPath(c);}return;
#endif
    if(a>=1){if(stroke)CGContextSetRGBStrokeColor(c,v[0],v[1],v[2],1);else CGContextSetRGBFillColor(c,v[0],v[1],v[2],1);if(stroke)CGContextStrokePath(c);else CGContextFillPath(c);return;}
    static CGColorSpaceRef rgb;static dispatch_once_t o;dispatch_once(&o,^{rgb=CGColorSpaceCreateDeviceRGB();});const CGFloat k[8]={v[0],v[1],v[2],a,v[0],v[1],v[2],a};
    CGContextSaveGState(c);if(stroke)CGContextReplacePathWithStrokedPath(c);const CGRect b=CGContextGetPathBoundingBox(c);if(!CGRectIsEmpty(b)&&a>0){CGContextClip(c);CGGradientRef g=CGGradientCreateWithColorComponents(rgb,k,NULL,2);
        CGContextDrawLinearGradient(c,g,b.origin,CGPointMake(CGRectGetMaxX(b),b.origin.y),kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);CGGradientRelease(g);}else CGContextBeginPath(c);CGContextRestoreGState(c);
}
static void dyed(CGContextRef c,const uint8_t *rgb,double t,double a,int stroke){crest_ink(c,(double[]){fmin(255,floor(rgb[0]*t))/255,fmin(255,floor(rgb[1]*t))/255,fmin(255,floor(rgb[2]*t))/255},a,stroke);}   // 颜料乘 t
static void grey(CGContextRef c,double v,double a,int stroke){crest_ink(c,(double[]){v,v,v},a,stroke);}
// ---------- 一支笔 ----------
typedef struct{double u,v,w,tone,ink,ph,x,y;}Hair;
@implementation CrestPen{
    CrestItem *it;int i,n,flat,went,hasLast,hasDir,hasEdge;double size,run,s,left,lx,ly,dx,dy,edge[4];Hair h[30];
}
-(instancetype)initWith:(CrestItem*)t{
    if(!(self=[super init]))return nil;it=t;const int s_=t->k=='s';size=s_?BRUSH[t->b].size:RAG.size;n=s_?BRUSH[t->b].n:RAG.n;run=s_?BRUSH[t->b].run:RAG.run;flat=s_&&BRUSH[t->b].flat;uint32_t r=t->e;
    for(int j=0;j<n;j++){const double q=(j+.5)/n*2-1,a=j*2.39996,m=sqrt((j+.5)/n);Hair *g=h+j;
        if(flat){g->u=q+(crest_rnd(&r)-.5)*.05;g->v=(crest_rnd(&r)-.5)*.10;}else{g->u=cos(a)*m;g->v=sin(a)*m;}
        g->w=.7+crest_rnd(&r)*.7;g->tone=(crest_rnd(&r)-.5)*.16-((flat&&fabs(q)>.9)||(!flat&&m>.88)?.10:0);g->ink=.62+crest_rnd(&r)*.66;g->ph=crest_rnd(&r)*99;}
    return self;
}
// 采样点：两点中点之间走二次曲线，所以总比手慢半段，抬笔时补上
-(void)feed:(CrestCloth*)q wet:(CGContextRef)wet done:(BOOL)done{
    const CrestDot *p=it.dot;const int m=it.dots,to=done?m:m-1;
    #define AT(j) p[(j)<0?0:(j)>m-1?m-1:(j)]
    #define MID(a,b) ((CrestDot){((a).x+(b).x)/2,((a).y+(b).y)/2,((a).w+(b).w)/2})
    while(i<to){
        CrestDot A,B,C;
        if(m==1){A=B=p[0];C=(CrestDot){p[0].x+.6,p[0].y+.4,p[0].w};}
        else{A=i?MID(AT(i-1),AT(i)):p[0];C=done&&i==m-1?p[m-1]:MID(AT(i),AT(i+1));B=AT(i);}
        const double L=hypot(B.x-A.x,B.y-A.y)+hypot(C.x-B.x,C.y-B.y),step=fmax(size*(it->k=='e'?.14:.055)+.7,q->n<128?384./q->n:0);double d=left;
        while(d<=L){const double t=L?d/L:0,k=1-t;[self dab:q wet:wet x:k*k*A.x+2*k*t*B.x+t*t*C.x y:k*k*A.y+2*k*t*B.y+t*t*C.y w:k*k*A.w+2*k*t*B.w+t*t*C.w];d+=step;}
        left=d-L;i++;
    }
    if(done)[self lift:q];
}
// 缩小了画的时候，细线至少留两个像素宽，远处的小旗才认得出
-(double)half:(CrestCloth*)q{return fmax(size/2*it->z,.9*1024/q->n);}
-(void)dab:(CrestCloth*)q wet:(CGContextRef)wet x:(double)x y:(double)y w:(double)w{
    const double ox=lx,oy=ly;const int had=hasLast;lx=x;ly=y;hasLast=1;if(!had){s=0;return;}
    CGContextRef c=q->c;const double vx=x-ox,vy=y-oy,l=hypot(vx,vy)?:1,ex=flat?.34:.2;if(!hasDir){dx=vx/l;dy=vy/l;hasDir=1;}
    double a=dx+(vx/l-dx)*ex,b=dy+(vy/l-dy)*ex;const double m=hypot(a,b);if(m<.05){a=vx/l;b=vy/l;}else{a/=m;b/=m;}dx=a;dy=b;s+=l;
    if(it->k=='e'){[self wipe:q x:x y:y ox:ox oy:oy];return;}
    const uint8_t *rgb=CREST_DYE[it->c];const double R=[self half:q],grow=flat?1:mix(.42,1,unit(s/(R*1.5))),W=R*grow*mix(1,w,flat?.3:.75),age=s/run;const int core=age<.36,first=!went;went=1;
    if(core){
        if(flat)[self bar:c ink:rgb ox:ox oy:oy x:x y:y a:a b:b w:W*.9*unit((.36-age)/.12)];
        else{CGContextSetLineCap(c,kCGLineCapRound);CGContextSetLineWidth(c,W*1.55);CGContextMoveToPoint(c,ox,oy);CGContextAddLineToPoint(c,x,y);dyed(c,rgb,1,1,1);}
    }
    if(wet){CGContextSetLineCap(wet,kCGLineCapRound);CGContextSetLineWidth(wet,W*1.75);CGContextMoveToPoint(wet,ox,oy);CGContextAddLineToPoint(wet,x,y);grey(wet,1,unit(1.15-age*1.6),1);}
    for(int j=0;j<n;j++){Hair *g=h+j;const double px=g->x,py=g->y,u=g->u*W,v=g->v*W,k=flat?1:.9;g->x=x-b*u-a*v*k;g->y=y+a*u-b*v*k;if(first)continue;
        const double dry=unit((age-.30)/(.70*g->ink)),f=sin(s*.031+g->ph)*.5+sin(s*.0131+g->ph*3.1)*.5;if(dry>0&&f<dry*2.3-1.15)continue;
        const double al=unit(1.05-dry*.72),e=al<.995?.3/(hypot(g->x-px,g->y-py)?:1):0;
        CGContextSetLineWidth(c,fmax(.8,2*W/n*(flat?1.25:2.1)*g->w*(1-dry*.35)*(dry>0?.16+.84*unit((f-dry*2.3+1.15)/.42):1)));
        CGContextSetLineCap(c,e?kCGLineCapButt:kCGLineCapRound);CGContextMoveToPoint(c,px-(g->x-px)*e,py-(g->y-py)*e);CGContextAddLineToPoint(c,g->x,g->y);dyed(c,rgb,1+g->tone,al,1);}
}
-(void)bar:(CGContextRef)c ink:(const uint8_t*)rgb ox:(double)ox oy:(double)oy x:(double)x y:(double)y a:(double)a b:(double)b w:(double)W{
    double o[4]={ox-b*W,oy+a*W,ox+b*W,oy-a*W};const double e[4]={x-b*W,y+a*W,x+b*W,y-a*W};if(hasEdge)memcpy(o,edge,sizeof o);
    CGContextSetLineCap(c,kCGLineCapButt);CGContextSetLineWidth(c,1.5);
    for(int pass=0;pass<2;pass++){CGContextMoveToPoint(c,o[0],o[1]);CGContextAddLineToPoint(c,e[0],e[1]);CGContextAddLineToPoint(c,e[2],e[3]);CGContextAddLineToPoint(c,o[2],o[3]);CGContextClosePath(c);dyed(c,rgb,1,1,pass);}
    memcpy(edge,e,sizeof edge);hasEdge=1;
}
// 抬笔：圆笔收一个尖；只点了一下就留一个墨点
-(void)lift:(CrestCloth*)q{
    if(it->k=='e'||!hasLast)return;CGContextRef c=q->c;const double x=lx,y=ly,R=[self half:q];const uint8_t *rgb=CREST_DYE[it->c];
    if(s<R*.7){uint32_t r=it->e+7;for(int j=0;j<=22;j++){const double a=j/22.*TAU,k=1+(crest_rnd(&r)-.5)*.13,X=x+cos(a)*R*(flat?1:.72)*k,Y=y+sin(a)*R*(flat?.42:.72)*k;if(j)CGContextAddLineToPoint(c,X,Y);else CGContextMoveToPoint(c,X,Y);}dyed(c,rgb,1,.95,0);return;}
    if(flat||!hasDir)return;
    const double w=it.dot[it.dots-1].w,W=R*mix(1,w,.75),a=dx,d=dy,l=W*(1.5+w*.5),age=s/run,dry=unit((age-.30)/.7),X=x+a*l,Y=y+d*l;
    for(int j=0;j<n;j++){const Hair *g=h+j;if(dry>.5&&g->ink<.9)continue;
        const double z=fmax(1.3,2*W/n*2.1*g->w*(1-dry*.35))/2,mx=(g->x+X)/2+(g->x-x)*.26,my=(g->y+Y)/2+(g->y-y)*.26;
        CGContextMoveToPoint(c,g->x-d*z,g->y+a*z);CGContextAddQuadCurveToPoint(c,mx-d*z*.8,my+a*z*.8,X,Y);CGContextAddQuadCurveToPoint(c,mx+d*z*.8,my-a*z*.8,g->x+d*z,g->y-a*z);CGContextAddArc(c,g->x,g->y,z,0,TAU,0);dyed(c,rgb,1+g->tone,unit(1.05-dry*.72),0);}
    if(dry<=.1){CGContextMoveToPoint(c,x-d*W*.7,y+a*W*.7);CGContextAddQuadCurveToPoint(c,x+a*l*.5-d*W*.5,y+d*l*.5+a*W*.5,X,Y);CGContextAddQuadCurveToPoint(c,x+a*l*.5+d*W*.5,y+d*l*.5-a*W*.5,x+d*W*.7,y-a*W*.7);dyed(c,rgb,1,1,0);}
}
// 湿布：一团不规则的布，压着抹过去
-(void)wipe:(CrestCloth*)q x:(double)x y:(double)y ox:(double)ox oy:(double)oy{
    CGContextRef c=q->c;const double R=RAG.size/2*it->z;CGContextSaveGState(c);CGContextSetBlendMode(c,kCGBlendModeDestinationOut);
    CGContextSetLineCap(c,kCGLineCapRound);CGContextSetLineWidth(c,R*1.36);CGContextMoveToPoint(c,ox,oy);CGContextAddLineToPoint(c,x,y);grey(c,0,.96,1);
    for(int j=0;j<n;j++){const double k=1+sin(s*.02+h[j].ph)*.10,u=h[j].u*R*.74*k,v=h[j].v*R*.74*k;CGContextAddArc(c,x+u,y+v,R*.36*h[j].w,0,TAU,0);grey(c,0,.55,0);}CGContextRestoreGState(c);
}
@end
// ---------- 花样：漏版扑上去的颜料，边上略积一圈，中间匀而不死 ----------
CGImageRef crest_pounce(void){
    static CGImageRef made;static dispatch_once_t once;dispatch_once(&once,^{
        CGContextRef c=sheet(512);CGContextScaleCTM(c,2,2);uint32_t r=41;CGContextSetGrayFillColor(c,0,.90);CGContextFillRect(c,CGRectMake(0,0,512,512));CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();
        for(int i=0;i<900;i++){const double x=crest_rnd(&r)*512,y=crest_rnd(&r)*512,R=9+crest_rnd(&r)*26,a=.10+crest_rnd(&r)*.22;const CGFloat v[8]={0,0,0,a,0,0,0,0};CGGradientRef g=CGGradientCreateWithColorComponents(s,v,NULL,2);
            CGContextSaveGState(c);CGContextClipToRect(c,CGRectMake(x-R,y-R,R*2,R*2));CGContextDrawRadialGradient(c,g,CGPointMake(x,y),0,CGPointMake(x,y),R,0);CGContextRestoreGState(c);CGGradientRelease(g);}
        CGColorSpaceRelease(s);made=CGBitmapContextCreateImage(c);CGContextRelease(c);});return made;
}
static void place(CGContextRef c,const CrestItem *d){CGContextTranslateCTM(c,d->x,d->y);CGContextRotateCTM(c,d->r);CGContextScaleCTM(c,d->s*(d->f?-1:1),d->s);}   // 花样自己的坐标：−500…500
static void within(CGContextRef t,void (^draw)(void)){     // 只留下画到的地方：外面也要清掉，得整张一起合
    CGContextSaveGState(t);CGContextSetBlendMode(t,kCGBlendModeDestinationIn);CGContextBeginTransparencyLayer(t,NULL);CGContextSetBlendMode(t,kCGBlendModeNormal);draw();CGContextEndTransparencyLayer(t);CGContextRestoreGState(t);
}
void crest_stencil(CrestCloth *q,CrestItem *d,double grow){
    CGContextRef t=q->tmp;const uint8_t *rgb=CREST_DYE[d->c];CGPathRef path=crest_plate(d->plate);
    CGContextSaveGState(t);CGContextSetBlendMode(t,kCGBlendModeCopy);lay(t,crest_pounce(),ALL);CGContextSetBlendMode(t,kCGBlendModeSourceIn);CGContextAddRect(t,ALL);dyed(t,rgb,1,1,0);CGContextRestoreGState(t);
    within(t,^{place(t,d);CGContextTranslateCTM(t,-500,-500);CGContextSetGrayFillColor(t,0,1);CGContextAddPath(t,path);CGContextEOFillPath(t);});
    CGContextSaveGState(t);CGContextSetBlendMode(t,kCGBlendModeSourceAtop);place(t,d);CGContextTranslateCTM(t,-500,-500);CGContextSetLineWidth(t,13);CGContextAddPath(t,path);dyed(t,rgb,.62,.30,1);CGContextRestoreGState(t);
    for(CrestItem *w in d->w){CGContextSaveGState(t);place(t,d);CrestCloth u={t,NULL,q->n};[[[CrestPen alloc]initWith:w] feed:&u wet:NULL done:YES];CGContextRestoreGState(t);}
    if(grow<1)within(t,^{CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();const CGFloat v[8]={0,0,0,1,0,0,0,0},at[2]={.72,1};CGGradientRef g=CGGradientCreateWithColorComponents(s,v,at,2);const CGPoint o={d->x,d->y};
        CGContextDrawRadialGradient(t,g,o,0,o,760*d->s*grow*1.25+1,kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);CGGradientRelease(g);CGColorSpaceRelease(s);});
    CGImageRef m=CGBitmapContextCreateImage(t);lay(q->c,m,ALL);CGImageRelease(m);
}
// 对折一印：干净的那半边印上反过来的另半边
static void foldOver(CrestCloth *q,int a,int from){
    crest_copy(q->tmp,q->c);CGImageRef m=CGBitmapContextCreateImage(q->tmp);CGContextRef c=q->c;const double h=512,at=from<0?h:0;const CGRect r=a?CGRectMake(0,at,1024,h):CGRectMake(at,0,h,1024);
    CGContextSaveGState(c);CGContextClipToRect(c,r);CGContextClearRect(c,r);if(a){CGContextTranslateCTM(c,0,1024);CGContextScaleCTM(c,1,-1);}else{CGContextTranslateCTM(c,1024,0);CGContextScaleCTM(c,-1,1);}lay(c,m,ALL);CGContextRestoreGState(c);CGImageRelease(m);
}
void crest_add(CrestCloth *q,CrestItem *it,CGContextRef wet){@autoreleasepool{
    if(it->k=='s'||it->k=='e')[[[CrestPen alloc]initWith:it] feed:q wet:wet done:YES];
    else if(it->k=='d')crest_stencil(q,it,1);
    else if(it->k=='p'){int g;uint8_t *m=tileOpen(it->map.bytes,it->map.length,&g);if(m)tileShow(m,g,CREST_DYE,CGBitmapContextGetData(q->c),CGBitmapContextGetBytesPerRow(q->c),q->n);free(m);}
    else if(it->k=='f')foldOver(q,it->a,it->o);
    else if(it->k=='m'){crest_copy(q->tmp,q->c);CGImageRef m=CGBitmapContextCreateImage(q->tmp);CGContextClearRect(q->c,ALL);lay(q->c,m,CGRectOffset(ALL,it->x,it->y));CGImageRelease(m);}
}}
NSData *crest_tile(CGContextRef c,size_t most){
    static const int TRY[8][2]={{256,0},{256,1},{256,2},{208,1},{176,1},{144,1},{112,1},{64,2}};uint8_t *m=malloc(TILE*TILE);NSData *to=nil;
    for(int i=0;i<8&&!to;i++){const int g=TRY[i][0];tileSee(CGBitmapContextGetData(c),CGBitmapContextGetBytesPerRow(c),(int)CGBitmapContextGetWidth(c),CREST_DYE,m,g);for(int k=0;k<TRY[i][1];k++)tileCalm(m,g);size_t n;uint8_t *b=tilePack(m,g,&n);if(n<=most)to=[NSData dataWithBytes:b length:n];free(b);}free(m);return to;
}
void crest_render(CrestCloth *q,NSArray<CrestItem*> *items){CGContextClearRect(q->c,ALL);for(CrestItem *t in items)crest_add(q,t,NULL);}
// ---------- 颜料和布太近时镶的细边 ----------
// 旗帜的老规矩：两块颜色太近，中间隔一道浅的或深的。只镶在布上，不盖别的颜料。宽 15（画布 1024），和 crest.metal 的 rimmed 一样
enum{RIM=15};
static int nearOf(const uint8_t *q,unsigned dyes){             // 这一点是不是这几种颜料
    const int a=q[3];if(a<128)return 0;for(int d=0;d<CREST_DYES;d++)if(dyes>>d&1){int s=0;for(int k=0;k<3;k++){const int v=q[k]*255/a-CREST_DYE[d][k];s+=v*v;}if(s<34*34)return 1;}return 0;
}
uint8_t *crest_rim(CGContextRef c,unsigned dyes){
    const int n=(int)CGBitmapContextGetWidth(c);const size_t row=CGBitmapContextGetBytesPerRow(c);const uint8_t *p=CGBitmapContextGetData(c);int *d=malloc(sizeof(int)*n*n),some=0;
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){const int is=nearOf(p+y*row+x*4,dyes);d[y*n+x]=is?0:1<<20;some|=is;}if(!some){free(d);return NULL;}uint8_t *o=malloc((size_t)n*n);
    // 离最近的那点颜料多远，来回两趟扫出来（直走 5、斜走 7、跳马 11）
    static const int S[8][3]={{-1,0,5},{0,-1,5},{-1,-1,7},{1,-1,7},{-2,-1,11},{2,-1,11},{-1,-2,11},{1,-2,11}};
    for(int f=1;f>-2;f-=2)for(int j=0;j<n;j++)for(int i=0;i<n;i++){const int y=f>0?j:n-1-j,x=f>0?i:n-1-i;int *a=d+y*n+x;for(int s=0;s<8;s++){const int u=x+S[s][0]*f,v=y+S[s][1]*f;if(u>=0&&v>=0&&u<n&&v<n)*a=MIN(*a,d[v*n+u]+S[s][2]);}}
    const double r=RIM*n/1024.+.5;for(int i=0;i<n*n;i++)o[i]=255*unit(r-d[i]/5.);free(d);return o;
}
void crest_under(CGContextRef c,const uint8_t *rim,int dark){
    static const uint8_t RGB[2][3]={{237,224,194},{92,64,43}};const uint8_t *to=RGB[dark!=0];const int n=(int)CGBitmapContextGetWidth(c);const size_t row=CGBitmapContextGetBytesPerRow(c);uint8_t *p=CGBitmapContextGetData(c);
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){uint8_t *q=p+y*row+x*4;const int k=rim[y*n+x]*(255-q[3])/255;if(k){for(int j=0;j<3;j++)q[j]+=to[j]*k/255;q[3]+=k;}}
}
// ---------- 画好的那一套 ----------
// 一枚从 1024 到 16 七级，压着留最近一枚；存档夹旁边的 crest.made/ 里另存几枚，重开游戏直接拿。只认画了什么，布色、镶边、针脚不管，那些是印的时候才加的。
// 这一份丢了、坏了只是重画一回：不进存档，不跟存档一起提交，写不成也不碍存档的事
enum{MADE=1,STEPS=7,SHELF=12};                             // MADE：画法改了，画出来不一样了，就加一，旧的自己作废；SHELF：盘上最多留几枚
typedef struct{char tag[4];uint32_t made,size[STEPS];uint8_t sum[32];}MadeHead;
static NSData *madeKey,*madePix[STEPS];static os_unfair_lock madeLock=OS_UNFAIR_LOCK_INIT;
static int stepOf(int n){for(int k=0;k<STEPS;k++)if(CREST_SIZE>>k==n)return k;return -1;}
NSData *crest_key(NSArray<CrestItem*> *items){static const CrestDress none;return items.count?crest_write(items,&none,0):nil;}
static void sumOf(NSData *key,const void *p,size_t n,uint8_t *to){CC_SHA256_CTX c;CC_SHA256_Init(&c);CC_SHA256_Update(&c,key.bytes,(CC_LONG)key.length);CC_SHA256_Update(&c,p,(CC_LONG)n);CC_SHA256_Final(to,&c);}
static int madeDir(char *f,size_t n){const char *save=getenv("DM_SAVE");if(!save||!*save)return 0;snprintf(f,n,"%s",save);char *cut=strrchr(f,'/');if(!cut)return 0;snprintf(cut,n-(cut-f),"/crest.made");return 1;}
static int madePath(NSData *key,char *f,size_t n){char d[1040];uint8_t h[32];if(!madeDir(d,sizeof d))return 0;sumOf(key,"",0,h);int k=snprintf(f,n,"%s/",d);for(int i=0;i<8;i++)k+=snprintf(f+k,n-k,"%02x",h[i]);snprintf(f+k,n-k,".made");return 1;}
static void fetch(NSData *key){@autoreleasepool{           // 从盘上拿整套；对不上的当场删掉，当没有
    char f[1100];if(!madePath(key,f,sizeof f))return;NSData *d=[NSData dataWithContentsOfFile:@(f)];if(!d)return;MadeHead h;const uint8_t *p=d.bytes;uint8_t sum[32];size_t at=sizeof h;int ok=d.length>sizeof h;
    if(ok){memcpy(&h,p,sizeof h);ok=!memcmp(h.tag,"CRSM",4)&&h.made==MADE;for(int k=0;k<STEPS&&ok;k++)ok=h.size[k]>0&&h.size[k]<=d.length,at+=h.size[k];ok=ok&&at==d.length;if(ok){sumOf(key,p+sizeof h,d.length-sizeof h,sum);ok=!memcmp(sum,h.sum,32);}}
    if(!ok){fprintf(stderr,"[纹章] 盘上画好的那份对不上，删掉重画\n");unlink(f);return;}
    os_unfair_lock_lock(&madeLock);madeKey=key;at=sizeof h;for(int k=0;k<STEPS;k++){madePix[k]=[d subdataWithRange:NSMakeRange(at,h.size[k])];at+=h.size[k];}os_unfair_lock_unlock(&madeLock);
}}
void crest_shelve(NSData *key){@autoreleasepool{           // 七级齐了就存盘；盘上已经有的不重写
    char f[1100],t[1110],d[1040],b[1300],last[1300];NSData *pix[STEPS];os_unfair_lock_lock(&madeLock);int ok=key&&[madeKey isEqualToData:key];for(int k=0;k<STEPS;k++){pix[k]=madePix[k];ok=ok&&pix[k];}os_unfair_lock_unlock(&madeLock);
    if(!ok||dm_fs_save_sealed()||!madePath(key,f,sizeof f)||!access(f,F_OK)||!madeDir(d,sizeof d))return;if(mkdir(d,0755)&&errno!=EEXIST){fprintf(stderr,"[纹章] 放画好那份的夹子建不出来 errno=%d\n",errno);return;}
    MadeHead h={{'C','R','S','M'},MADE};NSMutableData *all=[NSMutableData data];for(int k=0;k<STEPS;k++){h.size[k]=(uint32_t)pix[k].length;[all appendData:pix[k]];}sumOf(key,all.bytes,all.length,h.sum);
    snprintf(t,sizeof t,"%s.new",f);FILE *q=fopen(t,"wb");ok=q&&fwrite(&h,1,sizeof h,q)==sizeof h&&fwrite(all.bytes,1,all.length,q)==all.length;if(q&&fclose(q))ok=0;if(!ok||rename(t,f)){unlink(t);fprintf(stderr,"[纹章] 画好的那份没存成\n");return;}
    for(;;){int n=0;time_t old=0;DIR *o=opendir(d);if(!o)return;for(struct dirent *e;(e=readdir(o));){const size_t l=strlen(e->d_name);struct stat s;if(l<5||strcmp(e->d_name+l-5,".made"))continue;snprintf(b,sizeof b,"%s/%s",d,e->d_name);if(stat(b,&s))continue;if(!n++||s.st_mtime<old)old=s.st_mtime,strcpy(last,b);}closedir(o);if(n<=SHELF||unlink(last))return;}
}}
BOOL crest_made(CrestCloth *q,NSData *key){@autoreleasepool{
    const int k=stepOf(q->n);if(k<0||!key)return NO;NSData *z=nil;for(int i=0;i<2&&!z;i++){if(i)fetch(key);os_unfair_lock_lock(&madeLock);if([madeKey isEqualToData:key])z=madePix[k],i=1;os_unfair_lock_unlock(&madeLock);}
    const size_t n=(size_t)q->n*q->n*4;return z&&compression_decode_buffer(CGBitmapContextGetData(q->c),n,z.bytes,z.length,NULL,COMPRESSION_LZ4)==n;}}
void crest_bake(CrestCloth *q,NSData *key){@autoreleasepool{
    const int k=stepOf(q->n);if(k<0||!key)return;const size_t n=(size_t)q->n*q->n*4,most=n+n/64+64;void *o=malloc(most);if(!o)return;const size_t m=compression_encode_buffer(o,most,CGBitmapContextGetData(q->c),n,NULL,COMPRESSION_LZ4);NSData *z=m?[NSData dataWithBytes:o length:m]:nil;free(o);if(!z)return;
    os_unfair_lock_lock(&madeLock);if(![madeKey isEqualToData:key]){madeKey=key;for(int i=0;i<STEPS;i++)madePix[i]=nil;}madePix[k]=z;os_unfair_lock_unlock(&madeLock);}}
// 大的画好了，小一半的直接两两相并：和重画的一样。只有最细的那支笔粗得过小图上的下限（half: 里那个 .9）才行，不然细线会丢，得照笔画重画
int crest_whole(NSData *key){for(int i=0;i<2;i++){if(i)fetch(key);os_unfair_lock_lock(&madeLock);int ok=key&&[madeKey isEqualToData:key];for(int k=0;k<STEPS;k++)ok=ok&&madePix[k];os_unfair_lock_unlock(&madeLock);if(ok)return 1;}return 0;}
BOOL crest_halve(CrestCloth *to,CrestCloth *from,NSArray<CrestItem*> *items){
    double least=1e9;for(CrestItem *t in items){if(t->k=='s')least=fmin(least,BRUSH[t->b].size/2*t->z);for(CrestItem *u in t->w)least=fmin(least,RAG.size/2*u->z);}if(from->n!=to->n*2||least<.9*1024/to->n)return NO;
    const uint8_t *s=CGBitmapContextGetData(from->c);uint8_t *d=CGBitmapContextGetData(to->c);const size_t a=CGBitmapContextGetBytesPerRow(from->c),b=CGBitmapContextGetBytesPerRow(to->c);for(int y=0;y<to->n;y++){const uint8_t *p=s+2*y*a,*r=p+a;uint8_t *o=d+y*b;for(int x=0;x<to->n*4;x++){const int i=x/4*8+x%4;o[x]=(p[i]+p[i+4]+r[i]+r[i+4]+2)/4;}}return YES;}
// 正画着的那一张：每隔一会儿抄一份出来，画架照着往布上显，像有人在补画
static CrestCloth part;static NSData *partKey;static unsigned partAt;static os_unfair_lock partLock=OS_UNFAIR_LOCK_INIT;
unsigned crest_peek(CrestCloth *q,NSData *key,unsigned seen){os_unfair_lock_lock(&partLock);if(part.c&&q->n==part.n&&partAt!=seen&&[partKey isEqualToData:key]){memcpy(CGBitmapContextGetData(q->c),CGBitmapContextGetData(part.c),(size_t)part.n*part.n*4);seen=partAt;}os_unfair_lock_unlock(&partLock);return seen;}
void crest_paint(CrestCloth *q,NSArray<CrestItem*> *items,NSData *key){
    if(q->n!=CREST_SIZE||!key){crest_render(q,items);return;}static pthread_mutex_t gate=PTHREAD_MUTEX_INITIALIZER;pthread_mutex_lock(&gate);
    if(!crest_made(q,key)){CrestCloth p=crest_cloth(q->n);double last=0;os_unfair_lock_lock(&partLock);part=p;partKey=key;os_unfair_lock_unlock(&partLock);CGContextClearRect(q->c,ALL);
        for(CrestItem *t in items){crest_add(q,t,NULL);const double now=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1e6;if(now-last<60)continue;last=now;os_unfair_lock_lock(&partLock);memcpy(CGBitmapContextGetData(p.c),CGBitmapContextGetData(q->c),(size_t)q->n*q->n*4);partAt++;os_unfair_lock_unlock(&partLock);}
        os_unfair_lock_lock(&partLock);part=(CrestCloth){0};partKey=nil;os_unfair_lock_unlock(&partLock);crest_uncloth(&p);crest_bake(q,key);}
    pthread_mutex_unlock(&gate);}
