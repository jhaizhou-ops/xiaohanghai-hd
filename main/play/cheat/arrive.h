// 瞬间移动的到岸页（作者 2026-12-26：“最好有个过渡页，告诉他到了哪了，做的漂亮一点”）：摊开那片海的海图，一道红线照海上的路从来处划过来，船跟着到，一张纸写着到了哪儿，盖上火漆，再化开成海面。
// 这里只画几张静的：海图、船、纸、火漆；怎么动在 leap.inc。由 instruments.m 引入
// 底下那张纸占哪儿。side：0 正中，-1 靠左，1 靠右——海路要从底下过的时候让开
static CGRect arCard(const SVArrive *a,int side){
    const CGFloat u=scr.ui>1.25?scr.ui*.9:1,w=MIN(1100,MAX(560,MAX(widthOf(@(a->name),BRUSH,96)+200,widthOf(@(a->sub),KAI,27)+130))),z=(w+80)*u,edge=64*scr.ui;
    return CGRectMake(side<0?edge:side>0?scr.w-edge-z:(scr.w-z)/2,scr.h-MAX(44,scr.bottom)-18*u-(258+60)*u,z,(258+60)*u);
}
// 哪张图：整条路都装得下的里头挑最近的一张；都装不下就用全图。没有路的（n 是 0）照老样子，看目的地离哪张图的当中最近
static double arTurn;static CGPoint arAt(int m,double x,double y){return chartOf(m,arTurn,MIDMAP,x,y);}
static int arArea(const SVArrive *a){arTurn=0;
    int best=7;double top=1e18;for(int k=0;k<7;k++){const CGPoint p=arAt(k,a->x,a->y);const double *r=AREA[k];double d=a->n?MAX((r[2]-r[0])/1320,(r[3]-r[1])/860):hypot((p.x-700)/660,(p.y-548)/430);
        int in=CGRectContainsPoint(CGRectInset(MAP,40,40),p);for(int i=0;i<a->n&&in;i++)in=CGRectContainsPoint(CGRectInset(MAP,24,24),arAt(k,a->way[i][0],a->way[i][1]));if(in&&d<top)top=d,best=k;}return best;
}
CGImageRef sv_arrive_map(const SVArrive *a,double k,SVWay *w){
    const int m=arArea(a);const CGFloat W=scr.w,H=scr.h,cover=MAX(W/CHART.size.width,H/CHART.size.height)*1.02;CGFloat s=MAX(H/1080*(m==7?1.7:1.25),cover);
    // 全图东西两边接着画，过太平洋一笔就到：先把图转到整条路都在里头，再从目的地往回一点点接
    const int n=a->n;const double cell=16/mapUnit(AREA[m]);double lo=0,hi=0,d=0;for(int i=n-1;i>=0;i--)d+=remainder(a->way[i][0]-(i<n-1?a->way[i+1][0]:a->x),2500),lo=MIN(lo,d),hi=MAX(hi,d);if(!n)d=remainder(a->x0-a->x,2500),lo=MIN(0,d),hi=MAX(0,d);if(m==7)arTurn=sv_chartFace(0,a->x,lo,hi);
    const CGPoint p=arAt(m,a->x,a->y);static CGPoint road[SV_LANE+1];for(int i=0;i<n;i++)road[i]=arAt(m,a->x,a->way[i][1]);road[n]=p;mapJoin(road,n+1,n,cell/16,^double(int i){return 16*(i<n?a->way[i][0]:a->x);});CGRect box=CGRectMake(p.x,p.y,0,0);for(int i=0;i<n;i++)box=CGRectUnion(box,CGRectMake(road[i].x,road[i].y,0,0));
    // 摆法：整条路露着，不压在纸底下，船帆不顶出画布。图只有这么大，挪不挪得动跟比例有关，所以比例一档档试、纸在三处试，按盖住多长、出去多长记账；差不多就要近的、纸在正中的
    const CGFloat ui=scr.ui,head=172*ui,big=s;CGFloat x=0,y=0;double least=1e18;w->side=0;
    for(int side=0;side>-2;side=side==0?1:side==1?-1:-2){const CGRect card=arCard(a,side),keep=CGRectInset(card,-26*ui,-26*ui),in=CGRectInset(CGRectMake(0,0,W,H),40*ui,34*ui);const CGFloat foot=side?H-60*ui:keep.origin.y,l=side<0?CGRectGetMaxX(keep):0,r=side>0?keep.origin.x:W;if(side&&(!a->n||r-l<W*.4))continue;
        for(int q=0;q<=24;q++)for(int c=0;c<(side?3:1);c++){const CGFloat z=big+(cover-big)*q/24,px=p.x*z,py=p.y*z;CGFloat u=(c==0?(l+r)/2:c==1?W/2:(l+r+W)/4)-CGRectGetMidX(box)*z,v=a->n?MAX((40*ui+foot)/2-CGRectGetMidY(box)*z,head-py):H*.38-py;
            u=MIN(W-110*ui-px,MAX(110*ui-px,u));u=MIN(-CHART.origin.x*z,MAX(W-CGRectGetMaxX(CHART)*z,u));v=MIN(-CHART.origin.y*z,MAX(H-CGRectGetMaxY(CHART)*z,v));
            double lost=(side?170*ui:0)+420*ui*(1-z/big)+6*MAX(0,head-py-v)+(CGRectContainsPoint(keep,CGPointMake(px+u,py+v))?2000*ui:0);CGPoint was=CGPointZero;
            for(int i=0;i<a->n&&lost<least;i++){const CGPoint o=road[i],e=CGPointMake(o.x*z+u,o.y*z+v);if(i){const double far=hypot(e.x-was.x,e.y-was.y);const int cut=(int)(far/(24*ui))+1;for(int k_=1;k_<=cut;k_++){const CGPoint b=CGPointMake(was.x+(e.x-was.x)*k_/cut,was.y+(e.y-was.y)*k_/cut);lost+=far/cut*((CGRectContainsPoint(keep,b)?1.5:0)+(CGRectContainsPoint(in,b)?0:1.5));}}was=e;}
            if(lost<least)least=lost,s=z,x=u,y=v,w->side=side;}}
    const CGAffineTransform t=CGAffineTransformMake(s,0,0,s,x,y);w->n=0;w->to=CGPointApplyAffineTransform(p,t);
    for(int i=0;i<a->n;i++)w->p[w->n++]=CGPointApplyAffineTransform(road[i],t);
    if(w->n<2){const CGPoint f=CGPointApplyAffineTransform(CGPointMake(p.x+remainder(a->x0-a->x,2500)*cell,arAt(m,a->x,a->y0).y),t),e=w->to;const double dx=f.x-e.x,dy=f.y-e.y,l=MAX(1,hypot(dx,dy)),z=MIN(1,1500*scr.ui/l),len=l*z;const CGPoint b=CGPointMake(e.x+dx*z,e.y+dy*z),o=CGPointMake((b.x+e.x)/2,(b.y+e.y)/2-len*.16);      // 接不上的：一条微弯的线，来处太远就从图外头划进来
        w->n=0;for(int i=0;i<=40;i++){const double u=i/40.,v=1-u;w->p[w->n++]=CGPointMake(b.x*v*v+2*o.x*u*v+e.x*u*u,b.y*v*v+2*o.y*u*v+e.y*u*u);}}
    // 船头朝哪边：看往前一段是往东还是往西，来回一点点不算；末了那一小段跟着前头，到岸不翻身
    double all=0;int face=-1;for(int i=w->n-1;i>=0;i--){double far=0;int j=i;for(;j+1<w->n&&far<170*scr.ui;j++)far+=hypot(w->p[j+1].x-w->p[j].x,w->p[j+1].y-w->p[j].y);const double dx=w->p[j].x-w->p[i].x;if(fabs(dx)>60*scr.ui||(!i&&face<0)){if(face<0)for(int q=i+1;q<w->n;q++)w->east[q]=dx>0;face=dx>0;}w->east[i]=face>0;if(i)all+=hypot(w->p[i].x-w->p[i-1].x,w->p[i].y-w->p[i-1].y);}
    w->run=1.15+.35*MIN(1,MAX(0,all/(scr.ui*1000)-.7));      // 路长的多走一会儿
    return paint(CGRectMake(0,0,W,H),k,^{
        CGContextSaveGState(cx);CGContextConcatCTM(cx,t);if(m==7){worldSheet(-arTurn*16/WORLD_U);chartCorners();}else chartSheet(m);
        for(int i=0;i<nPort;i++)if(port[i].kind>=0)for(int e=m==7?-1:0;e<=(m==7?1:0);e++){CGPoint q=arAt(m,port[i].x,port[i].y);q.x+=e*WORLD_SPAN;if(CGRectContainsPoint(CHART,q)&&hypot(q.x-p.x,q.y-p.y)>16)signAt(i,q.x,q.y,.5,0,0);}      // 去过的地方淡淡地在图上
        CGContextRestoreGState(cx);
        ramp(CGRectMake(0,H*.52,W,H*.48),HEX(0x2a1608,0),HEX(0x2a1608,.62),0);       // 底下压暗一些，托住那张纸
    });
}
CGImageRef sv_arrive_ship(const SVArrive *a,int east,double k,CGRect *r){
    const CGFloat w=190*scr.ui;*r=CGRectMake(-w*.5,-w*.80,w,w*.88);const CGRect q=*r;      // 图上的船头朝左，往东走就翻过来
    return paint(q,k,^{if(east)CGContextScaleCTM(cx,-1,1);lift(5,12,.6);inside(art(hullPic(a->hull)),CGRectInset(q,w*.06,w*.03));});
}
CGImageRef sv_arrive_card(const SVArrive *a,int side,double k,CGRect *r){
    NSString *name=@(a->name),*tag=@(a->tag),*sub=@(a->sub);const CGFloat u=scr.ui>1.25?scr.ui*.9:1,z=96,h=258;*r=arCard(a,side);const CGFloat w=r->size.width/u-80;const CGRect q=*r;
    return paint(q,k,^{CGContextTranslateCTM(cx,q.origin.x,q.origin.y);CGContextScaleCTM(cx,u,u);const CGRect c=CGRectMake(40,20,w,h);const CGFloat x=CGRectGetMidX(c);
        folio(c);rim(CGRectInset(c,13,13),0,HEX(0x5b3a1e,.42),1);text(tag,x,72,KAI,27,RED,C_);fit(name,x,170,BRUSH,z,INK,C_,w-120);flourish(x,196,MIN(w-150,520),HEX(0x5b3a1e,.8));fit(sub,x,240,KAI,27,UMBER,C_,w-110);});
}
CGImageRef sv_arrive_seal(double k,CGRect *r){const CGFloat w=132*(scr.ui>1.25?scr.ui*.9:1);*r=CGRectMake(-w/2,-w*.62,w,w*1.24);const CGRect q=*r;return paint(CGRectInset(q,-20,-20),k,^{lift(5,12,.5);inside(art(@"hero/seal.png"),q);});}
