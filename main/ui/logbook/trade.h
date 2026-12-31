// 交易所：买就是把货从柜台搬上船，卖就是从船上搬到账单。买卖和计价都由原程序算。

static void press_(CGRect r,NSString *k,NSString *s,int bit);      // chart.h
static int tSide,tWare,tShip,tCell,tBill;                  // tSide：0 柜台 1 船上 2 账单里待卖的
static NSString *grade(int g,int star){return star?@"★":F(@"%d 级",g);}
static NSString *signedNum(int64_t v){return v<0?F(@"−%@",num(-v)):F(@"+%@",num(v));}
static int freeHold(int s){for(int k=0;k<tr.ship[s].cargo;k++)if(tr.ship[s].hold[k].id==NOGOODS)return 1;return 0;}
static LBHold *cellAt(void){if(tShip>=tr.nShips)return NULL;LBTradeShip *s=&tr.ship[tShip];return &s->hold[tCell];}
static int64_t rest(void){return tr.gold-tr.buy+tr.sell;}
static int bought(int id){int n=0;for(int s=0;s<tr.nShips;s++)for(int k=0;k<5;k++)n+=tr.ship[s].hold[k].fresh&&tr.ship[s].hold[k].id==id;return n;}

// ---- 画面：天光下的码头。船靠着岸，货卸在船前的石岸上；眼前是店家的柜台；右边挂着这一趟的账单 ----
static struct{int id,side,s,k;CGPoint a;uint64_t t;}tFly[32];static int nFly;static Board tQuay,tPaper;  // 正在搬的货：从柜台上船，从船上到账单，或搬回来
static int flying(int side,int s,int k){for(int i=0;i<nFly;i++)if(tFly[i].side==side&&tFly[i].s==s&&tFly[i].k==k)return 1;return 0;}
// 整船、全部：能卖的货一次搬到账单上，再来一次搬回去。tKept：上回搬完还留在船上的，这里不能卖。tGoal：这一批搬完账单上有几舱，格子先按它排，中途不重排
static int tKept[5],tGoal;static int loaded(int s){int n=0;for(int k=0;k<tr.ship[s].cargo;k++)n+=tr.ship[s].hold[k].id!=NOGOODS&&!tr.ship[s].hold[k].fresh;return n;}
static int waiting(int s){int n=0;for(int k=0;k<5;k++)n+=tr.ship[s].tray[k].id!=NOGOODS;return n;}
static int sellable(int from,int to){for(int s=from;s<to;s++)if(loaded(s)>tKept[s])return 1;return 0;}
static int laid(int from,int to){int n=0;for(int s=from;s<to;s++)n+=waiting(s);return n;}
static int64_t gainOf(int from,int to){int64_t v=0;for(int s=from;s<to;s++)for(int k=0;k<tr.ship[s].cargo;k++){const LBHold *h=&tr.ship[s].hold[k];if(h->id!=NOGOODS&&!h->fresh)v+=h->price-h->cost;}return v;}      // 这几条船上的货全卖掉，赚亏多少
static CGFloat wX(int i){return 768-146.4*tr.nWares+292.8*i+74;}
static int traysOf(const LBTrade *q,int *o){int n=0;for(int s=0;s<q->nShips;s++)for(int k=0;k<5;k++)if(q->ship[s].tray[k].id!=NOGOODS)o[n++]=s*10+5+k;return n;}
static int trays(int *o){return traysOf(&tr,o);}
static int trayWide(int n){n=MAX(n,tGoal);return n>18?7:n>10?6:5;}
static CGPoint trayAt(int i,int n){int w=trayWide(n);CGFloat p=270./w;return CGPointMake(1576+p*(i%w+.5),254+(p*.98)*(i/w+1));}
// 卖了就评得上黄金航线的（h->gold，判法在 bridge.c 的 tradeGold）：那个数垫一块金，不另写字
static void goldPlate(CGFloat x,CGFloat y,CGFloat w,CGFloat h){const CGRect r=CGRectMake(x-w/2,y,w,h);box(r,h*.3,HEX(0xf2c23e,1));rim(r,h*.3,HEX(0x8a5a10,.95),1.6);}
static void drawCargo(void){
    CGFloat z=tSize();
    for(int s=0;s<tr.nShips;s++){
        LBTradeShip *q=&tr.ship[s];int used=0;for(int k=0;k<q->cargo;k++)used+=q->hold[k].id!=NOGOODS;
        const CGFloat W=MIN(tCol(),420);spot(CGRectMake(tX(s)-W/2,430,W,132),HIT_TAB,s);      // 点船名、点船都是整船
        if(!loaded(s)&&!waiting(s))moorName(s,zh(q->name),used,s==tShip);
        else{NSString *const u=phone&&tTwo()&&tr.clerk&&loaded(s)?@"":F(@"%d/%d",used,q->cargo),*const g=tr.clerk&&loaded(s)?signedNum(gainOf(s,s+1)):nil;      // 整船卖掉赚亏多少，写在船名后头。手机上船多时让掉“几舱”，空舱本来就画着
            const CGFloat uw=u.length?widthOf(u,NUM,20):-12,gw=g?widthOf(g,NUM,21)+12:0,nw=MIN(MIN(widthOf(zh(q->name),BRUSH,27),190),tCol()-44-uw-gw),w=nw+12+uw+gw;CGFloat x=tX(s)-w/2;slip(CGRectMake(x-14,521,w+28,42),s==tShip);
            fit(zh(q->name),x,552,BRUSH,27,s==tShip?WINE:INK,L_,nw);x+=nw+12;text(u,x,551,NUM,20,used<q->cargo?LEAF:SEPIA,L_);if(g)text(g,x+uw+12,551,NUM,21,gainOf(s,s+1)<0?WINE:LEAF,L_);}
        for(int k=0;k<q->cargo;k++){
            LBHold *h=&q->hold[k];CGPoint p=tFoot(s,k);int on=tSide==1&&s==tShip&&k==tCell;spot(CGRectMake(p.x-z*.52,p.y-z-6,z*1.04,z+28),HIT_SLOT,s*10+k);
            if(h->id==NOGOODS){hollow(p,z,on);continue;}
            if(flying(1,s,k))continue;
            real(@"goods",h->id,p.x,p.y,z*1.12,z,on,1);
            // 底下的字：价钱，再一行赚亏（没派会计是等级，战利品没有进价）。手机上分两排时只够写一行：派了会计写赚亏，价钱看底下那条
            const int64_t gain=h->price-h->cost;const int two=tTwo(),pays=tr.clerk&&h->cost;NSString *a=num(h->price),*b=h->fresh?nil:pays?signedNum(gain):tr.clerk?@"战利品":grade(h->grade,0);
            Ink ca=on?WINE:h->fresh?LEAF:INK,cb=!pays?SEPIA:gain<0?WINE:LEAF;int fb=pays?NUM:KAI;const int one=two&&phone;if(one&&b&&tr.clerk){a=b;ca=cb;}if(one)b=nil;const int fa=one&&!h->fresh&&tr.clerk?fb:NUM;const CGFloat za=two&&!phone?17:on?21:19,zb=two&&!phone?16:pays?18:17,most=one?80:86;
            if(on){const CGFloat w=MIN(94,MAX(70,MAX(widthOf(a,fa,za),b?widthOf(b,fb,zb):0)+20));slip(CGRectMake(p.x-w/2,p.y-1,w,two&&b?39:30),1);}
            const CGFloat ya=two&&!phone?16:on?21:18,yb=two&&!phone?33:on||phone?50:40;if(h->gold){const CGFloat zz=b?zb:za,yy=b?yb:ya;goldPlate(p.x,p.y+yy-zz*.92,MIN(most,widthOf(b?b:a,b?fb:fa,zz))+14,zz*1.28);if(b)cb=HEX(0x3a2206,1);else ca=HEX(0x3a2206,1);}
            fit(a,p.x,p.y+ya,fa,za,ca,C_,most);if(b)fit(b,p.x,p.y+yb,fb,zb,cb,C_,most);
            if(h->fresh){CGRect g=CGRectMake(p.x-z*.5-2,p.y-z-2,26,24);box(g,4,LEAF);text(@"买",CGRectGetMidX(g),g.origin.y+18,KAI,17,HEX(0xfff8e4,1),C_);}
        }
    }
}
static void drawWares(void){
    for(int i=0;i<tr.nWares;i++){
        LBWare *q=&tr.ware[i];int on=i==tWare&&!tSide,n=bought(q->id);CGFloat x=wX(i),y=888;CGRect t=CGRectMake(x+56,764,phone?176:164,phone?212:150);const int m=phone;   // 手机上字大一号，牌子高一截，余货另起一行
        const CGFloat r1=m?32:36,r2=m?64:60,r3=m?108:98,r4=m?144:131,r5=m?182:131;spot(CGRectMake(x-72,744,290,176),HIT_ROW,i);
        real(@"goods",q->id,x,y,134,132,on,q->left?1:.35);slip(t,on);
        fit(zh(q->name),t.origin.x+15,t.origin.y+r1,KAI,27,on?WINE:INK,L_,t.size.width-30);fit(F(@"%@　%@",zh(q->kindName),grade(q->grade,q->star)),t.origin.x+15,t.origin.y+r2,KAI,17,SEPIA,L_,t.size.width-22);
        text(num(q->price),t.origin.x+15,t.origin.y+r3,NUM,33,q->dear?WINE:INK,L_);
        Ink c=q->rate<=95?LEAF:q->rate>=105?WINE:SEPIA;CGFloat e=text(q->dear?@"单价加倍":@"行情 ",t.origin.x+15,t.origin.y+r4,KAI,17,q->dear?WINE:SEPIA,L_);if(!q->dear)text(F(@"%d%%",q->rate),t.origin.x+15+e,t.origin.y+r4+1,NUM,19,c,L_);   // 买货看行情：便宜是绿，贵是红
        if(q->left){e=text(F(@"%d",q->left),CGRectGetMaxX(t)-14,t.origin.y+r5+1,NUM,19,INK,R_);text(@"余 ",CGRectGetMaxX(t)-14-e,t.origin.y+r5,KAI,17,SEPIA,R_);}else text(@"卖完",CGRectGetMaxX(t)-14,t.origin.y+r5,KAI,18,WINE,R_);
        if(n)rounded(F(@"+%d",n),x-44,772,31);
    }
    if(!tr.nWares)text(@"这里眼下没有特产可买",768,860,KAI,29,CREAM,C_);
}
#define BILL CGRectMake(1530,34,360,972)
static void drawBill(void){
    onPaper(BILL);tPaper=boardNow();vellum9(BILL);CGFloat a=1576,b=1846;int64_t left=rest();int idle=!tr.buy&&!tr.sell,o[25],n=trays(o);
    text(F(DATE_SAY,lb.year,lb.month,lb.day),a,phone?72:86,KAI,21,SEPIA,L_);CGFloat w=text(num(tr.gold),b,121,NUM,29,INK,R_);coin(b-w-20,111,11);rule(a,138,b,138,HEX(0x6f5a34,.5),1.2);
    const CGFloat sy=tr.bonus?165:174;text(@"船上卖出",a,sy,KAI,23,HEX(0x5b3a1e,1),L_);text(tr.sell?signedNum(tr.sell):@"0",b,sy+1,NUM,25,tr.sell?LEAF:SEPIA,R_);
    if(tr.bonus){text(@"另添",a,189,KAI,18,SEPIA,L_);text(signedNum(tr.bonus),b,190,NUM,19,LEAF,R_);}
    const int more=sellable(0,tr.nShips);if(more||n){spot(CGRectMake(a-14,146,b-a+28,118),HIT_KEY,PLUS);const CGRect r=CGRectMake(a+8,YY(221)-22,b-a-16,44);const CGFloat was=tightK;tightK=1;press_(r,@"＋",more?tr.clerk?F(@"全部卖出 %@",signedNum(gainOf(0,tr.nShips))):@"全部卖出":@"全部搬回",PLUS);tightK=was;}      // 手指点得着：连上头那一行都算
    CGFloat p=270./trayWide(n);for(int i=0;i<n;i++){int s=o[i]/10,k=o[i]%10-5;CGPoint c=trayAt(i,n);int on=tSide==2&&i==tBill;if(!flying(2,s,k))real(@"goods",tr.ship[s].tray[k].id,c.x,c.y,p*.84,p*.8,on,1);spot(CGRectMake(c.x-p/2,c.y-p*.94,p,p),HIT_PICK,i);}
    if(!n)text(more?@"点船名，整船的货一次搬过来":@"船上没有可卖的货",(a+b)/2,320,KAI,20,fade(SEPIA,.7),C_);
    rule(a,418,b,418,HEX(0x6f5a34,.35),1);text(@"柜台买入",a,454,KAI,23,HEX(0x5b3a1e,1),L_);text(tr.buy?F(@"−%@",num(tr.buy)):@"0",b,455,NUM,25,tr.buy?WINE:SEPIA,R_);
    CGFloat y=502;for(int i=0;i<tr.nWares;i++){int m=bought(tr.ware[i].id);if(!m)continue;real(@"goods",tr.ware[i].id,a+20,y+6,38,36,0,1);fit(zh(tr.ware[i].name),a+50,y,KAI,22,INK,L_,130);text(F(@"× %d",m),b,y,NUM,22,INK,R_);y+=42;}
    if(!tr.buy)text(@"从柜台上挑货装船",(a+b)/2,498,KAI,20,fade(SEPIA,.7),C_);
    rule(a,706,b,706,HEX(0x6f5a34,.5),1.2);text(left<0?@"钱不够":@"成交后",a,752,KAI,23,left<0?WINE:HEX(0x5b3a1e,1),L_);fit(left<0?F(@"−%@",num(-left)):num(left+tr.bonus),b,756,NUM,40,left<0?WINE:INK,R_,200);
    sealAct(CGRectMake(1636,822,148,188),idle?@"还没有买卖":left<0?@"钱不够":@"决定成交",!idle&&left>=0);offPaper();
}
#define DEAR @"自家的份额买完了，这是跟别家匀来的，单价加倍"
static CGFloat bit(NSString *a,NSString *b,CGFloat x,Ink c,int n){x+=text(a,x,1046,KAI,21,SEPIA,L_)+10;return x+text(b,x,1047,n?NUM:KAI,n?25:24,c,L_)+34;}
static void drawNote(void){                                // 钉在柜台正面的一条纸：指着什么就写什么；有话要说时先说话
    LBHold *h=NULL;int o[25],n=trays(o);LBTradeShip *s=tr.nShips?&tr.ship[tShip]:NULL;if(tSide==1)h=cellAt();if(tSide==2&&tBill<n){s=&tr.ship[o[tBill]/10];h=&s->tray[o[tBill]%10-5];}
    if(!s&&!toast)return;const CGFloat W=phone?(lineRoom(paperLeft(BILL))-backRoom())/Z-20:tSide?1180:810;CGRect r=CGRectMake(48,1004,W,64);      // 挑货时右边最多五颗钮，纸条收窄让开
    if(phone)pinTo(EDGE_TOP|EDGE_LEFT,r,Z,40,88);else pin(EDGE_BOTTOM|EDGE_LEFT,r);slip(r,1);CGFloat x=76;
    if(toast){fit(toast,x,1046,KAI,25,WINE,L_,W-52);unpin();return;}
    if(!tSide&&tr.nWares&&tr.ware[tWare].dear){x+=fit(zh(tr.ware[tWare].name),x,1047,BRUSH,29,WINE,L_,200)+18;fit(DEAR,x,1046,KAI,22,INK,L_,W+28-x);unpin();return;}
    if(!tSide){x+=fit(zh(s->name),x,1047,BRUSH,29,WINE,L_,240)+18;int e=0;for(int k=0;k<s->cargo;k++)e+=s->hold[k].id==NOGOODS;NSString *w=e?F(@"买来的货先装这条船，还空 %d 舱",e):@"这条船装满了，买来的货装别的船";if(![s->name[0]?zh(s->name):@"" isEqualToString:zh(s->typeName)]&&x+widthOf(zh(s->typeName),KAI,22)+34+widthOf(w,KAI,22)<W+28)x+=text(zh(s->typeName),x,1046,KAI,22,SEPIA,L_)+34;fit(w,x,1046,KAI,22,INK,L_,W+28-x);unpin();return;}
    if(h&&h->id!=NOGOODS){
        x+=fit(zh(h->name),x,1047,KAI,29,WINE,L_,200)+16;x+=text(F(@"%@　%@",zh(h->kindName),grade(h->grade,0)),x,1046,KAI,21,SEPIA,L_)+34;x=bit(h->fresh?@"买价":@"在此卖价",num(h->price),x,INK,1);
        if(!h->fresh){if(!tr.clerk)x=bit(@"进价",@"派了会计才知道",x,SEPIA,0);else if(!h->cost)x=bit(@"来路",@"战利品",x,INK,0);else{if(h->gold){const CGFloat w=widthOf(num(h->cost),NUM,25);x+=text(@"进价",x,1046,KAI,21,SEPIA,L_)+18;goldPlate(x+w/2,1047-24,w+18,34);x+=text(num(h->cost),x,1047,NUM,25,INK,L_)+42;}else x=bit(@"进价",num(h->cost),x,INK,1);x=bit(h->price<h->cost?@"亏":@"赚",num(llabs((long long)h->price-h->cost)),x,h->price<h->cost?WINE:LEAF,1);}}
    }else x+=text(@"空舱",x,1046,KAI,25,INK,L_)+34;
    NSString *q=F(@"%@　%@",zh(s->name),zh(s->typeName));if(x+widthOf(q,KAI,20)<W+20)text(q,W+20,1046,KAI,20,SEPIA,R_);unpin();
}
static void tradeFoot(void){
    CGFloat x=1868;KEY(@"B",@"离开",B_)
    if(tr.buy||tr.sell)KEY(@"−",@"全部重来",MINUS)
    if(!tSide&&tr.nWares){const int more=tr.nShips>1;if(more&&freeHold(tShip))KEY(@"ZR",@"买满这条船",ZR_)KEY(@"Y",more?@"买满全队":@"买满",Y_)KEY(@"A",@"买一舱",A_)}      // 只有一条船时两样是一回事
    if(tSide==1){LBHold *h=cellAt();if(sellable(tShip,tShip+1)||waiting(tShip))KEY(@"Y",sellable(tShip,tShip+1)?@"整船卖出":@"整船搬回",Y_)if(h&&h->id!=NOGOODS)KEY(@"A",h->fresh?@"退掉":@"卖出",A_)}
    if(tSide==2)KEY(@"A",@"搬回船上",A_)
}
static double tGone(int i){return (mach_absolute_time()-tFly[i].t)/24e6/.30;}   // 搬货用三成秒
static CGPoint flyTo(int i){const int s=tFly[i].s,k=tFly[i].k;if(tFly[i].side==1)return onBoard(tQuay,tFoot(s,k));int o[25],n=trays(o),j=0;while(j<n&&o[j]!=s*10+5+k)j++;return onBoard(tPaper,trayAt(j,n));}
static void tradeNow(void){
    surface();nHit=0;CGContextSaveGState(cx);onStage(765,paperLeft(BILL));scene(@"quay");dock.fine=1;dock.n=tr.nShips;for(int s=0;s<tr.nShips;s++){dock.ship[s].type=tr.ship[s].type;dock.ship[s].cargo=tr.ship[s].cargo;}drawFleet();
    onFloor(FLOORW);tQuay=boardNow();drawCargo();drawWares();offFloor();offStage();pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,20,700,76));caption(@"交易所",48,84,56,L_);caption(zh(tr.town),232,80,32,L_);unpin();drawBill();drawNote();tradeFoot();
    for(int i=0;i<nFly;i++){__typeof__(tFly[0]) *f=tFly+i;double t=MIN(1,tGone(i));t=t*t*(3-2*t);const CGPoint b=flyTo(i);const CGFloat z=(tSize()+20)*tQuay.t.a,x=f->a.x+(b.x-f->a.x)*t,y=f->a.y+(b.y-f->a.y)*t-sin(M_PI*t)*110;CGImageRef m=art(F(@"real/goods/%03d.webp",f->id));CGContextSaveGState(cx);if(nFly<4)lift(16,18,.4);if(m)image(m,footed(m,x,y,z,z));CGContextRestoreGState(cx);}
    CGContextRestoreGState(cx);hand();
}
static void settle(void){                                 // 货挪动后光标别落在空处
    if(tShip>=tr.nShips)tShip=MAX(0,tr.nShips-1);if(tWare>=tr.nWares)tWare=MAX(0,tr.nWares-1);int o[25],n=trays(o);if(tBill>=n)tBill=MAX(0,n-1);if(tSide==2&&!n)tSide=tr.nShips?1:0;
    if(tr.nShips)tCell=MIN(tCell,MAX(0,tr.ship[tShip].cargo-1));
}
static void carry(int s,int cmd,CGPoint from){              // 做一笔，并让那件货从原处搬到新处
    static LBTrade was;was=tr;lb_trade_do(s,cmd);
    for(int q=0;q<tr.nShips;q++)for(int k=0;k<5;k++)for(int side=1;side<3;side++){
        LBHold *a=side==1?&was.ship[q].hold[k]:&was.ship[q].tray[k],*b=side==1?&tr.ship[q].hold[k]:&tr.ship[q].tray[k];if(b->id==NOGOODS||a->id!=NOGOODS||nFly==32)continue;
        __typeof__(tFly[0]) *f=tFly+nFly++;f->id=b->id;f->side=side;f->s=q;f->k=k;f->a=from;f->t=mach_absolute_time();
    }
}
static int buyOne(int quiet){
    if(!tr.nWares)return 0;LBWare *w=&tr.ware[tWare];
    if(!w->left){if(!quiet)say(F(@"%@ 已经卖完了",zh(w->name)));return 0;}
    int s=tShip,k=0;for(;k<tr.nShips&&!freeHold(s);k++)s=(s+1)%tr.nShips;
    if(k==tr.nShips){if(!quiet)say(@"所有货舱都满了，先卖掉一些");return 0;}
    int64_t was=tr.buy;tShip=s;carry(s,T_BUY+tWare,onBoard(tQuay,CGPointMake(wX(tWare),880)));return tr.buy!=was;
}
// 成批的活：每走一帧做一舱，和自己一舱舱点是同一条指令。不许一口气连发：原程序每做一笔重搭一遍它的窗口，拆下来的隔一帧才还内存，连发二十几笔内存池就空了，当场停机
enum{JOB_SELL=1,JOB_BACK,JOB_BUY};static struct{int what,s,to,k,n,left,dear;}job;      // 买货时 to 是只装哪条船＋1，0 是一条条装满全队；dear 按下去的时候单价已经加倍了没有
static void haul(int from,int to){                         // 从第 from 条到第 to 条之前：能卖的整船搬到账单；没有能卖的了，就把账单上的搬回来。刚买的不动
    memset(&job,0,sizeof job);job.s=from;job.to=to;if(sellable(from,to)){job.what=JOB_SELL;tGoal=laid(0,tr.nShips);for(int s=from;s<to;s++)tGoal+=loaded(s);}else if(laid(from,to)){job.what=JOB_BACK;tGoal=laid(0,tr.nShips);}
    if(job.what)lb_sound(SE_OK);else{int n=0;for(int s=from;s<to;s++)n+=loaded(s);say(n?@"剩下的货这里不能卖":@"船上没有可卖的货");}
}
static void jobStep(void){                                 // 做一舱就回去；全做完把 what 清零
    if(job.what==JOB_BUY&&tr.ware[tWare].dear&&!job.dear&&tr.ware[tWare].left){say(F(@"买了 %d 舱，自家的份额买完了。再买要跟别家匀，单价加倍",job.n));NSLog(@"[交易] 买满停在加倍前，买了 %d 舱",job.n);job.what=0;settle();return;}      // 到加倍那一档先停，要买再按一次
    if(job.what==JOB_BUY){const int full=job.to&&!freeHold(job.to-1);if(!full&&tr.ware[tWare].left&&rest()>=tr.ware[tWare].price&&buyOne(1)){job.n++;return;}say(F(full?@"买了 %d 舱 %@，%@ 装满了":@"买了 %d 舱 %@",job.n,zh(tr.ware[tWare].name),full?zh(tr.ship[job.to-1].name):@""));job.what=0;settle();char w[120]="";for(int s=0,m=0;s<tr.nShips&&m<100;s++){int u=0;for(int k=0;k<tr.ship[s].cargo;k++)u+=tr.ship[s].hold[k].fresh;m+=snprintf(w+m,sizeof w-m," %d/%d",u,tr.ship[s].cargo);}NSLog(@"[交易] 买满%s，各船装舱%s",job.to?"这条船":"全队",w);return;}
    const int out=job.what==JOB_SELL;
    for(;job.s<job.to;job.s++,job.k=0){
        const int s=job.s;while(job.k<(out?tr.ship[s].cargo:5)){
            const int k=job.k++;const LBHold *h=out?&tr.ship[s].hold[k]:&tr.ship[s].tray[k];if(h->id==NOGOODS||(out?h->fresh:!freeHold(s)))continue;
            int o[25],n=trays(o),i=0;while(i<n&&o[i]!=s*10+5+k)i++;carry(s,(out?T_SELL:T_BACK)+k,out?onBoard(tQuay,tFoot(s,k)):onBoard(tPaper,trayAt(i,n)));return;
        }
        job.left+=out?(tKept[s]=loaded(s)):waiting(s);
    }
    if(job.left)say(F(out?@"还有 %d 舱货这里不能卖，留在船上了":@"船上没有空舱，还有 %d 舱搬不回去",job.left));job.what=tGoal=0;settle();
}
static int tradePress(unsigned b){
    if(!b)return 0;dirty=1;if(toast&&!(b&(UP|DOWN|LEFT|RIGHT)))toast=nil;
    if(b&B_){lb_sound(SE_BACK);return 1;}
    if(b&X_){if(!tr.buy&&!tr.sell)say(@"还没有选好要买卖的货");else if(rest()<0)say(@"钱不够，少买一些或再卖一些");else{lb_sound(SE_OK);return 2;}return 0;}
    if(b&MINUS&&(tr.buy||tr.sell)){lb_sound(SE_BACK);lb_trade_reset();settle();say(@"已恢复成进门时的样子");return 0;}
    if(b&PLUS){haul(0,tr.nShips);return 0;}
    if(!tSide){
        if(b&LEFT)step(&tWare,-1,tr.nWares);if(b&RIGHT){int o=tWare,q[25];step(&tWare,1,tr.nWares);if(o==tWare&&trays(q)){tSide=2;tBill=0;lb_sound(SE_MOVE);}}
        if(b&UP&&tr.nShips){CGFloat x=wX(tWare),d=1e9;for(int s=0;s<tr.nShips;s++)for(int k=0;k<tr.ship[s].cargo;k++){CGPoint p=tFoot(s,k);CGFloat e=fabs(p.x-x)+(716-p.y)*.5;if(e<d){d=e;tShip=s;tCell=k;}}tSide=1;lb_sound(SE_MOVE);}
        if(b&(TL|TR)&&tr.nShips){tShip=(tShip+(b&TL?tr.nShips-1:1))%tr.nShips;lb_sound(SE_MOVE);say(F(@"货先装 %@",zh(tr.ship[tShip].name)));}
        if(b&A_&&tr.nWares){const int dear=tr.ware[tWare].dear;if(buyOne(0)){lb_sound(SE_OK);if(!dear&&tr.ware[tWare].dear&&tr.ware[tWare].left)say(@"自家的份额买完了。再买要跟别家匀，单价加倍");}}
        if(b&(Y_|ZR_)&&tr.nWares){const int one=b&ZR_&&tr.nShips?tShip+1:0;      // 买满：全队，或者只装选中的这一条
            if(one&&!freeHold(tShip))say(F(@"%@ 已经装满了",zh(tr.ship[tShip].name)));else if(rest()<tr.ware[tWare].price)say(@"剩下的钱不够买一舱");else{const int dear=tr.ware[tWare].dear;if(buyOne(0)){lb_sound(SE_OK);memset(&job,0,sizeof job);job.what=JOB_BUY;job.n=1;job.to=one;job.dear=dear;}}}
        return 0;
    }
    if(tSide==2){
        int o[25],n=trays(o),w=trayWide(n);if(b&LEFT){if(tBill%w)step(&tBill,-1,n);else{tSide=tr.nShips?1:0;tShip=MAX(0,tr.nShips-1);tCell=9;settle();lb_sound(SE_MOVE);}}
        if(b&RIGHT)step(&tBill,1,n);if(b&UP&&tBill>=w)step(&tBill,-w,n);if(b&DOWN){if(tBill/w<(n-1)/w)step(&tBill,w,n);else if(tr.nWares){tSide=0;tWare=tr.nWares-1;lb_sound(SE_MOVE);}}
        if(b&A_&&n){int s=o[tBill]/10,k=o[tBill]%10-5;if(!freeHold(s))say(@"船上没有空舱，先退掉一舱");else{carry(s,T_BACK+k,onBoard(tPaper,trayAt(tBill,n)));lb_sound(SE_OK);}settle();}
        return 0;
    }
    int c=tr.nShips?tr.ship[tShip].cargo:0;
    if(b&LEFT){if(tCell)tCell--;else if(tShip){tShip--;tCell=tr.ship[tShip].cargo-1;}lb_sound(SE_MOVE);}
    if(b&RIGHT){int q[25];if(tCell+1<c)tCell++;else if(tShip+1<tr.nShips){tShip++;tCell=0;}else if(trays(q)){tSide=2;tBill=0;}lb_sound(SE_MOVE);}
    if(b&(TL|TR)&&tr.nShips){tShip=(tShip+(b&TL?tr.nShips-1:1))%tr.nShips;lb_sound(SE_MOVE);}
    if(b&UP&&tTwo()&&tCell>=3){tCell-=3;lb_sound(SE_MOVE);}
    if(b&DOWN){if(tTwo()&&tCell<3&&c>3)tCell=MIN(c-1,tCell+3);else if(tr.nWares){CGFloat x=tFoot(tShip,tCell).x,d=1e9;for(int i=0;i<tr.nWares;i++){CGFloat e=fabs(wX(i)+60-x);if(e<d){d=e;tWare=i;}}tSide=0;}lb_sound(SE_MOVE);}
    settle();if(tSide!=1)return 0;LBHold *h=cellAt();
    if(b&A_&&h&&h->id!=NOGOODS){
        int full=1;for(int k=0;k<5;k++)full&=tr.ship[tShip].tray[k].id!=NOGOODS;
        if(!h->fresh&&full)say(@"这条船待卖的格子满了");else{carry(tShip,T_SELL+tCell,onBoard(tQuay,tFoot(tShip,tCell)));lb_sound(SE_OK);settle();}
    }
    if(b&Y_&&tr.nShips)haul(tShip,tShip+1);
    return 0;
}
static int tradeTap(CGFloat x,CGFloat y){                  // 点一下选中，再点一下就买卖
    for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){
        int w=hit[i].what,a=hit[i].arg;dirty=1;
        if(w==HIT_KEY)return tradePress(a);
        if(w==HIT_TAB&&!loaded(a)&&!waiting(a)&&tr.nWares){tSide=0;tShip=a;lb_sound(SE_MOVE);say(F(@"货先装 %@",zh(tr.ship[a].name)));return 0;}      // 空船没货可卖：点它就是选它来装
        if(w==HIT_TAB){tSide=1;tShip=a;haul(a,a+1);return 0;}
        if(w==HIT_ROW){if(!tSide&&tWare==a)return tradePress(A_);tSide=0;tWare=a;lb_sound(SE_MOVE);return 0;}
        if(w==HIT_SLOT){if(tSide==1&&tShip==a/10&&tCell==a%10)return tradePress(A_);tSide=1;tShip=a/10;tCell=a%10;lb_sound(SE_MOVE);return 0;}
        if(w==HIT_PICK){if(tSide==2&&tBill==a)return tradePress(A_);tSide=2;tBill=a;lb_sound(SE_MOVE);return 0;}
    }
    return 0;
}
void logbook_trade(void){
    tSide=!tr.nWares&&tr.nShips;tWare=tShip=tCell=tBill=0;nFly=job.what=tGoal=0;memset(tKept,0,sizeof tKept);settle();toast=nil;nHit=0;lb_pad();dirty=1;
    for(int n=0,go=0;;){
        float x,y;unsigned b=lb_pad();
        @autoreleasepool{
            const int tap=tapOn(&x,&y);if(job.what){jobStep();dirty=1;}else{if(n&&b)go=tradePress(b);if(n&&!go&&!job.what&&tap)go=tradeTap(x,y);}      // 正搬着，按的键不算
            if(toast&&(mach_absolute_time()-toastAt)/24000000.>2.6){toast=nil;dirty=1;}
            if(nFly){int m=0;for(int i=0;i<nFly;i++)if(tGone(i)<1)tFly[m++]=tFly[i];nFly=m;dirty=1;}
            if(dirty&&!go){dirty=0;painted(!n,^{tradeNow();});}
        }
        if(go){if(lb_trade_close(go==2))break;go=0;n=0;settle();lb_pad();dirty=1;if(*tr.hint){say(zh(tr.hint));*tr.hint=0;}continue;}   // 店主没谈拢就接着改，他说的话写在页上
        if(!n++)atomic_store(&lbOpen,1);
        if(!turnOver())break;
    }
    atomic_store(&lbOpen,0);
}
