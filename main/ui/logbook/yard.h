// 造船厂：自己的船连船底立在船台上，可以拖着转一圈看；右边一张纸写这艘船和能对它做的事，挑一件、盖火漆就办。
// ---------- 状态 ----------
enum{YV_SHIP,YV_BILL,YV_LOCAL};
static LBYard *yd;static int yView,yRow,yGrip,ySpin,yTurned,yWay;static double yTurn,yFrom;static float yGx;static uint64_t yCame;static NSString *yNote;static int yAsking;   // yAsking：正替原程序问一句
static const short yOrder[]={YD_FIX,YD_REFIT,YD_JOIN,YD_CREW,YD_CAPTAIN,YD_SAME,YD_SELL,YD_BUY};
static LBBerth *yB(void){return &yd->b[yd->at];}
static int yActs(int *o){int n=0;for(int i=0;i<8;i++)if(yB()->deed[yOrder[i]].shown)o[n++]=yOrder[i];return n;}
static int yAct(void){int o[8],n=yActs(o);return n?o[MIN(yRow,n-1)]:-1;}
static NSString *yWord(int k){return k==YD_FIX?@"修理":k==YD_REFIT?@"改造":k==YD_CREW?@"分配水手":k==YD_CAPTAIN?@"任命舰长":k==YD_JOIN?@"编进船队":k==YD_SAME?@"照样再造一艘":k==YD_SELL?@"卖给船厂":@"买下这艘";}
static NSString *yName_(LBBerth *b){return zh(*b->s.name?b->s.name:b->s.typeName);}
static double yGone(void){return (mach_absolute_time()-yCame)/24e6;}
static void yPick_(int act){int o[8],n=yActs(o);yRow=0;for(int i=0;i<n;i++)if(o[i]==act)yRow=i;}
static void ySettle(void){                                 // 停到一艘船上：受伤修得起的先指着修理，停坞的先指着编进船队
    LBDeed *q=&yB()->deed[YD_FIX];yPick_(yB()->group==2?YD_BUY:q->on?YD_FIX:yB()->group?YD_JOIN:YD_REFIT);}
static void yGo_(int at){if(at<0||at>=yd->n||at==yd->at)return;yWay=at>yd->at?1:-1;yd->at=at;yCame=mach_absolute_time();yTurn=0;yView=YV_SHIP;yd->name[0]=0;yd->say[0]=0;yNote=nil;ySettle();dirty=1;lb_sound(SE_MOVE);}
static int yFirst(int g){for(int i=0;i<yd->n;i++)if(yd->b[i].group==g)return i;return -1;}
// ---------- 一张单子卖几条（内测 某位玩家） ----------
// 能卖的有两条以上，“卖给船厂”翻开的就是一张单子：正看着的那条先勾上，点哪一行勾哪条，船台上换成那条给人认；一道火漆一起卖
static int sIx[LB_YARD],sN,sAt,sTop,sRows=7;static CGFloat sH=62;
static int ySelling(void){return yView==YV_BILL&&yd->act==YD_SELL&&sN>1;}
static int sTicked(void){int n=0;for(int i=0;i<sN;i++)n+=yd->tick[sIx[i]]!=0;return n;}
static void sOpen(void){memset(yd->tick,0,sizeof yd->tick);sN=sAt=sTop=0;sIx[sN++]=yd->at;for(int g=1;g>=0;g--)for(int i=0;i<yd->n;i++)if(i!=yd->at&&yd->b[i].group==g&&yd->b[i].deed[YD_SELL].on)sIx[sN++]=i;      /* 要卖的多半是停着的 */yd->tick[yd->at]=1;}
static void sLook(int row){sAt=row;if(yd->at!=sIx[row])yWay=sIx[row]>yd->at?1:-1,yd->at=sIx[row],yCame=mach_absolute_time(),yTurn=0;dirty=1;}
// ---------- 画 ----------
static void yHead(void){
    static NSString *const T[3]={@"随行",@"停坞",@"现货"};CGFloat x=52;pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,20,700,76));NSString *s=phone?@"造船厂":F(@"%@造船厂",zh(yd->town));{CGFloat all=widthOf(s,BRUSH,50)+44+46+50;const int g=yd->n?yB()->group:0;for(int i=0;i<3;i++)all+=widthOf(T[i],BRUSH,i==g?38:28)+widthOf(F(@"%d",yd->count[i]),NUM,i==g?25:20)+29;
    if(!phone||all<(lineRoom(paperLeft(PG))-backRoom())/Z)caption(s,x,84,50,L_),x+=widthOf(s,BRUSH,50)+44;}      // 窄屏手机放不下：不写页名，把切换那一排留全，和航线图一样
    knob(@"L",x+15,66);spot(CGRectMake(x-16,30,62,70),HIT_KEY,TL);x+=46;int g=yd->n?yB()->group:0;
    for(int i=0;i<3;i++){int on=i==g;CGFloat z=on?38:28;NSString *q=F(@"%d",yd->count[i]);if(!yd->count[i])CGContextSaveGState(cx),CGContextSetAlpha(cx,.4);caption(T[i],x,80,z,L_);CGFloat w=widthOf(T[i],BRUSH,z);text(q,x+w+5,80,NUM,on?25:20,on?WINE:INK,L_);w+=widthOf(q,NUM,on?25:20)+5;if(!yd->count[i])CGContextRestoreGState(cx);else spot(CGRectMake(x-8,30,w+16,70),HIT_TAB,i);x+=w+24;}
    knob(@"R",x+10,66);spot(CGRectMake(x-14,30,60,70),HIT_KEY,TR);unpin();dated();
}
// 船签一字排开：随行、停坞、现货，左右一路走过去。右边那排钮有几个、写几个字，船坞里各不相同，所以钮先画，牌子只排到钮的左边为止。
// 排不下就左右滑：手拖、点露出半块的那张、方向键都行，正看着的那条总在里头；宽窄调一调，右头一定露出半块，看得出后头还有
static CGFloat yStop,yKept;static int yHad;static double yOff,yOffTo,yOffWas;static int yTagAt=-1,ySlip;static float ySlipX;static CGRect yBand;static uint64_t yOffAt;      // yStop：牌子到画布哪里为止；yKept：平常那一页排到哪里，账单、问话开着时照旧停在那儿；yHad：这趟进门见过“全部修好”；yOff：滑过去多少；ySlip：1 按在牌子上 2 已经拖开了 3 这一下不算
static void yStopAt(CGFloat x){keysIn();yStop=CGRectGetMinX(onCanvas(CGRectMake(x+24,1020,1,48)))+MX;unpin();}      // x 是按键条画完以后剩下的右端，最左那个钮从 x+24 起
static CGFloat yWide(NSString *s){return !s?0:byTouch()?MAX(42,widthOf(s,KAI,23)+25.2)+28:widthOf(s,KAI,21)+10+MAX(30,widthOf(named(@"A"),KAI,18)+18)+28;}      // 确定那个钮写这几个字占多宽，同 key()
static CGFloat yRoom(void){                               // 上下翻选项时确定那个钮有长有短：照这艘船最长的那个词留好，牌子才不跟着一伸一缩
    if(!yd->n||yView||yAsking||yB()->group==2)return 0;int o[8],n=yActs(o);CGFloat w=0;for(int i=0;i<n;i++)if(yB()->deed[o[i]].on)w=MAX(w,yWide(yWord(o[i])));return MAX(0,w-(yB()->deed[yAct()].on?yWide(yWord(yAct())):0));
}
static void yTags(void){
    // 牌子不许伸到钮待过的地方。账单、问话一开，钮少了，从前牌子跟着往右伸，正好压住“全部修好”原来的位置：点了没见动静、隔半秒再点一下，就跳去现货船，原位再盖章就买下了（内测 某位玩家，成品包隔 0.4 秒以上局局中）。
    // 修完以后那个钮没了，它待过的地方也照样空着
    CGFloat stop=yStop;if(!yView&&!yAsking&&(yd->fixOk||!yHad))yKept=yStop,yHad|=yd->fixOk;else if(yKept>0)stop=MIN(stop,yKept);
    enum{WIDE=218,GAP=10};const CGFloat home=phone?20:48,room=(MIN(stop,phone?paperLeft(PG):canvas.w)-pinLeft(home))/Z-(phone?20:24);if(yd->n<1||room<120)return;
    const int fits=yd->n*WIDE-GAP<=room;const CGFloat step=fits?WIDE:room/(MAX(1,floor(room/WIDE-.25))+.5),all=yd->n*step-GAP,most=MAX(0,all-room);
    const int now=yd->at+100*yd->n+10000*(int)room;if(now!=yTagAt){const CGFloat l=(yd->at-(yd->at>0?.25:0))*step,r=(yd->at+1+(yd->at<yd->n-1?.25:0))*step-GAP-room;const int first=yTagAt<0;yTagAt=now;if(yOffTo>l)yOffTo=l;if(yOffTo<r)yOffTo=r;if(first)yOff=MAX(0,MIN(most,yOffTo)),dirty=1;}
    yOffTo=MAX(0,MIN(most,yOffTo));if(ySlip==2)yOff=yOffTo;else{const uint64_t n=mach_absolute_time();const double t=MIN(.05,(n-yOffAt)/24e6);yOffAt=n;yOff+=(yOffTo-yOff)*(1-exp(-t*13));if(fabs(yOffTo-yOff)<.4){if(yOff!=yOffTo)yOff=yOffTo,dirty=1;}else dirty=1;}      // 纸画在牌子前头：到位这一帧它还当在滑，再照常画一遍
    pinTo(EDGE_BOTTOM|EDGE_LEFT,CGRectMake(48,1006,room,60),Z,home,14);const CGRect band=CGRectMake(48,1006,room,60);yBand=onCanvas(CGRectInset(band,0,-8));
    CGContextSaveGState(cx);if(!fits)CGContextClipToRect(cx,YR(CGRectMake(yOff>0?48:28,990,room+(yOff>0?0:20)+(yOff<most?0:20),90)));
    for(int i=0;i<yd->n;i++){LBBerth *b=&yd->b[i];const CGRect r=CGRectMake(48+i*step-yOff,1006,step-GAP,60),seen=CGRectIntersection(r,band);if(CGRectIsNull(seen)||seen.size.width<2)continue;const int on=i==yd->at,bad=b->group<2&&b->s.dur<b->s.durMax;const CGFloat m=CGRectGetMidX(r);slip(r,on);fit(yName_(b),m,1034,KAI,22,on?WINE:INK,C_,step-28);
        text(b->group==2?F(@"现货　%@",num(b->deed[YD_BUY].pay)):bad?F(@"%@　受损",b->flag?@"旗舰":b->group?@"停坞":@"随行"):b->flag?@"旗舰":b->group?@"停坞":@"随行",m,1056,KAI,16,bad?WINE:SEPIA,C_);spot(seen,HIT_ROW,i);}
    CGContextRestoreGState(cx);unpin();
    static int told=-1;if(told<0)told=getenv("HIT_LOG")!=NULL;if(told)for(int i=0;i<nHit;i++)if(hit[i].what==HIT_KEY&&(hit[i].arg==PINCH_||hit[i].arg==PLUS))fprintf(stderr,"DOOR %d %.1f %.1f %.1f %.1f 牌子上边 %.1f\n",hit[i].arg,CGRectGetMinX(hit[i].r)+MX,CGRectGetMinY(hit[i].r)+MY,CGRectGetMaxX(hit[i].r)+MX,CGRectGetMaxY(hit[i].r)+MY,CGRectGetMinY(yBand)+MY+8*Z);
    if(told)fprintf(stderr,"TAGS 随行%d 停坞%d 现货%d 手机%d 共%d 当前%d 牌子 %.1f-%.1f 钮左边 %.1f 纸左边 %.1f 当前那条 %.1f-%.1f 滑 %.1f/%.1f 画布 %.1f\n",yd->count[0],yd->count[1],yd->count[2],phone,yd->n,yd->at,CGRectGetMinX(yBand)+MX,CGRectGetMaxX(yBand)+MX,yStop,paperLeft(PG),pinLeft(home)+(yd->at*step-yOff)*Z,pinLeft(home)+((yd->at+1)*step-GAP-yOff)*Z,yOff,most,canvas.w);      // 走查用框量，不靠眼看
}
static int ySlide(int down,float px,float py){             // 手指、鼠标按着牌子左右拖。返回 1：这一下归牌子，别去转船
    // 只认刚按下的那一刻。点“全部修好”，账单翻开、钮少了，牌子会伸到手底下：手还没松的那一下、跟着连点的几下（3）都不归牌子，不然就跳去别的船，再盖章成了买船（内测 某位玩家）
    static float x0,y0;static int held;const int fresh=down&&!held;held=down;if(fresh&&!ySlip&&!yGrip&&!yAsking&&CGRectContainsPoint(yBand,CGPointMake(px,py))){const uint64_t t=mach_absolute_time();const int chain=tapWas.t&&!tapLate(t);if(chain)tapWas.t=t;ySlip=chain?3:1,ySlipX=x0=px,y0=py,yOffWas=yOff;}if(!ySlip)return 0;
    float a,b;lb_tap(&a,&b);                                // 平常一按下就算点中，拖之前船就换了：这一排先扣住，松手时没拖过才算点
    if(!down){const int go=ySlip;ySlip=0;dirty=1;if(go==1)for(int i=nHit-1;i>=0;i--)if(hit[i].what==HIT_ROW&&CGRectContainsPoint(hit[i].r,CGPointMake(x0,y0))){yGo_(hit[i].arg);break;}return 1;}
    if(ySlip==1&&fabsf(px-ySlipX)>14*(canvas.tap>0?canvas.tap/44:1))ySlip=2;if(ySlip==2){const double to=yOffWas-(px-ySlipX)/Z;if(to!=yOffTo)yOffTo=to,dirty=1;}return 1;
}
// 平时场上只有船。有人说话才出来：和对话框同一套真半身，站在镜头前，身子伸到屏幕下沿以外；话写在胸前那张纸上。原程序替他问事时话在右边纸上，这里只站人
enum{TALKS=7};static char ySaying[512];static uint64_t yTalk;    // 进门提的那句停几秒；正说着的话，从什么时候说起
static double yTold(void){return (mach_absolute_time()-yTalk)/24e6;}
static void yKeeper(void){
    if(!yd->say[0]){ySaying[0]=0;return;}if(strcmp(ySaying,yd->say))strlcpy(ySaying,yd->say,sizeof ySaying),yTalk=mach_absolute_time();
    const double t=yTold(),a=MIN(1,t/.22)*(yView||yAsking?1:1-MAX(0,MIN(1,(t-TALKS+.25)/.25)));if(a<1)dirty=1;
    if(a<1){CGContextSaveGState(cx);CGContextSetAlpha(cx,a);CGContextBeginTransparencyLayer(cx,NULL);}
    const CGFloat h=phone?580:600,w=h*768/998;const CGRect him=CGRectMake(24,1080-h,w,h);pinTo(EDGE_BOTTOM|EDGE_LEFT,him,phone?1.1:1,24,0);sayWho(yd->sayBust,him);unpin();
    if(!yAsking){
        NSString *s=zh(yd->say);const CGFloat W=MIN(phone?640:860,MAX(560,widthOf(s,KAI,27)+92)),lines=ceil(widthOf(s,KAI,27)/(W-92)+.02)+([s componentsSeparatedByString:@"\n"].count-1),H=74+36*lines+18;const CGRect r=CGRectMake(40,992-H,W,H);
        if(phone)pinTo(EDGE_BOTTOM|EDGE_LEFT,r,1.1,24,112);else pin(EDGE_BOTTOM|EDGE_LEFT,r);vellum9(r);
        CGContextSaveGState(cx);path(CGRectInset(r,12,11),5);CGContextClip(cx);CGContextSetAlpha(cx,.5);{const CGFloat m=H+14,n=m*2544/530;image(art(@"say.webp"),CGRectMake(CGRectGetMaxX(r)-n-10,r.origin.y-7,n,m));}CGContextRestoreGState(cx);
        if(*yd->sayWho)text(zh(yd->sayWho),r.origin.x+46,r.origin.y+46,BRUSH,32,WINE,L_);rule(r.origin.x+46,r.origin.y+58,CGRectGetMaxX(r)-46,r.origin.y+58,HEX(0x8a6030,.42),1);para(s,r.origin.x+46,r.origin.y+62,W-92,H-70,27,36,INK);unpin();
    }
    if(a<1){CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);}
}
static void yBetter(NSString *k,NSString *v,double now,double was,int less,CGFloat x,CGFloat x2,CGFloat y){   // 现货旁写和旗舰差多少
    text(k,x,y,KAI,21,SEPIA,L_);CGFloat w=0;double d=now-was;if(d)w=text(F(@"%+.0f",d),x2,y,NUM,18,(d>0)!=less?LEAF:WINE,R_)+8;text(v,x2-w,y+1,NUM,24,INK,R_);rule(x,y+13,x2,y+13,HEX(0x8a6030,.22),1);
}
static void yNameRow(LBBerth *b,CGFloat y){                // 船名：压着凹槽的一栏，按 Y 或点它就地改写
    yField=CGRectMake(PA+76,y,PB-PA-76-(hrPen==4&&byTouch()?NMB+14:0),58);text(@"船名",PA,y+38,KAI,22,SEPIA,L_);hrGroove(yField,hrPen==4);if(hrPen!=4)fit(*yd->name?zh(yd->name):b->group==2?yName_(b):zh(b->s.typeName),yField.origin.x+22,y+41,KAI,30,INK,L_,yField.size.width-44);spot(yField,HIT_KEY,Y_);
}
static CGFloat yTopHalf(LBBerth *b){                       // 纸的上半：这是艘什么船
    CGFloat x=PA,x2=PB,a=(x+x2)/2-18,c=a+36;LBShip *s=&b->s;fit(yName_(b),x,176,BRUSH,50,INK,L_,480);
    fit(b->group==2?F(@"%@　现货，当场就能开走",zh(s->typeName)):F(@"%@　%@%@",zh(s->typeName),b->flag?@"旗舰":b->group?@"停在船坞":@"随行",*b->captain?F(@"　舰长 %@",zh(b->captain)):b->group?@"":@"　还没有舰长"),x,216,KAI,22,SEPIA,L_,x2-x);if(yd->n>1)of(yd->at,yd->n);
    if(b->group==2){LBShip *f=yd->count[0]?&yd->b[0].s:NULL,z=*s;if(!f)f=&z;head(f==&z?@"这艘船":F(@"这艘船，和旗舰「%@」比",zh(f->name)),x,268,x2);
        yBetter(@"耐久",F(@"%d",s->durMax),s->durMax,f->durMax,0,x,a,318);yBetter(@"炮门",F(@"%d",s->gunCount),s->gunCount,f->gunCount,0,c,x2,318);
        yBetter(@"横帆",F(@"%d∠%d",s->sailA[0],s->sailA[1]),s->sailA[0],f->sailA[0],0,x,a,366);yBetter(@"纵帆",F(@"%d∠%d",s->sailB[0],s->sailB[1]),s->sailB[0],f->sailB[0],0,c,x2,366);
        yBetter(@"货舱",F(@"%d",s->cargo),s->cargo,f->cargo,0,x,a,414);yBetter(@"物资仓库",F(@"%d",s->stores),s->stores,f->stores,0,c,x2,414);
        yBetter(@"最多水手",F(@"%d",s->cap),s->cap,f->cap,0,x,a,462);yBetter(@"最少水手",F(@"%d",s->need),s->need,f->need,1,c,x2,462);return 520;}
    int bad=s->dur<s->durMax;text(@"耐久",x,266,KAI,22,INK,L_);meter(x+66,252,370,12,s->durMax?(CGFloat)s->dur/s->durMax:0,0,bad?WINE:HEX(0x9b6d2c,1),HEX(0x5b3a1e,.2));text(F(@"%d / %d",s->dur,s->durMax),x2,268,NUM,25,bad?WINE:INK,R_);
    text(@"水手",x,312,KAI,22,INK,L_);meter(x+66,298,370,12,s->cap?(CGFloat)s->crew/s->cap:0,0,s->crew<s->need?WINE:HEX(0x9b6d2c,1),HEX(0x5b3a1e,.2));if(s->cap){CGFloat q=x+66+370.*s->need/s->cap;rule(q,292,q,316,WINE,2.5);}text(F(@"%d / %d",s->crew,s->cap),x2,314,NUM,25,s->crew<s->need?WINE:INK,R_);
    entry(@"横帆",F(@"%d ∠ %d",s->sailA[0],s->sailA[1]),x,a,362,INK);entry(@"纵帆",F(@"%d ∠ %d",s->sailB[0],s->sailB[1]),c,x2,362,INK);
    entry(@"火炮",s->gun<6?F(@"%@炮 %d 门",zh(s->gunName),s->gunCount):@"未装",x,a,406,s->gun<6?INK:SEPIA);int used=0;for(int k=0;k<s->cargo;k++)used+=s->goods[k].id!=NOGOODS;entry(@"货舱",F(@"%d 间，装了 %d",s->cargo,used),c,x2,406,INK);return 452;
}
static void yPay(int64_t v,int in,CGFloat y){              // 付多少，付完剩多少
    CGFloat x=PA;text(in?@"到手":@"要付",x,y,KAI,22,SEPIA,L_);CGFloat w=text(num(v),x+64,y+6,NUM,46,in?LEAF:v>(int64_t)lb.gold?WINE:INK,L_);coin(x+64+w+20,y-9,12);
    int64_t r=(int64_t)lb.gold+(in?v:-v);text(@"手上",x,y+44,KAI,22,SEPIA,L_);w=text(num(lb.gold),x+64,y+45,NUM,24,INK,L_);text(F(@"→ %@",num(r)),x+72+w,y+45,NUM,24,r<0?WINE:INK,L_);
}
static NSString *yRight(int k,LBDeed *q){return k==YD_REFIT||k==YD_CREW||k==YD_CAPTAIN||k==YD_JOIN?@"›":q->pay?num(q->pay):@"";}
static NSString *yAside(int k,LBBerth *b){
    LBDeed *q=&b->deed[k];if(!q->on)return U(q->why);LBShip *s=&b->s;
    if(k==YD_FIX)return F(@"%d 点，1 天",s->durMax-s->dur);if(k==YD_REFIT)return @"帆、舱室、炮、船首像";if(k==YD_CREW)return s->crew<s->need?F(@"还差 %d 人才能开船",s->need-s->crew):F(@"现有 %d 人",s->crew);
    if(k==YD_CAPTAIN)return *b->captain?F(@"现在是%@",zh(b->captain)):@"还没有舰长";if(k==YD_JOIN)return yd->fleet<5?F(@"船队现有 %d 艘",yd->fleet):@"船队满五艘，要换下一艘";if(k==YD_SAME)return q->days?F(@"%d 天",q->days):@"当天";return @"";
}
static void ySheet(void){
    LBBerth *b=yB();onPaper(PG);vellum9(PG);CGFloat y=yTopHalf(b),x=PA,x2=PB;int o[8],n=yActs(o);
    if(b->group==2){LBDeed *q=&b->deed[YD_BUY];head(@"买下它",x,y+12,x2);yNameRow(b,y+34);
        entry(@"停放",yd->fleet<5?F(@"编进船队，第 %d 艘",yd->fleet+1):@"船队满五艘，先停在船坞",x,x2,y+136,INK);entry(@"水手",@"买下以后再分配",x,x2,y+184,INK);yPay(q->pay,0,y+274);if(!q->on)text(U(q->why),x,y+364,KAI,22,SEPIA,L_);
        sealBy(CGRectMake(1722,868,104,118),@"买下",q->on,@"A",A_);sealOnly();offPaper();return;}      // 账都写在这一页上，盖一下就成交，不再问第二遍
    const CGFloat rh=rowOf(68,n,956-y);for(int i=0;i<n;i++){
        LBDeed *q=&b->deed[o[i]];int on=i==yRow;CGRect r=CGRectMake(x-12,y+i*rh,x2-x+24,rh-6);const CGFloat by_=CGRectGetMidY(r)+11;if(on)hrGroove(r,1);else rule(x,CGRectGetMaxY(r)+3,x2,CGRectGetMaxY(r)+3,HEX(0x8a6030,.25),1);Ink c=q->on?on?WINE:INK:fade(SEPIA,.75);
        CGFloat z=text(yWord(o[i]),x+4,by_,KAI,29,c,L_),w=0;NSString *v=yRight(o[i],q);int coins=![v isEqualToString:@"›"]&&v.length;if(q->on||coins)w=text(v,x2-4,by_,NUM,coins?28:34,!q->on?fade(SEPIA,.75):o[i]==YD_SELL?LEAF:c,R_);if(coins&&q->on)coin(x2-w-22,by_-10,11),w+=30;
        CGFloat at=x+z+22,room=x2-w-20-at;NSString *s=yAside(o[i],b);if(room>60)fit(s,at,by_-1,KAI,20,(o[i]==YD_CREW&&b->s.crew<b->s.need)||(o[i]==YD_FIX&&q->on)?WINE:SEPIA,L_,room);spot(r,HIT_PICK,i);
    }
    y+=n*rh+30;NSString *t=yd->fixN>1&&yd->fixOk?F(@"船队里 %d 艘受了伤。一起修只等 1 天，分开修每艘各等 1 天。",yd->fixN):b->group==1?@"停在船坞的船不随船队出海。":b->s.crew<b->s.need&&!b->group?@"水手不够的船开不出港。":nil;if(t&&y<940)para(t,x,y-14,x2-x,980-y,21,32,SEPIA);offPaper();
}
static void yBill(void){                                   // 就要成交：上半还是这艘船，下半把账写全，盖火漆
    LBBerth *b=yB();int k=yd->act,all=k<0;LBDeed *q=all?NULL:&b->deed[k];CGFloat x=PA,x2=PB,y;onPaper(PG);vellum9(PG);
    if(all){text(@"全部修好",x,184,BRUSH,54,INK,L_);text(F(@"船队里受了伤的 %d 艘，一起修",yd->fixN),x,226,KAI,23,SEPIA,L_);rule(x,250,x2,250,HEX(0x8a6030,.45),1);y=300;}
    else{y=yTopHalf(b)+42;text(yWord(k),x,y,BRUSH,40,WINE,L_);CGFloat w=widthOf(yWord(k),BRUSH,40);rule(x+w+16,y-12,x2,y-12,HEX(0x8a6030,.45),1);y+=54;}
#define YL(a,v,c) {entry(a,v,x,x2,y,c);y+=50;}
    if(all){for(int i=0;i<yd->n;i++){LBBerth *t=&yd->b[i];if(t->group||t->s.dur>=t->s.durMax)continue;YL(zh(t->s.name),F(@"耐久 %d → %d",t->s.dur,t->s.durMax),INK)}YL(@"工期",@"一起修，只等 1 天",INK)}
    else if(k==YD_FIX){YL(@"耐久",F(@"%d → %d",b->s.dur,b->s.durMax),INK)YL(@"工期",@"1 天",INK)if(yd->fixN>1&&yd->fixOk)YL(@"还有伤船",F(@"%d 艘，一起修也只等 1 天",yd->fixN-1),WINE)}
    else if(k==YD_SELL){int used=0;for(int i=0;i<b->s.cargo;i++)used+=b->s.goods[i].id!=NOGOODS;YL(@"水手",b->s.crew?F(@"%d 人，接着分到其余船上",b->s.crew):@"船上没有人",INK)YL(@"货舱",used?F(@"%d 舱货，接着分到其余船上",used):@"空的",INK)YL(@"卖了以后",F(@"名下还有 %d 艘",yd->count[0]+yd->count[1]-1),INK)}
    else{yNameRow(b,y-30);y+=76;YL(@"工期",q->days?F(@"%d 天造好，和这艘一个样",q->days):@"当天",INK)YL(@"停放",yd->fleet<5?F(@"编进船队，第 %d 艘",yd->fleet+1):@"船队满五艘，先停在船坞",INK)}
    if((all||k==YD_FIX)&&yd->smith)YL(@"船匠",F(@"%@ 省下 %@（%d%%）",zh(yd->smithName),num((all?yd->fixWas:(b->s.durMax-b->s.dur)*10)-(all?yd->fixAll:q->pay)),yd->smith),LEAF)
#undef YL
    yPay(all?yd->fixAll:q->pay,!all&&k==YD_SELL,MAX(y+64,all?700:800));sealBy(CGRectMake(1722,868,104,118),k==YD_SELL?@"卖掉":all||k==YD_FIX?@"动工":@"成交",1,@"A",A_);if(all||k==YD_FIX)sealFor("船厂");else sealOnly();offPaper();
}
static void ySellRow(int i,CGRect r,int peek){
    const LBBerth *b=&yd->b[sIx[i]];const int on=i==sAt,tick=yd->tick[sIx[i]];const CGFloat x=PA,x2=PB,m=CGRectGetMidY(r);if(on&&!peek)hrGroove(r,1);else rule(x,CGRectGetMaxY(r)+3,x2,CGRectGetMaxY(r)+3,HEX(0x8a6030,.25),1);
    const CGRect q=CGRectMake(x+4,m-14,28,28);box(q,4,HEX(0xfff8e4,.8));rim(q,4,tick?WINE:HEX(0x8a6030,.7),2);if(tick){CGContextSaveGState(cx);ink(WINE,4.5);CGContextSetLineCap(cx,kCGLineCapRound);CGContextSetLineJoin(cx,kCGLineJoinRound);CGContextMoveToPoint(cx,q.origin.x+6,YY(q.origin.y+14));CGContextAddLineToPoint(cx,q.origin.x+12,YY(q.origin.y+21));CGContextAddLineToPoint(cx,q.origin.x+25,YY(q.origin.y+3));CGContextStrokePath(cx);CGContextRestoreGState(cx);}
    const CGFloat w=text(num(b->deed[YD_SELL].pay),x2-4,m+10,NUM,27,tick?LEAF:SEPIA,R_),z=fit(yName_((LBBerth*)b),x+48,m+10,KAI,28,tick?WINE:INK,L_,250),at=x+48+z+16,room=x2-w-24-at;
    if(room>50)fit(F(@"%@%@",b->group?@"停坞":@"随行",b->s.dur<b->s.durMax?@"　受损":@""),at,m+9,KAI,19,SEPIA,L_,room);if(!peek)spot(r,HIT_PICK,i);
}
static void ySellList(void){
    onPaper(PG);vellum9(PG);const CGFloat x=PA,x2=PB,y0=250;const int n=sTicked();int crew=0,used=0;int64_t pay=0;for(int i=0;i<sN;i++)if(yd->tick[sIx[i]]){const LBBerth *b=&yd->b[sIx[i]];pay+=b->deed[YD_SELL].pay;crew+=b->s.crew;for(int k=0;k<b->s.cargo;k++)used+=b->s.goods[k].id!=NOGOODS;}
    text(yWord(YD_SELL),x,176,BRUSH,50,INK,L_);text(n?F(@"勾上了 %d 艘，一起卖",n):@"点一下就勾上，勾上的一起卖",x,216,KAI,22,SEPIA,L_);rule(x,234,x2,234,HEX(0x8a6030,.45),1);
    sRows=rowsOf(62,7,sN,&sH);sTop=keep(sAt,sTop,sN,sRows);for(int i=sTop;i<sN&&i<sTop+sRows;i++)ySellRow(i,CGRectMake(x-12,y0+(i-sTop)*sH,x2-x+24,sH-6),0);
    if(sTop+sRows<sN&&sRows*sH<7*62-10){const CGFloat y=y0+sRows*sH;CGContextSaveGState(cx);CGContextClipToRect(cx,YR(CGRectMake(x-12,y,x2-x+24,sH*.45)));CGContextSetAlpha(cx,.45);ySellRow(sTop+sRows,CGRectMake(x-12,y,x2-x+24,sH-6),1);CGContextRestoreGState(cx);}
    slider(x2+20,y0,sRows*sH-6,sTop,sN,sRows);rule(x,690,x2,690,HEX(0x8a6030,.45),1);int beds=0,holds=0;for(int i=0;i<yd->n;i++)if(!yd->b[i].group&&!yd->tick[i]){const LBShip *s=&yd->b[i].s;beds+=MAX(0,s->cap-s->crew);for(int k=0;k<s->cargo;k++)holds+=s->goods[k].id==NOGOODS;}      // 随行里不卖的那几条还装得下多少
    entry(@"水手",!crew?@"船上没有人":crew>beds?beds?F(@"%d 人，别的船最多收 %d 人",crew,beds):F(@"%d 人，别的船都满了",crew):F(@"%d 人，接着分到其余船上",crew),x,x2,724,crew>beds?WINE:INK);entry(@"货舱",!used?@"空的":used>holds?holds?F(@"%d 舱货，别的船只空 %d 舱",used,holds):F(@"%d 舱货，别的船都满了",used):F(@"%d 舱货，接着分到其余船上",used),x,x2,766,used>holds?WINE:INK);entry(@"卖了以后",F(@"名下还有 %d 艘",yd->count[0]+yd->count[1]-n),x,x2,808,INK);
    yPay(pay,1,900);sealBy(CGRectMake(1722,868,104,118),@"卖掉",n>0,@"A",A_);sealOnly();offPaper();
}
static NSString *const YL_[3]={@"组建地方舰队",@"编组地方舰队",@"解散地方舰队"};
static void yLocal(void){
    onPaper(PG);vellum9(PG);CGFloat x=PA,x2=PB;text(@"地方舰队",x,184,BRUSH,54,INK,L_);text(@"把停在这里的船交给别人带，替你办事",x,226,KAI,23,SEPIA,L_);rule(x,250,x2,250,HEX(0x8a6030,.45),1);
    for(int i=0;i<3;i++){int on=i==yRow,ok=yd->local[i];CGRect r=CGRectMake(x-12,276+i*84,x2-x+24,74);if(on)hrGroove(r,1);else rule(x,CGRectGetMaxY(r)+5,x2,CGRectGetMaxY(r)+5,HEX(0x8a6030,.25),1);text(YL_[i],x+4,r.origin.y+48,KAI,31,ok?on?WINE:INK:fade(SEPIA,.75),L_);if(!ok)text(i?@"这里没有你的地方舰队":yd->guild==2?@"还没有人能当提督":yd->guild==3?@"这里没有闲着的船":@"现在不能组建",x2-4,r.origin.y+46,KAI,20,SEPIA,R_);spot(r,HIT_PICK,i);}
    para(@"能当提督的人，统率力要到 150，手上也没有别的船队。等级越高统率力越高，魅力和精神高的人涨得快。\n组建一支地方舰队要 100,000 金币。",x,548,x2-x,300,24,36,SEPIA);offPaper();      // 原函数 9d130、9d350
}
static void yAsk_(void){onPaper(PG);vellum9(PG);text(*yd->sayWho?zh(yd->sayWho):@"要这样办吗",PA,184,BRUSH,*yd->sayWho?44:54,INK,L_);rule(PA,214,PB,214,HEX(0x8a6030,.45),1);para(zh(yd->say),PA,240,PB-PA,560,30,48,INK);sealBy(CGRectMake(1722,868,104,118),@"就这样",1,@"A",A_);offPaper();}
static int yEasel(void){return yd->count[0]+yd->count[1]>0;}      // 纹章是全船队一枚：没有自己的船、只看现货时不立
static CGFloat yUnder(void){                                // 页名那一行的下沿；手机上日期挪到了页名底下，就从日期的下沿算
    if(phone)topLine();else pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,20,700,76));const CGFloat y=canvas.h-CGPointApplyAffineTransform(CGPointMake(0,phone?86:92),unitOf()).y;unpin();return y;
}
// 画架最小也要占 166 宽，立在船右边。窄屏（iPhone SE）纸占去一半，右边不够，船就往左靠一点，最多 150，左边也得留 480 给船头。在台上叫（要看 stageL、stageR）
static CGFloat yLean(void){return yEasel()?MAX(0,MIN(MIN(150,SLIP_X-MAX(0,stageL)-480),SLIP_X+272-(stageR-16-166-222))):0;}      // 166 是画架，222 是捏船的台子
static int yMine(void){return yd->n&&yB()->group<2&&forge_lost()!=1;}      // 台上是自己的船才捏得，现货不行；显卡画不了的不出这张台子
static void yardNow(void){
    slipHead=yUnder();
    onStage(SLIP_X,paperLeft(PG));scene(@"yard");slipLean=-yLean();if(yd->n&&!yAsking){if(atomic_load(&slipStage))yCame=mach_absolute_time();double t=MIN(1,yGone()/.22),e=1-(1-t)*(1-t);if(yGrip||ySpin||ySlip==2)moving=1;slipLate=1;const int got=onSlip(&yB()->slip,yTurn,(1-e)*yWay*90,e,0,0,1,0);slipLate=0;if(got==1)yCame=mach_absolute_time(),t=0;if(got<2&&t<1)moving=dirty=1;}
    else if(yd->n)onSlip(&yB()->slip,yTurn,0,1,0,0,1,0);
    slipLean=0;if(yEasel()){const CGFloat left=SLIP_X+272-yLean(),room=stageR-16-left;const int on=yMine(),tight=room<200+8+160;const CGFloat w=tight?196:MIN(300,MAX(200,room*.52));easel_(on&&!tight?left+w+8:left,GROUND,!yView&&!yAsking);
        if(on)bench_(tight?stageL+14+w/2:left+w/2,GROUND+62,w,yB()->slip.craft!=0,!yView&&!yAsking);}      // iPhone SE 这么窄的，右边只站得下画架，台子放到船头底下那块空地
    if(yd->n&&!yTurned&&!yd->say[0])caption(byTouch()?@"按住船拖着看":hand_now()==HAND_PAD?F(@"⟦%@⟧　转着看",U(hand_word(ACT_SPIN))):F(@"按住船拖着看，或按 ⟦%@⟧",U(hand_word(ACT_SPIN))),SLIP_X-yLean(),GROUND+74,22,C_);offStage();
    yHead();rail(960);yKeeper();int was=moving;moving=0;
    if(yAsking)yAsk_();else if(yView==YV_LOCAL)yLocal();else if(!yd->n){onPaper(PG);vellum9(PG);text(@"没有船",PA,184,BRUSH,54,INK,L_);offPaper();}else if(ySelling())ySellList();else if(yView==YV_BILL)yBill();else if(yGrip||ySpin||ySlip==2||yOff!=yOffTo){moving=1;const CGFloat left=floor(paperLeft(PG))-48;stayedIn(CGRectApplyAffineTransform(CGRectMake(left,0,canvas.w-left,canvas.h),CGAffineTransformInvert(unitOf())),F(@"厂%d-%d",yd->at,yRow),^{ySheet();});}else ySheet();moving=was;
    if(hrPen==4){yTags();return;}CGFloat x=1868;if(yAsking){KEY(@"B",@"再想想",B_)KEY(@"A",@"就这样",A_)yStopAt(x);yTags();return;}
    if(yView){KEY(@"B",@"再看看",B_)if(yView==YV_LOCAL)KEY(@"A",@"选定",A_)else{if(!byTouch())KEY(@"A",@"盖章",A_)if(ySelling()&&!byTouch())KEY(@"Y",yd->tick[sIx[sAt]]?@"不卖这艘":@"勾上",Y_)if(yd->act==YD_SAME)KEY(@"Y",@"起船名",Y_)if(yd->act==YD_FIX&&yd->fixN>1&&yd->fixOk)KEY(@"X",@"全部修好",X_)}}
    else{KEY(@"B",@"离开",B_)if(yd->n)if(yB()->deed[yAct()].on)KEY(@"A",yB()->group==2?@"买下":yWord(yAct()),A_)if(yd->fixOk)KEY(@"X",@"全部修好",X_)if(yd->n&&yB()->group==2)KEY(@"Y",@"起船名",Y_)else KEY(@"Y",@"编组船队",Y_)if(yd->guild)KEY(@"−",@"地方舰队",MINUS)}
    yStopAt(x-yRoom());yTags();
    if(yNote){CGFloat w=widthOf(yNote,KAI,24)+48;CGRect r=CGRectMake(SLIP_X-w/2,GROUND-370,w,50);onStage(SLIP_X,paperLeft(PG));slip(r,1);text(yNote,SLIP_X,GROUND-337,KAI,24,WINE,C_);offStage();}
}
// ---------- 操作 ----------
static unsigned yOut(int go){return go+1;}
static unsigned yCommit(int k){                            // 选中一件事：要花钱卖船的先看账，其余直接去办
    LBDeed *q=&yB()->deed[k];if(!q->on){yNote=U(q->why);toastAt=mach_absolute_time();lb_sound(SE_BACK);return 0;}lb_sound(SE_OK);yd->act=k;if(k==YD_BUY)return yOut(YG_DO);if(k==YD_JOIN)return yOut(YG_SQUAD);if(k==YD_REFIT||k==YD_CREW||k==YD_CAPTAIN)return yOut(YG_DO);yView=YV_BILL;sN=0;if(k==YD_SELL)sOpen();if(!ySelling())lb_yard_say(k);return 0;      // 单子上写着各卖多少，店主就不逐艘问了
}
static unsigned yPress(unsigned b){
    dirty=1;yNote=nil;if(!yView&&!yAsking)yd->say[0]=0;if(yAsking){if(b&B_){lb_sound(SE_BACK);return 1;}if(b&A_){lb_sound(SE_OK);return 2;}return 0;}
    if(b&PLUS&&!yView&&yEasel()){lb_sound(SE_OK);logbook_crest();dirty=1;return 0;}
    if(b&PINCH_&&!yView&&yMine()){logbook_pinch(yB()->s.id);lb_craft_slip(&yB()->slip,yB()->s.id);const int no=forge_lost();if(no)yNote=no==1?@"这台机器的显卡画不了捏的船":@"图纸存好了，海上先照原来的样子画",toastAt=mach_absolute_time();dirty=1;return 0;}
    if(yView==YV_LOCAL){if(b&(B_|MINUS)){yView=YV_SHIP;ySettle();lb_sound(SE_BACK);}if(b&UP)step(&yRow,-1,3);if(b&DOWN)step(&yRow,1,3);if(b&A_){if(yd->local[yRow]){lb_sound(SE_OK);return yOut(YG_LOCAL+yRow);}lb_sound(SE_BACK);}return 0;}
    if(ySelling()){if(b&UP&&sAt)sLook(sAt-1),lb_sound(SE_MOVE);if(b&DOWN&&sAt<sN-1)sLook(sAt+1),lb_sound(SE_MOVE);if(b&Y_)yd->tick[sIx[sAt]]^=1,lb_sound(SE_MOVE);if(b&A_&&!sTicked()){lb_sound(SE_BACK);return 0;}}
    if(yView==YV_BILL){if(b&B_){yView=YV_SHIP;yd->say[0]=0;if(yd->act<0)yd->act=YD_FIX;lb_sound(SE_BACK);return 0;}if(b&Y_&&yd->act==YD_SAME){hrPen=4;lb_sound(SE_OK);return yOut(YG_NAME);}
        if(b&X_&&yd->act==YD_FIX&&yd->fixN>1&&yd->fixOk){yd->act=-1;lb_yard_say(-1);lb_sound(SE_OK);return 0;}if(b&A_){lb_sound(SE_OK);return yOut(yd->act<0?YG_ALL:YG_DO);}return 0;}
    if(b&B_){lb_sound(SE_BACK);return 1;}
    if(b&X_&&yd->fixOk){yd->act=-1;lb_yard_say(-1);yView=YV_BILL;lb_sound(SE_OK);return 0;}
    if(b&MINUS&&yd->guild){yView=YV_LOCAL;yRow=!yd->local[0]&&yd->local[1];lb_sound(SE_OK);return 0;}
    if(!yd->n)return b&Y_?yOut(YG_SQUAD):0;
    if(b&Y_){lb_sound(SE_OK);if(yB()->group==2){yd->act=YD_BUY;hrPen=4;return yOut(YG_NAME);}return yOut(YG_SQUAD);}
    if(b&(TL|TR)){int g=yB()->group,d=b&TL?-1:1;for(g+=d;g>=0&&g<3;g+=d)if(yd->count[g]){yGo_(yFirst(g));break;}return 0;}
    if(b&LEFT)yGo_(yd->at-1);if(b&RIGHT)yGo_(yd->at+1);int o[8],n=yActs(o);if(b&(UP|DOWN)&&n){yRow=(yRow+(b&UP?n-1:1))%n;lb_sound(SE_MOVE);}if(b&A_&&n)return yCommit(yAct());return 0;   // 上下首尾相接：往上一下就是「卖给船厂」
}
static unsigned yTapped(int w,int a){
    dirty=1;if(w==HIT_KEY)return yPress(a);if(yAsking)return 0;if(w==HIT_ROW){yGo_(a);}if(w==HIT_TAB&&yd->count[a])yGo_(yFirst(a));
    if(w==HIT_PICK&&ySelling()){sLook(a);yd->tick[sIx[a]]^=1;lb_sound(SE_MOVE);return 0;}
    if(w==HIT_PICK){int o[8];if(!yView&&a<yActs(o)){const LBDeed *q=&yB()->deed[o[a]];if(q->on&&q->pay>0&&o[a]==YD_FIX)sealArm("船厂");}if(yRow==a)return yPress(A_);yRow=a;yNote=nil;lb_sound(SE_MOVE);}return 0;
}
static int yLoop(void){
    unsigned go=0;int k=0;nHit=0;dirty=1;yGrip=ySpin=ySlip=0;lb_pad();
    do{
        const int roll=ySelling()&&sN>sRows;lb_gesture(roll,(int)(sH*Z));const int by_=lb_rolled();if(roll&&by_){int at=sAt;slide(by_,&at,&sTop,sN,sRows);if(at!=sAt)sLook(at);dirty=1;}
        float x,y,px,py;unsigned b=lb_pad();
        @autoreleasepool{
            if(k&&b)go=yPress(b);
            const int down=pen(&px,&py),onTag=ySlide(down,px,py);      // 要在认点按之前：拖过牌子的那一下它先收走
            if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){go=yTapped(hit[i].what,hit[i].arg);break;}
            const int in=px+MX<paperLeft(PG)-12&&py+MY>110*Z&&py+MY<canvas.h-90*Z;if(down&&!yGrip&&!onTag&&in){yGrip=1;yGx=px;yFrom=yTurn;}
            if(yGrip&&!down){yGrip=0;dirty=1;}if(yGrip){const double t=yFrom-(px-yGx)/9.;if(t!=yTurn){yTurn=t;yTurned=dirty=1;}}   // 拖着转：跟手，九个像素五度
            unsigned h=lb_held();int turn=(h&512?1:0)-(h&256?1:0),was=ySpin;ySpin=turn!=0;if(turn)yTurn+=turn*.4,yTurned=dirty=1;else if(was)dirty=1;
            {static unsigned worn;CrestLook c;crest_look(&c);if(c.seq!=worn){worn=c.seq;for(int i=0;i<yd->n;i++)if(yd->b[i].group<2)floatArt(yd->b[i].s.face);}}      // 画好一枚新的：日记里自己那几型趁现在补上
            if(yd->say[0]&&!yView&&!yAsking&&ySaying[0]&&yTold()>TALKS-.25){dirty=1;if(yTold()>TALKS)yd->say[0]=0;}      // 说完退下
            {static int lost;if(!lost&&forge_lost()){lost=1;for(int i=0;i<yd->n;i++)if(yd->b[i].group<2)lb_craft_slip(&yd->b[i].slip,yd->b[i].s.id);slipSeen.m=NULL;if(forge_shut())yNote=@"捏船在这台手机上会停住，先关着，图纸都留着",toastAt=mach_absolute_time();dirty=1;}}      // 刚知道画不了：台上那条换回原样
            if(atomic_load(&slipStage)==2)dirty=1;              // 后台那艘画好了
            if(yNote&&(mach_absolute_time()-toastAt)/24e6>2.6){yNote=nil;dirty=1;}
            if(dirty&&!go){dirty=0;painted(!k,^{surface();nHit=0;CGContextSaveGState(cx);yardNow();CGContextRestoreGState(cx);hand();});pcShut();}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    lb_gesture(0,0);return go?(int)go-1:0;
}
int logbook_yard(LBYard *y){
    forge_warm();                                          // 要用捏船台的多半就在这儿：先译起来，点进去就不用等
    yd=y;yAsking=0;if(y->fresh){yTurn=0;yTagAt=-1;yOffTo=0;yTurned=0;yCame=0;yView=YV_SHIP;yWay=1;yNote=nil;yKept=0;yHad=0;for(int i=0;i<y->n;i++)if(y->fixN&&y->b[i].s.dur<y->b[i].s.durMax&&!y->b[i].group){y->at=i;break;}if(y->n)ySettle();}
    else if(y->done){y->done=0;yView=YV_SHIP;yNote=nil;if(y->n){if(y->act>=0&&yB()->deed[y->act].shown)yPick_(y->act);else ySettle();if(y->act==YD_FIX)ySettle();if(y->sold>1){ySettle();yNote=F(@"卖了 %d 艘，到手 %@ 金币",y->sold,num(y->soldFor));toastAt=mach_absolute_time();y->sold=0;}}}
    slipKeep=1;const int go=yLoop();if(!go){slipKeep=0;slipDone();}return go;
}
int logbook_yard_ask(LBYard *y){yd=y;yAsking=1;int r=yLoop();yAsking=0;dirty=1;return r==1;}
