// 造船厂改造。船剖面铺满整屏，换上当场看见；挑船外看得见的件，画面换成整条船、凑近那一处，指到哪样就是装着哪样的样子；右边一张改造单：这一处能换什么、各要多少钱，改前改后差多少，按下火漆就动工。
static int rfAt,rfList,rfPick,rfTop,nOpt;static LBOption opt[64];
static CGImageRef rfPic(int img){return img>=200?art(F(@"item/%03d.jpg",img-200)):img>=100?art(F(@"refit/gun%d.jpg",img-100)):img<21||img==28?art(F(@"deck/room%02d.jpg",img)):art(F(@"refit/%02d.jpg",img));}
#define WORKS CGRectMake(1410,100,478,904)
static SlipAsk rfWith[64];static int rfView,rfWas;static uint64_t rfCame;   // 换上每一样以后整条船的样子；看整条船时看哪一处，0 是剖面图；上回看的那一处
static int rfSeen(int id){                                 // 这一处从船外看不看得见。own 是船模自己备齐帆的四型：14、15 的前桅主桅换帆连船型都变才看得见，第三根桅没有斜帆可挂；其余船型的帆见 model/sails34.py
    const int t=rf.b.type,own=t==5||t==6||t==14||t==15;
    if(id<3)return (t!=14&&t!=15)||id==2||(nOpt==2&&rfWith[0].type!=rfWith[1].type)?SLIP_MAST+id:0;if(id<31)return 0;if(id<RF_SIDE)return SLIP_MAST+id-RF_UP;if(id<RF_GEAR)return !own||id-RF_SIDE<2?SLIP_MAST+id-RF_SIDE:0;
    return id==RF_GEAR?SLIP_BOW:id==RF_GEAR+1?SLIP_STERN:id==RF_FIGURE?SLIP_FIGURE:id==RF_GUN?SLIP_GUNS:SLIP_SIDE;
}
static void rfLook(void){
    const int id=rf.part[rfAt].id;nOpt=lb_refit_options(id,opt,64);for(int i=0;i<nOpt;i++)lb_refit_slip(id,opt[i].v,rfWith+i);if(!rfList)for(int i=0;i<nOpt;i++)if(opt[i].now)rfPick=i;rfPick=MIN(rfPick,MAX(0,nOpt-1));
    rfView=rfList?rfSeen(id):0;if(rfView!=rfWas)rfCame=mach_absolute_time();rfWas=rfView;dirty=1;
}
static void rfWhole(void){                                 // 船台上的整条船，镜头半秒里凑到改的那一处
    static const struct{float turn,big,low;} at[]={[SLIP_BOW]={4.02,2.3,560},[SLIP_STERN]={2.30,3.1,560},[SLIP_SIDE]={3.50,1.45,640},[SLIP_GUNS]={3.75,5.5,540},[SLIP_FIGURE]={4.02,6.4,520},[SLIP_MAST]={3.62,1.45,480},[SLIP_MAST+1]={3.62,1.45,480},[SLIP_MAST+2]={3.30,1.6,480}};
    const double t=MIN(1,(mach_absolute_time()-rfCame)/24e6/.5),e=t*t*(3-2*t);slipHead=0;onStage(SLIP_X,paperLeft(WORKS));scene(@"yard");if(t<1)moving=dirty=1;
    if(onSlip(rfWith+rfPick,(at[rfView].turn-SLIP_FRONT)*e*SLIP_N/(2*M_PI),0,1,rfView,e,at[rfView].big,at[rfView].low))rfCame=mach_absolute_time(),dirty=1;if(t<1)moving=dirty=1;offStage();rail(960);
}
static void rfTo(int id){for(int i=0;i<rf.n;i++)if(rf.part[i].id==id){rfAt=i;break;}rfAt=MIN(rfAt,rf.n-1);rfLook();}
static void rfGo(int dx,int dy){
    LBPart *o=&rf.part[rfAt];int best=-1;long top=1L<<40;
    for(int i=0;i<rf.n;i++){LBPart *r=&rf.part[i];long x=(r->x-o->x)*(dx?dx:1),y=(r->y-o->y)*(dy?dy:1),a=dx?x:y,s=labs(dx?y:x);if(!r->can||i==rfAt||a<40)continue;long d=a+s*3;if(d<top){top=d;best=i;}}
    if(best>=0){rfAt=best;rfPick=rfTop=0;rfLook();lb_sound(SE_MOVE);}
}
static NSString *rfCost(int64_t v){return v>0?num(v):v<0?F(@"退 %@",num(-v)):@"不要钱";}
static void rfDraw(int img,CGRect r){if(img>=200){const CGRect g=YS(r);RIGID(box(g,3,HEX(0x2a170b,1));)inside(art(F(@"real/item/%03d.webp",img-200)),CGRectInset(r,5,5));}else image(rfPic(img),r);}
static void rfShip(void){
    hullX=-22;CGFloat l=1e9,r_=0;for(int i=0;i<rf.n;i++){CGRect r=cabinAt(rf.part[i].x,rf.part[i].y);l=MIN(l,r.origin.x);r_=MAX(r_,CGRectGetMaxX(r));}
    onHull(l,r_,paperLeft(WORKS));hullBack(rf.hull);
    for(int i=0;i<rf.n;i++){
        LBPart *q=&rf.part[i];CGRect r=cabinAt(q->x,q->y);int on=i==rfAt;
        if(q->empty){box(r,3,HEX(0x140a05,.55));CGFloat X=CGRectGetMidX(r),Y=r.origin.y+52;rule(X-17,Y,X+17,Y,HEX(0xf0d9a4,.8),2.5);rule(X,Y-17,X,Y+17,HEX(0xf0d9a4,.8),2.5);}else{rfDraw(q->img,r);if(!q->can){fill(HEX(0x0a0502,.5));CGContextFillRect(cx,r);}}
        cabinName(r,zh(q->name),on,q->can?(q->empty?.8:1):.55);if(q->changed){CGRect k=CGRectMake(r.origin.x+88,r.origin.y+8,32,28);box(k,14,WINE);text(@"改",CGRectGetMidX(k),k.origin.y+21,KAI,18,HEX(0xfff3d6,1),C_);}
        cabinRim(r,on,rfList,q->can?1:.45);if(q->can)spot(r,HIT_SLOT,i);
    }
    offStage();
}
static void rfRow(int i,NSString *k,NSString *a,NSString *b,int up){       // 改前 → 改后；没变只写一个数
    CGFloat x=i%2?1662:1456,y=686+i/2*40,x2=x+184;int same=[a isEqualToString:b];text(k,x,y,KAI,20,SEPIA,L_);
    if(same)text(a,x2,y+2,NUM,23,INK,R_);else{CGFloat w=text(b,x2,y+2,NUM,26,up?LEAF:WINE,R_);text(F(@"%@→",a),x2-w-5,y+1,NUM,17,SEPIA,R_);}rule(x,y+12,x2,y+12,HEX(0x8a6030,.22),1);
}
static int rfDirty(void);
static int rfRows=5;
static void rfSide(void){
    onPaper(WORKS);vellum9(WORKS);CGFloat a=1456,b=1846;LBPart *q=&rf.part[rfAt];const char *why=lb_refit_why(q->id);
    fit(zh(q->name),a,184,BRUSH,50,INK,L_,b-a);NSString *was=@"";for(int i=0;i<nOpt;i++)if(opt[i].was&&!opt[i].now)was=opt[i].img==28||(!opt[i].v&&q->id>=RF_UP&&q->id<RF_GEAR)?@"原来空着":F(@"原来是%@",zh(opt[i].name));
    text(q->id==RF_GUN?@"全船的炮一起换":was.length?was:q->empty?@"现在空着":@"现在就是这样",a,220,KAI,22,SEPIA,L_);CGFloat y=236,h=78;const int rows=rfRows=phone&&nOpt>4?4:5;if(rows<5)h=390/4.45;rfTop=keep(rfPick,rfTop,nOpt,rows);if(nOpt>rows)text(F(@"%d – %d，共 %d 样",rfTop+1,MIN(nOpt,rfTop+rows),nOpt),b,220,KAI,19,SEPIA,R_);
    for(int i=rfTop;i<nOpt&&i<rfTop+rows;i++){
        LBOption *o=&opt[i];int on=rfList&&i==rfPick;CGRect k=CGRectMake(a-10,y+(i-rfTop)*h,b-a+20,h-4);if(on)hrGroove(k,1);else rule(a,CGRectGetMaxY(k)+2,b,CGRectGetMaxY(k)+2,HEX(0x8a6030,.25),1);if(!*why)spot(k,HIT_PICK,i);CGFloat R=b-6;
        CGRect f=CGRectMake(a+2,k.origin.y+8,58,58);rfDraw(o->img,f);if(o->img==28||((q->id>=RF_UP&&q->id<RF_GEAR)&&!o->v)){fill(HEX(0x0a0502,.55));CGContextFillRect(cx,YS(f));}{const CGRect g=YS(f);RIGID(rim(g,3,HEX(0x6d4520,.9),1.4);)}
        NSString *note=@"";if(q->id==RF_GUN)note=F(@"威力 %d%@",atoi(o->note),strchr(o->note,'L')?@"　射程远":@"");else if(*o->note)note=F(@"现装在%@",zh(o->note));
        CGFloat w;if(o->now)w=text(@"现装",R,k.origin.y+46,KAI,22,LEAF,R_);else if(o->was)w=text(@"改回原样",R,k.origin.y+46,KAI,21,SEPIA,R_);else if(o->cost>0){w=text(num(o->cost),R,k.origin.y+48,NUM,28,on?WINE:INK,R_)+34;coin(R-w+12,k.origin.y+38,11);}else w=text(rfCost(o->cost),R,k.origin.y+46,KAI,21,SEPIA,R_);
        CGFloat x=a+76,room=R-w-x-12;fit(zh(o->name),x,k.origin.y+(note.length?34:47),KAI,26,on?WINE:INK,L_,room);if(note.length)fit(note,x,k.origin.y+62,KAI,18,SEPIA,L_,room);
    }
    if(rows<5&&rfTop+rows<nOpt){const CGFloat at=y+rows*h;CGContextSaveGState(cx);CGContextClipToRect(cx,YR(CGRectMake(a-12,at,b-a+24,h*.3)));CGContextSetAlpha(cx,.45);fit(zh(opt[rfTop+rows].name),a+76,at+h*.3+8,KAI,26,INK,L_,240);CGContextRestoreGState(cx);}      // 还有的，露半行：字裁在半腰，底下“改造前后”才不挤
    if(*why)para(U(why),a,y+(nOpt?h+14:14),b-a,120,23,34,WINE);
    LBShip *s=&rf.a,*t=&rf.b;CGFloat z=text(@"改造前后",a,648,KAI,22,SEPIA,L_);rule(a+z+12,641,b,641,HEX(0x8a6030,.45),1);
#define RV(k,e) {int u=s->e,v=t->e;rfRow(j++,k,F(@"%d",u),F(@"%d",v),v>=u);}
    int j=0;RV(@"耐久",durMax)RV(@"炮门",gunCount)RV(@"水手上限",cap){int u=s->need,v=t->need;rfRow(j++,@"至少水手",F(@"%d",u),F(@"%d",v),v<=u);}
    rfRow(j++,@"横帆",F(@"%d∠%d",s->sailA[0],s->sailA[1]),F(@"%d∠%d",t->sailA[0],t->sailA[1]),t->sailA[0]+t->sailA[1]>=s->sailA[0]+s->sailA[1]);rfRow(j++,@"纵帆",F(@"%d∠%d",s->sailB[0],s->sailB[1]),F(@"%d∠%d",t->sailB[0],t->sailB[1]),t->sailB[0]+t->sailB[1]>=s->sailB[0]+s->sailB[1]);
    RV(@"货舱",cargo)RV(@"粮舱",stores)
#undef RV
    if(!rfDirty()){text(@"挑一处换上看看，",a,890,KAI,23,SEPIA,L_);text(@"动工才付钱。",a,924,KAI,23,SEPIA,L_);}
    else{if(rf.smith)fit(F(@"船匠 %@ 少收 %d%%",zh(rf.smithName),rf.smith),a,844,KAI,21,LEAF,L_,250);text(@"费用",a,878,KAI,21,SEPIA,L_);if(rf.smith)fit(F(@"原价 %@",num(rf.was)),a+legible(21)*2+16,878,KAI,21,SEPIA,L_,190);text(rfCost(rf.cost),a,920,rf.cost>0?NUM:KAI,rf.cost>0?38:27,rf.cost>(int64_t)lb.gold?WINE:INK,L_);text(F(@"工期 %@",rf.days?F(@"%d 日",rf.days):@"当天就好"),a,960,KAI,23,INK,L_);}
    sealBy(CGRectMake(1722,868,104,118),@"动工",rfDirty(),@"X",X_);offPaper();
}
static int rfDirty(void){for(int i=0;i<rf.n;i++)if(rf.part[i].changed)return 1;return 0;}   // 换船首像不花钱也不费时，所以按每一处来看。船名写好就算数，不在里头
static void rfNow(void){
    lowLine=1;CGFloat x;if(rfView)rfWhole();else rfShip();pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,20,900,60));shipTitle(@"改造",F(@"%@　%@",zh(rf.name),zh(rf.typeName)),&x);unpin();dated();rfSide();x=1868;
    if(rfList){KEY(@"B",@"返回",B_)KEY(@"A",@"换上",A_)}
    else{KEY(@"B",rfDirty()?@"不改了":@"离开",B_)KEY(@"+",@"改船名",PLUS)KEY(@"Y",@"大炮",Y_)if(!*lb_refit_why(rf.part[rfAt].id))KEY(@"A",@"更换",A_)}
    if(toast)word(toast);
}
static void rfPut(int i){if(i<0||i>=nOpt)return;int id=rf.part[rfAt].id;if(!opt[i].now)lb_refit_set(id,opt[i].v);rfList=rfView!=0;lb_sound(SE_OK);rfTo(id);}   // 看着整条船换的，换上以后接着看
static unsigned rfPress(unsigned b){
    dirty=1;if(toast)toast=nil;
    if(rfList&&!(b&X_)){if(b&(B_|LEFT|RIGHT)){rfList=0;rfLook();lb_sound(SE_BACK);}if(b&UP)step(&rfPick,-1,nOpt);if(b&DOWN)step(&rfPick,1,nOpt);if(b&A_)rfPut(rfPick);return 0;}
    if(b&B_){lb_sound(SE_BACK);return 1;}
    if(b&X_){if(!rfDirty())say(@"还没有改动");else{lb_sound(SE_OK);int id=rf.part[rfAt].id,fig=-1;for(int i=0;i<rf.n;i++){LBPart *p=&rf.part[i];if(p->id==RF_FIGURE&&p->changed&&!p->empty)fig=p->img-200;}
        if(lb_refit_done()){if(fig>=0)slipDone(),rite(rf.mount,fig,zh(rf.name));return 2;}rfTo(id);}return 0;}      // 换上新船首像，演一幕
    if(b&PLUS){lb_sound(SE_OK);under=rfNow;lb_refit_name();under=NULL;dirty=1;return 0;}
    if(b&Y_){rfPick=rfTop=0;rfTo(RF_GUN);if(nOpt>1){rfList=1;rfLook();}lb_sound(SE_OK);return 0;}
    if(b&A_){const char *w=lb_refit_why(rf.part[rfAt].id);if(*w)lb_sound(SE_BACK);else if(nOpt<2)say(@"这里没有别的可换");else if(nOpt==2&&!rfSeen(rf.part[rfAt].id))rfPut(opt[0].now);else{rfList=1;if(nOpt==2)rfPick=opt[0].now;rfLook();lb_sound(SE_OK);}return 0;}   // 只有两样、又看不见整条船的，直接换过去
    if(b&LEFT)rfGo(-1,0);else if(b&RIGHT)rfGo(1,0);else if(b&UP)rfGo(0,-1);else if(b&DOWN)rfGo(0,1);
    return 0;
}
void logbook_refit(void){
    rfList=rfPick=rfTop=rfAt=rfView=rfWas=0;for(int i=0;i<rf.n;i++)if(rf.part[i].can){rfAt=i;break;}rfLook();
    pageRow=(int)(78*Z);pageRoll=^(int by){const int was=rfPick;slide(by,&rfPick,&rfTop,nOpt,rfRows);if(was!=rfPick){rfList=1;rfLook();}};
    page(^{rfNow();},^unsigned(unsigned b){return rfPress(b);},^(int w,int a){
        if(w==HIT_PICK){if(rfPick==a&&rfList)rfPut(a);else if(nOpt==2&&!rfSeen(rf.part[rfAt].id))rfPut(a);else{rfList=1;rfPick=a;rfLook();}}
        else if(w==HIT_SLOT){rfList=0;if(rfAt==a)rfPress(A_);else{rfAt=a;rfPick=rfTop=0;rfLook();lb_sound(SE_MOVE);}}});
    if(!slipKeep)slipDone();
}
