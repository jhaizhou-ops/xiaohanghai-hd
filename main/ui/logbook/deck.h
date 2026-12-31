// 人事甲板与分配水手。
static int dkAt,dkMode,dkPick,dkTop,dkPlan,nHand;static LBHand hand_[LB_PEOPLE];static NSString *dkWord;   // dkMode：0 看船 1 挑人 2 编制
static int pen(float *x,float *y);static NSString *dkTold;static int dkHold=-1,dkIdle,dkShown;                               // 手上选着哪个待命的人，-1 没有；待命的人多，从第几个排起
static LBPerson *who(int id){for(int i=0;i<lb.nPeople;i++)if(lb.people[i].id==id)return &lb.people[i];return NULL;}
static NSString *whoName(int id){LBPerson *p=who(id);return p?zh(p->name):@"";}
static LBRoom *roomAt(int slot){for(int i=0;i<dk.n;i++)if(dk.room[i].slot==slot)return &dk.room[i];return NULL;}
static NSString *roomName(int duty){return duty<21?zh(*lbPost[duty].name?lbPost[duty].name:lbPost[duty].cabin):@"空舱";}      // 有岗位的写岗位，没有的写原程序自己的舱名，和改造页同一张表。21、22 是可加的船舱，还空着
static int dkAuto;static void dkLook(void){dkAuto=lb_roster_on();LBRoom *r=&dk.room[dkAt];nHand=r->post?lb_deck_hands(r->slot,hand_,LB_PEOPLE):0;dkPick=MIN(dkPick,MAX(0,nHand-1));dkWord=r->who>=0?zh(lb_deck_word(r->who)):nil;dirty=1;}
static struct{int id,from,go,over;CGPoint at,now;}dkGrip={.id=-1};      // 手指、鼠标按住的那个人：在岗的、待命的都行。from 原来哪个舱位（-1 待命），go 拖动了，over 眼下在哪间上头（room 里第几个，-1 没有）
static int dkDragging(void){return dkGrip.id>=0&&dkGrip.go;}
static int dkWho(void){return dkDragging()?dkGrip.id:dkMode==2?-1:dkHold>=0?dkHold:dkMode==1&&nHand?hand_[dkPick].id:-1;}      // 眼下在给谁找岗位
static void dkFresh(void){lb_deck_read();dkLook();}
static void dkGo(int dx,int dy){                           // 往这个方向找最近的岗位
    LBRoom *o=&dk.room[dkAt];int best=-1;long top=1L<<40;
    for(int i=0;i<dk.n;i++){LBRoom *r=&dk.room[i];long x=(r->x-o->x)*(dx?dx:1),y=(r->y-o->y)*(dy?dy:1),a=dx?x:y,s=labs(dx?y:x);if(!r->post||i==dkAt||a<40)continue;long d=a+s*3;if(d<top){top=d;best=i;}}
    if(best>=0){dkAt=best;dkPick=dkTop=0;dkLook();lb_sound(SE_MOVE);}
}
static int dkSeek;static char dkCan[31];static void dkMark(void){dkSeek=dkWho();for(int i=0;i<dk.n;i++)dkCan[i]=dkSeek>=0&&dk.room[i].post&&lb_deck_fits(dk.room[i].slot,dkSeek);}      // 问原程序只在自己这条线上问，画的时候只看记下的
// 选着人的时候，他能去的舱位四角亮起来（原窗口的规矩，判定也是原程序的）：青釉的三角包着金边，和按键同一种料
static void dkCorners(CGRect r){
    const CGFloat a=36,x[2]={r.origin.x-3,CGRectGetMaxX(r)+3},y[2]={r.origin.y-3,CGRectGetMaxY(r)+3};
    for(int i=0;i<4;i++){const CGFloat X=x[i&1],Y=y[i>>1],u=i&1?-1:1,v=i>>1?-1:1;CGContextSaveGState(cx);CGContextBeginPath(cx);CGContextMoveToPoint(cx,X,Y);CGContextAddLineToPoint(cx,X+u*a,Y);CGContextAddLineToPoint(cx,X,Y+v*a);CGContextClosePath(cx);CGPathRef p=CGContextCopyPath(cx);
        CGContextSetShadowWithColor(cx,CGSizeZero,14,(__bridge CGColorRef)(id)CFBridgingRelease(CGColorCreateSRGB(.55,1,.92,.95)));fill(HEX(0x2fb3a2,1));CGContextFillPath(cx);CGContextRestoreGState(cx);
        CGContextSaveGState(cx);CGContextAddPath(cx,p);CGContextSetLineJoin(cx,kCGLineJoinRound);CGContextSetLineWidth(cx,2.6);ink(HEX(0xffe3a0,1),2.6);CGContextStrokePath(cx);CGContextRestoreGState(cx);CGPathRelease(p);}
}
#define POST CGRectMake(1384,100,500,904)
static void drawShip(void){                               // 船占满整屏，舱室就在船身上；谁在岗，窗里就是谁
    CGFloat l=1e9,r_=0;for(int i=0;i<dk.n;i++){CGRect r=cabinAt(dk.room[i].x,dk.room[i].y);l=MIN(l,r.origin.x);r_=MAX(r_,CGRectGetMaxX(r));}
    hullX=0;onHull(l,r_,paperLeft(POST));hullBack(dk.hull);
    for(int i=0;i<dk.n;i++){
        LBRoom *q=&dk.room[i];CGRect r=cabinAt(q->x,q->y);int on=dkDragging()?i==dkGrip.over&&dkCan[i]:i==dkAt;LBPerson *w=q->who>=0?who(q->who):NULL;
        image(art(F(@"deck/room%02d.jpg",q->duty<21?q->duty:28)),r);if(w){CGContextSaveGState(cx);CGContextClipToRect(cx,r);part(art(bust(w->bust)),CGRectMake(134,60,500,500),r);CGContextRestoreGState(cx);}
        if(w&&dkDragging()&&q->slot==dkGrip.from){fill(HEX(0x0a0502,.6));CGContextFillRect(cx,r);}      // 人在手上，原来那间暗着
        else if(!w&&!q->post){fill(HEX(0x0a0502,.42));CGContextFillRect(cx,r);}
        cabinName(r,roomName(q->duty),on,q->post?(w?1:.78):.5);if(q->rats){box(CGRectMake(r.origin.x+84,r.origin.y+8,36,26),12,WINE);text(@"鼠",r.origin.x+102,r.origin.y+27,KAI,18,HEX(0xfff3d6,1),C_);}
        const int can=dkCan[i];if(dkSeek>=0&&q->post&&!can){fill(HEX(0x0a0502,.38));CGContextFillRect(cx,r);}
        cabinRim(r,on,dkMode,q->post?1:.45);if(can)dkCorners(r);if(q->post)spot(r,HIT_SLOT,i);
    }
    {static int told=-1;if(told<0)told=getenv("HIT_LOG")!=NULL;if(told){fprintf(stderr,"DECKROOM %d",dk.hull);for(int i=0;i<dk.n;i++)fprintf(stderr," %d:%d:%d:%d",dk.room[i].slot,dk.room[i].x-320,dk.room[i].y-60,dk.room[i].duty);fprintf(stderr,"\n");}}      // 走查用：几号剖面图、每间在图上哪儿
    offStage();
}
static void drawPost(void){                                // 右边一张纸：这个岗位要什么、谁在、谁能来
    onPaper(POST);vellum9(POST);CGFloat a=1430,b=1838;LBRoom *r=&dk.room[dkAt];LBPost *t=r->duty<21?&lbPost[r->duty]:NULL;LBPerson *w=r->who>=0?who(r->who):NULL;int skill=t&&t->skill<10;
    if(w){                                                 // 在岗的人淡进纸里
        const CGRect m=CGRectMake(1602,142,238,309);const CGFloat y0=YY(372),y1=YY(448);kept(F(@"岗 %d %.1f %.1f",w->bust,y0,y1),CGRectInset(YS(m),-1,-1),^{CGContextSaveGState(cx);CGContextBeginTransparencyLayer(cx,NULL);image(art(F(@"sit/%03d.webp",w->bust>=0xd3?0xaa:w->bust)),m);CGContextSetBlendMode(cx,kCGBlendModeDestinationIn);CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();CGFloat e[8]={0,0,0,1,0,0,0,0};CGGradientRef g=CGGradientCreateWithColorComponents(cs,e,NULL,2);
        CGContextDrawLinearGradient(cx,g,CGPointMake(0,y0),CGPointMake(0,y1),kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);CGGradientRelease(g);CGColorSpaceRelease(cs);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);});
    }
    text(roomName(r->duty),a,190,BRUSH,52,INK,L_);text(skill?F(@"需%@ %d",U(SKILL[t->skill]),t->need):@"谁都可以",a,232,KAI,24,SEPIA,L_);
    if(w){NSArray *n=[zh(w->name) componentsSeparatedByString:@"·"];if(n.count>2)n=@[[[n subarrayWithRange:NSMakeRange(0,n.count-1)] componentsJoinedByString:@"·"],n.lastObject];      // 最多两行：排成三行会压住底下的“在岗”和本事
        CGFloat y=296;for(NSString *p in n){fit(p,a,y,KAI,31,INK,L_,196);y+=phone?46:38;}text(@"在岗",a,y,KAI,22,LEAF,L_);if(skill){CGFloat k=text(U(SKILL[t->skill]),a,424,KAI,22,SEPIA,L_);text(F(@"%d",w->skill[t->skill]),a+k+12,428,NUM,44,WINE,L_);}}
    else text(@"这里还没有人",a,320,KAI,27,fade(SEPIA,.9),L_);
    CGFloat k=text(w?@"可以换上":@"可以派来",a,490,KAI,23,SEPIA,L_);rule(a+k+14,482,b,482,HEX(0x8a6030,.45),1);dkTop=keep(dkPick,dkTop,nHand,5);
    for(int i=dkTop;i<nHand&&i<dkTop+5;i++){
        LBHand *h=&hand_[i];LBPerson *c=who(h->id);if(!c)continue;int on=dkMode==1&&i==dkPick;CGRect q=CGRectMake(a-10,506+(i-dkTop)*90,b-a+20,86);if(on)hrGroove(q,1);else rule(a,CGRectGetMaxY(q)+2,b,CGRectGetMaxY(q)+2,HEX(0x8a6030,.25),1);spot(q,HIT_PICK,i);
        faceOf(c->bust,CGRectMake(a+2,q.origin.y+9,68,68));fit(zh(c->name),a+86,q.origin.y+38,KAI,27,on?WINE:INK,L_,250);
        LBRoom *f=h->from>=0?roomAt(h->from):NULL;fit(!f?@"待命":F(h->swap?@"%@，与%@对调":@"现在%@",roomName(f->duty),whoName(r->who)),a+86,q.origin.y+68,KAI,20,f?LEAF:SEPIA,L_,250);if(skill)text(F(@"%d",h->value),b-4,q.origin.y+54,NUM,33,on?WINE:INK,R_);
    }
    if(!nHand)text(@"眼下没有别人能胜任",(a+b)/2,570,KAI,25,SEPIA,C_);if(nHand>5)text(F(@"%d – %d，共 %d 人",dkTop+1,MIN(nHand,dkTop+5),nHand),(a+b)/2,976,KAI,19,SEPIA,C_);
    offPaper();
}
static void drawPlans(void){
    wash(HEX(0x0a0502,.45));nHit=0;pin(0,CGRectMake(560,226,800,620));vellum9(CGRectMake(560,226,800,620));text(@"编制",612,316,BRUSH,54,INK,L_);text(dkAuto?@"开战自动换成“战斗”，打完换回来":@"存过“战斗”和另一套，开战就自动换",1308,312,KAI,22,dkAuto?LEAF:SEPIA,R_);rule(612,340,1308,340,HEX(0x8a6030,.45),1);
    static NSString *const N[4]={@"交易",@"战斗",@"探险",@"自定义"};
    for(int i=0;i<4;i++){CGRect r=CGRectMake(604,358+i*92,712,84);int on=i==dkPlan;if(on)hrGroove(r,1);else rule(616,r.origin.y+88,1304,r.origin.y+88,HEX(0x8a6030,.25),1);spot(r,HIT_PICK,i);text(N[i],632,r.origin.y+54,KAI,32,on?WINE:INK,L_);
        const CGRect k=CGRectMake(1136,r.origin.y+15,168,54);{box(k,7,HEX(0xf3e2b8,.35));hrGroove(k,0);text(@"存成这套",CGRectGetMidX(k),k.origin.y+36,KAI,23,INK,C_);spot(k,HIT_SLOT,i);}      // 手指点：一行是换过去，右边这格是把眼下的存进来
        fit(dk.plan[i]?@"用存好的安排":i<3?@"还没存过，按各人所长自动派":@"还没存过",1116,r.origin.y+52,KAI,22,SEPIA,R_,370);}
    unpin();CGFloat x=1868;KEY(@"B",@"返回",B_)if(!byTouch()){KEY(@"Y",@"存成这套",Y_)KEY(@"A",@"套用",A_)}
}
static NSString *dkFate(void){                             // 手上拖着人：现在松手会怎样
    NSString *n=whoName(dkGrip.id);if(dkGrip.over<0)return F(@"把%@放到亮着四角的舱位",n);LBRoom *r=&dk.room[dkGrip.over];NSString *to=roomName(r->duty);if(r->who==dkGrip.id)return F(@"%@现在就在%@",n,to);
    if(!dkCan[dkGrip.over])return F(@"%@做不了%@",n,to);if(r->who<0)return F(@"松手，%@就去%@",n,to);return dkGrip.from>=0&&lb_deck_fits(dkGrip.from,r->who)?F(@"松手，%@和%@对调",n,whoName(r->who)):F(@"松手，%@去%@，%@下来待命",n,to,whoName(r->who));
}
static void deckNow(void){
    surface();nHit=0;CGContextSaveGState(cx);lowLine=1;drawShip();pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,20,900,60));CGFloat x;shipTitle(@"甲板",F(@"%@　%@",zh(dk.name),zh(dk.typeName)),&x);
    const CGFloat step=phone?72:56,f=phone?54:48;int n=MIN(dk.nIdle,phone?5:7);const int more=dk.nIdle>n;NSString *const say_=F(@"待命 %d 人%@",dk.nIdle,more||phone?@" ›":@"");CGFloat w=widthOf(say_,KAI,23);if(phone)n=MAX(0,MIN(n,(int)(((paperL-canvas.left-backRoom())/Z-(x-40)-w-60)/step)));
    if(dk.nIdle<=n)dkIdle=0;else if(dkIdle>=dk.nIdle)dkIdle=0;dkShown=n;const int m=MIN(n,dk.nIdle-dkIdle);CGRect r=CGRectMake(x,20,w+36+n*step+(n?6:0),60);slip(r,0);text(dk.nIdle>n?say_:F(@"待命 %d 人",dk.nIdle),x+18,61,KAI,23,dk.nIdle?INK:SEPIA,L_);
    if(dk.nIdle>n)spot(CGRectMake(x,12,w+28,76),HIT_ROW,-1);      // 排不下的，点这几个字换下一批
    for(int i=0;i<m;i++){const int id=dk.idle[dkIdle+i];LBPerson *p=who(id);if(!p)continue;const CGRect q=CGRectMake(x+w+30+i*step,50-f/2,f,f);faceOf(p->bust,q);if(id==dkHold)rim(CGRectInset(q,-4,-4),5,HEX(0x2fb3a2,1),4);spot(CGRectMake(q.origin.x-(step-f)/2,8,step,84),HIT_ROW,dkIdle+i);}
    unpin();dated();drawPost();LBRoom *q=&dk.room[dkAt];LBPerson *o=q->who>=0?who(q->who):NULL;if(dkDragging())word(dkTold);else if(toast)word(toast);else if(dkHold>=0&&dkMode<2)word(F(@"%@能去亮着四角的舱位，点一处就派过去",whoName(dkHold)));else if(dkMode<2&&dkWord.length&&o)word(F(@"%@：%@",zh(o->name),[dkWord stringByReplacingOccurrencesOfString:@"\n" withString:@""]));
    if(dkMode==2)drawPlans();else if(!dkDragging()){x=1868;KEY(@"B",dkHold>=0?@"放下":dkMode?@"返回":@"离开",B_)if(!dkMode&&dkHold<0)KEY(@"−",@"编制",MINUS)if(q->who>=0||dkMode||dkHold>=0)KEY(@"X",@"海员资料",X_)if(!dkMode&&dkHold<0&&q->who>=0)KEY(@"Y",@"撤下",Y_)if((nHand||dkHold>=0)&&!byTouch())KEY(@"A",dkHold>=0?@"派过去":dkMode?@"派来":q->who>=0?@"换人":@"派人",A_)}
    if(dkDragging()){LBPerson *p=who(dkGrip.id);const CGFloat f=phone?120:96;if(p)RIGID(CGContextSaveGState(cx);lift(6,18,.7);faceOf(p->bust,CGRectMake(dkGrip.now.x-f/2,dkGrip.now.y-f*.72,f,f));CGContextRestoreGState(cx);)}      // 人跟着手指走，抬高一点，别让指头盖住脸
    CGContextRestoreGState(cx);hand();
}
static void dkCard(int id){for(int i=0;i<lb.nPeople;i++)if(lb.people[i].id==id){tab=CREW;sel[CREW]=i;logbook_info();atomic_store(&lbOpen,1);lb_read();dkFresh();return;}}
static int deckPress(unsigned b){
    if(!b)return 0;dirty=1;LBRoom *r=&dk.room[dkAt];if(toast)toast=nil;
    if(dkMode==2){
        if(b&B_){dkMode=0;lb_sound(SE_BACK);}if(b&UP)step(&dkPlan,-1,4);if(b&DOWN)step(&dkPlan,1,4);
        if(b&A_){if(dkPlan==3&&!dk.plan[3])say(@"这套还没存过");else{int had=dk.plan[dkPlan];lb_deck_plan(dkPlan);dkMode=0;lb_sound(SE_OK);lb_read();dkFresh();say(had?@"已换成存好的安排":@"已按各人所长派好");}}
        if(b&Y_){lb_deck_keep(dkPlan);dkFresh();lb_sound(SE_OK);say(dk.plan[dkPlan]?@"已把现在的安排存下":@"岗位都空着，没有可存的安排");}
        return 0;
    }
    if(dkHold>=0){                                         // 手上选着人：定下就派到选中的舱位，返回是放下
        if(b&B_){dkHold=-1;lb_sound(SE_BACK);return 0;}
        if(b&A_){const int id=dkHold;if(lb_deck_fits(r->slot,id)&&lb_deck_put(r->slot,id)){dkHold=-1;dkPick=dkTop=0;lb_sound(SE_OK);lb_read();dkFresh();}else{lb_sound(SE_BACK);say(F(@"%@做不了%@",whoName(id),roomName(r->duty)));}return 0;}
        if(b&(MINUS|Y_))dkHold=-1;
    }
    if(b&X_){int id=dkHold>=0?dkHold:dkMode&&nHand?hand_[dkPick].id:r->who;if(id>=0){lb_sound(SE_OK);dkCard(id);}return 0;}
    if(dkMode==1){
        if(b&(B_|LEFT|RIGHT)){dkMode=0;lb_sound(SE_BACK);}if(b&UP)step(&dkPick,-1,nHand);if(b&DOWN)step(&dkPick,1,nHand);
        if(b&A_&&nHand&&lb_deck_put(r->slot,hand_[dkPick].id)){dkMode=dkPick=dkTop=0;lb_sound(SE_OK);lb_read();dkFresh();}
        return 0;
    }
    if(b&B_){lb_sound(SE_BACK);return 1;}
    if(b&MINUS){dkMode=2;lb_sound(SE_OK);}
    if(b&Y_&&r->who>=0){lb_deck_put(r->slot,-1);lb_sound(SE_BACK);lb_read();dkFresh();}
    if(b&A_){if(nHand){dkMode=1;dkPick=0;lb_sound(SE_OK);}else say(@"眼下没有别人能胜任");}
    if(b&LEFT)dkGo(-1,0);else if(b&RIGHT)dkGo(1,0);else if(b&UP)dkGo(0,-1);else if(b&DOWN)dkGo(0,1);
    return 0;
}
static int dkSpot(CGPoint p){for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,p))return i;return -1;}
static int dkRoom(CGPoint p){const int i=dkSpot(p);return i>=0&&hit[i].what==HIT_SLOT?hit[i].arg:-1;}
static void dkDrag(void){                                  // 按住一个人拖到别的舱位，松手就派过去；没拖开的还是点一下
    static int was;float x,y;const int down=pen(&x,&y),fresh=down&&!was;was=down;const CGPoint p=CGPointMake(x,y);
    if(fresh){dkGrip.id=-1;const int i=dkMode<2?dkSpot(p):-1;if(i<0)return;const int w=hit[i].what,a=hit[i].arg;dkGrip.id=w==HIT_SLOT?dk.room[a].who:w==HIT_ROW&&a>=0?dk.idle[a]:-1;dkGrip.from=w==HIT_SLOT?dk.room[a].slot:-1;dkGrip.go=0;dkGrip.over=-1;dkGrip.at=dkGrip.now=p;return;}
    if(dkGrip.id<0)return;
    if(down){
        if(!dkGrip.go&&hypot(x-dkGrip.at.x,y-dkGrip.at.y)>14*(canvas.tap>0?canvas.tap/44:1)){dkGrip.go=1;dkHold=-1;dkMode=0;dkTold=nil;toast=nil;lb_sound(SE_MOVE);dkMark();}
        if(!dkGrip.go||(CGPointEqualToPoint(p,dkGrip.now)&&dkTold))return;const int over=dkRoom(p);dkGrip.now=p;if(over!=dkGrip.over||!dkTold)dkGrip.over=over,dkTold=dkFate();dirty=1;return;
    }
    const int id=dkGrip.id,go=dkGrip.go,a=dkRoom(dkGrip.now);dkGrip.id=-1;if(!go)return;float tx,ty;lb_tap(&tx,&ty);dirty=1;      // 拖出去又拖回来的，不再当点一下
    if(a<0||dk.room[a].who==id){lb_sound(SE_BACK);return;}LBRoom *r=&dk.room[a];
    if(lb_deck_fits(r->slot,id)&&lb_deck_put(r->slot,id)){dkAt=a;dkPick=dkTop=0;lb_sound(SE_OK);lb_read();dkFresh();}else{lb_sound(SE_BACK);say(F(@"%@做不了%@",whoName(id),roomName(r->duty)));}
}
void logbook_deck(void){
    if(!dk.n)return;dkMode=dkPick=dkTop=dkPlan=dkIdle=0;dkHold=dkGrip.id=-1;dkAt=0;for(int i=0;i<dk.n;i++)if(dk.room[i].post){dkAt=i;if(dk.room[i].who>=0)break;}
    toast=nil;nHit=0;lb_pad();dkLook();int go=0,k=0;
    do{
        if(k)dkDrag();lb_gesture(dkGrip.id>=0?4:dkMode<2,(int)(90*Z));float x,y;unsigned b=lb_pad();const int roll=lb_rolled();
        @autoreleasepool{
            if(k&&b)go=deckPress(b);if(roll&&dkMode<2&&nHand>5){dkTop=MAX(0,MIN(nHand-5,dkTop+roll));dkPick=MAX(dkTop,MIN(dkTop+4,dkPick));dirty=1;}
            if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){   // 点舱位选中，点右边的人就派过去
                int w=hit[i].what,a=hit[i].arg;dirty=1;if(w==HIT_KEY)go=deckPress(a);
                else if(w==HIT_ROW){if(dkMode==2)continue;dkMode=0;if(a<0)dkIdle+=MAX(1,dkShown),lb_sound(SE_MOVE);else{const int id=dk.idle[a];dkHold=dkHold==id?-1:id;lb_sound(SE_MOVE);}}      // 点上头待命的人：选中，再点一下放下
                else if(w==HIT_PICK){dkHold=-1;if(dkMode==2)dkPlan=a;else{dkMode=1;dkPick=a;}go=deckPress(A_);}   // 点谁就派谁、点哪套就换哪套，换错了再点回来
                else if(w==HIT_SLOT&&dkMode==2){dkPlan=a;go=deckPress(Y_);}
                else if(w==HIT_SLOT){dkMode=0;if(dkHold>=0){dkAt=a;dkPick=dkTop=0;dkLook();go=deckPress(A_);}else if(dkAt==a)go=deckPress(A_);else{dkAt=a;dkPick=dkTop=0;dkLook();lb_sound(SE_MOVE);}}break;}
            if(toast&&(mach_absolute_time()-toastAt)/24000000.>2.6){toast=nil;dirty=1;}
            if(dirty&&!go){dirty=0;dkMark();painted(!k,^{deckNow();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    lb_gesture(0,0);atomic_store(&lbOpen,0);dkWord=nil;dirty=1;
}
// ---- 分配水手：水手站在各自的船前，人多人少一眼看见；柜台上每条船一张名签，刻线是开得动船的最低人数 ----
static LBCrew *cw;static int cwAt,cwHow;
static int cwLeft(void){int s=0;for(int i=0;i<cw->n;i++)s+=cw->ship[i].crew;return cw->total-s;}
static CGRect cwSlip(int i){CGFloat W=tCol(),w=MIN(W-14,430);return CGRectMake(tX(i)-w/2,776,w,176);}
static CGRect cwBar(int i){CGRect r=cwSlip(i);return CGRectMake(r.origin.x+22,r.origin.y+112,r.size.width-44,14);}
static int cwUnit(void){int m=1;for(int i=0;i<cw->n;i++)m=MAX(m,cw->ship[i].cap);static const int U_[6]={1,2,5,10,20,50};for(int i=0;i<6;i++)if(m<=U_[i]*16)return U_[i];return 100;}   // 一个人影代表几名水手
#define CREWBILL CGRectMake(1530,104,360,896)
static void crewNow(void){
    static NSString *const N[3]={@"重视旗舰",@"最低人数",@"平均化"};int left=cwLeft(),per=cwUnit();
    surface();nHit=0;CGContextSaveGState(cx);onStage(765,paperLeft(CREWBILL));scene(@"quay");dock.n=cw->n;for(int i=0;i<cw->n;i++){dock.ship[i].type=cw->ship[i].type;dock.ship[i].cargo=0;}CGFloat W=tCol();onFloor(FLOORW);pool(tX(cwAt),640,W*.6,110,HEX(0xfff0bf,.6));offFloor();drawFleet();onFloor(FLOORW);
    for(int i=0;i<cw->n;i++){
        __typeof__(cw->ship[0]) *s=&cw->ship[i];int on=i==cwAt,low=s->crew<s->need,m=(s->crew+per-1)/per,b=m/2,f=m-b;CGFloat g=MIN(62,(W-46)/MAX(4.4,f-.4));
        for(int k=0;k<b;k++)crowd(i*5+k*7+3,tX(i)+(k-(b-1)/2.)*g,628+(k*37%9),126);for(int k=0;k<f;k++)crowd(i*5+k*5,tX(i)+(k-(f-1)/2.)*g+(b==f?g*.4:0),708+(k*23%11),142);
        if(!s->crew)text(@"还没有人",tX(i),650,KAI,23,WINE,C_);spot(CGRectMake(tX(i)-W/2,170,W,580),HIT_ROW,i);
        CGRect r=cwSlip(i),t=cwBar(i);slip(r,on);spot(r,HIT_ROW,i);CGFloat a=r.origin.x+22,z=CGRectGetMaxX(r)-22,v=text(F(@"/%d",s->cap),z,r.origin.y+48,NUM,21,SEPIA,R_);v+=text(F(@"%d",s->crew),z-v-4,r.origin.y+50,NUM,38,low?WINE:INK,R_);
        fit(zh(s->name),a,r.origin.y+46,BRUSH,30,on?WINE:INK,L_,z-a-v-14);if(*s->captain)fit(F(@"舰长 %@",zh(s->captain)),a,r.origin.y+80,KAI,19,SEPIA,L_,z-a);
        box(t,7,HEX(0x5b3a1e,.26));if(s->crew&&s->cap)box(CGRectMake(t.origin.x,t.origin.y,MAX(14,t.size.width*s->crew/s->cap),14),7,low?HEX(0xb23a2c,1):HEX(0x9b7430,1));CGFloat q=t.origin.x+t.size.width*s->need/MAX(1,s->cap);rule(q,t.origin.y-8,q,t.origin.y+22,INK,2);text(F(@"最少 %d",s->need),MIN(MAX(q,a+34),z-34),r.origin.y+158,KAI,19,low?WINE:SEPIA,C_);spot(CGRectInset(t,0,-26),HIT_SLOT,i);
    }
    offFloor();offStage();sceneTop(@"分配水手",1);onPaper(CREWBILL);vellum9(CREWBILL);CGFloat a=1576,b=1846,m=(a+b)/2;text(@"还没上船",m,176,KAI,24,SEPIA,C_);text(F(@"%d",left),m,250,NUM,70,left?WINE:INK,C_);int u=(left+per-1)/per,o=MIN(u,8);for(int i=0;i<o;i++)crowd(i*7+2,m+(i-(o-1)/2.)*MIN(42,230./MAX(1,o-1)),376,104);
    entry(@"水手共",F(@"%d 人",cw->total),a,b,424,INK);text(left?@"没上船的就地遣散":per>1?F(@"一个人影是 %d 名水手",per):@"一个人影是一名水手",m,470,KAI,left?22:19,left?WINE:SEPIA,C_);text(@"自动分配",m,526,KAI,23,SEPIA,C_);
    for(int i=0;i<3;i++){CGRect q=CGRectMake(1590,544+i*62,242,54);hrGroove(q,i==cwHow);text(N[i],m,q.origin.y+36,KAI,25,i==cwHow?WINE:INK,C_);spot(q,HIT_PICK,i);}
    sealBy(CGRectMake(1638,796,144,176),@"就这样分",1,@"A",A_);offPaper();rail(1010);CGFloat x=1868;KEY(@"B",@"不改了",B_)if(!byTouch())KEY(@"Y",@"自动分配",Y_)KEY(@"R",@"上满",TR)KEY(@"L",@"最少",TL){if(!byTouch()){keysIn();text(@"上下加减人",x,1052,KAI,21,CREAM,R_);unpin();}}
    CGContextRestoreGState(cx);hand();
}
static void cwSet(int v){__typeof__(cw->ship[0]) *s=&cw->ship[cwAt];v=MIN(v,MIN(s->cap,s->crew+cwLeft()));v=MAX(0,v);if(v!=s->crew){s->crew=v;cwHow=-1;dirty=1;lb_sound(SE_MOVE);}}
int logbook_crew(LBCrew *c){
    static const int HOW[3]={0,2,1};cw=c;cwAt=MIN(cwAt,MAX(0,c->n-1));cwHow=-1;int go=0,k=0;dirty=1;lb_pad();
    do{
        float x,y;unsigned b=lb_pad();
        if(k&&c->n){
            if(tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){int a=hit[i].arg;dirty=1;
                if(hit[i].what==HIT_KEY)b|=a;else if(hit[i].what==HIT_ROW)cwAt=a;else if(hit[i].what==HIT_SLOT){cwAt=a;CGRect t=hit[i].r;cwSet((int)lround((x-t.origin.x)/t.size.width*c->ship[a].cap));}else{cwHow=a;lb_crew_auto(HOW[a],c);lb_sound(SE_OK);}break;}
            {static int grip=-1;float px,py;const int down=pen(&px,&py);if(!down)grip=-1;else if(grip<0){grip=c->n;for(int i=0;i<nHit;i++)if(hit[i].what==HIT_SLOT&&CGRectContainsPoint(hit[i].r,CGPointMake(px,py)))grip=hit[i].arg;}   // 按住一条船的刻度拖，人跟着上船下船；grip＝n：这一下不是按在刻度上
                if(down&&grip<c->n)for(int i=0;i<nHit;i++)if(hit[i].what==HIT_SLOT&&hit[i].arg==grip){cwAt=grip;cwSet((int)lround((px-hit[i].r.origin.x)/hit[i].r.size.width*c->ship[grip].cap));break;}}
            int now=c->ship[cwAt].crew;if(b&LEFT)step(&cwAt,-1,c->n);if(b&RIGHT)step(&cwAt,1,c->n);if(b&DOWN)cwSet(now-1);if(b&UP)cwSet(now+1);if(b&TL)cwSet(c->ship[cwAt].need);if(b&TR)cwSet(c->ship[cwAt].cap);
            if(b&Y_){cwHow=(cwHow+1)%3;lb_crew_auto(HOW[cwHow],c);dirty=1;lb_sound(SE_OK);}if(b&(LEFT|RIGHT))dirty=1;
        }
        if(k&&b&B_){go=2;lb_sound(SE_BACK);}else if(k&&b&A_){go=1;lb_sound(SE_OK);}
        if(dirty&&!go){dirty=0;painted(!k,^{crewNow();});}
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    atomic_store(&lbOpen,0);dirty=1;return go==1;
}
