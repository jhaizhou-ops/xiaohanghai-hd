// 小屏情报牌怎么画（tight.h）。内容和大牌一样不少，只是排得紧：日期、景气、金币在上面的匾额里，发展度那一行、占有率三行、特产五格都在。
#include "tight.h"
static LBPanel tgP;static LBStrip tgS;static float tgK;static int tgW,tgH,tgVer;static uint8_t *tgPix;
static void tightHead(NSString *s,CGFloat x,CGFloat y,CGFloat x2){CGFloat w=text(s,x,y,KAI,18,HEX(0x5b3a1e,1),L_);rule(x+w+10,y-6,x2,y-6,HEX(0x8a6030,.5),1);}
static void tightBody(const LBPanel *p){
    const LBTown *t=&p->t;const CGFloat x=26,x2=374;CGFloat y=66;
    CGFloat w=MAX(widthOf(zh(t->typeName),KAI,18),widthOf(geo(p->x,p->y),KAI,18));
    fit(zh(t->name),x,y+42,BRUSH,42,INK,L_,x2-x-w-12);text(zh(t->typeName),x2,y+24,KAI,18,SEPIA,R_);text(geo(p->x,p->y),x2,y+46,KAI,18,SEPIA,R_);y+=56;
    rule(x,y,x2,y,HEX(0x8a6030,.45),1);
    NSString *K[3]={@"发展度",@"武装度",@"疲劳"};const int v[3]={t->dev,t->arms,p->tired};
    for(int k=0;k<3;k++){const CGFloat a=x+(x2-x)*k/3,c=a+(x2-x)/6;text(K[k],c,y+47,KAI,18,SEPIA,C_);
        if(k<2&&!p->full)text(@"？",c,y+26,KAI,24,fade(SEPIA,.8),C_);else text(F(@"%d",v[k]),c,y+27,NUM,26,k==2&&p->tired>=50?WINE:INK,C_);
        if(k)rule(a,y+10,a,y+44,HEX(0x8a6030,.3),1);}
    y+=54;
    const int known=p->full||p->fleet;tightHead(@"占有率",x,y+20,x2);y+=28;
    for(int k=0;!known&&k<3;k++){text(@"？",x,y+k*38+23,KAI,20,fade(SEPIA,.8),L_);meter(x,y+k*38+30,x2-x,4,0,0,INK,HEX(0x5b3a1e,.18));}
    // 有货流行时，占有率那三行的地方分几行给它，排不下就收行距、省掉底下那道条
    int any=0,has=0;for(int k=0;known&&k<3;k++)has+=t->share[k]!=0;const int rows=MAX(1,has)+p->nVogue;const CGFloat gap=MIN(38,116./rows);const int bars=gap>=34;const CGFloat low=MIN(23,gap-4);
    for(int k=0;known&&k<3;k++)if(t->share[k]){Ink c=whose(t->tone[k],INK);CGFloat f=0;const CGFloat r=y+any*gap;any++;
        if(p->flags[k]){f=54;flag(x2-112,r+low+1,c,.5);text(F(@"×%d",p->flags[k]),x2-92,r+low-1,NUM,18,SEPIA,L_);}
        fit(zh(t->who[k]),x,r+low,KAI,20,c,L_,x2-x-62-f);text(F(@"%d%%",t->share[k]),x2,r+low,NUM,22,c,R_);
        if(bars)meter(x,r+30,x2-x,4,t->share[k]/100.,0,whose(t->tone[k],OCHRE),HEX(0x5b3a1e,.18));}
    if(known&&!any)text(@"还没有商会占有份额",x,y+24,KAI,18,SEPIA,L_);
    for(int k=0;k<p->nVogue;k++){const LBVogue *q=p->vogue+k;const CGFloat r=y+(MAX(1,has)+k)*gap;const CGRect tag=CGRectMake(x,r+low-18,42,21);box(tag,3,WINE);text(@"流行",CGRectGetMidX(tag),r+low-1,KAI,17,CREAM,C_);
        const CGFloat w=text(F(@"还有 %d 天",MAX(1,q->days)),x2,r+low-1,KAI,18,SEPIA,R_);NSString *s=q->up?F(@"%@ %d%%",q->fall?@"回落到涨":@"涨",q->up):q->fall?@"落回原价":@"还没涨价";const CGFloat v=widthOf(s,KAI,18);text(s,x2-w-12,r+low-1,KAI,18,INK,R_);fit(zh(q->name),x+50,r+low-1,KAI,20,WINE,L_,x2-w-v-24-x-50);}
    y+=118;tightHead(p->fleet?@"舰队":@"特产",x,y+20,x2);y+=30;
    if(p->fleet){for(int k=0;k<p->nShips;k++){CGFloat a=x+(k%2)*178,b=y+k/2*36;hullOf(p->shipType[k],p->ship[k],CGRectMake(a,b,38,34));fit(zh(p->ship[k]),a+44,b+25,KAI,18,INK,L_,126);}return;}
    const CGFloat c=62,step=(x2-x-c)/4;int m=0;
    for(int k=0;k<5;k++)if(!known||t->special[k]<NOGOODS){CGRect r=CGRectMake(x+m*step,y,c,c);m++;
        if(!known){box(r,4,HEX(0x7d5526,.10));rim(r,4,HEX(0x7d5526,.45),1.2);text(@"？",CGRectGetMidX(r),CGRectGetMidY(r)+9,KAI,24,fade(SEPIA,.55),C_);continue;}
        const int hot=t->special[k]==p->hot;image(art(F(@"goods/%03d.jpg",t->special[k])),r);rim(r,4,hot?WINE:HEX(0x7d5526,1),hot?2.6:1.4);
        fit(zh(t->good[k]),CGRectGetMidX(r),y+c+20,KAI,18,hot?WINE:INK,C_,step-3);}
    if(!m)text(@"无",x,y+24,KAI,20,SEPIA,L_);
}
static void tightStrip(const LBStrip *p){
    plaque(CGRectMake(14,8,372,46),0);const CGFloat y=39;NSString *d=F(DATE_SAY,p->year,p->month,p->day);
    const CGFloat w=text(num(p->gold),364,y+1,NUM,23,GILT,R_),c=364-w-15,a=32+fit(d,32,y,KAI,19,CREAM,L_,c-18-32);coin(c,y-7,9);
    if(*p->mid&&c-9-a>36)fit(zh(p->mid),(a+c-9)/2,y,KAI,18,HEX(0xdcc79a,1),C_,c-9-a-8);
}
static void tightPaint(void){                              // 在画布线程上
    if(tgK<=0)return;
    const int w=lroundf(TIGHT_W*tgK),h=lroundf(TIGHT_H*tgK);CGContextRef keep=cx;CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();
    cx=CGBitmapContextCreate(NULL,w,h,8,w*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGContextTranslateCTM(cx,0,h);CGContextScaleCTM(cx,(CGFloat)w/TIGHT_W,-(CGFloat)h/TIGHT_H);CGContextSetShouldSmoothFonts(cx,false);
    const CGRect r=CGRectMake(12,46,376,TIGHT_H-54);CGContextSaveGState(cx);lift(5*tgK,8*tgK,.6);box(r,5,HEX(0xe8d3a4,1));CGContextRestoreGState(cx);hung(r);tightBody(&tgP);tightStrip(&tgS);CGContextFlush(cx);
    pthread_mutex_lock(&lbLock);if(w!=tgW||h!=tgH)tgPix=realloc(tgPix,w*h*4);tgW=w;tgH=h;memcpy(tgPix,CGBitmapContextGetData(cx),w*h*4);tgVer++;pthread_mutex_unlock(&lbLock);
    CGContextRelease(cx);CGColorSpaceRelease(s);cx=keep;
}
void lb_tight(float k){
    static float asked;if(asked==k)return;asked=k;
    dispatch_async(easel(),^{@autoreleasepool{tgK=k;tightPaint();if(k<=0){pthread_mutex_lock(&lbLock);free(tgPix);tgPix=NULL;tgW=tgH=0;pthread_mutex_unlock(&lbLock);}}});
}
int lb_tight_copy(int seen,int w,int h,void *to){
    int v=0;pthread_mutex_lock(&lbLock);if(tgPix&&w==tgW&&h==tgH&&tgVer!=seen){if(to)memcpy(to,tgPix,(size_t)w*h*4);v=tgVer;}pthread_mutex_unlock(&lbLock);return v;
}
int lb_digits(void *to){
    static uint8_t px[36*540*4];static _Atomic int done;static int asked;if(!asked){asked=1;dispatch_async(easel(),^{@autoreleasepool{CGContextRef keep=cx;const CGFloat was=tightK;CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();
        cx=CGBitmapContextCreate(px,36,540,8,144,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGContextTranslateCTM(cx,0,540);CGContextScaleCTM(cx,1,-1);CGContextSetShouldSmoothFonts(cx,false);tightK=1;for(int i=0;i<9;i++)text(F(@"%d",i+1),18,39+60*i,KAI,26,HEX(0xe9d3a0,.78),C_);CGContextRelease(cx);cx=keep;tightK=was;CGColorSpaceRelease(s);atomic_store(&done,1);}});}
    if(!atomic_load(&done))return 0;memcpy(to,px,sizeof px);return 1;
}
int lb_caps(void *to){
    static uint8_t px[60*240*4];static _Atomic int done;static int asked;if(!asked){asked=1;dispatch_async(easel(),^{@autoreleasepool{CGContextRef keep=cx;const CGFloat was=tightK;static const int A[4]={ACT_CHART,ACT_DECK,ACT_LOG,ACT_SET};CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();
        cx=CGBitmapContextCreate(px,60,240,8,240,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGContextTranslateCTM(cx,0,240);CGContextScaleCTM(cx,1,-1);CGContextSetShouldSmoothFonts(cx,false);tightK=1;for(int i=0;i<4;i++)cap(U(hand_word(A[i])),30,29+60*i,33,52);CGContextRelease(cx);cx=keep;tightK=was;CGColorSpaceRelease(s);atomic_store(&done,1);}});}
    if(!atomic_load(&done))return 0;memcpy(to,px,sizeof px);return 1;
}
