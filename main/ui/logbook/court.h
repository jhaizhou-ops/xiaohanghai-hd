// 王宫、总督府：隔着一张长案跟主人说话。契约、钱袋、书信、礼箱、宝物都摆在案上，右边一张纸写着这座城归谁、能办什么事。
// 他听、准、不准、见到宝物各是一幅画，底图在 art/court/（出图见 界面/场景/王宫.py、装王宫.py）。
enum{CV_ROOM,CV_BAGS,CV_SHOW,CV_PLAN};
static LBCourt *ct;static int cvView,cvRow,cvDo,cvTop,cvId;static NSString *cvNow,*cvWas,*cvNote;static uint64_t cvCame,cvGrew;
static NSString *cvBack(void){return F(@"court/%d_%d.jpg",ct->room,ct->pose);}
static int cvActs(int *o){int n=0;for(int i=0;i<CT_ACTS;i++)if(ct->shown[i])o[n++]=i;return n;}
static int cvAct(void){int o[CT_ACTS],n=cvActs(o);return o[MIN(cvRow,n-1)];}
static void cvPoint(int k){int o[CT_ACTS],n=cvActs(o);for(int i=0;i<n;i++)if(o[i]==k)cvRow=i;}
static NSString *cvWord(int k){return k==CT_SIGN?@"签合约":k==CT_ARMS?@"军事投资":k==CT_LETTER?ct->letter==1?@"递上推荐信":ct->letter==0?@"递上介绍信":@"推荐信、介绍信":k==CT_SHOW?@"陈列宝物":k==CT_WONDER?U(ct->wWord):@"送礼";}
static NSString *cvHouse(int k){NSString *n=zh(ct->t.who[k]);return [n isEqual:@"?"]||[n isEqual:@"？"]?@"不认识的商会":n;}
static int cvFull(void){return ct->full&&!ct->get[20];}      // 再投也换不来份额了：没有空着的，也没有交战的对手可压
static int cvTaken(int n){int s=0;for(int k=0;k<3;k++)s+=ct->cut[MIN(20,MAX(0,n))][k];return s;}      // 投 n 袋，从别家身上压过来多少
static NSString *cvFoes(int n){NSMutableString *s=[NSMutableString new];for(int k=0;k<3;k++)if(ct->cut[MIN(20,MAX(0,n))][k])[s appendFormat:@"%@%@",s.length?@"、":@"",cvHouse(k)];return s;}
static NSString *cvGrow(NSString *what){                   // 投资那一行旁边的小字，官府、交易所两处共用
    int foes=0;for(int k=0;k<3;k++)foes+=ct->cut[20][k]>0;
    return !ct->mine?F(@"%@，不算份额",what):cvFull()?F(@"份额分完了，只%@",what):ct->full&&!ct->free?F(@"%@，压低%@的份额",what,foes>1?@"交战那两家":cvFoes(20)):F(@"%@，份额也会涨",what);
}
static NSString *cvTold(int n){                            // 投这几袋，份额从哪儿来；全从空着的来就不说
    if(!ct->full||n<=ct->free)return nil;const int s=cvTaken(n),got=ct->get[MIN(20,n)];NSString *t=s?ct->free?F(@"空着的 %d%% 先占满，另外 %d%% 从交战的%@那里压过来",ct->free,s,cvFoes(n)):F(@"没有空着的份额，这 %d%% 从交战的%@那里压过来",s,cvFoes(n)):ct->free?F(@"空着的只有 %d%%",ct->free):@"没有空着的份额";
    return !got?F(@"%@，这 %d 袋不换份额",t,n):n>got?F(@"%@，多出的 %d 袋不再换份额",t,n-got):t;
}
static NSString *cvAside(int k){
    if(k==CT_WONDER)return U(ct->wAside);
    if(!ct->on[k])return U(ct->why[k]);if(k==CT_SIGN)return ct->full&&ct->shut?@"份额已经分完了":@"签了才能在这里做买卖";if(k==CT_ARMS)return cvGrow(@"修城防");
    if(k==CT_LETTER)return ct->letter==0&&!ct->mayor?ct->ming?@"这儿只认推荐信":@"王宫里只认推荐信":!ct->mine?@"能换到第一份份额":F(@"最多再占 %d%%，别家的也能分过来",ct->letter?10:5);if(k==CT_SHOW)return ct->nLent?F(@"陈列着 %d 件",ct->nLent):@"借给他，按月收钱";return F(@"送上%@",zh(ct->gift));
}
static int64_t cvRent(LBItem *t){return (int64_t)(t->value/50);}   // 原函数 a7820：价值的五十分之一
static int cvMost(void){int64_t u=ct->pay[cvDo];return u>0?(int)MAX(1,MIN(20,lb.gold/u)):1;}
static int cvMore(void){return cvDo==CT_SIGN||ct->mine?ct->full?ct->get[MIN(20,ct->bags)]:ct->bags:0;}
// 定几袋：“出多少”底下两颗钮，不藏在页脚的按键说明里（内测 某位玩家）。最多：原版一回收二十袋，钱不够就按钱算。连点两下就照最多投下去
static CGFloat mostRow(CGFloat y,int bags,int most){
    if(most<2)return y;NSString *const T[2]={@"最少　1 袋",F(@"最多　%d 袋",most)};CGFloat x=PB;const CGFloat h=phone?78:56;
    for(int i=1;i>=0;i--){const int on=bags==(i?most:1);const CGFloat k=lead(phone?46:40),w=widthOf(T[i],KAI,26)+52+k;const CGRect r=CGRectMake(x-w,y,w,h);slip(r,on);text(T[i],r.origin.x+26+k,y+h/2+9,KAI,26,on?WINE:INK,L_);if(k)knob(i?@"R":@"L",r.origin.x+32,y+h/2);spot(CGRectInset(r,-4,-5),HIT_KEY,i?TR:TL);x-=w+18;}
    return y+h+14;
}
// ---------- 场面 ----------
static CGPoint cvBag(int i){return CGPointMake(116+(i%10)*108,i<10?978:1062);}
static void cvTable(void){                                 // 案上的东西：指着哪件，哪件底下亮
    if(cvView==CV_BAGS){for(int i=0;i<cvMost();i++){CGPoint p=cvBag(i);if(i<ct->bags)real(@"purse",0,p.x,p.y,88,82,i==ct->bags-1,1);else{CGContextSaveGState(cx);CGFloat d[2]={7,6};CGContextSetLineDash(cx,0,d,2);ink(HEX(0xffe9b8,.6),2);CGContextStrokeEllipseInRect(cx,CGRectMake(p.x-34,YY(p.y)-28,68,28));CGContextRestoreGState(cx);}spot(CGRectMake(p.x-53,p.y-84,106,92),HIT_SLOT,i);}return;}
    if(cvView==CV_SHOW){if(ct->n&&!ct->pose){LBItem *t=&ct->it[ct->at];real(@"item",t->id,560,1012,230,150,1,1);}return;}
    int k=ct->asking?ct->act:cvAct();CGFloat x=230;
    for(int a=0;a<CT_ACTS;a++){if(!ct->shown[a]||a==CT_WONDER||(a==CT_LETTER&&ct->letter<0)||(a==CT_SHOW&&!ct->nLent))continue;
        if(a==CT_SHOW){for(int i=0;i<MIN(3,ct->nLent);i++)real(@"item",ct->it[i].id,x+20+i*122,985,108,104,k==a&&!i,1);spot(CGRectMake(x-50,870,MIN(3,ct->nLent)*122+30,130),HIT_ROW,a);x+=MIN(3,ct->nLent)*122+60;continue;}
        if(a==CT_ARMS)real(@"purse",0,x,985,96,92,k==a,1);else real(@"court",a==CT_SIGN?0:a==CT_LETTER?ct->letter==1?1:2:3,x,985,a==CT_SIGN?190:150,a==CT_GIFT?116:92,k==a,1);
        spot(CGRectMake(x-90,880,180,120),HIT_ROW,a);x+=a==CT_SIGN?200:190;}
}
static void cvSay(void){if(ct->from<ct->nSaid&&!ct->said[ct->nSaid-1].ask)uttered(&ct->said[ct->nSaid-1],1062,1e9);}
// ---------- 纸 ----------
static CGFloat cvShare(CGFloat y,int plus,int bags){       // 这座城归谁：一条长条分几段，自己那段是青的；plus：照眼下的数目还会多出多少；bags：要投几袋，交战的那几家会跟着少
    CGFloat x=PA,w=PB-PA,at=x;LBTown *t=&ct->t;Ink mine=OURS;const int *cut=ct->cut[plus?MIN(20,bags):0],press=plus?cvTaken(bags):0;head(@"占有率",x,y,PB);box(CGRectMake(x,y+16,w,18),3,HEX(0x5b3a1e,.18));
    double g=ct->gain?MIN(1,(mach_absolute_time()-cvGrew)/24e6/.9):1;g=1-(1-g)*(1-g);if(g<1)dirty=1;CGFloat now=ct->mine-ct->gain*(1-g);
    if(ct->full){Ink c[3]={HEX(0x9b6d2c,1),HEX(0x7d5526,1),HEX(0xb98d4c,1)};int other=0;box(CGRectMake(x,y+16,w*now/100,18),2,mine);at+=w*now/100;if(plus){box(CGRectMake(at,y+16,w*plus/100,18),0,HEX(0x57aaa0,.75));at+=w*plus/100;}
        for(int k=0;k<3;k++)if(t->share[k]&&t->tone[k]!=T_OURS){CGFloat q=MIN(w*(t->share[k]-cut[k])/100.,PB-at);box(CGRectMake(at+1.5,y+16,MAX(0,q-1.5),18),0,whose(t->tone[k],c[other]));at+=q;other++;}}
    else{box(CGRectMake(x,y+16,w*now/100,18),2,mine);if(plus)box(CGRectMake(x+w*now/100,y+16,w*MIN(plus,100-now)/100,18),0,HEX(0x57aaa0,.75));}
    y+=66;CGFloat a=x;NSString *me=F(@"自家 %.0f%%",now);a+=text(me,a,y,KAI,23,ct->mine||plus?OURS:SEPIA,L_);if(plus)a+=text(F(@" → %d%%",ct->mine+plus),a,y,KAI,23,OURS,L_);else if(ct->gain>0)a+=text(F(@"　刚多了 %d%%",ct->gain),a,y,KAI,21,OURS,L_);
    text(ct->full?ct->free>plus-press?F(@"还空着 %d%%",ct->free-plus+press):@"没有空着的份额":@"别家占多少，还没打听到",PB,y,KAI,21,SEPIA,R_);
    if(ct->full){int o=0;for(int k=0;k<3;k++)if(t->share[k]&&t->tone[k]!=T_OURS){CGFloat q=x+o++*(w/2);fit(cut[k]?F(@"%@ %d%% → %d%%",cvHouse(k),t->share[k],t->share[k]-cut[k]):F(@"%@ %d%%",cvHouse(k),t->share[k]),o==2?PB:q,y+34,KAI,21,whose(t->tone[k],INK),o==2?R_:L_,w/2-10);if(o==2)break;}if(o)y+=34;
        if(ct->parties-(ct->mine>0)>2)for(int k=2;k<3;k++)if(t->tone[k]!=T_OURS){fit(cut[k]?F(@"%@ %d%% → %d%%",cvHouse(k),t->share[k],t->share[k]-cut[k]):F(@"%@ %d%%",cvHouse(k),t->share[k]),x,y+32,KAI,21,whose(t->tone[k],INK),L_,w/2-10);y+=32;}}
    if(ct->full&&cvView==CV_ROOM){y+=36;CGFloat b=x;b+=text(@"发展度 ",b,y,KAI,21,SEPIA,L_);b+=text(F(@"%d",t->dev),b,y+1,NUM,23,INK,L_)+30;b+=text(@"武装度 ",b,y,KAI,21,SEPIA,L_);text(F(@"%d",t->arms),b,y+1,NUM,23,INK,L_);}
    return y+26;
}
static void cvSheet(void){
    vellum9(PG);CGFloat y=cvShare(162,0,0);int o[CT_ACTS],n=cvActs(o);
    const CGFloat h=rowOf(66,n,440);for(int i=0;i<n;i++){int k=o[i];tvRowAt(CGRectMake(PA-12,y+i*h,PB-PA+24,h-6),cvWord(k),cvAside(k),k<=CT_ARMS||(k==CT_WONDER&&ct->pay[k])?num(ct->pay[k]):nil,i==cvRow,ct->on[k],0,i);}
    y+=n*h+38;head(ct->ming?@"堂上的话":@"殿上的话",PA,y,PB);if(ct->nSaid)words(ct->said,ct->nSaid,ct->from,y+14,970);
}
static void cvBags(void){                                  // 出几袋：一袋换百分之一，写清楚换到多少再盖印
    vellum9(PG);CGFloat x=PA,x2=PB;int more=cvMore();int64_t u=ct->pay[cvDo];text(cvWord(cvDo),x,184,BRUSH,54,INK,L_);text(cvDo==CT_SIGN?@"出的钱越多，份额越大":!ct->mine?@"替他修城防。没签合约，不算份额":cvFull()?@"替他修城防":@"替他修城防，份额也跟着涨",x,226,KAI,23,SEPIA,L_);rule(x,250,x2,250,HEX(0x8a6030,.45),1);
    CGFloat y=cvShare(294,more,ct->bags)+40;entry(@"出多少",F(@"%d 袋，一袋 %@",ct->bags,num(u)),x,x2,y,INK);y=mostRow(y+22,ct->bags,cvMost())-(cvMost()>1?18:0);if(cvDo==CT_SIGN||(ct->mine&&!cvFull())){entry(@"一袋换",@"1% 份额",x,x2,y+48,INK);y+=48;}
    if(ct->full){entry(@"武装度",F(@"%d",ct->t.arms),x,x2,y+48,INK);y+=48;if(cvDo==CT_SIGN){entry(@"发展度",F(@"%d",ct->t.dev),x,x2,y+48,INK);y+=48;}}entry(@"办完",@"过一天",x,x2,y+48,INK);y+=48;
    if(cvDo==CT_SIGN||ct->mine){NSString *s=cvTold(ct->bags);if(s)para(s,x,y+20,x2-x,70,21,31,WINE);}
    payBack=ct->rebate;tvPay(u*ct->bags,846);sealBy(CGRectMake(1722,868,104,118),cvDo==CT_SIGN?@"签约":@"投入",1,@"A",A_);sealFor("王宫");
}
static void cvShow(void){
    vellum9(PG);CGFloat x=PA,x2=PB;const int rows=7;text(@"陈列宝物",x,184,BRUSH,54,INK,L_);int64_t sum=0;for(int i=0;i<ct->nLent;i++)sum+=cvRent(&ct->it[i]);text(ct->nLent?F(@"陈列着 %d 件，每月收 %@ 金币",ct->nLent,num(sum)):@"借给他陈列，每月收钱，随时能要回来",x,226,KAI,23,SEPIA,L_);rule(x,250,x2,250,HEX(0x8a6030,.45),1);
    cvTop=keep(ct->at,cvTop,ct->n,rows);
    for(int i=cvTop;i<ct->n&&i<cvTop+rows;i++){LBItem *t=&ct->it[i];int on=i==ct->at,out=i<ct->nLent;CGRect r=CGRectMake(x-12,266+(i-cvTop)*80,x2-x+24,74);if(on)hrGroove(r,1);else rule(x,CGRectGetMaxY(r)+3,x2,CGRectGetMaxY(r)+3,HEX(0x8a6030,.25),1);CGFloat y=r.origin.y;
        real(@"item",t->id,x+42,y+66,64,58,0,1);fit(zh(t->name),x+92,y+36,KAI,27,on?WINE:INK,L_,300);{const CGFloat w=text(zh(t->kindName),x+92,y+63,KAI,19,SEPIA,L_);if(t->used==1)text(@"　去过了",x+92+w,y+63,KAI,19,WINE,L_);}CGFloat w=text(num(cvRent(t)),x2-6,y+38,NUM,26,on?WINE:INK,R_);coin(x2-w-24,y+28,11);text(out?@"陈列中，每月":@"每月",x2-w-44,y+37,KAI,20,out?TEAL:SEPIA,R_);spot(r,HIT_PICK,i);}
    slider(PB+14,266,rows*80-6,cvTop,ct->n,rows);if(ct->nSaid)words(ct->said,ct->nSaid,ct->from,850,970);
    sealBy(CGRectMake(1722,868,104,118),ct->at<ct->nLent?@"收回":@"借出",ct->n>0,@"A",A_);
}
// 奇观的图纸：左边整张摊开，右边写明白要多少钱、盖多久、立在哪。盖上火漆就是付钱动工，不再问第二遍
static CGRect cvPlanAt(void){const CGFloat l=MAX(0,stageL),w=MIN(1060,stageR-l-60);return CGRectMake(l+(stageR-l-w)/2,150+(795-w*.75)/2,w,w*.75);}      // 摆在看得见、又没被纸盖住的那一段正中
static void cvPlan(void){
    vellum9(PG);const Wonder *w=WONDER+ct->wonder-1;const CGFloat x=PA,x2=PB;fit(@(w->name),x,184,BRUSH,54,INK,L_,x2-x);text(F(ct->wonder>GRANDS?@"挖在%@":@"立在%@",@(w->where)),x,226,KAI,23,SEPIA,L_);rule(x,250,x2,250,HEX(0x8a6030,.45),1);para(@(w->plan),x,274,x2-x,230,29,46,INK);
    CGFloat y=608;entry(ct->wonder>GRANDS?@"要挖多久":@"要盖多久",F(@"%d 天",w->days),x,x2,y,INK);y+=48;entry(@"付几次",@"一次付清",x,x2,y,INK);y+=48;entry(@"落成以后",@(w->gift),x,x2,y,INK);if(ct->wonder>GRANDS){y+=48;entry(@"每月收税",F(@"%@ 金币",num(CANAL_TOLL[ct->wonder-1-GRANDS])),x,x2,y,INK);}
    if(lb.gold<w->cost)text(F(@"身上 %@，还差 %@",num(lb.gold),num(w->cost-lb.gold)),x,y+44,KAI,21,WINE,L_);tvPay(w->cost,846);sealBy(CGRectMake(1722,868,104,118),@"动工",lb.gold>=w->cost,@"A",A_);sealFor("王宫");
}
static void cvAsk(void){LBWord *w=&ct->said[ct->nSaid-1];vellum9(PG);text(*w->who?zh(w->who):@"要这样办吗",PA,184,BRUSH,50,INK,L_);rule(PA,214,PB,214,HEX(0x8a6030,.45),1);para(zh(w->say),PA,238,PB-PA,190,31,48,INK);head(ct->ming?@"堂上的话":@"殿上的话",PA,470,PB);words(ct->said,ct->nSaid,ct->from,484,840);const CGRect q=CGRectMake(1722,868,104,118);sealBy(q,@"就这样",1,@"A",A_);otherWay(q,@"不用了");}
static void courtNow(void){
    NSString *b=cvBack();if(![b isEqual:cvNow]){cvWas=cvNow;cvNow=b;cvCame=0;}double t=cvWas&&!cvCame?0:cvWas?MIN(1,(mach_absolute_time()-cvCame)/24e6/.45):1;t=t*t*(3-2*t);
    onStage(590,paperLeft(PG));crossed(cvWas,cvNow,t,&cvCame,@"",^(NSString *n){spread(once(n));});if(t<1)dirty=1;else cvWas=nil;
    if(cvView!=CV_ROOM||(!ct->pose&&(ct->asking||ct->from>=ct->nSaid||ct->said[ct->nSaid-1].ask))){onFloor(1172);cvTable();offFloor();}   // 他正说着话，案上让给那张纸签
    if(cvView==CV_PLAN&&!ct->asking){fill(HEX(0x140b06,.38));CGContextFillRect(cx,CGRectInset(CGContextGetClipBoundingBox(cx),-4,-4));CGContextSaveGState(cx);lift(0,14,.8);image(art(F(@"wonder/%d.jpg",ct->wonder-1)),YR(cvPlanAt()));CGContextRestoreGState(cx);}
    offStage();titled(F(@"%@%@",zh(ct->town),ct->ming?@"衙门":ct->mayor?@"总督府":@"王宫"));if(cvView!=CV_BAGS&&cvView!=CV_PLAN)rail(980);footPurse();if(cvView==CV_ROOM)cvSay();
    onPaper(PG);if(ct->asking)cvAsk();else if(cvView==CV_BAGS)cvBags();else if(cvView==CV_SHOW)cvShow();else if(cvView==CV_PLAN)cvPlan();else cvSheet();offPaper();
    CGFloat x=1868;if(ct->asking){if(byTouch())backLeaf(B_);return;}
    if(cvView==CV_BAGS){KEY(@"B",@"再想想",B_)return;}
    if(cvView==CV_PLAN){KEY(@"B",@"再想想",B_)return;}
    if(cvView==CV_SHOW){KEY(@"B",@"好了",B_)KEY(@"A",ct->at<ct->nLent?@"收回":@"借出",A_)return;}
    KEY(@"B",@"告退",B_)if(ct->on[cvAct()])KEY(@"A",cvWord(cvAct()),A_)
    if(cvNote){CGFloat w=widthOf(cvNote,KAI,24)+48;whisper(cvNote,w);}
}
// ---------- 操作 ----------
static void cvArm(int k){if(cvView==CV_ROOM&&ct->on[k]&&ct->pay[k]>0&&(k==CT_ARMS||k==CT_SIGN||k==CT_WONDER))sealArm("王宫");}
static unsigned cvPress(unsigned b){                       // 返回值减一是 CT_*
    dirty=1;cvNote=nil;if(ct->asking){if(b&B_){lb_sound(SE_BACK);return CT_NO+1;}if(b&A_){lb_sound(SE_OK);return CT_YES+1;}return 0;}
    if(cvView==CV_BAGS){int o=ct->bags,m=cvMost();if(b&RIGHT)ct->bags++;if(b&LEFT)ct->bags--;if(b&DOWN)ct->bags+=10;if(b&UP)ct->bags-=10;if(b&TR)ct->bags=m;if(b&TL)ct->bags=1;ct->bags=MAX(1,MIN(m,ct->bags));if(o!=ct->bags)lb_sound(SE_MOVE);
        if(b&B_){cvView=CV_ROOM;lb_sound(SE_BACK);return 0;}if(b&A_){lb_sound(SE_OK);return cvDo+1;}return 0;}
    if(cvView==CV_PLAN){if(b&B_){cvView=CV_ROOM;lb_sound(SE_BACK);return 0;}if(b&A_){if(lb.gold<WONDER[ct->wonder-1].cost){lb_sound(SE_BACK);return 0;}lb_sound(SE_OK);return CT_WONDER+1;}return 0;}
    if(cvView==CV_SHOW){int d=b&UP?-1:b&DOWN?1:0;if(d&&ct->n){ct->at=(ct->at+d+ct->n)%ct->n;ct->pose=0;lb_sound(SE_MOVE);}if(b&B_){cvView=CV_ROOM;lb_sound(SE_BACK);return 0;}if(b&A_&&ct->n){lb_sound(SE_OK);cvId=ct->it[ct->at].id;return CT_SHOW+1;}return 0;}
    if(b&B_){lb_sound(SE_BACK);return CT_LEAVE+1;}
    int o[CT_ACTS],n=cvActs(o),d=b&(UP|LEFT)?n-1:b&(DOWN|RIGHT)?1:0;if(d){cvRow=(cvRow+d)%n;ct->pose=0;ct->from=ct->nSaid;lb_sound(SE_MOVE);}
    if(b&A_){int k=cvAct();if(!ct->on[k]){cvNote=k==CT_WONDER?U(ct->wAside):U(ct->why[k]);toastAt=mach_absolute_time();lb_sound(SE_BACK);return 0;}lb_sound(SE_OK);
        if(k==CT_ARMS||(k==CT_SIGN&&!ct->shut)){cvDo=k;cvView=CV_BAGS;ct->bags=1;ct->pose=0;return 0;}if(k==CT_SHOW){cvView=CV_SHOW;cvTop=0;ct->pose=0;return 0;}if(k==CT_WONDER&&ct->wState==WS_GIVEN){cvView=CV_PLAN;ct->pose=0;return 0;}return k+1;}return 0;
}
static unsigned cvTapped(int w,int a){
    dirty=1;if(w==HIT_KEY){if(cvView==CV_BAGS&&a==TR&&!ct->asking)sealArm("王宫");return cvPress(a);}if(ct->asking)return 0;      // 问着话：案上的东西点了不算答应
    if(w==HIT_SLOT){if(cvView==CV_BAGS)sealArm("王宫");if(ct->bags!=a+1){ct->bags=a+1;lb_sound(SE_MOVE);}return 0;}
    if(w==HIT_ROW){cvArm(a);if(cvAct()==a)return cvPress(A_);cvPoint(a);cvNote=nil;lb_sound(SE_MOVE);return 0;}
    if(w==HIT_PICK){int *at=cvView==CV_SHOW?&ct->at:&cvRow,o[CT_ACTS];if(cvView==CV_ROOM&&a<cvActs(o))cvArm(o[a]);if(*at==a)return cvPress(A_);*at=a;ct->pose=0;ct->from=ct->nSaid;cvNote=nil;lb_sound(SE_MOVE);}return 0;
}
int logbook_court(LBCourt *c){
    ct=c;cvNote=nil;if(c->fresh){cvNow=cvWas=nil;cvRow=0;dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{@autoreleasepool{for(int i=1;i<4;i++)soon(F(@"court/%d_%d.jpg",c->room,i),0);}});}
    else if(!c->asking&&c->act>=0)cvPoint(c->act);if(c->gain)cvGrew=mach_absolute_time();if(!c->asking)cvView=c->act==CT_SHOW&&!c->fresh&&c->n?CV_SHOW:CV_ROOM;
    if(cvView==CV_SHOW&&!c->asking)for(int i=0;i<c->n;i++)if(c->it[i].id==cvId)c->at=i;   // 借出的排到前头去了，光标跟着它走
    unsigned go=0;int k=0;nHit=0;dirty=1;lb_pad();
    do{
        float x,y;unsigned b=lb_pad();const int list=cvView==CV_SHOW&&!c->asking;lb_gesture(list,(int)(80*Z));const int by=lb_rolled();      // 陈列的单子会超过一屏：手指拖、滚轮都能滚
        if(list&&by&&c->n>7){cvTop=MAX(0,MIN(c->n-7,cvTop+by));c->at=MAX(cvTop,MIN(cvTop+6,c->at));dirty=1;}
        @autoreleasepool{
            if(k&&b)go=cvPress(b);if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){go=cvTapped(hit[i].what,hit[i].arg);break;}
            if(cvNote&&(mach_absolute_time()-toastAt)/24e6>2.6){cvNote=nil;dirty=1;}
            if(dirty&&!go){dirty=0;painted(!k,^{surface();nHit=0;CGContextSaveGState(cx);courtNow();CGContextRestoreGState(cx);hand();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    lb_gesture(0,0);const int r=go?(int)go-1:c->asking?CT_NO:CT_LEAVE;if(r==CT_LEAVE)soonDrop();return r;
}
