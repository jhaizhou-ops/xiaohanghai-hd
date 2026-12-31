// 黄金航线、委托：左边海图标出地方，右边一块说明牌。船只、舰队：和日志里同一套画法，单独成页。
static void (^pageRoll)(int);static int pageRow;             // 名单超过一屏的页，开页前交代怎么滚、一行多高（画布单位）；用一次就清
static void page(void (^draw)(void),unsigned (^act)(unsigned),void (^tap)(int,int)){   // 这几页共用的走帧；tap 只管选中，按键区直接当按键
    void (^const roll)(int)=pageRoll;const int row=pageRow;pageRoll=nil;__block unsigned go=0;int k=0;NSString *old=toast;toast=nil;nHit=0;dirty=1;lb_pad();
    do{
        lb_gesture(roll!=nil,row);const int by_=lb_rolled();if(by_&&roll){roll(by_);dirty=1;}
        float x,y;unsigned b=lb_pad();
        @autoreleasepool{
            if(k&&b)go=act(b);
            if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){dirty=1;if(hit[i].what==HIT_KEY)go=act(hit[i].arg);else tap(hit[i].what,hit[i].arg);break;}
            if(dirty&&!go){dirty=0;painted(!k,^{surface();nHit=0;CGContextSaveGState(cx);ground();draw();CGContextRestoreGState(cx);hand();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    lb_gesture(0,0);atomic_store(&lbOpen,0);toast=old;cTurn=0;dirty=1;
}
static void beam(NSString *s){put(Z,-MX,-MY);bed(CGRectMake(-30,-14,canvas.w/Z+60,120+canvas.top/Z),0);unpin();pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,20,700,76));text(s,52,72,BRUSH,50,GILT,L_);unpin();lowLine=2;purse();}   // 整页的顶梁：通长台面，下沿一道铜轨
static int fitArea(const LBSpot *a,const LBSpot *b){return a->id>=0&&(b->id<0||b->id==a->id||b->area==a->area)&&a->area<7?a->area:7;}   // 两地同在一片海就看那张图，否则看世界
static void pinAt(const LBSpot *s,NSString *label,Ink c,int up){   // 大图钉加名牌，名牌不出图
    if(s->id<0)return;CGPoint p=onMap(s->x,s->y);halo(p.x,p.y-5,32);city(p.x,p.y,1,1,0,0);NSString *t=F(@"%@　%@",label,zh(s->name));CGFloat w=widthOf(t,KAI,27)+34,x=MAX(MAP.origin.x+14,MIN(p.x-w/2,CGRectGetMaxX(MAP)-w-14)),y=up?p.y-94:p.y+38;
    if(y<MAP.origin.y+10)y=p.y+38;if(y+46>CGRectGetMaxY(MAP)-10)y=p.y-94;CGRect r=CGRectMake(x,y,w,46);CGContextSaveGState(cx);lift(3,10,.55);box(r,5,HEX(0xf8e8c0,.98));CGContextRestoreGState(cx);rim(r,5,c,2);text(t,CGRectGetMidX(r),y+33,KAI,27,INK,C_);
}
static void titled(NSString *s){                          // 左上角一张签写着这是哪儿
    const CGFloat all=widthOf(s,BRUSH,46),w=phone&&!lowLine?MIN(all,(lineRoom(paperL)-backRoom())/Z-56-14):all;      // 手机上城名长的，字收小一点，不钻到纸底下
    pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,28,700,66));slip(CGRectMake(40,28,w+56,66),0);fit(s,68,76,BRUSH,46,INK,L_,w+.5);unpin();if(!phone||lowLine){dated();return;}
    besideName(40+w+56+10);
}
static void mapTop(NSString *s){lowLine=1;titled(s);}
static void ports(int a,int b){for(int i=0;i<ch.nPorts;i++){LBMark *m=&ch.port[i];if((cArea<7&&m->area!=cArea)||m->id==a||m->id==b)continue;CGPoint p=onMap(m->x,m->y);if(cArea<7&&CGRectContainsPoint(MAP,p))city(p.x,p.y,.86,m->big,0,1);}}
static int laneWay(int from,int to,CGPoint *out,int max){  // 沿已知航线走的最短路；没有连通的航线返回 0
    if(from<0||from>=0x61||to<0||to>=0x61)return 0;double d[0x61];int by[0x61],done[0x61]={0};for(int i=0;i<0x61;i++)d[i]=1e18,by[i]=-1;d[from]=0;
    for(;;){int u=-1;for(int i=0;i<0x61;i++)if(!done[i]&&d[i]<1e17&&(u<0||d[i]<d[u]))u=i;if(u<0||u==to)break;done[u]=1;
        for(int i=0;i<ch.nLanes;i++){LBLane *l=&ch.lane[i];int v=l->t0==u?l->t1:l->t1==u?l->t0:-1;if(v<0||v>=0x61||l->n<2)continue;double s=0;for(int k=1;k<l->n;k++)s+=hypot(mapStep(l->p[k-1][0],l->p[k][0]),l->p[k][1]-l->p[k-1][1]);if(d[u]+s<d[v])d[v]=d[u]+s,by[v]=i;}}
    if(by[to]<0)return 0;int n=0;                          // 从终点往回收，顺序倒着不影响画线
    for(int t=to;t!=from&&n<max-9;){LBLane *l=&ch.lane[by[t]];int back=l->t1==t;for(int k=0;k<l->n;k++){int j=back?l->n-1-k:k;out[n++]=CGPointMake(l->p[j][0],l->p[j][1]);}t=back?l->t0:l->t1;}
    for(int i=0;i<n/2;i++){CGPoint t=out[i];out[i]=out[n-1-i];out[n-1-i]=t;}return n;
}
static int wayOf(const LBSpot *a,const LBSpot *b,CGPoint *q,int max,int *dash){      // 从 a 到 b 的线，世界坐标，横着连成一气（过了日期变更线接着往外数）；没有连通的航线就两点一根虚线，抄近的那边
    int n=laneWay(a->id,b->id,q,max);*dash=!n;if(!n){q[0]=CGPointMake(a->x,a->y);q[1]=CGPointMake(b->x,b->y);n=2;}mapJoin(q,n,0,1,^double(int i){return q[i].x;});return n;
}
static void seaTurn(const LBSpot *a,const LBSpot *b,int m){      // 看世界图的页，画之前先转好：a 到 b 起的 m 处，连同中间的线都摆进来
    static CGPoint q[900];if(a->id<0&&m)a=b;cTurn=0;if(cArea<7||a->id<0)return;double lo=0,hi=0;int dash;
    for(int k=0;k<m;k++)if(b[k].id>=0&&b[k].id!=a->id){const int n=wayOf(a,b+k,q,900,&dash);for(int i=0;i<n;i++)lo=MIN(lo,q[i].x-a->x),hi=MAX(hi,q[i].x-a->x);}
    cTurn=worldTurn(0,a->x,lo,hi);
}
static void way(const LBSpot *a,const LBSpot *b){
    if(a->id<0||b->id<0||a->id==b->id)return;static CGPoint q[900];int dash;const int n=wayOf(a,b,q,900,&dash);const double from=q[0].x,k=mapSpan(),x0=onMap(from,q[0].y).x;
    for(int i=0;i<n;i++)q[i]=CGPointMake(x0+(q[i].x-from)*k,onMap(from,q[i].y).y);
    trackRound(q,n,dash,40000*k);
}
// ---- 黄金航线 ----
static LBRoads *rd;static int rdAt,rdTop,rdBy;
static double rate(LBGold *g){return g->cost>0?100.*g->sell/g->cost:0;}
static void rdSort(void){int id=rd->n?rd->g[rdAt].id:-1;qsort_b(rd->g,rd->n,sizeof *rd->g,^int(const void *x,const void *y){LBGold *a=(LBGold*)x,*b=(LBGold*)y;double d=rdBy?rate(b)-rate(a):(double)(b->prize-a->prize);return d>0?1:d<0?-1:a->id-b->id;});for(int i=0;i<rd->n;i++)if(rd->g[i].id==id)rdAt=i;}
static int rdRows=7;static CGFloat rdH=64;
static void roadsNow(void){
    if(!rd->n){beam(@"黄金航线");text(@"还没有评出黄金航线",960,540,KAI,30,MUTED,C_);CGFloat x=1868;KEY(@"B",@"返回",B_)return;}
    LBGold *g=&rd->g[rdAt];cArea=fitArea(&g->from,&g->to);if(g->from.id<0)cArea=7;seaTurn(&g->from,&g->to,1);onChart(paperLeft(boardAt(980)));seaBase(0);ports(g->from.id,g->to.id);way(&g->from,&g->to);
    int up=g->from.id>=0&&g->to.id>=0&&onMap(g->from.x,g->from.y).y<onMap(g->to.x,g->to.y).y;pinAt(&g->from,@"买",HEX(0x1f5a57,1),up);pinAt(&g->to,@"卖",HEX(0xa32a22,1),!up);offStage();mapTop(rd->fresh?@"发现黄金航线":@"黄金航线");
    board(980);CGFloat x=PX+34,x2=PX+PW-34;rdRows=rowsOf(64,7,rd->n,&rdH);const int rows=rdRows;const CGFloat h=rdH;NSString *A=g->from.id<0?@"？":zh(g->from.name),*B=g->to.id<0?@"？":zh(g->to.name);
    if(rd->fresh){                                         // 刚发现的一条一页，货摆在正中；点哪儿都算看过了
        spot(CGRectMake(-2000,-2000,6000,6000),HIT_KEY,A_);
        real(@"goods",g->id,PX+PW/2,470,330,270,0,1);fit(zh(g->name),PX+PW/2,560,BRUSH,60,INK,C_,x2-x);if(rd->n>1)text(F(@"%d / %d",rdAt+1,rd->n),x2,176,NUM,24,SEPIA,R_);rule(x,592,x2,592,HEX(0x8a6030,.45),1);
        pair(@"购买都市",A,x,x2,642,INK);pair(@"卖出都市",B,x,x2,692,INK);pair(@"利润率",F(@"%.0f%%",rate(g)),x,x2,742,LEAF);pair(@"黄金航路的奖金",num(g->prize),x,x2,792,INK);
        sealFree();sealBy(CGRectMake(PX+PW/2-50,856,100,112),rdAt<rd->n-1?@"下一条":@"知道了",1,nil,A_);offPaper();return;
    }
    text(@"货物",x,180,KAI,21,SEPIA,L_);text(rdBy?@"利润率":@"奖金",x2,180,KAI,21,WINE,R_);rdTop=keep(rdAt,rdTop,rd->n,rows);
    for(int i=rdTop;i<rd->n&&i<rdTop+rows;i++){LBGold *q=&rd->g[i];int on=i==rdAt;CGRect r=CGRectMake(PX+24,192+(i-rdTop)*h+(h-64)/2,PW-54,58);if(on)hrGroove(r,1);else rule(r.origin.x+4,CGRectGetMaxY(r)+3,CGRectGetMaxX(r)-4,CGRectGetMaxY(r)+3,HEX(0x8a6030,.25),1);spot(CGRectInset(r,0,(64-h)/2),HIT_ROW,i);Ink c=on?WINE:INK;
        real(@"goods",q->id,r.origin.x+34,r.origin.y+53,54,46,0,1);fit(zh(q->name),r.origin.x+66,r.origin.y+38,KAI,25,c,L_,190);text(rdBy?F(@"%.0f%%",rate(q)):num(q->prize),CGRectGetMaxX(r)-14,r.origin.y+39,NUM,26,on?WINE:INK,R_);}
    if(h>64&&rdTop+rows<rd->n){const CGFloat at=192+rows*h;CGContextSaveGState(cx);CGContextClipToRect(cx,YR(CGRectMake(PX+20,at,PW-46,h*.45)));CGContextSetAlpha(cx,.45);fit(zh(rd->g[rdTop+rows].name),PX+90,at+h*.27+9,KAI,25,INK,L_,190);CGContextRestoreGState(cx);}
    slider(PX+PW-20,192,rows*h-6,rdTop,rd->n,rows);CGFloat y=660;rule(x,y,x2,y,HEX(0x8a6030,.45),1);
    real(@"goods",g->id,x+50,y+122,108,100,0,1);fit(zh(g->name),x+114,y+72,BRUSH,46,INK,L_,x2-x-114);text(@"黄金航线",x+114,y+108,KAI,21,SEPIA,L_);
    pair(@"购买都市",A,x,x2,y+164,INK);pair(@"卖出都市",B,x,x2,y+206,INK);pair(@"利润率",F(@"%.0f%%",rate(g)),x,x2,y+248,LEAF);pair(@"黄金航路的奖金",num(g->prize),x,x2,y+290,INK);offPaper();
    kb(@"B",@"返回",B_);kb(@"Y",rdBy?@"按奖金排":@"按利润率排",Y_);kbDraw();
}
void logbook_roads(LBRoads *r){
    rd=r;rdAt=rdTop=rdBy=0;if(!r->fresh)rdSort();rdAt=0;if(!r->fresh){pageRow=(int)(64*Z);pageRoll=^(int by){slide(by,&rdAt,&rdTop,rd->n,rdRows);};}
    page(^{roadsNow();},^unsigned(unsigned b){if(rd->fresh){if(!(b&(A_|B_)))return 0;lb_sound(SE_OK);dirty=1;return ++rdAt>=rd->n;}if(b&B_){lb_sound(SE_BACK);return 1;}if(b&UP)step(&rdAt,-1,rd->n);if(b&DOWN)step(&rdAt,1,rd->n);if(b&Y_&&rd->n){rdBy^=1;rdSort();dirty=1;lb_sound(SE_OK);}return 0;},^(int w,int a){rdAt=a;lb_sound(SE_MOVE);});
}
// ---- 委托 ----
static void questNow(LBQuest *q){
    cArea=fitArea(&q->home,&q->to);seaTurn(&q->home,&q->to,1);onChart(paperLeft(boardAt(980)));seaBase(0);ports(q->home.id,q->to.id);if(q->to.id!=q->home.id)way(&q->home,&q->to);
    CGPoint a=onMap(q->home.x,q->home.y),b=onMap(q->to.x,q->to.y);int up=q->to.id>=0&&a.y<b.y;pinAt(&q->home,@"委托人",HEX(0x1f5a57,1),up);if(q->to.id!=q->home.id)pinAt(&q->to,@"目的地",HEX(0xa32a22,1),!up);offStage();mapTop(@"委托");
    board(980);CGFloat x=PX+34,x2=PX+PW-34,y=176;static NSString *const S[3]={@"委托内容",@"委托中",@"已达成"};Ink c=q->state==2?LEAF:q->state?TEAL:WINE;
    NSString *const k=q->state==2&&q->home.id>=0?F(@"已达成，回%@的行会领报酬",zh(q->home.name)):S[q->state];      // 送到不等于领钱，原版只在托你的那座城付（内测 某位玩家）
    CGFloat w=MIN(x2-x,widthOf(k,KAI,23)+32);box(CGRectMake(x,y,w,38),4,c);fit(k,x+w/2,y+27,KAI,23,HEX(0xfff6e0,1),C_,w-24);y+=106;
    fit(zh(q->name),x,y,BRUSH,46,INK,L_,x2-x);y+=26;rule(x,y,x2,y,HEX(0x8a6030,.45),1);y+=24;
    if(q->goods<NOGOODS||q->item<NOITEM){real(q->goods<NOGOODS?@"goods":@"item",q->goods<NOGOODS?q->goods:q->item,PX+PW/2,y+186,230,180,0,1);y+=206;}
    para(zh(q->text),x,y,x2-x,790-y,27,42,INK);
    if(*q->sea)para(F(@"他在%@一带出没，久了会去别处。\n打沉或者拿下他的旗舰，就算办成。旗舰跑了不算，再追上去打赢也算。",zh(q->sea)),x,y+110,x2-x,680-y,24,40,SEPIA);      // 原版只写名字，打沉僚舰、放跑旗舰的以为算（内测 某位玩家）
    if(q->hand)fit(q->hand==2?F(@"宝物在手上了，进%@的行会就交给他们",zh(q->home.name)):@"交差时宝物要交给行会",x,820,KAI,23,WINE,L_,x2-x);      // 原版一进行会当场收走，不再问（内测 某位玩家：以为丢了）
    pair(@"委托城市",q->home.id<0?@"？":zh(q->home.name),x,x2,858,INK);text(@"报酬",x,926,KAI,23,SEPIA,L_);text(num(q->pay),x2,930,NUM,42,INK,R_);offPaper();
    if(q->accept){kb(@"B",@"再看看",B_);kb(@"A",@"接下这件委托",A_);}else kb(@"B",@"返回",B_);kbDraw();
}
int logbook_quest(LBQuest *q){
    __block int yes=0;page(^{questNow(q);},^unsigned(unsigned b){if(b&B_){lb_sound(SE_BACK);return 1;}if(b&A_){yes=q->accept;lb_sound(yes?SE_OK:SE_BACK);return 1;}return 0;},^(int w,int a){});return yes;
}
// ---- 船只：左边一列，中间大图，右边数据 ----
static LBPick *pk;static int pkAt;
static NSString *pkNote(int i){return pk->price[i]>=0?num(pk->price[i]):*pk->state[i]?zh(pk->state[i]):nil;}
static void shipsNow(void){
    LBShip *s=&pk->ship[pkAt];bayStage(1,pkAt,pk->n,^LBShip*(int i){return &pk->ship[i];},^NSString*(int i){return pkNote(i);});
    onPaper(PG);stayed(F(@"选%d",pkAt),^{shipSheet(s,*pk->state[pkAt]?F(@"%@　%@",zh(s->typeName),zh(pk->state[pkAt])):zh(s->typeName),pkAt,pk->n);});offPaper();sceneTop(pk->choose?@"选一艘船":@"船只",1);
    if(pk->price[pkAt]>=0){int poor=pk->buy&&pk->price[pkAt]>(int64_t)lb.gold;NSString *v=num(pk->price[pkAt]);CGFloat w=widthOf(v,NUM,40)+widthOf(@"价格",KAI,25)+76;CGRect r=CGRectMake(596-w/2,phone?884:900,w,62);onStage(596,paperLeft(PG));grown(596,931,Z*canvas.h/1080>1.5?1:Z);slip(r,1);text(@"价格",r.origin.x+26,r.origin.y+41,KAI,25,SEPIA,L_);text(v,CGRectGetMaxX(r)-26,r.origin.y+45,NUM,40,poor?WINE:INK,R_);if(poor)text(@"钱不够",CGRectGetMaxX(r)+16,r.origin.y+42,KAI,24,WINE,L_);unpin();offStage();}
    CGFloat x=1868;KEY(@"B",pk->choose?@"不选了":@"返回",B_)if(pk->choose)KEY(@"A",@"就这艘",A_)
}
int logbook_ships(LBPick *p){
    if(p->n<1)return -1;pk=p;pkAt=MAX(0,MIN(p->at,p->n-1));glide[1]=pkAt;__block int got=-1;
    page(^{shipsNow();},^unsigned(unsigned b){if(b&B_){lb_sound(SE_BACK);return 1;}if(b&A_&&pk->choose){got=pkAt;lb_sound(SE_OK);return 1;}int d=b&LEFT?-1:b&RIGHT?1:b&UP?-5:b&DOWN?5:0;if(d)step(&pkAt,d,pk->n);return 0;},^(int w,int a){pkAt=a;lb_sound(SE_MOVE);});return got;
}
// ---- 舰队 ----
int logbook_fleet(LBFleet *f,int order){
    __block int go=0;
    page(^{fleetStage(f);onPaper(PG);fleetSheet(f,0,1);offPaper();sceneTop(@"舰队",1);rail(1010);CGFloat x=1868;KEY(@"B",@"返回",B_)if(order)KEY(@"Y",@"变更命令",Y_)KEY(@"X",@"提督资料",X_)if(f->ships)KEY(@"A",@"船只详细",A_)},
        ^unsigned(unsigned b){if(b&B_){lb_sound(SE_BACK);go=0;return 1;}go=b&A_&&f->ships?LF_SHIPS:b&X_?LF_CARD:b&Y_&&order?LF_ORDER:0;if(go)lb_sound(SE_OK);return go;},^(int w,int a){});return go;
}
