// 晒纹章、收纹章：一枚纹章压成一小段，印在图上的方块码里；收的时候原样摊开。由 table.m 包含一次，走查 qa/post.m 也用
// 一笔里最占地方的是一个个点：抹掉看不出来的（偏不过 eps，画布一共 1024），坐标和粗细取整，只记和上一个点差多少。
// 摊开时点要铺密（隔 6）：笔是照“两点中点之间走曲线”画的，点稀了拐弯处会被抹圆
#pragma once
#import "paint.h"
static const double POST_WIDE[3]={28,14,5};                 // 粗细差 1 当成偏了多远：半支笔的一半，粗细抖一点没有位置偏一点显眼；擦布照最宽的
enum{POST_CODES=4,POST_MOST=2550};                          // 一张图最多几块码；四块一共装得下多少字节
static const double POST_EPS[4]={.5,.9,1.4,2};               // 装不下就再抹粗一档；都装不下，存成一张小图（tile.h）
static void ptNum(NSMutableData *d,uint32_t v){do{uint8_t b=(v&127)|(v>127?128:0);[d appendBytes:&b length:1];v>>=7;}while(v);}
static void ptDiff(NSMutableData *d,int v){ptNum(d,((uint32_t)v<<1)^(uint32_t)(v>>31));}
typedef struct{const uint8_t *p,*end;int bad;}PostIn;
static uint32_t ptGet(PostIn *q){uint32_t v=0;for(int k=0;k<35;k+=7){if(q->p>=q->end){q->bad=1;return 0;}const uint8_t b=*q->p++;v|=(uint32_t)(b&127)<<k;if(!(b&128))return v;}q->bad=1;return 0;}
static int ptBack(PostIn *q){const uint32_t v=ptGet(q);return (int)(v>>1)^-(int)(v&1);}
static uint32_t ptSum(const uint8_t *p,size_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
static void ptThin(const CrestDot *p,uint8_t *keep,int n,double wide,double eps){      // 留哪几个点。自己摆一摞，不层层叫自己：一笔几万个点也不怕
    memset(keep,0,n);keep[0]=keep[n-1]=1;int *s=malloc(sizeof(int)*2*(n+1)),k=0;s[k++]=0;s[k++]=n-1;
    while(k){const int b=s[--k],a=s[--k];const double x=p[b].x-p[a].x,y=p[b].y-p[a].y,w=(p[b].w-p[a].w)*wide,l=x*x+y*y+w*w;double far=eps*eps;int at=-1;
        for(int i=a+1;i<b;i++){const double u=p[i].x-p[a].x,v=p[i].y-p[a].y,q=(p[i].w-p[a].w)*wide,t=l>0?fmax(0,fmin(1,(u*x+v*y+q*w)/l)):0,e=u-x*t,f=v-y*t,g=q-w*t,d=e*e+f*f+g*g;if(d>far)far=d,at=i;}
        if(at>0){keep[at]=1;s[k++]=a;s[k++]=at;s[k++]=at;s[k++]=b;}}
    free(s);
}
typedef struct{__unsafe_unretained NSMutableData *head,*x,*y,*w;double unit,eps;}PostOut;
static void ptDots(PostOut *o,CrestItem *t,double wide){
    const CrestDot *p=t.dot;const int n=t.dots;uint8_t *keep=malloc(n);ptThin(p,keep,n,wide,o->eps);int m=0,X=0,Y=0,W=0;for(int i=0;i<n;i++)m+=keep[i];ptNum(o->head,m);
    for(int i=0;i<n;i++)if(keep[i]){const int x=(int)lround(fmax(-4096,fmin(8192,p[i].x))/o->unit),y=(int)lround(fmax(-4096,fmin(8192,p[i].y))/o->unit),w=(int)lround(fmax(0,fmin(9,p[i].w))*20);ptDiff(o->x,x-X);ptDiff(o->y,y-Y);ptDiff(o->w,w-W);X=x;Y=y;W=w;}
    free(keep);
}
static NSData *crest_fold(NSArray<CrestItem*> *items,const CrestDress *d,double eps){
    NSMutableData *h=[NSMutableData data],*x=[NSMutableData data],*y=[NSMutableData data],*w=[NSMutableData data];const int unit=(int)fmax(1,round(eps*2));PostOut o={h,x,y,w,unit/4.,eps};      // 一格是画布的四分之几
    const uint8_t v[7]={1,unit,d->base,d->flag,d->edge,d->hem,d->lay};[h appendBytes:v length:7];ptNum(h,(uint32_t)items.count);
    for(CrestItem *t in items){const char k=t->k;[h appendBytes:&k length:1];
        if(k=='s'){const uint8_t b=t->b*16+t->c;[h appendBytes:&b length:1];ptNum(h,t->e);ptDots(&o,t,POST_WIDE[t->b]);}
        else if(k=='e'){ptNum(h,t->e);ptDots(&o,t,POST_WIDE[0]);}
        else if(k=='f'){const uint8_t b=t->a*2+(t->o>0);[h appendBytes:&b length:1];}
        else if(k=='m'){ptDiff(h,(int)lround(t->x*4));ptDiff(h,(int)lround(t->y*4));}
        else if(k=='d'){const uint8_t b[2]={t->plate,t->f*16+t->c};[h appendBytes:b length:2];ptNum(h,t->e);ptDiff(h,(int)lround(t->x*4));ptDiff(h,(int)lround(t->y*4));ptDiff(h,(int)lround(t->s*2000));ptDiff(h,(int)lround(t->r*2000));ptNum(h,(uint32_t)t->w.count);
            for(CrestItem *u in t->w){ptNum(h,u->e);ptNum(h,(uint32_t)lround(fmax(0,u->z)*200));ptDots(&o,u,POST_WIDE[0]*u->z);}}}
    const uint8_t kind=1;NSMutableData *all=[NSMutableData dataWithBytes:&kind length:1];ptNum(all,(uint32_t)h.length);ptNum(all,(uint32_t)x.length);ptNum(all,(uint32_t)y.length);[all appendData:h];[all appendData:x];[all appendData:y];[all appendData:w];const uint32_t c=ptSum(all.bytes,all.length);[all appendBytes:&c length:4];return all;
}
// 小图：头一个字节 2，布色、镶边五个，压着的小图，查错的四个。收来的小图上什么也没添的，原样再晒出去
static NSData *crest_photo(CGContextRef c,NSArray<CrestItem*> *items,const CrestDress *d){
    const uint8_t v[6]={2,d->base,d->flag,d->edge,d->hem,d->lay};NSData *m=items.count==1&&items[0]->k=='p'?items[0]->map:crest_tile(c,POST_MOST-10);NSMutableData *all=[NSMutableData dataWithBytes:v length:6];[all appendData:m];const uint32_t s=ptSum(all.bytes,all.length);[all appendBytes:&s length:4];return all;
}
static NSArray *ptPoints(PostIn *h,PostIn *x,PostIn *y,PostIn *w,double unit,int *left){
    const uint32_t n=ptGet(h);if(!n||n>200000)h->bad=1;NSMutableArray *a=[NSMutableArray array];double X=0,Y=0,W=0,px=0,py=0,pw=0;NSNumber *(^r)(double,double)=^(double v,double k){return @(round(v*k)/k);};
    for(uint32_t i=0;i<n&&!h->bad&&!x->bad&&!y->bad&&!w->bad;i++){X+=ptBack(x)*unit;Y+=ptBack(y)*unit;W+=ptBack(w)/20.;const double l=i?hypot(X-px,Y-py):0;const int m=l<4096*3?(int)fmax(1,ceil(l/6)):1;if((*left-=m)<0){h->bad=1;break;}
        for(int k=i?1:m;k<=m;k++){const double t=k/(double)m;[a addObject:@[r(px+(X-px)*(i?t:1),10),r(py+(Y-py)*(i?t:1),10),r(pw+(W-pw)*(i?t:1),100)]];}px=X;py=Y;pw=W;}
    return a;
}
static NSData *crest_unfold(NSData *all){                  // 摊回记录的写法（crest_parse 认的那种），不对就是 nil
    if(all.length<12)return nil;const uint8_t *b=all.bytes;uint32_t c;memcpy(&c,b+all.length-4,4);if(c!=ptSum(b,all.length-4))return nil;
    if(b[0]==2)return [NSJSONSerialization dataWithJSONObject:@{@"v":@1,@"seq":@0,@"items":@[@{@"k":@"p",@"d":[[all subdataWithRange:NSMakeRange(6,all.length-10)] base64EncodedStringWithOptions:0]}],@"base":@(b[1]),@"flag":@(b[2]),@"edge":@(b[3]),@"hem":@(b[4]),@"lay":@(b[5])} options:NSJSONWritingSortedKeys error:nil];
    if(b[0]!=1)return nil;PostIn q={b+1,b+all.length-4,0};const uint32_t nh=ptGet(&q),nx=ptGet(&q),ny=ptGet(&q);if(q.bad||(uint64_t)nh+nx+ny>(uint64_t)(q.end-q.p)||nh<8)return nil;PostIn h={q.p,q.p+nh,0},x={h.end,h.end+nx,0},y={x.end,x.end+ny,0},w={y.end,q.end,0};
    const uint8_t *v=h.p;h.p+=7;if(v[0]!=1||!v[1])return nil;const double unit=v[1]/4.;const uint32_t n=ptGet(&h);int left=400000;NSMutableArray *to=[NSMutableArray array];uint8_t (^one)(PostIn*)=^uint8_t(PostIn *p){if(p->p<p->end)return *p->p++;p->bad=1;return 0;};
    for(uint32_t i=0;i<n&&!h.bad;i++){const char k=one(&h);
        if(k=='s'){const int o=one(&h);const uint32_t e=ptGet(&h);[to addObject:@{@"k":@"s",@"b":@(o>>4),@"c":@(o&15),@"e":@(e),@"p":ptPoints(&h,&x,&y,&w,unit,&left)}];}
        else if(k=='e'){const uint32_t e=ptGet(&h);[to addObject:@{@"k":@"e",@"e":@(e),@"p":ptPoints(&h,&x,&y,&w,unit,&left)}];}
        else if(k=='f'){const int o=one(&h);[to addObject:@{@"k":@"f",@"a":@(o>>1&1),@"o":@(o&1?1:-1)}];}
        else if(k=='m'){const int a=ptBack(&h),b_=ptBack(&h);[to addObject:@{@"k":@"m",@"x":@(a/4.),@"y":@(b_/4.)}];}
        else if(k=='d'){const int g=one(&h),o=one(&h);const uint32_t e=ptGet(&h);const int a=ptBack(&h),b_=ptBack(&h),s=ptBack(&h),r=ptBack(&h);const uint32_t m=ptGet(&h);if(g>=CREST_PLATES){h.bad=1;break;}NSMutableArray *u=[NSMutableArray array];
            for(uint32_t j=0;j<m&&!h.bad;j++){const uint32_t f=ptGet(&h),z=ptGet(&h);[u addObject:@{@"e":@(f),@"z":@(z/200.),@"p":ptPoints(&h,&x,&y,&w,unit,&left)}];}
            [to addObject:@{@"k":@"d",@"n":@(CREST_PLATE[g]),@"x":@(a/4.),@"y":@(b_/4.),@"s":@(s/2000.),@"r":@(r/2000.),@"f":@(o>>4&1),@"c":@(o&15),@"e":@(e),@"w":u}];}
        else h.bad=1;}
    if(h.bad||x.bad||y.bad||w.bad||!to.count)return nil;
    return [NSJSONSerialization dataWithJSONObject:@{@"v":@1,@"seq":@0,@"items":to,@"base":@(v[2]),@"flag":@(v[3]),@"edge":@(v[4]),@"hem":@(v[5]),@"lay":@(v[6])} options:NSJSONWritingSortedKeys error:nil];
}
// 压成几块码：笔画装得下就存笔画，装不下、或者本来就是收来的小图，存小图。c：画好的画布（1024）。还回几块，记下存的是什么
extern int share_codes(const void *d,size_t n,CGImageRef *to,int most);
static int crest_post(NSArray<CrestItem*> *items,const CrestDress *d,CGContextRef c,CGImageRef *to,NSData *__strong *was){
    int lines=1,k=0;for(CrestItem *t in items)lines&=t->k!='p';NSData *f=nil;for(int i=0;i<4&&!k&&lines;i++)f=crest_fold(items,d,POST_EPS[i]),k=share_codes(f.bytes,f.length,to,POST_CODES);if(!k)f=crest_photo(c,items,d),k=share_codes(f.bytes,f.length,to,POST_CODES);if(was)*was=f;return k;
}
