// 城镇右侧的情报牌：不是单独的窗口，画好后在贴图那一步换掉原来的两张，层级和遮挡仍由游戏管。
_Atomic int lbPanelVer[2];                                 // 牌、日期条
_Atomic int lbPanelTall;                                   // 牌的木框下沿在第几行（画布单位，整张 936）：占有率有几家就有几行，牌有长有短，底下挂的遗迹、教堂、城门跟着它走
static void flag(CGFloat x,CGFloat y,Ink c,CGFloat k){      // 小旗：竿脚落在标记上
    CGContextSaveGState(cx);lift(2,5,.6);rule(x,y,x,y-34*k,HEX(0x2e1c10,1),3*k);CGContextBeginPath(cx);CGContextMoveToPoint(cx,x,y-34*k);CGContextAddCurveToPoint(cx,x+9*k,y-40*k,x+16*k,y-28*k,x+27*k,y-33*k);CGContextAddLineToPoint(cx,x+22*k,y-25*k);CGContextAddLineToPoint(cx,x+27*k,y-17*k);CGContextAddCurveToPoint(cx,x+16*k,y-12*k,x+9*k,y-24*k,x,y-18*k);CGContextClosePath(cx);fill(c);CGContextFillPath(cx);CGContextRestoreGState(cx);
    rule(x,y,x,y-34*k,HEX(0x2e1c10,1),2.4*k);
}
static uint8_t *pnPix[2];static int pnW[2],pnH[2];static const int PN[2][2]={{708,936},{700,88}};      // 画布单位；选 4K 时像素更多
void lb_panel_lend(int part,void (^use)(const void *px,int w,int h)){pthread_mutex_lock(&lbLock);if(pnPix[part])use(pnPix[part],pnW[part],pnH[part]);pthread_mutex_unlock(&lbLock);}
static void panelStrip(const LBStrip *p){                  // 日期、景气、金币：与下面的牌同宽
    CGRect lip=CGRectMake(188,64,464,16);box(lip,2,HEX(0x1d0f07,1));rule(190,75,650,75,HEX(0x7a4c22,.9),1.6);plaque(CGRectMake(178,18,484,54),0);CGFloat y=54;
    const CGFloat w=text(num(p->gold),624,y+1,NUM,29,GILT,R_),c=624-w-22;coin(c,y-8,11);const CGFloat e=210+fit(F(DATE_SAY,p->year,p->month,p->day),210,y,KAI,24,CREAM,L_,c-24-210);
    if(*p->mid&&c-11-e>48)fit(zh(p->mid),(e+c-11)/2,y,KAI,21,HEX(0xdcc79a,1),C_,c-11-e-10);      // 钱多到挤不下时，让景气那两个字
}
static NSString *vogueSay(const LBVogue *q){return q->up?F(@"涨 %d%%，%@",q->up,q->fall?@"在往回落":@"还在涨"):q->fall?@"价钱已经落回去了":@"刚开始，还没涨价";}
static CGFloat panelBody(const LBPanel *p,int dry){         // dry：只量高度
    const LBTown *t=&p->t;CGFloat x=212,x2=632,y=0;
    if(!dry){CGFloat w=MAX(widthOf(zh(t->typeName),KAI,22),widthOf(geo(p->x,p->y),KAI,18));fit(zh(t->name),x,72,BRUSH,58,INK,L_,x2-x-w-16);text(zh(t->typeName),x2,54,KAI,22,SEPIA,R_);text(geo(p->x,p->y),x2,84,KAI,18,SEPIA,R_);rule(x,104,x2,104,HEX(0x8a6030,.45),1);}
    y=104;const int n=3;NSString *K[3]={@"发展度",@"武装度",@"疲劳"};int v[3]={t->dev,t->arms,p->tired};   // 还没有情报的港版式不变，未知处写「？」：牌的高度也够挂牌挂住
    if(!dry)for(int k=0;k<n;k++){CGFloat c=x+(x2-x)*(k+.5)/n;if(k<2&&!p->full)text(@"？",c,y+46,KAI,32,fade(SEPIA,.8),C_);else text(F(@"%d",v[k]),c,y+48,NUM,36,k==n-1&&p->tired>=50?WINE:INK,C_);text(K[k],c,y+78,KAI,20,SEPIA,C_);if(k)rule(x+(x2-x)*k/n,y+22,x+(x2-x)*k/n,y+76,HEX(0x8a6030,.3),1);}
    y+=100;if(!p->full&&!p->fleet){if(!dry){head(@"占有率",x,y+28,x2);text(@"？",x,y+70,KAI,24,fade(SEPIA,.8),L_);meter(x,y+79,x2-x,6,0,0,INK,HEX(0x5b3a1e,.18));head(@"特产",x,y+130,x2);
        for(int k=0;k<5;k++){CGRect r=CGRectMake(x+k*86,y+146,76,76);box(r,4,HEX(0x7d5526,.10));rim(r,4,HEX(0x7d5526,.45),1.4);text(@"？",CGRectGetMidX(r),CGRectGetMidY(r)+11,KAI,30,fade(SEPIA,.55),C_);}}return y+246;}
    if(!dry)head(@"占有率",x,y+28,x2);y+=40;int any=0;
    for(int k=0;k<3;k++)if(t->share[k]){any=1;if(!dry){Ink c=whose(t->tone[k],INK);CGFloat w=0;if(p->flags[k]){w=58;flag(x2-196,y+31,c,.62);text(F(@"×%d",p->flags[k]),x2-172,y+28,NUM,20,SEPIA,L_);}
            fit(zh(t->who[k]),x,y+29,KAI,24,c,L_,x2-x-150-w);text(F(@"%d%%",t->share[k]),x2,y+30,NUM,26,c,R_);meter(x,y+39,x2-x,6,t->share[k]/100.,0,whose(t->tone[k],OCHRE),HEX(0x5b3a1e,.18));}y+=54;}
    if(!any){if(!dry)text(@"还没有商会占有份额",x,y+30,KAI,21,SEPIA,L_);y+=46;}y+=8;
    if(!dry)head(p->fleet?@"舰队":@"特产",x,y+28,x2);y+=44;
    if(p->fleet){for(int k=0;k<p->nShips;k++){CGFloat a=x+(k%2)*212,b=y+k/2*58;if(!dry){hullOf(p->shipType[k],p->ship[k],CGRectMake(a,b,58,52));fit(zh(p->ship[k]),a+66,b+36,KAI,22,INK,L_,138);}}y+=(p->nShips+1)/2*58;}
    else{int m=0;for(int k=0;k<5;k++)if(t->special[k]<NOGOODS){if(!dry){int hot=t->special[k]==p->hot;CGRect r=CGRectMake(x+m*86,y,76,76);image(art(F(@"goods/%03d.jpg",t->special[k])),r);rim(r,4,hot?WINE:HEX(0x7d5526,1),hot?3:1.6);fit(zh(t->good[k]),CGRectGetMidX(r),y+101,KAI,19,hot?WINE:INK,C_,84);}m++;}
        if(!m&&!dry)text(@"无",x,y+28,KAI,22,SEPIA,L_);y+=m?112:36;}
    if(p->nVogue){if(!dry)head(@"流行",x,y+28,x2);y+=42;for(int k=0;k<p->nVogue;k++,y+=62)if(!dry){const LBVogue *q=p->vogue+k;const CGRect r=CGRectMake(x,y,54,54);image(art(F(@"goods/%03d.jpg",q->good)),r);rim(r,4,WINE,2.4);
        const CGFloat a=x+68;fit(zh(q->name),a,y+23,KAI,24,WINE,L_,190);text(F(@"还有 %d 天左右",MAX(1,q->days)),x2,y+23,KAI,20,SEPIA,R_);text(vogueSay(q),a,y+49,KAI,20,INK,L_);}}
    return y+18;
}
static void panelPaint(int k,void(^draw)(void)){            // 在画布线程上画一张，画好才换版本号
    const CGFloat was=dens;dens=densNow();const int w=pxOf(PN[k][0]),h=pxOf(PN[k][1]);CGContextRef keepCx=cx;CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();
    cx=CGBitmapContextCreate(NULL,w,h,8,w*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGContextTranslateCTM(cx,0,h);CGContextScaleCTM(cx,dens,-dens);CGContextSetShouldSmoothFonts(cx,false);draw();CGContextFlush(cx);
    pthread_mutex_lock(&lbLock);if(pnW[k]!=w||pnH[k]!=h)free(pnPix[k]),pnPix[k]=malloc((size_t)w*h*4),pnW[k]=w,pnH[k]=h;memcpy(pnPix[k],CGBitmapContextGetData(cx),w*h*4);pthread_mutex_unlock(&lbLock);
    CGContextRelease(cx);CGColorSpaceRelease(s);cx=keepCx;dens=was;atomic_fetch_add(&lbPanelVer[k],1);
}
#include "tightdraw.h"
// 画完才回，还是画着先走：同一座城里只是换了数字（进码头前重算疲劳、过了一天），街上不等它，晚两三帧换上；头一次和换了城的要等，不然先露出上一座城的牌
static void panelSoon(int wait,void (^draw)(void)){if(wait)dispatch_sync(easel(),^{@autoreleasepool{draw();}});else dispatch_async(easel(),^{@autoreleasepool{draw();}});}
void logbook_strip(const LBStrip *now){
    static LBStrip old;static CGFloat at;const CGFloat d=densNow();if(d==at&&!memcmp(&old,now,sizeof old))return;old=*now;at=d;const LBStrip p=old;
    panelSoon(!atomic_load(&lbPanelVer[1]),^{panelPaint(1,^{panelStrip(&p);});tgS=p;tightPaint();});
}
void logbook_panel(const LBPanel *now){
    static LBPanel old;static CGFloat at;const CGFloat d=densNow();if(d==at&&!memcmp(&old,now,sizeof old))return;at=d;const int same=!strcmp(old.t.name,now->t.name);old=*now;const LBPanel p=old;
    panelSoon(!same||!atomic_load(&lbPanelVer[0]),^{panelPaint(0,^{
        CGFloat H=panelBody(&p,1);CGRect r=CGRectMake(180,2,484,H);CGContextSaveGState(cx);lift(6,16,.6);box(r,5,HEX(0xe8d3a4,1));CGContextRestoreGState(cx);hung(r);panelBody(&p,0);atomic_store(&lbPanelTall,lround(CGRectGetMaxY(r))+8);
    });tgP=p;tightPaint();});
}
