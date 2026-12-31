// 交易所、行会、旅馆、码头、广场店铺：同一种一屏。隔着柜台见人，能办的事一条条写在右边纸上，指着哪条，台面上哪件东西就亮。
// 底图在 art/hall/{处}_{地}_{立绘号}_{0迎 1成}.jpg，台面上的东西在 art/real/hall/（出图见 界面/场景/厅堂.py、具.py、装厅堂.py）。
enum{HV_ROOM,HV_BAGS,HV_LIST,HV_NIGHT};enum{HO_BOOK,HO_JOB,HO_TRAY,HO_LETTER,HO_KEY,HO_CASK,HO_CRATE,HO_MODEL,HO_SCALE};
static const CGFloat KX=34,KY=938;static LBHall *hv;static LBMenu *hm;static int hvView,hvAt,hvTop;static NSString *hvNow,*hvWas,*hvNote;static uint64_t hvCame;
static NSString *hvPicOf(int place,int room,int keeper,int pose){      // 这一处、这一地、这个人；没有「办成」那幅就用平时的。进门时后台也来备，两条线共用一本记录，要上锁
    if(place==HL_DOCK)pose=0;static NSMutableDictionary *had;static os_unfair_lock lock=OS_UNFAIR_LOCK_INIT;NSString *k=F(@"%d_%d_%d_%d",place,room,keeper,pose);
    os_unfair_lock_lock(&lock);if(!had)had=[NSMutableDictionary new];NSString *r=had[k];os_unfair_lock_unlock(&lock);if(r)return r;
    int p[3][3]={{room,keeper,pose},{room,keeper,0},{1,place==HL_MART?127:place==HL_GUILD?165:place==HL_INN?158:place==HL_DOCK?136:108,0}};
    for(int i=0;i<3&&!r;i++){NSString *n=F(@"hall/%d_%d_%d_%d.jpg",place,p[i][0],p[i][1],p[i][2]);if(drawn_(n))r=n;}
    if(!r)r=@"";os_unfair_lock_lock(&lock);had[k]=r;os_unfair_lock_unlock(&lock);return r;
}
void logbook_ahead(int room,int keeper,const int *type,int n){    // 刚进城：从码头出门一定要用的几张，后台先解好，走到那儿不用等。都是大图，一张 10 到 20 毫秒
    NSMutableArray *a=[NSMutableArray arrayWithObject:@"hero/deed.png"];for(int i=0;i<n;i++){if(type[i]<0)continue;NSString *s=shipArt(type[i]);if(![a containsObject:s])[a addObjectsFromArray:@[s,type[i]>100?F(@"legend/%s_float.webp",SHELL[(type[i]-100)%KEEL_ALL].mesh):F(@"float/%02d.webp",type[i])]];}
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{@autoreleasepool{for(NSString *s in a)@autoreleasepool{art(s);}NSString *p=hvPicOf(HL_DOCK,room,keeper,0);if(p.length)soon(p,1),soon([[p stringByDeletingPathExtension] stringByAppendingString:@"p.webp"],1);}});
}
static NSString *hvPic(int pose){return hvPicOf(hv->place,hv->room,hv->keeper,pose);}
static NSString *hvTitle(void){NSString *t=zh(hv->town);return hv->place==HL_MART?F(@"%@交易所",t):hv->place==HL_GUILD?F(@"%@同业公会",t):hv->place==HL_INN?F(@"%@旅馆",t):hv->place==HL_DOCK?F(@"%@码头",t):F(@"%@%@",t,*hv->kindName?F(@"%@店",zh(hv->kindName)):@"店铺");}
static LBLine *hvRow(void){return &hv->row[MAX(0,MIN(hvAt,hv->n-1))];}
static int hvMost(void){int64_t u=hv->c.pay[CT_ARMS];return u>0?(int)MAX(1,MIN(20,lb.gold/u)):1;}
static int hvMore(void){return !hv->c.mine?0:hv->c.full?hv->c.get[MIN(20,hv->bags)]:hv->bags;}
// 点了就要掏钱的几行，和酒馆一样：先亮价钱，盖了章才付。投资另有一页说清
static int hvCosts(const LBLine *d){return hv->place!=HL_MART&&hv->place!=HL_SHOP&&d->on&&d->pay>0;}
static int hvAnyCost(void){for(int i=0;i<hv->n;i++)if(hvCosts(&hv->row[i]))return 1;return 0;}
static NSString *hvDeed(const LBLine *d){return hv->place==HL_INN?@"住下":hv->place==HL_DOCK?d->act==DK_AUTO?@"选港":@"出海":d->act==GD_LETTER?@"送信":@"放弃";}
static int hvJob(const LBLine *d){return hv->place==HL_GUILD&&(d->act==GD_TAKE||d->act==GD_JOB);}      // 墙上的、手上的委托。原版委托也叫“购买宝物”，和柜台上的买卖重名，行首写明是委托
static NSString *hvName(LBLine *d){return hvJob(d)?F(@"委托：%@",zh(d->name)):zh(d->name);}
static NSString *hvSide(LBLine *d){if(hv->place==HL_MART&&d->act==1&&d->on)return cvGrow(@"涨发展度");return hvJob(d)?zh(d->note):U(d->note);}   // 委托的旁注是原程序里的名字，别的是我们写的
// ---------- 场面 ----------
static void hvThing(int act,int ref,NSString *dir,int id,CGFloat x,CGFloat w,CGFloat h){   // 台面上一件东西，对着纸上那一条
    int i=0;while(i<hv->n&&!(hv->row[i].act==act&&(ref<0||hv->row[i].ref==ref)))i++;if(i==hv->n)return;LBLine *d=hvRow();real(dir,id,x,985,w,h,!hv->asking&&d->act==act&&(ref<0||d->ref==ref),hv->row[i].on?1:.55);spot(CGRectMake(x-w/2-8,985-h-8,w+16,h+20),HIT_ROW,i);
}
static void hvPurses(void){for(int i=0;i<hvMost();i++){CGPoint p=cvBag(i);if(i<hv->bags)real(@"purse",0,p.x,p.y,88,82,i==hv->bags-1,1);else{CGContextSaveGState(cx);CGFloat d[2]={7,6};CGContextSetLineDash(cx,0,d,2);ink(HEX(0xffe9b8,.6),2);CGContextStrokeEllipseInRect(cx,CGRectMake(p.x-34,YY(p.y)-28,68,28));CGContextRestoreGState(cx);}spot(CGRectMake(p.x-53,p.y-84,106,92),HIT_SLOT,i);}}
static void hvTable(void){
    if(hvView==HV_BAGS){hvPurses();return;}
    if(hv->place==HL_MART){int n=0;for(int i=0;i<3;i++)if(*hv->c.t.good[i])hvThing(0,0,@"goods",hv->c.t.special[i],190+n++*128,120,108);hvThing(1,0,@"purse",0,190+n*128+30,104,100);hvThing(2,0,@"hall",HO_BOOK,190+n*128+230,236,112);}
    if(hv->place==HL_GUILD){hvThing(hv->job?GD_JOB:GD_TAKE,-1,@"hall",HO_JOB,170,170,100);for(int i=0;i<hv->sale;i++)hvThing(GD_BUY,0,@"item",hv->saleId[i],330+i*112,100,98);CGFloat x=330+hv->sale*112+50;hvThing(GD_SELL,0,@"hall",HO_TRAY,x,170,84);hvThing(GD_LETTER,0,@"hall",HO_LETTER,x+200,160,90);}
    if(hv->place==HL_INN)for(int i=0;i<4;i++){CGFloat x=220+i*220;hvThing(i,-1,@"hall",HO_KEY,x,170,100);text(num(hv->row[i].ref),x+KX,KY,NUM,24,INK,C_);}
    if(hv->place==HL_SHOP&&hv->goods<200){static const CGFloat P[3][4]={{104,1030,150,140},{1096,1012,120,112},{1010,1036,140,130}};for(int i=0;i<3;i++)real(@"goods",hv->goods,P[i][0],P[i][1],P[i][2],P[i][3],0,1);}
}
static void hvShips(void){                                 // 自己的船停在他身后的水上，旗舰最近；人和柱子另有一张抠好的盖在前头
    static const CGFloat P[5][4]={{952,872,410,500},{1108,706,190,200},{880,690,150,160},{1010,672,112,120},{760,668,96,100}};
    for(int i=MIN(5,hv->nShips)-1;i>=0;i--)moored(hv->shipType[i],P[i][0],P[i][1],P[i][2],P[i][3],i?.5:0);
    NSString *n=[[hvPic(0) stringByDeletingPathExtension] stringByAppendingString:@"p.webp"];if(drawn_(n))spread(baked(n,1920,1080,^{image(once(n),CGRectMake(0,0,1920,1080));}));
}
static int hvTalk(void){return hvView==HV_ROOM&&hv->place!=HL_SHOP&&!hv->asking&&hv->from<hv->nSaid&&hv->told<hv->nSaid;}      // 台面上那个框里有话
static int hvMoreTalk(void){return hvTalk()&&hv->told<hv->nSaid-1;}
static void hvSay(void){uttered(&hv->said[hv->told],1062,1e9);}
// ---------- 纸 ----------
static void hvGauge(NSString *k,int v,int max,int want,int bad,CGFloat y){
    CGFloat x=PA,w=PB-PA-66-150;text(k,x,y+14,KAI,22,INK,L_);meter(x+66,y,w,12,max?MIN(1,(CGFloat)v/max):0,0,bad?WINE:HEX(0x9b6d2c,1),HEX(0x5b3a1e,.2));if(want>0&&max){CGFloat q=x+66+w*MIN(1,(CGFloat)want/max);rule(q,y-6,q,y+18,TEAL,2.5);}
}
static CGFloat hvTopPart(void){                            // 纸的上半张：这一处最要紧的情形
    CGFloat x=PA,x2=PB,y=150;
    if(hv->place==HL_MART){y=cvShare(162,0,0);NSMutableString *s=[NSMutableString new];for(int i=0;i<5;i++)if(*hv->c.t.good[i])[s appendFormat:@"%@%@",s.length?@"、":@"",zh(hv->c.t.good[i])];if(s.length){entry(@"特产",s,x,x2,y+10,INK);y+=34;}return y+6;}
    if(hv->place==HL_GUILD){int n=0;for(int i=0;i<hv->n;i++)n+=hv->row[i].act==GD_TAKE;NSString *s=hv->job?hv->jobDone?F(@"委托已达成，回%@的行会领报酬",zh(hv->jobHome)):@"手上有一件委托，办完才能再接":n?F(@"墙上贴着 %d 件委托，数字是酬金",n):@"眼下没有委托";text(s,x,y+16,KAI,24,hv->job?TEAL:SEPIA,L_);rule(x,y+34,x2,y+34,HEX(0x8a6030,.45),1);return y+46;}
    if(hv->place==HL_INN){hvGauge(@"疲劳",hv->tired,100,0,hv->tired>=30,y);text(num(hv->tired),x2,y+16,NUM,25,hv->tired>=30?WINE:INK,R_);text(hv->ill?F(@"有 %d 个人带着伤，住下能好",hv->ill):hv->tired>=30?@"水手们累了，歇一歇再走":hv->tired?@"歇一天，疲劳就少一些":@"大家精神都好",x,y+54,KAI,21,hv->ill||hv->tired>=30?WINE:SEPIA,L_);return y+76;}
    if(hv->place==HL_DOCK){int half=hv->hold;hvGauge(@"水",hv->water,half,hv->wantW,hv->water*3<hv->wantW,y-4);text(hv->water<hv->wantW?F(@"%d / %d",hv->water,hv->wantW):num(hv->water),x2,y+12,NUM,23,INK,R_);hvGauge(@"粮食",hv->food,half,hv->wantF,hv->food*3<hv->wantF,y+34);text(hv->food<hv->wantF?F(@"%d / %d",hv->food,hv->wantF):num(hv->food),x2,y+50,NUM,23,INK,R_);
        NSString *s=F(@"%d 艘船　疲劳 %d",hv->nShips,hv->tired);text(s,x,y+92,KAI,22,hv->tired>=30?WINE:SEPIA,L_);NSMutableString *w=[NSMutableString new];if(hv->empty)[w appendFormat:@"%d 艘没有水手",hv->empty];else if(hv->short_)[w appendFormat:@"%d 艘人手不足",hv->short_];if(hv->worn)[w appendFormat:@"%@%d 艘该修了",w.length?@"，":@"",hv->worn];
        fit(w.length?w:@"船都没有损伤",x2,y+92,KAI,22,w.length?WINE:TEAL,R_,360);return y+110;}
    return y;
}
static void hvRatio(CGFloat y,int on){                     // 水和粮食各占几成：就在这一行上左右拨，四成到六成
    CGFloat x=PB-250,w=170,m=x+w*(hv->ratio-40)/20.;text(F(@"水 %d",hv->ratio),x-14,y+41,KAI,22,on?WINE:INK,R_);text(F(@"%d 粮",100-hv->ratio),PB-4,y+41,KAI,22,on?WINE:INK,R_);box(CGRectMake(x,y+30,w,6),3,HEX(0x5b3a1e,.22));box(CGRectMake(m-5,y+22,10,22),3,on?WINE:HEX(0x9b6d2c,1));
    if(on){spot(CGRectMake(x-90,y,90+m-x,60),HIT_KEY,LEFT);spot(CGRectMake(m,y,PB-m,60),HIT_KEY,RIGHT);}
}
static int hvRows=9;static CGFloat hvStep=66;       // 手机上没人说话时，名单用满整张纸
static void hvSheet(void){
    vellum9(PG);if(hv->place==HL_SHOP){CGFloat x=PA;LBWord *w=hv->nSaid?&hv->said[hv->nSaid-1]:NULL;fit(*hv->keeperName?zh(hv->keeperName):@"店主",x,184,BRUSH,50,INK,L_,PB-x);rule(x,214,PB,214,HEX(0x8a6030,.45),1);if(w)para(zh(w->say),x,240,PB-x,300,31,48,INK);if(hv->nSaid>1){head(@"先前说的",x,470,PB);words(hv->said,hv->nSaid-1,hv->nSaid-1,484,840);}sealBy(CGRectMake(1722,868,104,118),@"再问一句",1,@"A",A_);return;}
    CGFloat y=hvTopPart(),step;const int nine=MIN(hv->n,9),pay=!hv->asking&&!hvMoreTalk()&&hvCosts(hvRow())&&!sealShut;const int rows=hvRows=MIN(hv->n,rowsOf(hv->n>7?58:66,phone?hvAnyCost()?MAX(4,(int)((800-y)/(hv->n>7?58:66))):hv->nSaid?MAX(nine,7):MAX(7,(int)((950-y)/(hv->n>7?58:66))):nine,hv->n,&step));hvStep=step;hvTop=keep(hvAt,hvTop,hv->n,rows);
    {int k=0;while(k<rows&&hvJob(&hv->row[hvTop+k]))k++;if(k)box(CGRectMake(PA-14,y-3,PB-PA+28,k*step-1),6,HEX(0x2f6f63,.13));}      // 委托垫一层青，和底下柜台上的买卖分开
    for(int i=hvTop;i<hvTop+rows;i++){LBLine *d=&hv->row[i];if(i>hvTop&&!hvJob(d)&&hvJob(&hv->row[i-1]))rule(PA,y+(i-hvTop)*step-4,PB,y+(i-hvTop)*step-4,HEX(0x8a6030,.75),2);tvRowAt(CGRectMake(PA-12,y+(i-hvTop)*step,PB-PA+24,step-6),hvName(d),hvSide(d),d->pay?num(d->pay):d->earn?num(d->earn):nil,i==hvAt,d->on,0,i);if(hv->place==HL_DOCK&&d->act==DK_RATIO)hvRatio(y+(i-hvTop)*step+MAX(0,(step-66)/2),i==hvAt);}
    if(hvTop+rows<hv->n&&phone){CGContextSaveGState(cx);const CGFloat at=y+rows*step;CGContextClipToRect(cx,YR(CGRectMake(PA-20,at,PB-PA+40,step*.45)));CGContextSetAlpha(cx,.45);text(hvName(&hv->row[hvTop+rows]),PA+4,at+step*.27+11,KAI,29,INK,L_);CGContextRestoreGState(cx);}      // 还有的，露半行
    slider(PB+14,y,rows*step-6,hvTop,hv->n,rows);if(hvTop+rows<hv->n&&phone)y+=step*.45;y+=rows*step+38;if(pay){tvPay(hvRow()->pay,866);sealRow(CGRectMake(1722,868,104,118),hvDeed(hvRow()),1,@"A",A_);sealFor("厅堂");}if(hv->nSaid&&(!pay||y<700)){head(hv->place==HL_DOCK?@"码头上的话":@"柜台上的话",PA,y,PB);words(hv->said,hvMoreTalk()?hv->told+1:hv->nSaid,hv->from,y+14,pay?790:970);}
}
static void hvBags(void){
    vellum9(PG);CGFloat x=PA,x2=PB;int more=hvMore(),grow=hv->c.mine&&!cvFull();int64_t u=hv->c.pay[CT_ARMS];text(@"商业投资",x,184,BRUSH,54,INK,L_);text(grow?@"城里兴旺了，份额也跟着涨":hv->c.mine?@"份额分完了，只涨发展度":@"没签合约，不算份额",x,226,KAI,23,SEPIA,L_);rule(x,250,x2,250,HEX(0x8a6030,.45),1);
    CGFloat y=cvShare(294,more,hv->bags)+40;entry(@"出多少",F(@"%d 袋，一袋 %@",hv->bags,num(u)),x,x2,y,INK);y=mostRow(y+22,hv->bags,hvMost())-(hvMost()>1?18:0);entry(@"发展度",hv->grow[hv->bags]>hv->c.t.dev?F(@"%d，下月初 %d",hv->c.t.dev,hv->grow[MIN(20,hv->bags)]):F(@"%d",hv->c.t.dev),x,x2,y+48,INK);entry(@"办完",@"过一天",x,x2,y+96,INK);y+=116;
    if(hv->c.mine){NSString *s=cvTold(hv->bags);if(s)y=para(s,x,y,x2-x,70,21,31,WINE)+8;}
    for(int i=0;i<2;i++)if(*hv->next[i])y=para(U(hv->next[i]),x,y,x2-x,818-y,21,31,TEAL)+8;
    payBack=hv->c.rebate;tvPay(u*hv->bags,846);sealBy(CGRectMake(1722,868,104,118),@"投入",1,@"A",A_);sealFor("厅堂");
}
static void hvList(void){
    vellum9(PG);CGFloat x=PA,x2=PB;fit(hm->title?@(hm->title):@"怎么办",x,184,BRUSH,54,INK,L_,x2-x);rule(x,214,x2,214,HEX(0x8a6030,.45),1);CGFloat y=listOf(hm,&hvTop,240)+40;if(*hv->hint)y=para(U(hv->hint),x,y-14,x2-x,150,22,34,TEAL)+40;
    if(y<760&&hv->nSaid){head(@"柜台上的话",x,y,x2);words(hv->said,hv->nSaid,hv->from,y+14,970);}
}
static void hvAsk(void){LBWord *w=&hv->said[hv->nSaid-1];vellum9(PG);fit(*w->who?zh(w->who):@"要这样办吗",PA,184,BRUSH,50,INK,L_,PB-PA);rule(PA,214,PB,214,HEX(0x8a6030,.45),1);para(zh(w->say),PA,238,PB-PA,190,31,48,INK);if(hv->nSaid>1){head(@"刚才说的",PA,470,PB);words(hv->said,hv->nSaid-1,hv->from,484,840);}const CGRect q=CGRectMake(1722,868,104,118);sealBy(q,@"就这样",1,@"A",A_);otherWay(q,@"不用了");}      // 两条路都写在纸上：左上的返回看着像离开
static void hvNight(void){                                 // 一夜一夜过去：天数往上走，疲劳往下落
    vellum9(PG);CGFloat m=(PA+PB)/2;text(F(@"第 %d 天",hv->slept),m,330,BRUSH,84,INK,C_);text(hv->nights>1?F(@"说好住 %d 天",hv->nights):@"住一晚",m,384,KAI,25,SEPIA,C_);rule(PA+60,420,PB-60,420,HEX(0x8a6030,.45),1);
    if(hv->nights>1){CGFloat w=PB-PA-120,d=w/hv->nights;for(int i=0;i<hv->nights;i++)box(CGRectMake(PA+60+i*d+1.5,462,MAX(2,d-3),14),2,i<hv->slept?HEX(0x9b6d2c,1):HEX(0x5b3a1e,.18));}
    hvGauge(@"疲劳",hv->tired,100,0,hv->tired>=30,560);text(hv->tired<hv->was?F(@"%d → %d",hv->was,hv->tired):F(@"%d",hv->tired),PB,576,NUM,25,INK,R_);
}
static void hallNow(void){
    ct=&hv->c;cvView=CV_ROOM;NSString *b=hvPic(hv->pose);if(![b isEqual:hvNow]){hvWas=hvNow;hvNow=b;hvCame=0;}double t=hvWas&&!hvCame?0:hvWas?MIN(1,(mach_absolute_time()-hvCame)/24e6/.45):1;t=t*t*(3-2*t);
    onStage(590,paperLeft(PG));crossed(hvWas,hvNow,t,&hvCame,@"",^(NSString *n){spread(once(n));});if(t<1)dirty=1;else hvWas=nil;
    if(hv->place==HL_DOCK)hvShips();int talk=hvTalk();if(hvMoreTalk())spot(whole(),HIT_SLOT,0);if(hvView!=HV_NIGHT&&(hvView!=HV_ROOM||hv->place==HL_SHOP||(!hv->pose&&!talk))){onFloor(1172);hvTable();offFloor();}
    offStage();titled(hvTitle());if(hvView!=HV_BAGS)rail(980);footPurse();if(talk)hvSay();
    onPaper(PG);if(hv->asking)hvAsk();else if(hvView==HV_BAGS)hvBags();else if(hvView==HV_LIST)hvList();else if(hvView==HV_NIGHT)hvNight();else hvSheet();offPaper();
    CGFloat x=1868;if(hvView==HV_NIGHT){if(hv->slept<hv->nights)KEY(@"B",@"起身",B_)return;}if(hv->asking){if(byTouch())backLeaf(B_);return;}
    if(hvView==HV_BAGS){KEY(@"B",@"再想想",B_)return;}
    if(hvView==HV_LIST){KEY(@"B",@"算了",B_)KEY(@"A",@"选定",A_)return;}
    KEY(@"B",@"离开",B_)if(hvMoreTalk())KEY(@"A",@"接着听",A_)else if(hv->place==HL_DOCK&&hvRow()->act==DK_RATIO){if(!byTouch()){keysIn();text(@"左右拨",x,1052,KAI,21,CREAM,R_);unpin();}}else if(hv->place!=HL_SHOP&&hvRow()->on&&!hvCosts(hvRow()))KEY(@"A",!hvJob(hvRow())?hvName(hvRow()):hvRow()->act==GD_TAKE?@"看看这件委托":@"看看手上的委托",A_)
    if(hvNote){CGFloat w=widthOf(hvNote,KAI,24)+48;whisper(hvNote,w);}
}
// ---------- 操作 ----------
static unsigned hvPress(unsigned b){                       // 返回值减一：第几条；1000 起是离开、是、否
    dirty=1;hvNote=nil;if(hv->asking){if(b&B_){lb_sound(SE_BACK);return 1000-HL_NO;}if(b&A_){lb_sound(SE_OK);return 1000-HL_YES;}return 0;}
    if(hvView==HV_BAGS){int o=hv->bags,m=hvMost();if(b&RIGHT)hv->bags++;if(b&LEFT)hv->bags--;if(b&DOWN)hv->bags+=10;if(b&UP)hv->bags-=10;if(b&TR)hv->bags=m;if(b&TL)hv->bags=1;hv->bags=MAX(1,MIN(m,hv->bags));if(o!=hv->bags)lb_sound(SE_MOVE);
        if(b&B_){hvView=HV_ROOM;lb_sound(SE_BACK);return 0;}if(b&A_){lb_sound(SE_OK);return hvAt+1;}return 0;}
    if(hvView==HV_LIST){int d=b&UP?-1:b&DOWN?1:0;if(d){for(int k=0;k<hm->n;k++){hm->at=(hm->at+d+hm->n)%hm->n;if(hm->item[hm->at].on)break;}lb_sound(SE_MOVE);}if(b&B_){lb_sound(SE_BACK);return 1000-HL_LEAVE;}if(b&A_&&hm->item[hm->at].on){lb_sound(SE_OK);return hm->at+1;}return 0;}
    if(b&B_){lb_sound(SE_BACK);return 1000-HL_LEAVE;}
    if(b&A_&&hvMoreTalk()){hv->told++;lb_sound(SE_MOVE);return 0;}      // 他还有话，先听完
    if(hv->place==HL_DOCK&&hvRow()->act==DK_RATIO){int o=hv->ratio;if(b&LEFT)hv->ratio--;if(b&RIGHT)hv->ratio++;hv->ratio=MAX(40,MIN(60,hv->ratio));if(b&(LEFT|RIGHT)){if(o==hv->ratio)return 0;lb_sound(SE_MOVE);return hvAt+1;}if(b&A_)return 0;}
    int n=hv->n,d=b&(UP|LEFT)?n-1:b&(DOWN|RIGHT)?1:0;if(d&&n>1){hvAt=(hvAt+d)%n;sealShut=0;hv->pose=0;hv->from=hv->nSaid;lb_sound(SE_MOVE);}
    if(b&A_&&n){LBLine *k=hvRow();if(!k->on){hvNote=U(k->note);toastAt=mach_absolute_time();lb_sound(SE_BACK);return 0;}if(hvCosts(k)){if(sealShut){sealShut=0;lb_sound(SE_MOVE);return 0;}sealShut=1;}lb_sound(SE_OK);if(hv->place==HL_MART&&k->act==1){hvView=HV_BAGS;hv->bags=1;hv->pose=0;return 0;}return hvAt+1;}return 0;
}
static unsigned hvTapped(int w,int a){
    dirty=1;if(w==HIT_KEY){if(hvView==HV_BAGS&&a==TR)sealArm("厅堂");return hvPress(a);}if(hvMoreTalk())return hvPress(A_);if(w==HIT_SLOT){if(hvView==HV_BAGS)sealArm("厅堂");if(hv->bags!=a+1){hv->bags=a+1;lb_sound(SE_MOVE);}return 0;}
    if((w==HIT_PICK||w==HIT_ROW)&&!hv->asking){int *at=hvView==HV_LIST?&hm->at:&hvAt;if(hvView==HV_BAGS)return 0;if(hvView==HV_ROOM&&a<hv->n&&hv->row[a].on&&hv->row[a].pay>0&&hv->place!=HL_SHOP)sealArm("厅堂");
        if(hvView==HV_ROOM&&a<hv->n&&hvCosts(&hv->row[a])){hvAt=a;sealShut=0;hv->pose=0;hv->from=hv->nSaid;hvNote=nil;lb_sound(SE_MOVE);return 0;}      // 花钱的行，点几下都只是亮出价钱和印章
        if(*at==a)return hvPress(A_);if(hvView==HV_LIST&&(w==HIT_ROW||!hm->item[a].on))return 0;*at=a;hv->pose=0;hv->from=hv->nSaid;hvNote=nil;lb_sound(SE_MOVE);}return 0;
}
static void hvDraw(int fresh){painted(fresh,^{surface();nHit=0;CGContextSaveGState(cx);hallNow();CGContextRestoreGState(cx);hand();});}
static int hvLoop(void){
    unsigned go=0;int k=0;nHit=0;dirty=1;lb_pad();
    do{
        const int list=hvView==HV_LIST,room=hvView==HV_ROOM&&!hv->asking&&hv->n>hvRows;lb_gesture(list||room,(int)((list?listH:hvStep)*Z));
        float x,y;unsigned b=lb_pad();const int roll=lb_rolled();if(roll&&list){slide(roll,&hm->at,&hvTop,hm->n,listRows);dirty=1;}else if(roll&&room){slide(roll,&hvAt,&hvTop,hv->n,hvRows);dirty=1;}
        @autoreleasepool{
            if(k&&b)go=hvPress(b);if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){go=hvTapped(hit[i].what,hit[i].arg);break;}
            if(hvNote&&(mach_absolute_time()-toastAt)/24e6>2.6){hvNote=nil;dirty=1;}if(dirty&&!go){dirty=0;hvDraw(!k);}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    lb_gesture(0,0);const int r=go>1000?-(int)(go-1000):go?(int)go-1:hv->asking?HL_NO:HL_LEAVE;if(r==HL_LEAVE)soonDrop();return r;
}
int logbook_hall(LBHall *h){
    hv=h;hvNote=nil;hvView=HV_ROOM;if(h->fresh){sealShut=0;hvNow=hvWas=nil;hvAt=hvTop=0;while(hvAt<h->n-1&&!h->row[hvAt].on)hvAt++;const int p=h->place,r=h->room,k=h->keeper;dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{@autoreleasepool{if(p!=HL_DOCK)soon(hvPicOf(p,r,k,1),0);}});}
    else if(!h->asking&&h->act>=0){int at=-1;if(h->place==HL_GUILD&&h->act==GD_TAKE&&h->job)h->act=GD_JOB,h->ref=0x45;for(int i=0;i<h->n;i++)if(h->row[i].act==h->act&&(at<0||h->row[i].ref==h->ref))at=i;hvAt=at<0?0:at;}
    if(hvAt<0)hvAt=0;if(h->c.gain)cvGrew=mach_absolute_time();return hvLoop();
}
int logbook_hall_pick(LBHall *h,LBMenu *m){hv=h;hm=m;hvView=HV_LIST;hvTop=0;hvNote=nil;int r=hvLoop();return r>=0&&r<m->n?m->item[r].id:m->cancel;}
// 点哪儿都起身（内测 某位玩家：一夜才 0.2 秒，左上角那块点不准）。头一夜画出来以前点的，是住下那一串的，不算；起身那一串后头几下也不算，免得点着回来那一页
int logbook_hall_night(LBHall *h){hv=h;hvView=HV_NIGHT;hvNote=nil;nHit=0;dirty=1;lb_pad();uint64_t t0=mach_absolute_time();int up=0,k=0;double hold=h->nights>3?.2:h->nights>1?.5:.9;
    do{unsigned b=lb_pad();float x,y;if(b&B_)up=1;const int in=!k&&h->slept==1;if(!in&&tapOn(&x,&y))up=tapWas.spent=1;if(dirty){dirty=0;hvDraw(!k);}if(in&&tapOn(&x,&y))tapWas.spent=1;if(!k++)atomic_store(&lbOpen,1);}while((mach_absolute_time()-t0)/24e6<hold&&turnOver());return up&&h->slept<h->nights;}
