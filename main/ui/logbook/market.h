// 物价情报页。
// ---- 物价情报：城市就在海图上，点哪座哪座的价目表从旁边展开。翻开一座城收一次钱，照原规则 ----
static int mkOpen,mkKind=-1;                                  // mkOpen：价目表展开着
static LBPort *mkHere(void){Pin p=pinNow();if(p.kind!=P_TOWN)return NULL;for(int i=0;i<mk.nPorts;i++)if(mk.port[i].id==ch.port[p.at].id)return &mk.port[i];return NULL;}
static LBPort *mkOf(int stop){for(int k=0;k<stop_[stop].n;k++)for(int i=0;i<mk.nPorts;i++)if(mk.port[i].id==ch.port[stop_[stop].pin[k].at].id)return &mk.port[i];return NULL;}
static int mkKnown(int a){for(int i=0;i<mk.nPorts;i++)if(mk.port[i].area==a)return 1;return 0;}      // 这片海有打听得到行情的城
static void mkArea(int d){for(int a=mk.area+d;a>=0&&a<7;a+=d)if(mkKnown(a)){mk.area=a;chGo(a,CGPointMake(700,548));lb_sound(SE_PAGE);return;}}
// 四边“去某某海”：画法和海上的航线图同一份（marks.h）。没有一座城打听得到的海不写
static SeaGate mkGate[8];static int nGate;
static void mkGates(int draw){
    int next[8];for(int d=0;d<8;d++)next[d]=cArea<7&&ch.next[cArea][d]<7&&mkKnown(ch.next[cArea][d])?ch.next[cArea][d]:9;const CGFloat l=MAX(canvas.left,10),t=MAX(canvas.top,0)+100*Z;const CGAffineTransform back=CGAffineTransformInvert(cWay);
    nGate=seaGates(next,^NSString*(int to){return zh(mk.areaName[to]);},CGRectMake(l,t,canvas.w-MAX(canvas.right,10)-l,canvas.h-78*Z-t),MAX(1,Z),^int(CGRect q){const CGRect r=CGRectInset(CGRectApplyAffineTransform(q,back),-22*tagK,-20*tagK);for(int i=0;i<nStop;i++)if(CGRectContainsPoint(r,CGPointMake(stop_[i].x,stop_[i].y-8*tagK)))return 1;return 0;},-1,WINE,draw,mkGate);
}
static void mkCross(int to){                               // 从哪边过去，光标就停在那片海的哪一头
    CGPoint p=cAt<nStop?CGPointMake(stop_[cAt].x,stop_[cAt].y):CGPointMake(700,548);for(int i=0;i<nGate;i++)if(mkGate[i].to==to){const int d=mkGate[i].side;if(d>0&&d<4)p.x=MAP.origin.x;if(d>4)p.x=CGRectGetMaxX(MAP);if(d==4)p.y=MAP.origin.y;if(!d)p.y=CGRectGetMaxY(MAP);break;}
    mk.area=to;chGo(to,p);lb_sound(SE_PAGE);
}
static void mkMap(void){
    const CGFloat u=tagK;seaBase(0);CGRect put[180];int n=0;      // u：手机上记号、城名放大几倍，和海上的航线图一个算法
    if(!mkOpen){mkGates(0);for(int i=0;i<nGate;i++)put[n++]=CGRectApplyAffineTransform(mkGate[i].word,CGAffineTransformInvert(cWay));}for(int i=0;i<nStop;i++)put[n++]=CGRectMake(stop_[i].x-15*u,stop_[i].y-24*u,30*u,32*u);
    int order[140],m=0;for(int pass=0;pass<2;pass++)for(int i=0;i<nStop;i++){LBPort *q=mkOf(i);int hot=q&&(q->hot||q->here);if(hot!=pass&&i!=cAt)order[m++]=i;}
    for(int i=0;i<nStop;i++){LBPort *q=mkOf(i);LBMark *k=&ch.port[stop_[i].pin[0].at];if(i==cAt)halo(stop_[i].x,stop_[i].y-6*u,33*u);if(q&&q->hot)redRing(CGRectMake(stop_[i].x-25*u,stop_[i].y-32*u,50*u,50*u));city(stop_[i].x,stop_[i].y,(i==cAt?1.1:.92)*u,k->big,q&&q->here,!q);spot(CGRectMake(stop_[i].x-24*u,stop_[i].y-32*u,48*u,48*u),HIT_SLOT,i);}
    for(int h=1;h>=0;h--)for(int j=0;j<m;j++){int i=order[j];LBPort *q=mkOf(i);if(!q||(q->hot||q->here)!=h)continue;NSString *s=zh(q->name);const CGFloat z0=legible(20*u),big=z0-20*u,h0=23*u+big;CGFloat w=widthOf(s,KAI,20*u),x=stop_[i].x,y=stop_[i].y;   // 名字挑空处写，写不下就等指到再看
        const CGFloat o=q->hot?8*u:0;CGRect c[4]={CGRectMake(x-w/2,y+11*u+o,w,h0),CGRectMake(x-w/2,y-25*u-h0-o*.4,w,h0),CGRectMake(x+19*u+o*1.2,y-19*u,w,h0),CGRectMake(x-19*u-o*1.2-w,y-19*u,w,h0)};      // 圈着红圈的，名字让到圈外
        for(int t=0;t<4;t++){int bad=0;for(int z=0;z<n;z++)bad|=CGRectIntersectsRect(put[z],CGRectInset(c[t],-2,0));if(bad||n>=180)continue;put[n++]=c[t];tagIn(s,c[t],z0,q->here?TEAL:q->hot?WINE:INK);break;}}
    nTaken=0;for(int z=0;z<n;z++)taken[nTaken++]=put[z];
}
static void mkCard(void){                                  // 指着的城市：名字，翻开要多少钱
    LBPort *q=mkHere();CGFloat x=stop_[cAt].x,y=stop_[cAt].y;NSString *s=q?zh(q->name):zh(ch.port[pinNow().at].name),*f=!q?@"还打听不到这里的行情":q->fee?F(@"翻阅行情　金币 %d 枚",q->fee):@"本地行情　不收钱";
    if(q&&q->paid){nameTag(s,x,y,48,1);return;}              // 翻开过的，只写名字，再点就开
    CGFloat w=MAX(widthOf(s,BRUSH,34),widthOf(f,KAI,20))+48,h=q&&(q->hot||q->here)?112:86;const CGFloat k=Z/(canvas.h>1080?MIN(1.33,canvas.h/1080):1),lo=MAX(whole().origin.x,stageL)+20,hi=CGRectGetMaxX(whole())-20;CGRect r=CGRectMake(0,0,w,h);   // 名片跟在城边上，放大后仍不出屏
    put(k,MAX(lo,MIN(x-w*k/2,hi-w*k)),y>300?y-44*tagK-h*k:y+26*tagK);slip(r,1);CGFloat c=CGRectGetMidX(r);
    text(s,c,r.origin.y+41,BRUSH,34,WINE,C_);text(f,c,r.origin.y+70,KAI,20,SEPIA,C_);if(h>100)text(q->here&&q->hot?F(@"此地　有 %d 种货正流行",q->hot):q->here?@"船队就停在此地":F(@"有 %d 种货正流行",q->hot),c,r.origin.y+97,KAI,19,q->hot?WINE:TEAL,C_);
    if(q)spot(r,HIT_KEY,A_);unpin();
}
#define QUOTES CGRectMake(620,100,1264,904)
#define QUOTEK (phone?Z*.89:1)                              // 价目表宽，手机上少放大一点，左边还得看得见城
// 左边十九类货：电脑上一屏全摆下；用手指的机器一行不小于一根手指，一屏五六行，手指竖着滚，底下露出半行就是还有
static int mkTop;static CGFloat mkRowH=36.4;static int mkRows=LB_KINDS;
static void mkFit(void){                                    // 在纸上画之前叫：纸上的一个单位合多少画布单位，看此刻的矩阵和收紧的行距
    const CGFloat least=canvas.tap/(unitOf().a*tightK),all=688;if(least<36.4){mkRows=LB_KINDS;mkRowH=36.4;return;}mkRows=MAX(3,(int)(all/least-.4));mkRowH=all/(mkRows+.45);
}
static int mkHot(int k){for(int g=0;g<mk.nGood[k];g++)if(mk.good[k][g].trend)return 1;return 0;}      // 这一类里有正流行的
static void mkSheet(void){
    mkFit();mkTop=keep(MAX(0,mkKind),mkTop,LB_KINDS,mkRows);const int tall=mkRows<LB_KINDS;const CGFloat z=tall?28:23;
    vellum9(QUOTES);CGFloat x0=664,x1=1840,w=text(zh(mk.name),x0,194,BRUSH,58,INK,L_);text(zh(mk.typeName),x0+w+20,190,KAI,24,SEPIA,L_);
    CGFloat a=x0;a+=text(@"发展度 ",a,240,KAI,21,SEPIA,L_);a+=text(F(@"%d",mk.dev),a,241,NUM,25,INK,L_)+24;a+=text(@"武装度 ",a,240,KAI,21,SEPIA,L_);a+=text(F(@"%d",mk.arms),a,241,NUM,25,INK,L_)+24;a+=text(@"景气 ",a,240,KAI,21,SEPIA,L_);text(zh(mk.mood),a,240,KAI,23,INK,L_);
    int any=0;for(int k=0;k<3;k++)if(mk.share[k]){any=1;fit(zh(mk.who[k]),1084,166+k*32,KAI,21,INK,L_,180);text(F(@"%d%%",mk.share[k]),1330,167+k*32,NUM,23,INK,R_);}if(!any)text(@"还没有商会占有份额",1084,198,KAI,21,SEPIA,L_);
    text(@"特产",1376,198,KAI,21,SEPIA,L_);int n=0;for(int k=0;k<5;k++)if(mk.special[k]<NOGOODS)real(@"goods",mk.special[k],1462+n++*80,232,76,82,0,1);if(!n)text(@"无",1430,198,KAI,23,SEPIA,L_);
    rule(x0,264,x1,264,HEX(0x8a6030,.45),1);
    if(tall){CGContextSaveGState(cx);CGContextClipToRect(cx,YR(CGRectMake(x0-20,270,290,692)));}
    for(int k=mkTop;k<LB_KINDS&&k<=mkTop+mkRows;k++){        // 十九类行情
        int on=k==mkKind,hot=mkHot(k);CGRect r=CGRectMake(x0-8,274+(k-mkTop)*mkRowH,258,mkRowH-1.4);if(k<mkTop+mkRows)spot(r,HIT_TAB,k);else CGContextSetAlpha(cx,.45);CGFloat y=r.origin.y+mkRowH*(k<mkTop+mkRows?.5:.27)+(tall?10:6.8);if(tall&&!on)rule(x0,CGRectGetMaxY(r)+1,x0+242,CGRectGetMaxY(r)+1,HEX(0x8a6030,.25),1);if(on)hrGroove(CGRectInset(r,1,1),1);
        {const CGFloat w=text(zh(mk.kindName[k]),x0+14,y,KAI,z,on||hot?WINE:INK,L_),e=mkRowH/2-1;if(hot)redRing(YS(CGRectMake(x0+4,y-z*.34-MIN(e,z*.72),w+20,2*MIN(e,z*.72))));}int v=mk.rate[k];text(F(@"%d%%",v),x0+236,y,NUM,tall?26:23,v>=105?WINE:v<=95?LEAF:INK,R_);
    }
    if(tall){CGContextRestoreGState(cx);slider(x0+258,274,mkRows*mkRowH,mkTop,LB_KINDS,mkRows);for(int k=0;k<LB_KINDS;k++)if(mkHot(k)&&(k<mkTop||k>=mkTop+mkRows))box(CGRectMake(x0+254,274+mkRows*mkRowH*(k+.5)/LB_KINDS-6,13,13),6.5,WINE);}      // 滚出去看不见的，在滑条上点个红点
    rule(930,280,930,962,HEX(0x8a6030,.35),1);w=text(zh(mk.kindName[mkKind]),956,314,KAI,33,INK,L_);text(zh(mk.when[mkKind]),956+w+20,312,KAI,22,SEPIA,L_);text(@"收购价：店里收你的货，给这个价",x1,312,KAI,19,SEPIA,R_);
    for(int g=0;g<mk.nGood[mkKind];g++){
        LBQuote *q=&mk.good[mkKind][g];CGFloat x=952+g%4*224,y=334+g/4*210,b=x+206;if(q->trend){const CGRect f=CGRectMake(x-3,y+4,218,194);box(f,7,HEX(0xffe9b0,.5));rim(f,7,WINE,3.2);}real(@"goods",q->id,x+52,y+108,98,94,0,q->stock?1:.45);
        fit(zh(q->name),x+110,y+44,KAI,24,INK,L_,100);if(q->trend){const CGRect f=CGRectMake(x+110,y+54,56,28);box(f,4,WINE);text(@"流行",CGRectGetMidX(f),y+75,KAI,21,CREAM,C_);if(q->trend<20)text(@"还没涨价",x+110,y+103,KAI,18,SEPIA,L_);}if(q->held)text(F(@"船上 %d 舱",q->held),x+110,y+(!q->trend?74:q->trend<20?123:103),KAI,18,LEAF,L_);
        Ink c=q->trend>=20?WINE:INK;text(@"卖价",x+6,y+144,KAI,20,SEPIA,L_);text(q->stock?num(q->sell):@"无货",b,y+145,q->stock?NUM:KAI,q->stock?25:20,q->stock?c:fade(SEPIA,.7),R_);text(@"收购价",x+6,y+178,KAI,20,SEPIA,L_);text(num(q->buy),b,y+179,NUM,25,c,R_);rule(x+4,y+192,b,y+192,HEX(0x8a6030,.25),1);
    }
    if(!mk.nGood[mkKind])text(@"这类货眼下没有行情",1385,620,KAI,26,SEPIA,C_);
}
static void marketNow(void){
    surface();nHit=0;double t=ease(5,mkOpen);lowLine=mkOpen?0:2;CGContextSaveGState(cx);cWay=chartFor(canvas.w/2+418);tagK=phone?MAX(1,MIN(1.6,Z/cWay.a)):1;onChart(canvas.w/2+418);const CGFloat aim=(paperLeftBy(QUOTES,QUOTEK)/2-unitOf().tx)/unitOf().a,dx=MAX(MIN(0,CGRectGetMaxX(whole())-CGRectGetMaxX(CHART)),-MAX(0,stop_[cAt].x-aim)*t);      // 往左让，右边不许露出图外的黑
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,dx,0);mkMap();CGContextRestoreGState(cx);offStage();
    if(!mkOpen){put(1,-MX,-MY);mkGates(1);for(int i=0;i<nGate;i++)spot(mkGate[i].tap,HIT_ROW,mkGate[i].to);unpin();onChart(canvas.w/2+418);CGContextTranslateCTM(cx,dx,0);mkCard();offStage();}
    pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,28,700,66));slip(CGRectMake(40,28,widthOf(@"物价情报",BRUSH,46)+56,66),0);text(@"物价情报",68,76,BRUSH,46,INK,L_);unpin();if(phone&&mkOpen)shortPurse(40,104,0);else dated();
    if(!mkOpen){CGRect r=CGRectMake(300,34,330,54);pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,28,700,66));slip(r,0);knob(@"L",r.origin.x+30,61);knob(@"R",CGRectGetMaxX(r)-30,61);text(zh(mk.areaName[mk.area]),CGRectGetMidX(r),70,KAI,27,INK,C_);spot(CGRectMake(r.origin.x,28,80,66),HIT_KEY,TL);spot(CGRectMake(CGRectGetMaxX(r)-80,28,80,66),HIT_KEY,TR);unpin();
        pin(EDGE_BOTTOM|EDGE_LEFT,CGRectMake(40,1010,540,46));slip(CGRectMake(40,1010,540,46),0);redRing(CGRectMake(58,1021,25,25));text(@"红圈的城有货正流行",94,1041,KAI,21,WINE,L_);text(@"青字的城，船队在那儿",316,1041,KAI,21,TEAL,L_);unpin();}
    if(t>.01){CGContextSaveGState(cx);CGContextTranslateCTM(cx,(1-t)*(canvas.w-paperLeftBy(QUOTES,QUOTEK)+30),0);int k=nHit;onPaperBy(QUOTES,QUOTEK);mkSheet();offPaper();if(t<1)nHit=k;CGContextRestoreGState(cx);}
    rail(1000);LBPort *q=mkHere();CGFloat x=1868;KEY(@"B",mkOpen?@"收起":@"离开",B_)if(!mkOpen&&q&&!q->paid&&q->fee)payHere(A_);if(!mkOpen&&q)KEY(@"A",q->paid?@"再看价目":q->fee?F(@"翻开（%d）",q->fee):@"翻开",A_)if(mkOpen){if(!byTouch()){keysIn();text(@"上下换一类货",x,1052,KAI,21,CREAM,R_);unpin();}}    if(toast){CGFloat w=widthOf(toast,KAI,24)+64;CGRect r=CGRectMake(480,1006,w,54);pin(EDGE_BOTTOM|EDGE_LEFT,r);slip(r,1);text(toast,480+w/2,1041,KAI,24,WINE,C_);unpin();}
    CGContextRestoreGState(cx);tagK=1;hand();
}
static int marketPress(unsigned b){
    if(!b)return 0;dirty=1;if(toast&&!(b&(UP|DOWN)))toast=nil;
    if(mkOpen){if(b&(B_|A_)){mkOpen=0;lb_sound(SE_BACK);}if(b&UP)step(&mkKind,-1,LB_KINDS);if(b&DOWN)step(&mkKind,1,LB_KINDS);return 0;}
    if(b&B_){lb_sound(SE_BACK);return 1;}
    if(b&TL)mkArea(-1);if(b&TR)mkArea(1);if(b&(TL|TR))return 0;
    if(b&LEFT)chMove(-1,0);else if(b&RIGHT)chMove(1,0);else if(b&UP)chMove(0,-1);else if(b&DOWN)chMove(0,1);mk.area=cArea;
    if(b&A_){
        LBPort *q=mkHere();if(!q){say(@"还打听不到这里的行情");lb_sound(SE_BACK);return 0;}
        if(q->id==mk.town||lb_market_open(q->id)){mkOpen=1;lb_sound(SE_OK);if(mkKind<0){mkKind=0;for(int k=LB_KINDS-1;k>=0;k--)for(int g=0;g<mk.nGood[k];g++)if(mk.good[k][g].stock)mkKind=k;for(int k=LB_KINDS-1;k>=0;k--)if(mkHot(k))mkKind=k;}}else say(@"金币不够翻阅这里的行情");
    }
    return 0;
}
void logbook_market(void){
    if(!mk.nPorts)return;lb_chart_read();int keep_=cPick;cPick=3;mkOpen=0;glide[5]=0;cArea=mk.area;CGPoint at=CGPointMake(700,548);for(int i=0;i<ch.nPorts;i++)if(ch.port[i].id==ch.here&&ch.port[i].area==mk.area)at=flatMap(ch.port[i].x,ch.port[i].y);chGo(mk.area,at);
    toast=nil;nHit=0;lb_pad();int go=0,k=0;dirty=1;
    do{
        lb_gesture(mkOpen&&mkRows<LB_KINDS,(int)(mkRowH*Z));const int by_=lb_rolled();if(by_&&mkOpen){int o=mkKind;if(mkRows<LB_KINDS)slide(by_,&mkKind,&mkTop,LB_KINDS,mkRows);else mkKind=MAX(0,MIN(LB_KINDS-1,mkKind+(by_>0?1:-1)));dirty=1;if(o!=mkKind)lb_sound(SE_MOVE);}
        float x,y;unsigned b=lb_pad();
        @autoreleasepool{
            if(k&&b)go=marketPress(b);
            if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){   // 城市点一下选中，再点一下翻开，翻开过的一点就开；展开时点海图就收起
                int w=hit[i].what,a=hit[i].arg;dirty=1;if(w==HIT_KEY)go=marketPress(a);else if(w==HIT_TAB){mkKind=a;lb_sound(SE_MOVE);}else if(w==HIT_ROW)mkCross(a);
                else if(mkOpen)marketPress(B_);else if(cAt==a||(mkOf(a)&&mkOf(a)->paid)){cAt=a;cSeat=0;chLook();go=marketPress(A_);}else{cAt=a;cSeat=0;chLook();lb_sound(SE_MOVE);}break;}
            if(toast&&(mach_absolute_time()-toastAt)/24000000.>2.6){toast=nil;dirty=1;}
            if(dirty&&!go){dirty=0;painted(!k,^{marketNow();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    lb_gesture(0,0);cPick=keep_;atomic_store(&lbOpen,0);dirty=1;
}
