// 海图上的图记：城市、营帐、地名签、航线。城里的航线图和海上的航海图共用。
static const CGRect MAP={{16,100},{1354,884}};             // 标记和地名只落在这一块：上下左右都有东西压着
static const CGFloat PX=1384,PW=484,PY=96;
static NSString *geo(float x,float y){double la=(10000-y)*.009,lo=(x-20000)*.009;return F(@"%@ %d°　%@ %d°",la<0?@"南纬":@"北纬",(int)fabs(la),lo<0?@"西经":@"东经",(int)fabs(lo));}
// 图记：照老海图的画法，墨线城塔、小港屋、营帐；不用圆点。k 是大小，roof 是屋顶色
static void shape(const CGPoint *p,int n,Ink c,Ink o,CGFloat w){CGContextBeginPath(cx);CGContextAddLines(cx,p,n);CGContextClosePath(cx);CGPathRef q=CGContextCopyPath(cx);fill(c);CGContextFillPath(cx);CGContextAddPath(cx,q);CGPathRelease(q);ink(o,w);CGContextSetLineJoin(cx,kCGLineJoinRound);CGContextStrokePath(cx);}
static void slab(CGFloat x,CGFloat y,CGFloat w,CGFloat h,Ink c,Ink o,CGFloat l){CGPoint p[4]={{x,y},{x+w,y},{x+w,y+h},{x,y+h}};shape(p,4,c,o,l);}
static void pennon(CGFloat x,CGFloat y,CGFloat h,Ink c){     // 塔尖的小旗
    rule(x,y,x,y-h,HEX(0x2e1c10,1),1.5);CGPoint p[4]={{x,y-h},{x+13,y-h+2.5},{x+9,y-h+5},{x+13,y-h+8}};CGPoint q[5]={p[0],p[1],p[2],p[3],{x,y-h+9}};shape(q,5,c,HEX(0x2e1c10,1),1);
}
static void city(CGFloat x,CGFloat y,CGFloat k,int big,int own,int dim){const CGFloat was=tightK;y=YY(y);tightK=1;      // own：谁家点亮的，T_LIT 是别家的地盘
    Ink o=HEX(0x2e1c10,1),w=dim?HEX(0xdcc79a,1):HEX(0xfaeecb,1),sh=dim?HEX(0xc0a474,1):HEX(0xd9bd86,1),f=own?whose(own,OCHRE):dim?HEX(0x8f7650,1):HEX(0x74512c,1);
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextScaleCTM(cx,k,k);if(dim)CGContextSetAlpha(cx,.62);CGContextBeginTransparencyLayer(cx,NULL);
    CGContextSaveGState(cx);CGContextScaleCTM(cx,1,.26);box(CGRectMake(big?-22:-15,24,big?46:32,16),8,HEX(0x2a1608,.34));CGContextRestoreGState(cx);
    if(big){
        slab(-16,-3,32,12,w,o,1.4);slab(4,-2,11,10.5,sh,sh,.2);for(int i=0;i<5;i++)slab(-15+i*6.4,-6,3.8,3.4,w,o,1);
        for(int m=0;m<2;m++){CGFloat a=m?10:-19;slab(a,-10,9,19,w,o,1.4);slab(a+5.4,-9,3,17.4,sh,sh,.2);CGPoint t[3]={{a-1.8,-10},{a+4.5,-20},{a+10.8,-10}};shape(t,3,f,o,1.3);}
        slab(-6,-17,12,26,w,o,1.5);slab(1.6,-16,3.8,24.4,sh,sh,.2);CGPoint t[3]={{-8,-17},{0,-32},{8,-17}};shape(t,3,f,o,1.5);
        CGContextBeginPath(cx);CGContextMoveToPoint(cx,-3.2,9);CGContextAddLineToPoint(cx,-3.2,3.5);CGContextAddArc(cx,0,3.5,3.2,M_PI,0,0);CGContextAddLineToPoint(cx,3.2,9);CGContextClosePath(cx);fill(o);CGContextFillPath(cx);slab(-1,-12,2,5,o,o,.1);
        if(own)pennon(0,-31,13,HEX(0xe9b849,1));
    }else{
        slab(-10,-3,17,11,w,o,1.4);slab(2.6,-2,3.8,9.4,sh,sh,.2);CGPoint t[4]={{-12.5,-3},{-8,-11},{4,-11},{9,-3}};shape(t,4,f,o,1.3);
        slab(5,-9,7,17,w,o,1.3);slab(9.2,-8,2.2,15.4,sh,sh,.2);CGPoint q[3]={{3.4,-9},{8.5,-19},{13.6,-9}};shape(q,3,f,o,1.3);slab(-5,2,4,6,o,o,.1);
        if(own)pennon(8.5,-18,12,HEX(0xe9b849,1));
    }
    CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);tightK=was;
}
static void camp(CGFloat x,CGFloat y){                       // 补给村：营帐
    const CGFloat was=tightK;y=YY(y);tightK=1;Ink o=HEX(0x2e1c10,1);CGContextSaveGState(cx);CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextScaleCTM(cx,1,.26);box(CGRectMake(-15,24,32,16),8,HEX(0x2a1608,.34));CGContextRestoreGState(cx);
    CGPoint a[3]={{x-14,y+8},{x-1,y-12},{x+12,y+8}},b[3]={{x-1,y-12},{x+12,y+8},{x+3,y+8}},d[3]={{x-5,y+8},{x-1,y-4},{x+3,y+8}};shape(a,3,HEX(0xf4e6bf,1),o,1.4);shape(b,3,HEX(0xcfae74,1),o,1);shape(d,3,o,o,.5);rule(x-1,y-12,x-4,y-17,o,1.4);rule(x-1,y-12,x+2,y-17,o,1.4);CGContextRestoreGState(cx);tightK=was;
}
static void halo(CGFloat x,CGFloat y,CGFloat r){             // 选中：一圈细金环，四向各一个小尖，像罗经
    CGContextSaveGState(cx);lift(0,16,.85);ink(HEX(0xffe9b0,1),4.5);CGContextStrokeEllipseInRect(cx,CGRectMake(x-r,y-r,2*r,2*r));CGContextRestoreGState(cx);ink(WINE,1.8);CGContextStrokeEllipseInRect(cx,CGRectMake(x-r-3.6,y-r-3.6,2*r+7.2,2*r+7.2));
    for(int k=0;k<4;k++){CGFloat a=k*M_PI_2,s=sin(a),c=cos(a);CGPoint p[3]={{x+s*(r-8),y-c*(r-8)},{x+s*(r+7)+c*6,y-c*(r+7)+s*6},{x+s*(r+7)-c*6,y-c*(r+7)-s*6}};shape(p,3,WINE,HEX(0xffe9b0,1),1.2);}
}
static CGRect taken[260];static int nTaken;
static CGRect mapRoom={{16,100},{1354,884}};static CGFloat tagK=1;      // 眼下记号和地名落在哪一块，平时是 MAP；海上那张放大了就是看得见的整块。地名写多大几倍：手机上大一号
static int clash(CGRect r){for(int i=0;i<nTaken;i++)if(CGRectIntersectsRect(r,taken[i]))return 1;return !CGRectContainsRect(mapRoom,r);}
static void tagIn(NSString *s,CGRect r,CGFloat z,Ink c){      // 写在图上的字：外面一圈纸色，压着海岸、航线也认得清
    CGContextSaveGState(cx);CGContextSetLineJoin(cx,kCGLineJoinRound);CGContextSetTextDrawingMode(cx,kCGTextStroke);CGContextSetLineWidth(cx,5);CGContextSetRGBStrokeColor(cx,.96,.89,.72,.88);
    CTLineRef l=line(s,KAI,z,c);CTLineRef o=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)[[NSAttributedString alloc]initWithString:s attributes:@{(id)kCTFontAttributeName:(__bridge id)face(KAI,z),(id)kCTForegroundColorFromContextAttributeName:@YES}]);
    CGContextSetTextMatrix(cx,CGAffineTransformMakeScale(1,-1));CGContextSetTextPosition(cx,r.origin.x,r.origin.y+z-1);CTLineDraw(o,cx);CGContextSetTextDrawingMode(cx,kCGTextFill);CGContextSetTextPosition(cx,r.origin.x,r.origin.y+z-1);CTLineDraw(l,cx);CFRelease(o);CFRelease(l);CGContextRestoreGState(cx);
}
static void tagInk(NSString *s,CGRect r,CGFloat z){tagIn(s,r,z,INK);}      // 地名：墨字
static void redRing(CGRect r){                             // 红笔圈一圈：这儿有货正流行。底下垫一道纸色，压着海岸线也认得出
    for(int k=0;k<2;k++){const CGFloat w=MAX(1,r.size.width/62);ink(k?WINE:HEX(0xfbeac0,.9),(k?3.2:7)*w);CGContextStrokeEllipseInRect(cx,r);}
}
// 图边上“去某某海”：照原版四边那几个钮（1110d0 的八个方向），写成图上的字，点了就翻过去。海上的航线图、城里的物价情报都是这一份
// next：八个方向各去哪片海，大于 6 是没有；v 写在哪一块的四边上，z 放大几倍，都是眼下的坐标；busy：这一块底下有没有港；hot 正指着去哪片的，用 lit 的颜色；draw 0 只问占哪几块
typedef struct{CGRect tap,word;int to,side;}SeaGate;
static int seaGates(const int *next,NSString *(^name)(int),CGRect v,CGFloat z,int (^busy)(CGRect),int hot,Ink lit,int draw,SeaGate *out){
    static const CGFloat AT[8][2]={{.5,0},{1,.3},{1,.5},{1,.7},{.5,1},{0,.7},{0,.5},{0,.3}};int n=0;
    for(int d=0;d<8;d++){const int to=next[d];if(to<0||to>6)continue;NSString *t=F(@"去%@",name(to));const CGFloat f=24*z,w=widthOf(t,KAI,f),side=AT[d][0],y0=v.origin.y+AT[d][1]*v.size.height,x0=side==.5?CGRectGetMidX(v)-w/2:side?CGRectGetMaxX(v)-w-34*z:v.origin.x+34*z;CGFloat x=x0,y=y0;
        for(int k=0;k<11;k++){const CGFloat go=(k+1)/2*(k&1?-1:1);if(side!=.5){if(k>6){y=y0;break;}y=y0+go*46*z;}else x=x0+go*60*z;      // 躲开没放大时的记号，免得像是哪座港的名字，也免得盖着点不中：两边的上下挪，上下两头的左右挪
            const CGFloat m=side==.5?AT[d][1]?y-16*z:y+f*.65:y;if(!busy(CGRectMake(x-34*z,m-f,w+68*z,f*2)))break;if(k==10)x=x0;}
        const Ink c=to==hot?lit:INK;const CGFloat b=AT[d][1]==0?y+f:AT[d][1]==1?y-8*z:y+f*.35;
        if(draw){tagIn(t,CGRectMake(x,b-f+1,w,f+4),f,c);const CGFloat r=7*z;CGPoint p[3];
            if(side==.5){const CGFloat s=AT[d][1]?1:-1,px=x+w+16*z,py=b-f*.35;p[0]=CGPointMake(px-r,py-s*r*.6);p[1]=CGPointMake(px+r,py-s*r*.6);p[2]=CGPointMake(px,py+s*r);}
            else{const CGFloat s=side?1:-1,px=side?x+w+16*z:x-16*z,py=b-f*.35;p[0]=CGPointMake(px-s*r*.6,py-r);p[1]=CGPointMake(px-s*r*.6,py+r);p[2]=CGPointMake(px+s*r,py);}
            shape(p,3,c,HEX(0xf5e3b8,.88),5*z);fill(c);CGContextBeginPath(cx);CGContextAddLines(cx,p,3);CGContextClosePath(cx);CGContextFillPath(cx);}
        out[n++]=(SeaGate){CGRectMake(x-34*z,b-f-10*z,w+68*z,f+26*z),CGRectMake(x,b-f,w,f*1.3),to,d};}
    return n;
}
static void nameTag(NSString *s,CGFloat x,CGFloat y,CGFloat gap,int must){  // 城名找得到空处才写，选中的一定写
    gap*=tagK;CGFloat z=legible((must?27:21)*tagK),w=widthOf(s,KAI,z),h=z+4;CGRect c[6]={CGRectMake(x+gap,y-h/2,w,h),CGRectMake(x-gap-w,y-h/2,w,h),CGRectMake(x-w/2,y-gap-h,w,h),CGRectMake(x-w/2,y+gap,w,h),CGRectMake(x+gap*.7,y-gap*.7-h,w,h),CGRectMake(x+gap*.7,y+gap*.7,w,h)};
    int k=0;while(k<6&&clash(c[k]))k++;if(k==6){if(!must)return;for(k=0;k<5&&!CGRectContainsRect(mapRoom,c[k]);k++);}
    CGRect r=c[k];if(nTaken<260)taken[nTaken++]=r;
    if(must){CGRect q=CGRectInset(r,-13,-5);leather(q,5);text(s,r.origin.x,r.origin.y+z-1,KAI,z,HEX(0xfff3d6,1),L_);return;}
    tagInk(s,r,z);
}
static void track(CGPoint *q,int n,int dash){              // 一条要走的航线：赭金粗线，隔一段一个箭头指向终点
    for(int s=0;s<2;s++){CGContextSaveGState(cx);CGContextBeginPath(cx);CGContextAddLines(cx,q,n);CGContextSetLineJoin(cx,kCGLineJoinRound);CGContextSetLineCap(cx,kCGLineCapRound);if(dash){CGFloat l[2]={16,14};CGContextSetLineDash(cx,0,l,2);}ink(s?HEX(0xf0b53c,1):HEX(0x3a2010,.85),s?4.4:8.4);CGContextStrokePath(cx);CGContextRestoreGState(cx);}
    double all=0,at=70;for(int i=1;i<n;i++)all+=hypot(q[i].x-q[i-1].x,q[i].y-q[i-1].y);if(all<160)at=all/2;double run=0;
    for(int i=1;i<n;i++){double s=hypot(q[i].x-q[i-1].x,q[i].y-q[i-1].y);while(s>0&&run+s>=at&&at<all-30){double f=(at-run)/s;CGContextSaveGState(cx);CGContextTranslateCTM(cx,q[i-1].x+(q[i].x-q[i-1].x)*f,q[i-1].y+(q[i].y-q[i-1].y)*f);CGContextRotateCTM(cx,atan2(q[i].y-q[i-1].y,q[i].x-q[i-1].x));
            CGPoint p[4]={{13,0},{-9,-10},{-4,0},{-9,10}};shape(p,4,WINE,HEX(0xffe9b0,1),1.2);CGContextRestoreGState(cx);at+=120;}run+=s;}
}
static void trackRound(CGPoint *q,int n,int dash,double span){      // 绕得远的，隔一圈的那份也画，两头都看得见。span：一圈在图上多宽
    double lo=1e9,hi=-1e9;for(int i=0;i<n;i++)lo=MIN(lo,q[i].x),hi=MAX(hi,q[i].x);for(int k=-1;k<2;k++)if(lo+k*span<CGRectGetMaxX(mapRoom)&&hi+k*span>CGRectGetMinX(mapRoom)){CGContextSaveGState(cx);CGContextTranslateCTM(cx,k*span,0);track(q,n,dash);CGContextRestoreGState(cx);}
}
// ---------- 航线图的底：没探明的地方、航线、七片海的框。at：原版的世界坐标落在图上哪一点 ----------
// 只要影子不要本体：本体画在左边 9000 开外，前后几圈的都挪得出去
static void seaFog(const LBChart *c,CGPoint (*at)(float,float),CGRect all,CGFloat k_){      // 世界图、太平洋图上还没找到的地方：留白，边缘晕开。k_：同一段海在这张图上比世界图上长几倍，晕开的宽窄跟着长
    CGContextSaveGState(cx);CGContextClipToRect(cx,all);CGContextBeginTransparencyLayer(cx,NULL);CGContextSaveGState(cx);CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();CGFloat v[4]={0,0,0,1};CGColorRef k=CGColorCreate(cs,v);CGContextSetShadowWithColor(cx,CGSizeMake(9000*zoomOf(),0),30*k_*dens,k);CGColorRelease(k);CGColorSpaceRelease(cs);
    CGContextBeginPath(cx);for(int i=0;i<24;i++)if(!c->site[i].known)for(int j=0;j<2;j++){const float *f=c->site[i].fog[j];if(f[2]<=0)continue;for(int m=-2;m<3;m++){CGPoint a=at(f[0]+m*40000,f[1]),b=at(f[0]+f[2]+m*40000,f[1]+f[3]);CGContextAddRect(cx,CGRectMake(a.x-9000-4*k_,a.y-4*k_,b.x-a.x+8*k_,b.y-a.y+8*k_));}}
    fill(HEX(0,1));CGContextFillPath(cx);CGContextRestoreGState(cx);CGContextSetBlendMode(cx,kCGBlendModeSourceIn);image(art(@"chart/blank.jpg"),CHART);if(all.size.width>CHART.size.width)for(int k=0;k<2;k++){CGContextSaveGState(cx);CGContextTranslateCTM(cx,2*(k?CGRectGetMaxX(CHART)-1:CHART.origin.x+1),0);CGContextScaleCTM(cx,-1,1);image(art(@"chart/blank.jpg"),CHART);CGContextRestoreGState(cx);}      // 两头照镜子接，看不出缝
    CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
}
// 听人说起过、还没找到的村庄：圈一片，说不准在哪儿，圈里淡淡一层，圈边断断续续。k 是一个世界坐标在图上多长
static void seaTold(const LBChart *c,double k,CGPoint (*at)(float,float)){
    for(int i=0;i<24;i++)if(c->site[i].told&&!c->site[i].known){
        const CGPoint p=at(c->site[i].hx,c->site[i].hy);const CGFloat r=MAX(30,720*k);if(!CGRectIntersectsRect(CGRectInset(mapRoom,-r,-r),CGRectMake(p.x,p.y,1,1)))continue;const CGRect q=CGRectMake(p.x-r,YY(p.y)-r,2*r,2*r);
        CGContextSaveGState(cx);CGContextClipToRect(cx,mapRoom);fill(HEX(0x8a2418,.10));CGContextFillEllipseInRect(cx,q);const CGFloat d[2]={13,8};CGContextSetLineCap(cx,kCGLineCapRound);
        for(int s=0;s<2;s++){CGContextSetLineDash(cx,0,d,2);ink(s?HEX(0x9c2a1c,.95):HEX(0xfff1cc,.75),s?2.8:5.6);CGContextStrokeEllipseInRect(cx,q);}CGContextSetLineDash(cx,0,NULL,0);
        NSString *w=c->site[i].told>1?F(@"%@？",zh(c->site[i].name)):@"有个村庄？";const CGFloat z=r>60?30:22;CGContextSetShadowWithColor(cx,CGSizeZero,5,(__bridge CGColorRef)(id)CFBridgingRelease(CGColorCreateSRGB(1,.95,.8,1)));for(int t=0;t<3;t++)text(w,p.x,r>60?p.y+z*.35:p.y+r+z,KAI,z,HEX(0x7c1f14,1),C_);CGContextRestoreGState(cx);
    }
}
static void seaLanes(const LBChart *c,int area,unsigned me,int own,double k,CGPoint (*at)(float,float)){      // 两头都开了港就画，发现没发现不管：没发现的小港，就在线头上。me 那一家走得通的画实线，own 是谁家，k 是一个世界坐标在图上多长
    for(int pass=0;pass<2;pass++)for(int i=0;i<c->nLanes;i++){
        const LBLane *l=&c->lane[i];if(l->a!=area&&l->b!=area)continue;const int on=(l->who&me)!=0;if(on!=pass)continue;
        CGContextSaveGState(cx);CGPoint q[9];const int n=l->n;for(int i=0;i<n;i++)q[i]=at(l->p[i][0],l->p[i][1]);mapJoin(q,n,l->a==area?0:n-1,k,^double(int i){return l->p[i][0];});CGContextBeginPath(cx);CGContextAddLines(cx,q,n);
        CGContextSetLineJoin(cx,kCGLineJoinRound);CGContextSetLineCap(cx,kCGLineCapRound);CGFloat d[2]={7,6};if(on){ink(whose(own,INK),2.8);}else{CGContextSetLineDash(cx,0,d,2);ink(HEX(0x3d2612,.55),1.6);}CGContextStrokePath(cx);CGContextRestoreGState(cx);
    }
}
static void seaFrame(CGRect q,int on){if(on){fill(HEX(0xffe9b8,.30));CGContextFillRect(cx,q);}rim(q,3,on?WINE:HEX(0x4a2e16,.55),on?3.4:1.3);if(on)rim(CGRectInset(q,-3,-3),5,HEX(0xffe9b0,.9),1.6);}
static CGRect seaName(NSString *s,CGPoint a,int on){       // 框当中的海名，占住的地方记进 taken
    const CGFloat z=on?30:25,w=widthOf(s,KAI,z);const CGRect t=CGRectMake(a.x-w/2-15,a.y-21,w+30,42);if(on)leather(t,5);else{box(t,5,HEX(0xf6e6be,.9));rim(t,5,HEX(0x7d5526,.8),1.2);}
    if(nTaken<260)taken[nTaken++]=t;text(s,a.x,a.y+z*.34,KAI,z,on?HEX(0xfff3d6,1):INK,C_);return t;
}
// 交易所眼下卖的货：图标加名字，一行最多五样，城里的势力图、海上的航线图都是这一份。原版货架上只有特产，发展度不够、还没有的不算（lb_town 问 147a70，进门摆货的 1582a0 是同一套条件）。还回有几样
// pick：点着第几格，加一，0 没点。点着的那样描红框，底下五个名字换成一行：名字、分类、等级。第 k 格画在 wareBox[k]，没有的是空框
static CGRect wareBox[5];
#define GRADE(g,star) ((star)?@"★":[NSString stringWithFormat:@"%d 级",(int)(g)])
static int wares(const LBTown *t,CGFloat x,CGFloat x2,CGFloat y,CGFloat z,int pick){
    const CGFloat step=(x2-x)/5;int n=0;if(pick&&t->special[pick-1]>=NOGOODS)pick=0;
    for(int k=0;k<5;k++){wareBox[k]=CGRectZero;if(t->special[k]>=NOGOODS)continue;const CGFloat c=x+step*(n+++.5);const CGRect g=CGRectMake(c-step/2+3,y,step-6,z);wareBox[k]=CGRectMake(c-step/2,y-4,step,z+32);
        if(pick==k+1){box(CGRectInset(g,-1,-3),6,HEX(0xffe9b0,.55));rim(CGRectInset(g,-1,-3),6,WINE,2.4);}CGContextSaveGState(cx);lift(3,6,.6);inside(art(F(@"real/goods/%03d.webp",t->special[k])),g);CGContextRestoreGState(cx);if(!pick)fit(zh(t->good[k]),c,y+z+21,KAI,19,INK,C_,step-4);}
    if(pick){const int k=pick-1;NSString *a=zh(t->good[k]),*b=F(@"%@　%@%@",zh(t->kind[k]),GRADE(t->grade[k],t->star[k]),t->grade[k]==1?@"，最好的":@"，1 级最好");const CGFloat m=x2-x-8,w=widthOf(a,KAI,23)+16+widthOf(b,KAI,21),s=w>m?m/w:1,l=(x+x2-w*s)/2;text(a,l,y+z+23,KAI,23*s,WINE,L_);text(b,l+w*s,y+z+23,KAI,21*s,INK,R_);}
    return n;
}
// ---------- 舰队 ----------
// 舰队按跟我们的关系上色，八样照原版，见 app/link.h 的 TIE_INK
static Ink tint(int kind){return HEX(TIE_INK[kind&7],1);}
static Ink onTint(int kind){return kind==6||kind==2?HEX(0x2e1c10,1):HEX(0xfff6e0,1);}
static void swatch(CGRect r,CGFloat k,int kind){            // 白的描深边，黑的描浅边，压在哪儿都认得出。船底下那一小条，交战和海盗的剪成燕尾，看不出颜色也认得
    const Ink rim=HEX(kind==7?0xf2e2b8:0x2e1c10,1);if((kind&7)%7||r.size.width>=60){box(CGRectInset(r,-1.6,-1.6),k+1,rim);box(r,k,tint(kind));return;}
    for(int s=0;s<2;s++){const CGFloat e=s?0:1.7,x=r.origin.x-e,y=r.origin.y-1-e,x2=CGRectGetMaxX(r)+e*1.6,b=CGRectGetMaxY(r)+1+e;const CGPoint q[5]={{x,YY(y)},{x2,YY(y)},{x2-r.size.height*.9,YY(CGRectGetMidY(r))},{x2,YY(b)},{x,YY(b)}};fill(s?tint(kind):rim);CGContextBeginPath(cx);CGContextAddLines(cx,q,5);CGContextClosePath(cx);CGContextFillPath(cx);}
}
// 一支舰队的牌子：城里的势力图、海上的航线图都是这一张。返回写到了哪里
static CGFloat cardSail(const LBSail *s,CGFloat x,CGFloat x2,CGFloat y){
    CGFloat a=x;if(s->bust>=0){faceOf(s->bust,CGRectMake(x,y+4,92,92));a=x+108;}
    fit(zh(s->name),a,y+40,BRUSH,38,INK,L_,x2-a);
    CGFloat w=-12;if(*s->tie){NSString *k=zh(s->tie);w=widthOf(k,KAI,19)+22;swatch(CGRectMake(a,y+60,w,30),4,s->kind);text(k,a+w/2,y+82,KAI,19,onTint(s->kind),C_);}      // 关系的叫法和商会那页同一个原函数给的；自家的船不写
    if(*s->leaderName)fit(F(@"%@ 提督",zh(s->leaderName)),a+w+12,y+83,KAI,21,SEPIA,L_,x2-a-w-12);y+=112;
    if(*s->purpose||*s->to){pair(@"目的",F(@"%@%@",zh(s->purpose),*s->to?F(@"　%@",zh(s->to)):@""),x,x2,y+28,INK);y+=52;}
    head(F(@"船只　%d 艘",s->n),x,y+34,x2);y+=48;
    for(int k=0;k<s->n&&k<5;k++){inside(art(shipArt(s->type[k])),CGRectMake(x,y,66,56));fit(zh(s->ship[k]),x+82,y+38,KAI,23,INK,L_,x2-x-82);y+=62;}
    if(!s->n){text(@"没有船",x,y+28,KAI,21,SEPIA,L_);y+=44;}
    if(s->cash){head(F(@"收支　上月结余 %@",num(s->last)),x,y+34,x2);y+=44;NSString *N[3]={@"收入额",@"支出额",@"投资额"};int64_t v[3]={s->in,s->out,s->put};for(int k=0;k<3;k++){pair(N[k],num(v[k]),x,x2,y+28,INK);y+=42;}}
    if(s->due||s->toll){head(@"每月进账",x,y+34,x2);y+=44;if(s->due)pair(@"城市上缴",num(s->due),x,x2,y+28,INK),y+=42;if(s->toll)pair(@"过河税",num(s->toll),x,x2,y+28,INK),y+=42;}      // 月初那两句话自动航行时三秒自己收，数目在这儿翻得着
    return y;
}
// 海图右边那张纸能收：左上角折着一个小角，点它收到只剩一条边，再点放出来。城里、海上两张图同一个样子。
// 先 earCut 把那个角裁掉再画纸，画完 earFold 把折过来的角盖上
enum{EAR=44};
// 安卓：从屏幕边上往里划是返回。纸收着的时候右边那条要能往里拉，请系统把那一条让给我们；放出来、合上就还回去。四个数是屏幕的几分之几，全 0 是还
#if defined(__ANDROID__)
extern
#ifdef __cplusplus
"C"
#endif
void shell_shy(float l,float t,float r,float b);
static void edgeShy(float l,float t,float r,float b){static float was[4];const float now[4]={l,t,r,b};if(!memcmp(was,now,sizeof was))return;memcpy(was,now,sizeof was);shell_shy(l,t,r,b);}
#else
#define edgeShy(l,t,r,b) ((void)0)
#endif
static CGFloat slimOf(CGFloat k,CGFloat tap,CGFloat right){return MAX(46*k,tap)+MIN(right,tap/2);}      // 收起来露多宽一条边：不小于一根手指。那头有开孔、圆角的再往里让半根手指，折角才露得全；安卓从屏幕边上往里划是返回，也躲开那一条
static void earCut(CGRect r){const CGFloat x=r.origin.x,y=YY(r.origin.y),e=EAR+300,R=x+r.size.width+300,B=y+r.size.height+600;const CGPoint p[5]={{x+e,y-300},{R,y-300},{R,B},{x-300,B},{x-300,y+e}};CGContextSaveGState(cx);CGContextBeginPath(cx);CGContextAddLines(cx,p,5);CGContextClosePath(cx);CGContextClip(cx);}
static void earFold(CGRect r,int slim){
    CGContextRestoreGState(cx);const CGFloat x=r.origin.x,y=YY(r.origin.y),s=EAR;const CGPoint a={x+s,y},b={x,y+s},c={x+s-3,y+s-3};CGMutablePathRef p=CGPathCreateMutable();CGPathMoveToPoint(p,NULL,a.x,a.y);CGPathAddLineToPoint(p,NULL,b.x,b.y);CGPathAddQuadCurveToPoint(p,NULL,x+s*.5,y+s-1,c.x,c.y);CGPathAddQuadCurveToPoint(p,NULL,x+s-1,y+s*.5,a.x,a.y);CGPathCloseSubpath(p);
    CGContextSaveGState(cx);lift(4,9,.5);fill(HEX(0xcfae74,1));CGContextAddPath(cx,p);CGContextFillPath(cx);CGContextRestoreGState(cx);
    CGContextSaveGState(cx);CGContextAddPath(cx,p);CGContextClip(cx);for(int i=0;i<14;i++){const CGFloat t=i/14.,q=s*(1+t);const CGPoint v[4]={{x+q,y},{x+q+s/14+1,y},{x,y+q+s/14+1},{x,y+q}};fill(HEX(i<3?0xb08a52:0xe9d3a0,i<3?.55-.16*i:.10+.05*i));CGContextBeginPath(cx);CGContextAddLines(cx,v,4);CGContextFillPath(cx);}CGContextRestoreGState(cx);
    ink(HEX(0x7a5430,.75),1.2);CGContextAddPath(cx,p);CGContextStrokePath(cx);CGPathRelease(p);
    const CGFloat m=x+s*.68,n=y+s*.68,d=slim?-1:1;CGContextSaveGState(cx);CGContextSetLineCap(cx,kCGLineCapRound);CGContextSetLineJoin(cx,kCGLineJoinRound);ink(HEX(0x9a2a1e,1),3.2);CGContextBeginPath(cx);CGContextMoveToPoint(cx,m-d*3.5,n-6.5);CGContextAddLineToPoint(cx,m+d*3.5,n);CGContextAddLineToPoint(cx,m-d*3.5,n+6.5);CGContextStrokePath(cx);CGContextRestoreGState(cx);
}
