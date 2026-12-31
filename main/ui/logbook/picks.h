// 挑宝物、挑人、编组船队、分配货物：四张整页。规则都在 bridge.c 里照原函数算，这里只管摆和选。
// ---- 挑宝物：上面分类，左边一格格大图，右边是手上这件 ----
static LBGoods *gd;static int gdTab,gdAt,gdTop,gdN,gdList[LB_ITEMS];
static void gdFill(void){gdN=0;for(int i=0;i<gd->n;i++)if(!gdTab||gdKind(gd->item[i].kind)==gdTab)gdList[gdN++]=i;gdAt=MAX(0,MIN(gdAt,gdN-1));gdTop=0;}
static void gdTurn(int d){int o=gdTab;do{gdTab=(gdTab+7+d)%7;gdFill();}while(!gdN&&gdTab!=o);if(o!=gdTab){gdAt=0;dirty=1;lb_sound(SE_PAGE);}}
static void goodsNow(void){
    lowLine=3;velvet(gdN,gdAt,&gdTop,^LBItem*(int i){return &gd->item[gdList[i]];},HIT_ROW);sceneTop(gd->mode==4?@"博物馆":gd->mode==3?@"宝物":gd->mode==1?@"买宝物":gd->mode==2?@"卖宝物":@"选一件宝物",gd->mode==4?-1:0);
    sortRow(gd->item,gd->n,gdTab,0,420,42);
    onPaper(PG);    LBItem *q=&gd->item[gdList[gdAt]];CGFloat x=PA,x2=PB,y=itemSheet(q);
    y=itemFacts(q,x,x2,y);
    if(gd->mode!=1&&gd->mode!=4){entry(@"存放",q->owner>=0||*q->holder?zh(q->holder):@"仓库",x,x2,y,INK);y+=46;}
    if(gd->mode==0||gd->mode>=3){entry(@"估价",num(q->value),x,x2,y,INK);y+=46;}
    int deal=gd->mode==1||gd->mode==2;para(zh(q->text),x,y-20,x2-x,(deal?872:972)-y,21,32,HEX(0x4a2f1a,1));
    if(deal){int64_t v=gd->mode==1?(int64_t)q->value:(int64_t)(q->value/10*8);int poor=gd->mode==1&&v>(int64_t)lb.gold;rule(x,892,x2,892,HEX(0x8a6030,.45),1);text(gd->mode==1?@"卖价":@"店主出价",x,942,KAI,25,SEPIA,L_);CGFloat w=text(num(v),x2,946,NUM,46,poor?WINE:INK,R_);if(poor)text(@"钱不够",x2-w-22,942,KAI,22,WINE,R_);}
    offPaper();{CGFloat x=phone?1868:1796;if(gd->mode>=3)KEY(@"B",gd->mode==4?@"离开":@"返回",B_)else{KEY(@"B",@"不选了",B_)if(gd->mode)payHere(A_);KEY(@"A",gd->mode==1?@"买这件":gd->mode==2?@"卖这件":@"就这件",A_)}if(sageName())KEY(@"Y",F(@"问问%@",sageName()),Y_)KEY(@"R",@"后一类",TR)KEY(@"L",@"前一类",TL)}
}
int logbook_goods(LBGoods *g){
    if(g->n<1)return -1;gd=g;gdTab=g->tab;gdAt=0;gdFill();if(!gdN){gdTab=0;gdFill();}for(int i=0;i<gdN;i++)if(gdList[i]==g->at)gdAt=i;__block int got=-1;
    pageRow=(int)((phone?264:212)*canvas.h/1080);pageRoll=^(int by){const int per=velvetPer;if(per<1)return;int r=gdAt/per;const int c=gdAt%per;slide(by,&r,&gdTop,(gdN+per-1)/per,phone?3:4);gdAt=MIN(gdN-1,r*per+c);};
    page(^{goodsNow();},^unsigned(unsigned b){
        if(b&B_){lb_sound(SE_BACK);return 1;}if(b&A_){if(gd->mode<3)got=gdList[gdAt];lb_sound(SE_OK);return 1;}      // 只看的时候 A、B 都能关
        if(b&Y_&&sageName()){sageSay(gd->item[gdList[gdAt]].id,^{ground();goodsNow();});dirty=1;return 0;}if(b&TL)gdTurn(-1);if(b&TR)gdTurn(1);if(b&LEFT)step(&gdAt,-1,gdN);if(b&RIGHT)step(&gdAt,1,gdN);if(b&UP&&gdAt>=velvetPer)step(&gdAt,-velvetPer,gdN);if(b&DOWN&&gdAt/velvetPer<(gdN-1)/velvetPer)step(&gdAt,velvetPer,gdN);return 0;},
        ^(int w,int a){if(w==HIT_TAB){if(a!=gdTab){gdTab=a;gdAt=0;gdFill();lb_sound(SE_PAGE);}}else{gdAt=a;lb_sound(SE_MOVE);}});
    g->tab=gdTab;g->at=gdList[gdAt];return got;
}
static void squadNote(CGFloat x,CGFloat y){NSString *s=@"旗舰换了，岗位会按新船重排";const CGFloat w=widthOf(s,KAI,23)+48;slip(CGRectMake(x-w/2,y,w,46),1);text(s,x,y+31,KAI,23,WINE,C_);}      // 换旗舰的后果写在页上，定下以后不再问
// ---- 挑人：和日志的「人物」同一版面，左边名单可按任一项本事排 ----
static LBFolk *fk;
static void folkNo(void){                                   // 不肯去的那位当面说的话，换到别人就收
    if(!*fk->say||lb.people[sel[CREW]].id!=fk->at)return;NSString *s=zh(fk->say);onStage(590,paperLeft(PG));
    const CGFloat x=CGRectGetMidX(seat(sel[CREW]-ease(0,sel[CREW]))),W=MIN(widthOf(s,KAI,27)+2,MAX(240,2*((stageR-12-x)/Z-28))),H=ceil(widthOf(s,KAI,27)/W-.02)*36+26;grown(x,784,Z);const CGRect r=CGRectMake(x-W/2-28,772-H,W+56,H);slip(r,1);para(s,x-W/2,r.origin.y+6,W+8,H,27,36,WINE);unpin();offStage();
}
static void fkSort(void){int id=lb.people[sel[CREW]].id,k=fk->key;int o[LB_PEOPLE];for(int i=0;i<fk->n;i++)o[i]=i;int (*rk)[12]=fk->rank;qsort_b(o,fk->n,sizeof *o,^int(const void *a,const void *b){int x=*(int*)a,y=*(int*)b;return rk[x][k]!=rk[y][k]?rk[y][k]-rk[x][k]:x-y;});
    static LBPerson t[LB_PEOPLE];static int r[LB_PEOPLE][12];for(int i=0;i<fk->n;i++){t[i]=lb.people[o[i]];memcpy(r[i],fk->rank[o[i]],sizeof r[i]);}memcpy(lb.people,t,fk->n*sizeof *t);memcpy(fk->rank,r,fk->n*sizeof *r);for(int i=0;i<fk->n;i++)if(lb.people[i].id==id)sel[CREW]=i;}
int logbook_people(LBFolk *f){
    if(f->n<1)return -1;int om=mode,of=focus,os=sel[CREW],ot=top[CREW];fk=f;mode=focus=0;sel[CREW]=top[CREW]=0;fkSort();sel[CREW]=0;for(int i=0;i<f->n;i++)if(lb.people[i].id==f->at)sel[CREW]=i;glide[0]=sel[CREW];__block int got=-1;
    page(^{rosterBy=fk->key;{const LBPerson *p=&lb.people[sel[CREW]];int n=0;for(int k=0;k<5;k++)n+=p->item[k]!=NOITEM;const char *he=p->sex?"她":"他";crewNote=fk->lead&&n?F(@"%@身上的东西跟着%@走，解散舰队后才拿得回来",U(he),U(he)):nil;}drawCrew();crewNote=nil;rosterBy=-1;sceneTop(@"选一个人",0);rail(1010);word(F(@"按%@从高到低坐，左右看人",fk->key==0?@"岗位":fk->key==1?@"等级":U(SKILL[fk->key-2])));CGFloat x=1868;KEY(@"B",@"不选了",B_)KEY(@"A",@"就这位",A_)KEY(@"R",@"换个排法",TR)if(fk->fire)KEY(@"X",@"撤下舰长",X_)if(fk->helm>=0&&lb.people[sel[CREW]].id==fk->helm)squadNote(596,700);folkNo();},
        ^unsigned(unsigned b){if(b&B_){lb_sound(SE_BACK);return 1;}if(b&X_&&fk->fire){fk->fire=2;lb_sound(SE_OK);return 1;}if(b&A_){got=lb.people[sel[CREW]].id;lb_sound(SE_OK);return 1;}if(b&(TL|TR)){fk->key=(fk->key+(b&TR?1:11))%12;fkSort();dirty=1;lb_sound(SE_PAGE);}int d=b&LEFT?-1:b&RIGHT?1:b&UP?-4:b&DOWN?4:0;if(d)step(&sel[CREW],d,fk->n);return 0;},
        ^(int w,int a){if(w==HIT_ROW){sel[CREW]=a;lb_sound(SE_MOVE);}});
    mode=om;focus=of;sel[CREW]=os;top[CREW]=ot;return got;
}
// ---- 编组船队：左边上半是船队次序，下半是停在港里的船 ----
static LBSquad *sq;static int sqAt,sqTop,sqHeld;
static LBShip *sqShip(int i){return &sq->ship[i<sq->n?sq->in[i]:sq->out[i-sq->n]];}
static void sqShift(int d){int j=sqAt+d;if(sqAt>=sq->n||j<0||j>=sq->n)return;int t=sq->in[j];sq->in[j]=sq->in[sqAt];sq->in[sqAt]=t;sqAt=j;dirty=1;lb_sound(SE_MOVE);}
static CGFloat yUnder(void);      // yard.h：页名、日期那两行的下沿，画布单位
static void squadNow(void){                                // 船队在近处排开，停港的船在远处；编进来就是驶到近前
    const CGFloat under=yUnder();onStageIn(596,paperLeft(PG),1130,1);scene(@"bay");int all=sq->n+sq->m;static const short Y[5]={800,824,812,828,804};
    if(stageL<0){CGContextTranslateCTM(cx,stageL,0);stageR-=stageL;stageL=0;stageIn=MAX(48,canvas.left/unitOf().a);}      // iPhone SE 这么窄的，海湾那张图要顶住屏幕右边，左边空出一截：图不动，船往左挪满。原先船队第四、第五个位子压在纸底下
    const int more=sq->mode!=1&&sq->m>5;const CGFloat lo=stageIn-36,hi=stageR-12,gap=MIN(220,(hi-lo-(more?132:0))/5),mid=more?(lo+hi)/2:MAX(lo+gap*2.5,MIN(hi-gap*2.5,596));const int cramped=leastText/unitOf().a>30;      // 近处、远处两排一样排。停港的一屏摆不下，两头各留一格给翻页的箭头：右边那张纸占到哪儿，各种屏不一样。cramped：字已经缩到底还比名签高（iPhone SE），名签只写船名，几舱看右边的纸；“停在哪儿”挪到名签底下，上头让给日期
    if(sq->mode!=1){int k=sqAt-sq->n,rows=5;sqTop=keep(MAX(0,k),sqTop,sq->m,rows);
        for(int i=sqTop;i<sq->m&&i<sqTop+rows;i++){LBShip *q=sqShip(sq->n+i);int on=sq->n+i==sqAt;CGFloat x=mid+(i-sqTop-(MIN(rows,sq->m)-1)/2.)*gap;if(on)pool(x,480,130,26,HEX(0xffe7a0,.95));moored(q->face,x,484,on?216:186,on?190:162,.7);tagOn(*q->name?zh(q->name):zh(q->typeName),cramped?nil:phone?F(@"%d 舱",q->cargo):F(@"%@　%d 舱",zh(q->typeName),q->cargo),x,496,gap-16,on);spot(CGRectMake(x-gap/2+2,320,gap-4,232),HIT_ROW,sq->n+i);}
        const CGFloat l=stageIn,t=cramped?542:phone?MAX(230,under/unitOf().a+10):206;slip(CGRectMake(l,t,292,40),0);fit(F(@"停在%@　%d 艘",zh(sq->town),sq->m),l+146,t+28,KAI,22,INK,C_,276);if(sq->m>rows)text(F(@"%d – %d",sqTop+1,MIN(sq->m,sqTop+rows)),l+308,t+29,NUM,20,SEPIA,L_);if(!sq->m)caption(@"没有别的船",mid,470,28,C_);
        for(int d=0;d<2;d++){const int to=d?sqTop+rows:sqTop-1;if(d?to>=sq->m:to<0)continue;const CGFloat x=d?hi-30:lo+30;const CGRect q=CGRectMake(x-26,380,52,66);slip(q,0);text(d?@"›":@"‹",x,428,NUM,44,WINE,C_);spot(CGRectInset(q,-8,-24),HIT_ROW,sq->n+to);}
        static int log_=-1;if(log_<0)log_=getenv("HIT_LOG")!=NULL;if(log_)fprintf(stderr,"SQUADROW 在船队 %d 停着 %d 从 %d 眼下 %d｜左 %.0f 右 %.0f 纸从 %.0f 间距 %.0f\n",sq->n,sq->m,sqTop,sqAt,lo,hi,stageR,gap);}      // 两头还有船：点箭头翻过去
    for(int i=0;i<5;i++){CGFloat x=mid+(i-2)*gap,y=Y[i];
        if(i<sq->n){LBShip *q=sqShip(i);int on=i==sqAt;CGFloat up=on&&sqHeld?26:0;if(on)pool(x,y-4,140,34,HEX(0xffe7a0,.95));moored(q->face,x,y-up,on?262:226,on?250:216,0);tagOn(*q->name?zh(q->name):zh(q->typeName),cramped?nil:phone?F(@"%@%d 舱",i?@"":@"旗舰　",q->cargo):i?F(@"%@　%d 舱",zh(q->typeName),q->cargo):F(@"旗舰　%@　%d 舱",zh(q->typeName),q->cargo),x,846,gap-8,on);rounded(F(@"%d",i+1),x-gap/2+18,846,28);spot(CGRectMake(x-gap/2,y-220,gap,280),HIT_ROW,i);}
        else if(sq->mode!=1){CGContextSaveGState(cx);CGFloat d[2]={10,9};CGContextSetLineDash(cx,0,d,2);ink(HEX(0x3b2a18,.6),2.6);CGContextStrokeEllipseInRect(cx,CGRectMake(x-84,y-36,168,44));CGContextRestoreGState(cx);caption(@"空位",x,y-6,22,C_);}}
    {const CGFloat l=stageIn;slip(CGRectMake(l,918,360,44),0);const CGFloat w=text(F(@"%d / 5 艘",sq->n),l+342,948,KAI,22,sq->n==5?WINE:SEPIA,R_);fit(*sq->fleet?zh(sq->fleet):@"船队",l+18,948,KAI,24,INK,L_,324-w-16);}
    if(!toast&&sq->was>=0&&sq->n&&sqShip(0)->id!=sq->was)squadNote(596,640);
    if(toast){CGFloat w=widthOf(toast,KAI,23)+48;CGRect r=CGRectMake(596-w/2,640,w,46);slip(r,1);text(toast,596,671,KAI,23,WINE,C_);}
    offStage();onPaper(PG);if(all){LBShip *s=sqShip(sqAt);shipSheet(s,zh(s->typeName),0,1);}offPaper();
    sceneTop([NSString stringWithUTF8String:sq->title],1);rail(1010);
    CGFloat x=1868;KEY(@"B",@"不改了",B_)KEY(@"X",@"就这样",X_)if(sq->mode==0)KEY(@"Y",@"分配水手",Y_)
    if(sq->mode==1)KEY(@"A",sqHeld?@"放在这里":@"拿起来挪位",A_)else if(all)KEY(@"A",sqAt<sq->n?@"留在港里":@"编进船队",A_)
    if(sqAt<sq->n&&sq->n>1&&!sqHeld){KEY(@"R",@"往后",TR)KEY(@"L",@"往前",TL)}
}
static unsigned squadPress(unsigned b){
    int all=sq->n+sq->m;if(b&B_){if(sqHeld){sqHeld=0;dirty=1;lb_sound(SE_BACK);return 0;}lb_sound(SE_BACK);return 1;}
    if(b&(X_|Y_)&&!(b&Y_&&sq->mode)){if(!sq->n){say(@"船队里至少要有一艘船");lb_sound(SE_BACK);return 0;}lb_sound(SE_OK);return b&X_?2:3;}
    if(b&TL)sqShift(-1);if(b&TR)sqShift(1);
    if(b&A_&&all){
        if(sq->mode==1){sqHeld^=1;lb_sound(SE_OK);}
        else if(sqAt<sq->n){int s=sq->in[sqAt];for(int i=sqAt;i<sq->n-1;i++)sq->in[i]=sq->in[i+1];sq->n--;sq->out[sq->m++]=s;sqAt=MIN(sqAt,MAX(0,sq->n-1));lb_sound(SE_OK);}
        else if(sq->n>=5){say(@"一支船队最多五艘，先让一艘留下");lb_sound(SE_BACK);}
        else{int k=sqAt-sq->n,s=sq->out[k];for(int i=k;i<sq->m-1;i++)sq->out[i]=sq->out[i+1];sq->m--;sq->in[sq->n++]=s;sqAt=sq->m?MIN(sqAt+1,sq->n+sq->m-1):sq->n-1;lb_sound(SE_OK);}
        dirty=1;
    }
    if(b&(LEFT|RIGHT)){int d=b&LEFT?-1:1;if(sqHeld)sqShift(d);else if(sqAt<sq->n?sqAt+d>=0&&sqAt+d<sq->n:sqAt+d>=sq->n&&sqAt+d<all)step(&sqAt,d,all);}
    if(b&UP&&!sqHeld&&sqAt<sq->n&&sq->m&&sq->mode!=1){sqAt=sq->n+MIN(sq->m-1,sqTop+MIN(sqAt,MIN(5,sq->m)-1));dirty=1;lb_sound(SE_MOVE);}else if(b&DOWN&&!sqHeld&&sqAt>=sq->n&&sq->n){sqAt=MIN(sq->n-1,sqAt-sq->n-sqTop);dirty=1;lb_sound(SE_MOVE);}return 0;
}
int logbook_squad(LBSquad *q){                             // 0 不改 1 定下 2 去分配水手
    sq=q;sqAt=sqTop=sqHeld=0;__block int go=0;pageRow=(int)(120*Z);pageRoll=^(int by){if(sqHeld||sq->mode==1||sq->m<=5)return;int k=MAX(0,sqAt-sq->n);slide(by,&k,&sqTop,sq->m,5);sqAt=sq->n+k;};page(^{squadNow();},^unsigned(unsigned b){unsigned r=squadPress(b);if(r)go=r-1;return r;},^(int w,int a){if(sqHeld){if(a<sq->n){while(a!=sqAt)sqShift(a>sqAt?1:-1);squadPress(A_);}return;}      // 拿着的时候点哪个位子就放到哪个位子
        if(a==sqAt)squadPress(A_);else{sqAt=a;lb_sound(SE_MOVE);}});return go;
}
// ---- 分配货物：左边整支船队的货舱，右边是放在岸上的货 ----
static LBLoad *ld;static int ldSide,ldShip,ldCell,ldPool;    // ldShip 一直亮着：岸上的货装到这艘船
static int ldCount(void){int n=0;for(int i=0;i<25;i++)n+=ld->pool[i].id!=NOGOODS;return n;}
static void ldSort(void){qsort_b(ld->pool,25,sizeof *ld->pool,^int(const void *a,const void *b){const LBCase *x=a,*y=b;return x->id!=y->id?x->id-y->id:x->grade-y->grade;});}
static int ldOut(int s,int k){int n=ldCount();LBCase *c=&ld->ship[s].hold[k];if(c->id==NOGOODS||n>=25)return 0;ld->pool[n]=*c;*c=ld->none;return 1;}
static CGPoint ldAt(int i,int n){int w=n>10?13:MAX(1,n),row=n>10?i/13:0,m=n>10?(row?n-13:13):n;CGFloat st=n>10?112:MIN(146,1456./w);return CGPointMake(768+(i-row*13-(m-1)/2.)*st,n>10?858+row*96:896);}
#define LOADBILL CGRectMake(1530,104,360,896)
static void loadNow(void){                                 // 码头：船前是舱里的货，柜台上是卸下来的
    dock.n=ld->n;for(int s=0;s<ld->n;s++){dock.ship[s].type=ld->ship[s].type;dock.ship[s].cargo=ld->ship[s].cargo;}const int won=ld->kind>2;onStage(765,paperLeft(LOADBILL));scene(won?@"bay":@"quay");CGFloat W=tCol(),z=tSize();dock.sea=won;dock.fine=0;
    onFloor(FLOORW);pool(tX(ldShip),620,W*.62,120,HEX(0xfff0bf,.55));offFloor();drawFleet();dock.sea=0;onFloor(FLOORW);
    for(int s=0;s<ld->n;s++){__typeof__(ld->ship[0]) *q=&ld->ship[s];int used=0;for(int k=0;k<q->cargo;k++)used+=q->hold[k].id!=NOGOODS;spot(CGRectMake(tX(s)-W/2,180,W,380),HIT_ROW,s);moorName(s,zh(q->name),used,s==ldShip);
        for(int k=0;k<q->cargo;k++){CGPoint p=tFoot(s,k);int on=!ldSide&&s==ldShip&&k==ldCell;LBCase *c=&q->hold[k];if(c->id==NOGOODS)hollow(p,z,on);else{real(@"goods",c->id,p.x,p.y,z*1.12,z,on,1);if(on||!tTwo())fit(zh(c->name),p.x,p.y+20,KAI,18,on?WINE:INK,C_,88);}spot(CGRectMake(p.x-z*.52,p.y-z-6,z*1.04,z+28),HIT_SLOT,s*10+k);}}
    int n=ldCount();CGContextSaveGState(cx);lift(1,5,.95);text(won?@"从俘获的船上搬来的":ld->kind==2?@"拿出来免费送给居民的":ld->kind?@"新到手的货，还没装船":@"卸在岸上",44,n>7?767:786,KAI,n>7?22:25,HEX(0xfff3d6,1),L_);if(n)text(F(@"%d 舱",n),1490,n>7?766:784,KAI,22,GILT,R_);else text(won?@"都装上船了":ld->kind==2?@"还没有拿出来":@"岸上没有货",768,870,KAI,27,HEX(0xfff3d6,.75),C_);CGContextRestoreGState(cx);
    for(int i=0;i<n;i++){CGPoint p=ldAt(i,n);int on=ldSide&&i==ldPool;CGFloat y=n>10?82:118;real(@"goods",ld->pool[i].id,p.x,p.y,y*1.05,y,on,1);spot(CGRectMake(p.x-56,p.y-y-6,112,y+16),HIT_PICK,i);}
    offFloor();offStage();sceneTop(won?@"缴获的货物":ld->kind==2?@"发放交易品":@"分配货物",1);onPaper(LOADBILL);vellum9(LOADBILL);CGFloat a=1576,b=1846,m=(a+b)/2;__typeof__(ld->ship[0]) *q=&ld->ship[ldShip];LBCase *c=ldSide?&ld->pool[ldPool]:&q->hold[ldCell];
    if(c->id!=NOGOODS){real(@"goods",c->id,m,352,200,170,0,1);fit(zh(c->name),m,410,BRUSH,42,INK,C_,270);text(F(@"%@　%d 级",zh(c->kindName),c->grade),m,446,KAI,22,SEPIA,C_);entry(c->cost?@"进价":@"来路",c->cost?num(c->cost):@"战利品",a,b,498,INK);
        rule(a,534,b,534,HEX(0x6f5a34,.4),1);text(ldSide?ld->kind==2?@"收回到":@"装到":@"现在在",m,574,KAI,21,SEPIA,C_);fit(zh(q->name),m,614,BRUSH,32,WINE,C_,260);fit(zh(q->typeName),m,646,KAI,20,SEPIA,C_,260);if(!ldSide)text(by(@"A",ld->kind==2?@"拿出来":won?@"卸下来":@"卸到岸上"),m,686,KAI,21,SEPIA,C_);}
    else{text(ldSide?ld->kind==2?@"还没有拿出来":won?@"都装上船了":@"岸上没有货":@"这一舱空着",m,360,KAI,25,SEPIA,C_);fit(zh(q->name),m,440,BRUSH,34,WINE,C_,260);fit(zh(q->typeName),m,474,KAI,21,SEPIA,C_,260);}
    if(n&&ld->kind!=2){const int tow=MIN(n,ld->tow);if(tow)fit(F(@"%d 舱留在拖着的船上",tow),m,n>tow?690:722,KAI,22,INK,C_,276);if(n>tow)text(F(@"没装船的 %d 舱就不要了",n-tow),m,tow?720:726,KAI,22,WINE,C_);}
    sealAct(CGRectMake(1636,780,148,188),ld->kind==2?@"发放":@"就这样",1);offPaper();
    CGFloat x=1868;KEY(@"B",ld->kind==2?@"不发了":ld->tow?@"都不装船":ld->kind?@"都不要了":@"不改了",B_)KEY(@"Y",ld->kind==2?@"全部拿出":@"全部卸下",Y_)KEY(@"A",ld->kind==2?ldSide?@"收回":@"拿出来":ldSide?@"装船":@"卸下",A_)KEY(@"R",@"下一艘",TR)KEY(@"L",@"上一艘",TL)if(toast)word(toast);
}
static void ldAct(void){
    if(!ldSide){if(ld->ship[ldShip].hold[ldCell].id==NOGOODS)return;if(!ldOut(ldShip,ldCell)){say(ld->kind>2?@"甲板上已经堆满了":@"岸上已经堆满了");lb_sound(SE_BACK);return;}ldSort();lb_sound(SE_OK);dirty=1;return;}
    LBCase *c=&ld->pool[ldPool];if(c->id==NOGOODS)return;__typeof__(ld->ship[0]) *q=&ld->ship[ldShip];
    for(int k=0;k<q->cargo;k++)if(q->hold[k].id==NOGOODS){q->hold[k]=*c;*c=ld->none;ldSort();ldPool=MAX(0,MIN(ldPool,ldCount()-1));lb_sound(SE_OK);dirty=1;return;}
    say(F(@"「%@」的货舱满了",zh(q->name)));lb_sound(SE_BACK);
}
static unsigned loadPress(unsigned b){
    if(b&B_){lb_sound(SE_BACK);return 1;}if(b&X_){lb_sound(SE_OK);return 2;}if(b&A_)ldAct();
    if(b&Y_){int k=0;for(int s=0;s<ld->n;s++)for(int i=0;i<5;i++)k+=ldOut(s,i);if(k){ldSort();dirty=1;lb_sound(SE_OK);}}
    int s=ldShip,c=ldCell,d=ldSide,p=ldPool;if(b&TL)ldShip=(ldShip+ld->n-1)%ld->n;if(b&TR)ldShip=(ldShip+1)%ld->n;
    int n=ldCount(),cg=ld->ship[ldShip].cargo;
    if(!ldSide){
        if(b&LEFT){if(ldCell)ldCell--;else if(ldShip){ldShip--;ldCell=9;}}if(b&RIGHT){if(ldCell+1<cg)ldCell++;else if(ldShip+1<ld->n){ldShip++;ldCell=0;}}
        if(b&UP&&tTwo()&&ldCell>=3)ldCell-=3;if(b&DOWN){if(tTwo()&&ldCell<3&&cg>3)ldCell=MIN(cg-1,ldCell+3);else if(n){CGFloat x=tFoot(ldShip,ldCell).x,e=1e9;for(int i=0;i<MIN(n,n>10?13:n);i++)if(fabs(ldAt(i,n).x-x)<e){e=fabs(ldAt(i,n).x-x);ldPool=i;}ldSide=1;}}
    }else{
        if(b&LEFT&&ldPool)ldPool--;if(b&RIGHT&&ldPool+1<n)ldPool++;if(b&DOWN&&n>10&&ldPool<13)ldPool=MIN(n-1,ldPool+13);if(b&UP){if(n>10&&ldPool>=13)ldPool-=13;else ldSide=0;}
    }
    if(ldSide&&!n)ldSide=0;ldPool=MAX(0,MIN(ldPool,n-1));
    ldCell=MAX(0,MIN(ldCell,ld->ship[ldShip].cargo-1));if(!ld->ship[ldShip].cargo&&!ldSide)ldCell=0;if(s!=ldShip||c!=ldCell||d!=ldSide||p!=ldPool){dirty=1;lb_sound(SE_MOVE);}return 0;
}
int logbook_load(LBLoad *q){                               // 1 定下 0 不改
    if(q->n<1)return 0;ld=q;ldShip=ldCell=ldPool=0;ldSort();ldSide=ldCount()>0;__block int go=0;
    page(^{loadNow();},^unsigned(unsigned b){unsigned r=loadPress(b);if(r)go=r-1;return r;},^(int w,int a){
        if(w==HIT_ROW){ldShip=a;ldCell=MIN(ldCell,MAX(0,ld->ship[a].cargo-1));lb_sound(SE_MOVE);return;}
        int s=w==HIT_PICK,same=ldSide==s&&(s?ldPool==a:ldShip==a/10&&ldCell==a%10);ldSide=s;if(s)ldPool=a;else{ldShip=a/10;ldCell=a%10;}if(same)ldAct();else lb_sound(SE_MOVE);});
    return go;
}
