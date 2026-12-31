// 航海日志四页的场面：海员围坐船长桌，点到谁谁站起来；船停在海湾里，点到哪艘哪艘驶到眼前；宝物摆在绒布上。右边都是一张旧纸，写这一位、这一艘、这一件的详情。
#define PG CGRectMake(1172,100,712,904)
enum{PA=1222,PB=1834};                                     // 纸上文字的左右边
static double glide[8];static uint64_t glideAt;             // 换人、换船时滑过去，不是跳过去
static double ease(int w,int to){                          // 每帧追上一段；没到就要求再画一帧
    double d=to-glide[w];if(fabs(d)>6)glide[w]=to-(d>0?6:-6),d=to-glide[w];uint64_t n=mach_absolute_time();double t=MIN(.05,(n-glideAt)/24e6);glideAt=n;if(fabs(d)<.004){moving=0;return glide[w]=to;}moving=1;glide[w]+=d*(1-exp(-t*13));dirty=1;return glide[w];
}
static CGFloat lineWide(void){return phone&&!lowLine?MIN(384,MAX(296,(paperL-canvas.left-backRoom())/Z-14)):384;}      // 偏方的屏上收窄，不伸到纸上
static void topLine(void){const CGRect r=CGRectMake(1500,34,lineWide(),48);if(phone)lineAt(r);else pin(EDGE_TOP|EDGE_RIGHT,r);}   // 日期和钱：手机上右边归纸，挪到页名底下
static void dated(void){topLine();const CGRect r=CGRectMake(1500,34,lineWide(),48);const CGFloat e=CGRectGetMaxX(r)-20;slip(r,0);CGFloat w=text(num(lb.gold),e,68,NUM,27,INK,R_);coin(e-w-22,58,11);fit(F(DATE_SAY,lb.year,lb.month,lb.day),r.origin.x+20,67,KAI,24,SEPIA,L_,e-w-22-11-12-r.origin.x-20);unpin();}
static NSString *daySaid(int brief){return F(brief?DATE_BRIEF:DATE_SAY,lb.year,lb.month,lb.day);}
static CGFloat purseWide(int brief){return widthOf(num(lb.gold),NUM,24)+widthOf(daySaid(brief),KAI,22)+76;}      // 短签多宽只在这儿算，摆放的地方也问它
static void purseSlip(CGFloat x,CGFloat y,CGFloat w,int brief){slip(CGRectMake(x,y,w,54),0);const CGFloat g=text(num(lb.gold),x+w-14,y+36,NUM,24,INK,R_);coin(x+w-14-g-16,y+27,10);fit(daySaid(brief),x+14,y+35,KAI,22,SEPIA,L_,w-14-g-16-10-12-14);}
static void shortPurse(CGFloat x,CGFloat y,int brief){      // 手机上用的短签：日期和钱
    const CGFloat room=(lineRoom(paperL)-backRoom())/Z-(x-40)-12,w=room>240?MIN(room,purseWide(brief)):purseWide(brief);pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,28,700,66));purseSlip(x,y,w,brief);unpin();      // 离纸边留一条缝，钱再多一位就缩日期的字
}
// 站着人的屏上，日期和钱不许盖住人脸：页名后头写得下就接着写；写不下就把日期写短；还写不下，挪到纸底下那一条，按键的左边。原来是另起一行放在页名底下，加了年份正横在掌柜的眼睛上（作者 2026-12-30）
static int lowPurse;
static void besideName(CGFloat x){
    lowPurse=0;
    for(int brief=0;brief<2;brief++)if((x+purseWide(brief)-40)*Z+14<lineRoom(paperL)-backRoom()){shortPurse(x,34,brief);return;}
    lowPurse=1;
}
static void footPurse(void){                                // 画在压暗的那一条（rail）后头，和按键一个高矮
    if(!phone||!lowPurse)return;lowPurse=0;put(Z,paperL+40*Z-MX,canvas.h-MAX(4*Z,canvas.bottom*.55)-50*Z-MY);lift(1,6,.9);const CGFloat x=text(daySaid(0),0,31,KAI,22,CREAM,L_)+34;coin(x,23,10);text(num(lb.gold),x+18,32,NUM,24,GILT,L_);unpin();
}
static void sceneTop(NSString *s,int day){pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,20,700,76));if(day>0)caption(s,52,84,54,L_);else{CGContextSaveGState(cx);lift(2,8,.9);text(s,52,82,BRUSH,54,GILT,L_);CGContextRestoreGState(cx);}unpin();if(day>0)dated();else if(!day)purse();}   // day：0 写在场景上 1 签条 -1 不带日期和钱
static void tabs(void){
    if(mode==PICK_ITEM){sceneTop(slot==0?@"换武器":slot==1?@"换防具":@"换饰品",0);pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,20,700,76));text(F(@"%d 件可选",nCand),300,78,KAI,24,HEX(0xf2e4c0,.9),L_);unpin();return;}if(mode==PICK_PERSON){sceneTop(@"交给谁",0);return;}   // 四页的名字直接写在场景上，当前页大
    static NSString *const T[TABS]={@"海员",@"船只",@"舰队",@"宝物",@"传闻",@"收藏"};int day=tab==SHIPS||tab==FLEETS;CGFloat x=132,big=54,small=32,gap=30,all=0;
    for(int i=0;i<TABS;i++)all+=widthOf(T[i],BRUSH,i==tab?big:small)+gap;const int lean=phone&&x+all>(paperL-canvas.left-backRoom())/Z+20;if(lean)x=48,big=37,small=23,gap=10;      // 偏方的屏：字小一号，不画箭头，六页直接点
    const CGFloat in=lean||byTouch()?0:44;x-=in;           // 左上没有返回的时候，头一个键帽顶到页边那条线（40）
    pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,20,700,76));if(!lean){knob(@"L",100-in,60);spot(CGRectMake(66-in,24,66,70),HIT_KEY,TL);}
    for(int i=0;i<TABS;i++){
        int on=i==tab,n=count(i);CGFloat z=on?big:small,w=widthOf(T[i],BRUSH,z);if(day)caption(T[i],x,78,z,L_);else{CGContextSaveGState(cx);lift(2,8,.9);text(T[i],x,78,BRUSH,z,on?GILT:n?HEX(0xe6d2a2,.86):fade(MUTED,.5),L_);CGContextRestoreGState(cx);}
        spot(CGRectMake(x-gap/3,24,w+gap*2/3,72),HIT_TAB,i);x+=w+gap;
    }
    if(!lean){knob(@"R",x+8,60);spot(CGRectMake(x-24,24,66,70),HIT_KEY,TR);}unpin();
    if(day)dated();else if(!phone||tab!=GOODS||mode||!lb.nItems)purse();      // 手机上宝物页那一排签占了页名底下，日期和钱这一页不写，翻到别页看
}
static void rail(CGFloat y){pin(EDGE_BOTTOM,CGRectMake(0,0,1920,1080));toEdge(y,HEX(0x0f0703,0),HEX(0x0f0703,.72));unpin();}   // 按键条底下压暗
static void word(NSString *s){
    if(!s)return;CGFloat w=phone?MIN(690,MAX(296,(lineRoom(paperL)-(lowLine==1||lowLine==2?0:backRoom()))/Z-14)):1092;if(!phone&&deskK()>1){      // 电脑上字大一号，纸跟着话的长短走，长了折行往上长，别伸到右下角的按键那儿
        const CGFloat k=deskK(),t=widthOf(s,KAI,22),W=MIN(1032/k,MAX(320,t+50));const int n=t+50<=W+.5?1:(int)ceil(t/(W-52));const CGFloat h=n>1?18+n*30:46;const CGRect r=CGRectMake(48,1068-h,W,h);pinTo(EDGE_BOTTOM|EDGE_LEFT,r,k,48/k,12/k);slip(r,1);
        if(n>1)para(s,72,r.origin.y+9,W-44,h,22,30,toast?WINE:INK);else text(s,72,r.origin.y+31,KAI,22,toast?WINE:INK,L_);unpin();return;}
    CGRect r=CGRectMake(48,1006,w,62);if(phone)lineAt(r);else pin(EDGE_BOTTOM|EDGE_LEFT,r);   // 手机上写在页名底下，正好盖住日期，不压着手指要点的东西
    slip(r,1);if(widthOf(s,KAI,22)<w-48)text(s,72,1045,KAI,22,toast?WINE:INK,L_);else para(s,72,1010,w-44,56,phone?20:18,25,INK);unpin();
}   // 桌边的纸条：说明或提示
static void of(int i,int n){text(F(@"%d / %d",i+1,n),PB-30,160,NUM,22,SEPIA,R_);}
static void entry(NSString *k,NSString *v,CGFloat x,CGFloat x2,CGFloat y,Ink c){text(k,x,y,KAI,21,SEPIA,L_);fit(v,x2,y+1,KAI,23,c,R_,x2-x-widthOf(k,KAI,21)-14);rule(x,y+13,x2,y+13,HEX(0x8a6030,.22),1);}
// ---- 海员 ----
#define FULL 200.                                          // 技能条满刻度；岗位门槛最高 160
static int rosterBy=-1;                                    // 挑人时名牌上改写排序用的那项本事（2 起是十项技能）
#define STAND (phone?590.:704.)                             // 站着、坐着多高；手机上页名和日期占两行，人让开一点
#define SIT (phone?390.:438.)
static CGRect seat(double d){                              // 离正中 d 个位子的人坐在哪；站起来的在正中
    double a=fabs(d),k=a<1?a:1,s=d<0?-1:1,h=STAND+(SIT-STAND)*k,x=590+s*(a<1?328*a:328+(a-1)*196),w=h*584/759;h-=MAX(0,a-1)*34;w=h*584/759;return CGRectMake(x-w/2,806-h,w,h);
}
static int atBar;                                          // 酒馆：掌柜和女招待另有站在台后的画
static void person(int bust,int dim,CGRect r,CGFloat a){   // 站着的亮、坐着的暗，各烤一张，滑动时一张淡进另一张
    CGFloat h=dim?SIT:STAND,w=h*584/759,k=r.size.height/h,e=50;
    CGImageRef m=baked(F(@"sit%d-%d-%d",bust,dim,atBar),w+e*2,h+e*2,^{CGRect q=CGRectMake(e,e,w,h);CGImageRef s=art(atBar?F(@"tavern/w%d.webp",bust):F(@"sit/%03d.webp",bust>=0xd3?0xaa:bust));CGContextSaveGState(cx);lift(0,34,.6);image(s,q);CGContextRestoreGState(cx);if(!dim||!s)return;
        CGContextSaveGState(cx);CGContextTranslateCTM(cx,e,e+h);CGContextScaleCTM(cx,1,-1);CGContextClipToMask(cx,CGRectMake(0,0,w,h),s);CGContextSetBlendMode(cx,kCGBlendModeMultiply);fill((Ink){.61,.58,.54,1});CGContextFillRect(cx,CGRectMake(0,0,w,h));CGContextRestoreGState(cx);});
    CGContextSaveGState(cx);CGContextSetAlpha(cx,a);lay(m,CGRectMake(r.origin.x-e*k,r.origin.y-e*k,(w+e*2)*k,(h+e*2)*k));CGContextRestoreGState(cx);
}
static void crewStage(int at,int n,LBPerson *(^who_)(int)){                       // 船长桌：先画两边坐着的，最后画站着的
    double g=ease(0,at);onStage(590,paperLeft(PG));scene(@"cabin");
    for(int far=5;far>=0;far--)for(int i=0;i<n;i++){double d=i-g;int a=(int)lround(fabs(d));if(a!=far||a>4)continue;CGRect r=seat(d);if(CGRectGetMaxX(r)<0||r.origin.x>stageR+8)continue;
        if(!a)hrGlow(CGPointMake(CGRectGetMidX(r),380),40,520,HEX(0xffe2a4,.42*(1-MIN(1,fabs(d)*2))),HEX(0xffe2a4,0));
        double k=MIN(1,fabs(d));int b=who_(i)->bust;if(k>.02)person(b,1,r,1);if(k<.98)person(b,0,r,k>.02?1-k:1);
        spot(CGRectMake(r.origin.x+r.size.width*.16,r.origin.y,r.size.width*.68,r.size.height),mode?HIT_PICK:HIT_ROW,i);}
    const CGFloat dl=floor(whole().origin.x),dw=ceil(whole().size.width)+1;                                                             // 桌子横贯整屏，两头照镜子接过去
    lay(baked(F(@"desk%.0f",dw),dw,340,^{CGContextTranslateCTM(cx,-dl,-740);CGImageRef q=art(@"scene/quay.jpg");CGContextSaveGState(cx);lift(-4,26,.6);CGContextBeginTransparencyLayer(cx,NULL);for(int k=-1;k<2;k++){CGContextSaveGState(cx);if(k){CGContextTranslateCTM(cx,k<0?0:3840,0);CGContextScaleCTM(cx,-1,1);}part(q,CGRectMake(-CHART.origin.x,741-CHART.origin.y,1920,339),CGRectMake(0,800,1920,280));CGContextRestoreGState(cx);}CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
        fill(HEX(0x2a1306,.30));CGContextFillRect(cx,CGRectMake(dl,800,dw,280));ramp(CGRectMake(dl,800,dw,46),HEX(0x140803,.5),HEX(0x140803,0),0);}),CGRectMake(dl,740,dw,340));
    for(int i=0;i<n;i++){double d=i-g;if(fabs(d)>(phone?1.6:3.4))continue;CGRect r=seat(d);CGFloat x=CGRectGetMidX(r),w=i==at?250:172;if(x<-20||x>stageR-60)continue;LBPerson *p=who_(i);int on=i==at;grown(x,784,Z);CGRect t=CGRectMake(x-w/2,784,w,on?58:54);slip(t,on);
        fit(zh(p->name),x,t.origin.y+(on?28:24),KAI,on?25:20,on?WINE:INK,C_,w-18);
        NSString *b=rosterBy>1?F(@"%@ %d",U(SKILL[rosterBy-2]),p->skill[rosterBy-2]):F(@"%@　%d 级",*p->post?zh(p->post):@"待命",p->level);fit(b,x,t.origin.y+(on?50:45),KAI,on?18:16,p->hp*3<p->hpmax?WINE:SEPIA,C_,w-18);unpin();}
    offStage();
}
static void gear(LBPerson *p,int live){                    // 随身的五件摆在桌上
    static NSString *const K[5]={@"武器",@"防具",@"饰品",@"饰品",@"饰品"};
    onStage(590,paperLeft(PG));const CGFloat l=MAX(stageL,39.5),step=(MIN(stageR,1144.5)-l)/5;
    for(int k=0;k<5;k++){
        CGFloat x=l+step*(k+.5),y=phone?978:948;int on=live&&focus&&k==slot;LBItem *t=p->item[k]==NOITEM?NULL:itemOf(p->item[k]);
        if(t)real(@"item",t->id,x,y,118,104,on,1);else{if(on)pool(x,y-20,86,34,HEX(0xffe7a0,.9));CGContextSaveGState(cx);CGFloat d[2]={8,7};CGContextSetLineDash(cx,0,d,2);ink(HEX(0xf4dcaa,on?.95:.5),2);CGContextStrokeEllipseInRect(cx,CGRectMake(x-52,y-42,104,44));CGContextRestoreGState(cx);}
        CGContextSaveGState(cx);if(t||!on)lift(1,5,.95);fit(t?zh(t->name):K[k],x,y+(t?phone?32:25:-13),KAI,on?23:21,on?t?HEX(0xffe9a8,1):HEX(0x3a1c0a,1):t?HEX(0xfff3d6,1):HEX(0xf4dcaa,.8),C_,step-15);if(!t&&on)lift(1,5,.95);
        if(t){int ok=lb_active(p->id,k,t->id);fit(ok?effect(t):F(@"任%@时生效",zh(t->post)),x,y+(phone?64:48),KAI,18,ok?HEX(0xc4e6a4,1):HEX(0xe0cba0,.85),C_,step-15);}CGContextRestoreGState(cx);
        if(live)spot(CGRectMake(x-step/2+4,850,step-8,phone?200:150),HIT_SLOT,k);
    }
    offStage();
}
static CGFloat itemFacts(LBItem *q,CGFloat x,CGFloat x2,CGFloat y){   // 一件宝物加什么、要派在哪个岗位：日志、买卖、换装备三处都是这一段。返回下面从哪里接着写
    if(effect(q).length){entry(@"功效",effect(q),x,x2,y,LEAF);y+=46;}if(*q->post){entry(@"相关职务",zh(q->post),x,x2,y,INK);y+=46;}if(q->used){entry(@"这张图",q->used==1?F(@"%@去过了",U(q->usedAt)):@"用过了，证已经挖到",x,x2,y,WINE);y+=46;}return y;
}
static void crewSheet(LBPerson *p,const int *next,LBItem *q){        // 这个人的履历；next：换装预览；q 正挑着哪一件，底下写它
    vellum9(PG);CGFloat x=PA,x2=PB;fit(zh(p->name),x,176,BRUSH,50,INK,L_,480);
    text(F(@"%@　等级 %d　%@　%@",*p->post?zh(p->post):@"待命",p->level,p->sex?@"女":@"男",zh(p->signName)),x,216,KAI,22,SEPIA,L_);
    NSMutableArray *w=[NSMutableArray new];if(*p->healthName)[w addObject:zh(p->healthName)];if(*p->moodName)[w addObject:F(@"心情%@",zh(p->moodName))];text([w componentsJoinedByString:@"　"],x2,216,KAI,22,p->health>1?WINE:SEPIA,R_);
    text(@"生命",x,262,KAI,22,INK,L_);meter(x+62,249,384,11,p->hpmax?(CGFloat)p->hp/p->hpmax:0,0,p->hp*3<p->hpmax?WINE:HEX(0x9b7430,1),HEX(0x5b3a1e,.22));text(F(@"%d / %d",p->hp,p->hpmax),x2,263,NUM,24,INK,R_);
    head(@"资质",x,322,x2);for(int k=0;k<6;k++){CGFloat c=x+51+k*102;text(F(@"%d",p->st[k]),c,378,NUM,38,INK,C_);text(U(STAT[k]),c,406,KAI,19,SEPIA,C_);if(k)rule(c-51,350,c-51,402,HEX(0x8a6030,.3),1);}
    head(@"技能",x,462,x2);
    for(int k=0;k<10;k++){
        CGFloat a=x+(k/5)*316,y=508+(k%5)*50;int v=p->skill[k],b=MIN(v,p->base[k]),n=next?next[k]:v;
        text(U(SKILL[k]),a,y,KAI,22,INK,L_);meter(a+76,y-13,126,9,MIN(b,n)/FULL,MAX(0,n-MIN(b,n))/FULL,HEX(0x9b6d2c,1),HEX(0x5b3a1e,.2));
        for(int j=0;j<21;j++)if(lbPost[j].skill==k){CGFloat m=a+76+126*lbPost[j].need/FULL;int ok=(p->able>>j&1);rule(m,y-18,m,y+1,ok?HEX(0x4a2f1a,.95):HEX(0x4a2f1a,.4),ok?2.5:1.5);}
        if(n!=v){CGFloat q=text(F(@"%d",n),a+294,y+2,NUM,27,n>v?LEAF:WINE,R_);text(F(@"%d›",v),a+290-q,y,NUM,18,SEPIA,R_);}
        else{text(F(@"%d",v),a+250,y+2,NUM,26,INK,R_);if(v>p->base[k])text(F(@"+%d",v-p->base[k]),a+256,y,NUM,18,LEAF,L_);}
    }
    if(q){head(zh(q->name),x,782,x2);const CGFloat y=itemFacts(q,x,x2,830);if(effect(q).length){const int ok=lb_active(p->id,slot,q->id);text(ok?@"现在带上就生效":F(@"任%@时生效",zh(q->post)),x,y,KAI,22,ok?LEAF:WINE,L_);}return;}
    head(@"可胜任",x,782,x2);w=[NSMutableArray new];for(int j=0;j<21;j++)if(p->able>>j&1)[w addObject:zh(lbPost[j].name)];para(w.count?[w componentsJoinedByString:@"、"]:@"暂时没有够格的岗位",x,798,x2-x,150,22,33,INK);
}
// 用过的地图盖一方朱印，斜着，白字：和谁都不像，不靠颜色也认得出。s 是边长
static void usedStamp(CGFloat x,CGFloat y,CGFloat s,int used){
    if(!used)return;NSString *t=used==1?@"去过":@"挖过";const CGRect r=CGRectMake(-s/2,-s/2,s,s);CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,YY(y));CGContextRotateCTM(cx,-.14);const CGFloat was=tightK;tightK=1;
    CGContextSaveGState(cx);lift(1,4,.7);box(r,s*.1,HEX(0xa52a1a,1));CGContextRestoreGState(cx);rim(CGRectInset(r,s*.075,s*.075),s*.05,HEX(0xf8e9cd,.92),MAX(1.5,s*.035));
    text(t,0,s*.15,BRUSH,s*.41,HEX(0xfff2d8,1),C_);tightK=was;CGContextRestoreGState(cx);
}
// ---- 绒布上的宝物：一格一件实物，六件一排 ----
static int velvetPer=6,velvetRows=4;                       // 一排几件、一屏几排，方向键上下和滚动跟着它
static LBPerson *velvetFor;                                // 正替谁挑：每件底下多写两行，加什么、适合哪个岗位，不用先去宝物页查（内测 某位玩家）
static CGFloat velvetDrop;      // 盒子里头整个往下让多少
static void velvet(int n,int at,int *t,LBItem *(^get)(int),int what){
    onStage(590,paperLeft(PG));scene(@"drawer");const CGFloat l=MAX(stageL,phone?70:61),r=MIN(stageR,1135);   // 手机、平板一排少放几件，字才放得下
    const int roomy=phone&&velvetFor;int per=velvetPer=roomy?4:phone?5:MAX(4,(int)((r-l+4)/179)),rows=velvetRows=roomy?2:phone?3:4;const CGFloat step=(r-l)/per,big=phone?1.18:1,tall=roomy?396:phone?264:212;      // 手机上每件要多写两行，就少放一排
    *t=keep(at/per,*t,(n+per-1)/per,rows);                // 选到哪儿翻到哪儿
    for(int i=*t*per;i<n&&i<(*t+rows+phone)*per;i++){                          // 手机上多画一排，露出个头：底下还有
        LBItem *q=get(i);if(!q)continue;int on=i==at;CGFloat x=l+step*(i%per+.5),y=(phone?406:262)+velvetDrop+(i/per-*t)*tall;if(on)pool(x,y-60,104,92,HEX(0xffe9ae,.5));real(@"item",q->id,x,y,136*big,126*big,on,1);
        {const CGFloat s=phone?70:58;usedStamp(MIN(x+44*big,x+step/2-s*.58),y-26*big,s,q->used);}      // 最右一列不许伸到纸底下
        CGContextSaveGState(cx);lift(1,5,1);fit(zh(q->name),x,y+(phone?42:34),KAI,on?23:21,on?HEX(0xffe9a8,1):HEX(0xf2e4c0,.94),C_,step-5);
        if(velvetFor&&effect(q).length){const int ok=lb_active(velvetFor->id,slot,q->id);const Ink c=ok?HEX(0xc4e6a4,1):HEX(0xe0cba0,.85);const CGFloat y2=y+(phone?80:57);fit(effect(q),x,y2,KAI,phone?24:19,c,C_,step-8);if(*q->post)fit(F(ok?@"适合%@":@"任%@时生效",zh(q->post)),x,y2+(phone?36:21),KAI,phone?22:17,c,C_,step-8);}CGContextRestoreGState(cx);
        if(q->owner>=0)for(int k=0;k<lb.nPeople;k++)if(lb.people[k].id==q->owner){CGRect f=CGRectMake(x+38,y-42,42,42);CGContextSaveGState(cx);lift(2,6,.7);box(f,21,HULL);CGContextRestoreGState(cx);CGContextSaveGState(cx);path(f,21);CGContextClip(cx);faceOf(lb.people[k].bust,f);CGContextRestoreGState(cx);rim(f,21,BRASS,2);}
        spot(CGRectMake(x-step/2+1,y-140*big,step-2,(phone?56:46)+140*big),what,i);
    }
    slider(r+15,(phone?260:140)+velvetDrop,phone?760:840,*t,(n+per-1)/per,rows);offStage();
}
static NSString *sageName(void);static void sageSay(int item,void (^page)(void));      // say.h
static CGFloat itemSheet(LBItem *q){                       // 一件宝物的上半张纸，返回下面从哪里接着写
    vellum9(PG);CGFloat m=(PA+PB)/2;hrGlow(CGPointMake(m,300),20,250,HEX(0xfff8dc,.9),HEX(0xfff8dc,0));real(@"item",q->id,m,430,300,270,0,1);usedStamp(m+104,384,92,q->used);if(q->id<LB_HEIR&&sageName())spot(CGRectMake(m-160,150,320,290),HIT_KEY,Y_);
    fit(zh(q->name),m,512,BRUSH,50,INK,C_,560);text(zh(q->kindName),m,550,KAI,22,SEPIA,C_);return 606;
}
// ---- 海湾里的船 ----
static void mooredRaw(int type,CGFloat x,CGFloat y,CGFloat w,CGFloat h,CGFloat far){  // 船连同倒影；far：离得越远越淡
    CGImageRef m=floatArt(type);if(!m)return;CGRect r=footed(m,x,y,w,h);pool(x,y+3,r.size.width*.47,MAX(5,r.size.width*.035),HEX(0x173f47,.5));
    CGContextSaveGState(cx);CGFloat d=r.size.height*.42;CGContextClipToRect(cx,CGRectMake(r.origin.x,y,r.size.width,d));CGContextBeginTransparencyLayer(cx,NULL);CGContextSetAlpha(cx,.34);CGContextTranslateCTM(cx,0,y);CGContextScaleCTM(cx,1,-.62);image(m,CGRectMake(r.origin.x,-r.size.height,r.size.width,r.size.height));CGContextScaleCTM(cx,1,-1/.62);CGContextTranslateCTM(cx,0,-y);
    CGContextSetAlpha(cx,1);CGContextSetBlendMode(cx,kCGBlendModeDestinationIn);ramp(CGRectMake(r.origin.x-2,y,r.size.width+4,d),HEX(0x000000,1),HEX(0x000000,0),0);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
    CGContextSaveGState(cx);if(far>0)CGContextSetAlpha(cx,1-far*.28);image(m,r);CGContextRestoreGState(cx);
}
static void moored(int type,CGFloat x,CGFloat y,CGFloat w,CGFloat h,CGFloat far){
    CGImageRef s=floatArt(type);if(!s)return;CGFloat W=w,H=h,f=far;if(moving){W=far<1?800:226;H=far<1?620:184;f=far<1?0:1;}CGRect a=footed(s,0,0,w,h),b=footed(s,0,0,W,H);CGFloat k=a.size.width/b.size.width,cw=b.size.width+24,ch=b.size.height*1.42+16;
    CGImageRef m=baked(F(@"moor%d%@-%.0fx%.0f-%.2f",type,floatTag(type),W,H,f),cw,ch,^{mooredRaw(type,cw/2,b.size.height+4,W,H,f);});CGContextSaveGState(cx);if(moving&&far<1)CGContextSetAlpha(cx,1-far*.28);lay(m,CGRectMake(x-cw*k/2,y-(b.size.height+4)*k,cw*k,ch*k));CGContextRestoreGState(cx);
}
static void tagOn(NSString *a,NSString *b,CGFloat x,CGFloat y,CGFloat w,int on){slip(CGRectMake(x-w/2,y,w,b?phone?66:52:phone?40:34),on);fit(a,x,y+(phone?29:24),KAI,20,on?WINE:INK,C_,w-14);if(b)fit(b,x,y+(phone?56:44),KAI,16,SEPIA,C_,w-14);}
static CGRect mooring(double d){double a=fabs(d),s=d<0?-1:1,k=a<1?a:1;return CGRectMake(596+s*(a<1?372*a:372+(a-1)*170),k<1?862-(862-556)*k:556-MIN(2,a-1)*14,800-(800-226)*k-MAX(0,a-1)*24,620-(620-184)*k-MAX(0,a-1)*18);}   // 停在正中的最近最大；返回 x、吃水线、宽、高的上限
static int slipTop;
static void tagRow(int at,int n,int *t,NSString *(^name)(int),NSString *(^sub)(int)){   // 桌边一排名签：在纸左边一字排开，窄屏收窄，不钻到纸底下；放不下的跟着选中的那条走
    const CGFloat free=(paperLeft(PG)-pinLeft(48))/Z-14;const int row=MAX(1,MIN(MIN(n,phone?3:5),(int)((free+10)/124)));const CGFloat W=MIN(208,(free+10)/row-10);*t=keep(at,*t,n,row);
    pin(EDGE_BOTTOM|EDGE_LEFT,CGRectMake(48,1006,(W+10)*row-10,60));for(int i=*t;i<n&&i<*t+row;i++){CGRect r=CGRectMake(48+(i-*t)*(W+10),1006,W,60);const CGFloat m=CGRectGetMidX(r);slip(r,i==at);fit(name(i),m,1034,KAI,22,i==at?WINE:INK,C_,W-18);fit(sub(i),m,1056,KAI,16,SEPIA,C_,W-18);spot(r,HIT_ROW,i);}unpin();
}
static void bayStage(int w,int at,int n,LBShip *(^get)(int),NSString *(^note)(int)){   // 水上停着船，桌边一排名签
    double g=ease(w,at);onStage(596,paperLeft(PG));scene(@"bay");
    for(int far=4;far>=0;far--)for(int i=MAX(0,at-7);i<n&&i<at+8;i++){double d=i-g;int a=(int)lround(fabs(d));if(a!=far)continue;CGRect b=mooring(d);if(b.origin.x<-60||b.origin.x>stageR+70)continue;LBShip *q=get(i);moored(q->face,b.origin.x,b.origin.y,b.size.width,b.size.height,MIN(1,fabs(d)));
        spot(CGRectMake(b.origin.x-b.size.width*(a?.5:.33),b.origin.y-b.size.height,b.size.width*(a?1:.66),b.size.height+20),HIT_ROW,i);}
    offStage();rail(960);if(n<2)return;tagRow(at,n,&slipTop,^NSString*(int i){LBShip *q=get(i);return *q->name?zh(q->name):zh(q->typeName);},^NSString*(int i){NSString *s=note?note(i):nil;return s?s:zh(get(i)->typeName);});
}
static void shipSheet(LBShip *s,NSString *sub,int i,int n){
    vellum9(PG);CGFloat x=PA,x2=PB,m=(x+x2)/2;fit(*s->name?zh(s->name):zh(s->typeName),x,176,BRUSH,50,INK,L_,480);fit(sub,x,216,KAI,22,SEPIA,L_,x2-x);if(n>1)of(i,n);
    text(@"耐久",x,268,KAI,22,INK,L_);meter(x+66,254,370,12,s->durMax?(CGFloat)s->dur/s->durMax:0,0,s->dur*3<s->durMax?WINE:HEX(0x9b6d2c,1),HEX(0x5b3a1e,.2));text(F(@"%d / %d",s->dur,s->durMax),x2,270,NUM,25,INK,R_);
    text(@"水手",x,322,KAI,22,INK,L_);meter(x+66,308,370,12,s->cap?(CGFloat)s->crew/s->cap:0,0,s->crew<s->need?WINE:HEX(0x9b6d2c,1),HEX(0x5b3a1e,.2));text(F(@"%d / %d",s->crew,s->cap),x2,324,NUM,25,INK,R_);
    if(s->cap){CGFloat q=x+66+370.*s->need/s->cap;rule(q,302,q,326,WINE,2.5);text(F(@"航行至少 %d 人",s->need),q,349,KAI,17,s->crew<s->need?WINE:SEPIA,q>x+330?R_:C_);}
    head(@"性能与装备",x,404,x2);CGFloat a=m-18,b=m+18;
    entry(@"横帆",F(@"%d ∠ %d",s->sailA[0],s->sailA[1]),x,a,454,INK);entry(@"纵帆",F(@"%d ∠ %d",s->sailB[0],s->sailB[1]),b,x2,454,INK);
    entry(@"火炮",s->gun<6?F(@"%@炮 %d 门",zh(s->gunName),s->gunCount):@"未装",x,a,502,s->gun<6?INK:SEPIA);const int fig=s->figure!=NOITEM;entry(@"船首像",fig?zh(s->figureName):@"未装",b,x2,502,fig?INK:SEPIA);
    entry(@"武装炮台",F(@"%d 间",s->guns),x,a,550,INK);entry(@"水兵室",F(@"%d 间",s->marines),b,x2,550,INK);entry(@"物资仓库",F(@"%d 间",s->stores),x,a,598,INK);entry(@"水 / 粮食",F(@"%d / %d",s->water,s->food),b,x2,598,INK);
    head(F(@"货舱　%d 间",s->cargo),x,666,x2);
    for(int k=0;k<s->cargo;k++){
        CGFloat c=x+(x2-x)/5.*(k+.5);int id=s->goods[k].id;if(id==NOGOODS){CGContextSaveGState(cx);CGFloat d[2]={7,6};CGContextSetLineDash(cx,0,d,2);ink(HEX(0x7a5937,.45),1.8);CGContextStrokeEllipseInRect(cx,CGRectMake(c-46,YY(776)-20,92,40));CGContextRestoreGState(cx);text(@"空",c,783,KAI,20,SEPIA,C_);continue;}
        real(@"goods",id,c,798,100,94,0,1);fit(zh(s->goods[k].name),c,830,KAI,20,INK,C_,118);      // 名字底下不写数：那一格记的是进价，不是几件，原函数 11e0f0 只画货（内测 某位玩家：地方舰队买的货进价记 0，写成“鱼肉 0”像空舱）
        
    }
    if(!s->cargo)text(@"没有货舱",m,776,KAI,22,SEPIA,C_);
    static int told=-1;if(told<0)told=getenv("SHEET_LOG")!=NULL;if(told){fprintf(stderr,"SHEET 船 %d 水手 %d/%d 耐久 %d/%d 炮 %d×%d 水 %d 粮 %d 货舱 %d：",s->id,s->crew,s->cap,s->dur,s->durMax,s->gun,s->gunCount,s->water,s->food,s->cargo);for(int k=0;k<s->cargo;k++)fprintf(stderr," %d",s->goods[k].id);fputc('\n',stderr);}      // 走查用
}
static void fleetStage(LBFleet *f){                        // 整支舰队停成雁阵：旗舰在前，其余依次退远
    static const short P[10][3]={{596,872,520},{226,752,330},{968,758,330},{396,604,214},{800,608,214},{110,592,176},{1086,596,176},{262,524,136},{596,520,136},{940,526,136}};onStage(596,paperLeft(PG));scene(@"bay");int n=MIN(10,f->ships);strangers=!f->mine;
    for(int k=n-1;k>=0;k--){const short *p=P[k];moored(f->ship[k].type,p[0],p[1],p[2],p[2]*.9,(872-p[1])/352.);}
    strangers=0;offStage();
}
static void fleetSheet(LBFleet *f,int i,int n){
    vellum9(PG);CGFloat x=PA,x2=PB;if(f->bust>=0){CGRect q=CGRectMake(x,132,116,116);faceOf(f->bust,q);}CGFloat a=f->bust>=0?x+138:x;
    fit(zh(f->name),a,176,BRUSH,44,INK,L_,x2-a-(n>1?90:0));if(n>1)of(i,n);text(@"提督",a,214,KAI,21,SEPIA,L_);fit(zh(f->leaderName),a+54,214,KAI,24,INK,L_,x2-a-60);text(@"位置",a,246,KAI,21,SEPIA,L_);fit(zh(f->where),a+54,246,KAI,24,INK,L_,x2-a-60);
    int crew=0,cap=0;for(int k=0;k<f->ships&&k<10;k++){crew+=f->ship[k].crew;cap+=f->ship[k].cap;}entry(@"船只",F(@"%d 艘",f->ships),x,(x+x2)/2-18,300,INK);entry(@"水手",F(@"%d / %d",crew,cap),(x+x2)/2+18,x2,300,INK);
    head(@"船队",x,360,x2);CGFloat h=f->ships>5?58:phone?100:74;const int one=phone&&f->ships>5;   // 手机上船多时船名、船型写在一行
    for(int k=0;k<f->ships&&k<10;k++){CGFloat y=378+k*h;__typeof__(f->ship[0]) *q=&f->ship[k];hullOf(q->type,q->name,CGRectMake(x,y+2,h+8,h-8));if(one){CGFloat w=fit(zh(q->name),x+h+22,y+h/2+8,KAI,23,INK,L_,120);fit(zh(q->typeName),x+h+34+w,y+h/2+8,KAI,17,SEPIA,L_,236-w);}else{fit(zh(q->name),x+h+22,y+h/2-3,KAI,23,INK,L_,210);fit(zh(q->typeName),x+h+22,y+h/2+(phone?32:20),KAI,17,SEPIA,L_,230);}
        meter(x+330,y+h/2-4,130,9,q->durMax?(CGFloat)q->dur/q->durMax:0,0,q->dur*3<q->durMax?WINE:HEX(0x9b6d2c,1),HEX(0x5b3a1e,.2));CGFloat w=text(F(@"%d",q->crew),x2,y+h/2+6,NUM,23,INK,R_);text(@"水手",x2-w-8,y+h/2+5,KAI,18,SEPIA,R_);rule(x,y+h-2,x2,y+h-2,HEX(0x8a6030,.2),1);}
}
// ---- 四页 ----
static LBPerson *(^const aboard)(int)=^LBPerson*(int i){return &lb.people[i];};
static NSString *crewNote;                                 // 纸底下那一句，挑人的页自己写；不写的，换不了装备的人写怎样才能换
static void drawCrew(void){
    if(!lb.nPeople)return;LBPerson *p=&lb.people[sel[CREW]];
    if(mode==PICK_ITEM){
        int prev[10];const int *n=NULL;if(nCand){lb_preview(p->id,slot,cand[pick],prev);n=prev;}velvetFor=p;velvet(nCand,pick,&pickTop,^LBItem*(int i){return itemOf(cand[i]);},HIT_PICK);velvetFor=NULL;onPaper(PG);crewSheet(p,n,nCand?itemOf(cand[pick]):NULL);offPaper();return;
    }
    crewStage(sel[CREW],lb.nPeople,aboard);gear(p,1);NSString *note=crewNote?crewNote:p->fleet>=0?cantChange(p):nil;onPaper(PG);stayed(F(@"人%d%@",p->id,note?note:@""),^{crewSheet(p,NULL,NULL);of(sel[CREW],lb.nPeople);if(note)fit(note,PA,936,KAI,23,WINE,L_,PB-PA);});offPaper();
}
static void drawShips(void){
    if(!lb.nShips){onStage(960,canvas.w);scene(@"bay");caption(@"手上没有船",960,560,44,C_);offStage();return;}
    static NSString *const G[3]={@"随行",@"船坞",@"拖航"};LBShip *s=&lb.ships[sel[SHIPS]];
    bayStage(1,sel[SHIPS],lb.nShips,^LBShip*(int i){return &lb.ships[i];},^NSString*(int i){return G[lb.ships[i].group];});
    onPaper(PG);stayed(F(@"船%d",sel[SHIPS]),^{shipSheet(s,F(@"%@%@",zh(s->typeName),s->group==1?F(@"　停在%@船坞",zh(s->where)):s->group==2?@"　拖航中":@""),sel[SHIPS],lb.nShips);});offPaper();
}
static void drawFleets(void){
    if(!lb.nFleets)return;LBFleet *f=&lb.fleets[sel[FLEETS]];fleetStage(f);onPaper(PG);fleetSheet(f,sel[FLEETS],lb.nFleets);offPaper();rail(960);
    int k=phone?3:5;pin(EDGE_BOTTOM|EDGE_LEFT,CGRectMake(48,1006,218*k-10,60));int t=top[FLEETS]=keep(sel[FLEETS],top[FLEETS],lb.nFleets,k);for(int i=t;i<lb.nFleets&&i<t+k;i++){LBFleet *q=&lb.fleets[i];CGFloat x=48+(i-t)*218;int on=i==sel[FLEETS];CGRect r=CGRectMake(x,1006,208,60);slip(r,on);fit(zh(q->name),x+104,1034,KAI,22,on?WINE:INK,C_,190);fit(F(@"%@　%d 艘",zh(q->where),q->ships),x+104,1056,KAI,16,SEPIA,C_,190);spot(r,HIT_ROW,i);}
    unpin();
}
static int mineN(void){int n=0;while(n<lb.nShips&&!lb.ships[n].group)n++;return n;}      // 随行的船，都排在最前头。原版选船也只列这几条
static NSString *shipCalled(LBShip *s){return zh(*s->name?s->name:s->typeName);}
static void drawMount(LBItem *q){                          // 装到哪条船：左边是随行的船，右边写清装上会怎样
    const int n=mineN();LBShip *s=&lb.ships[pick];const int was=s->figure!=NOITEM;NSString *on=shipCalled(s);
    bayStage(1,pick,n,^LBShip*(int i){return &lb.ships[i];},^NSString*(int i){return lb.ships[i].figure!=NOITEM?zh(lb.ships[i].figureName):@"没装船首像";});
    onPaper(PG);CGFloat y=itemSheet(q);entry(@"装到",on,PA,PB,y,INK);y+=46;entry(@"船上原有",was?zh(s->figureName):@"没装",PA,PB,y,was?INK:SEPIA);y+=26;
    if(was)y=para(F(s->figure==LB_DEMON?@"%@上的「%@」换下来就毁了。":@"%@上的「%@」换下来，收回仓库。",on,zh(s->figureName)),PA,y,PB-PA,120,23,34,s->figure==LB_DEMON?WINE:HEX(0x4a2f1a,1))+10;
    if(q->id==LB_DEMON)y=para(@"装上就取不下来，硬拆它就毁了。",PA,y,PB-PA,70,23,34,WINE),y=para(@"装着它的船，船厂不肯改造。",PA,y,PB-PA,70,23,34,WINE)+10;
    para(zh(q->text),PA,y,PB-PA,952-y,21,32,HEX(0x4a2f1a,1));offPaper();
}
// 宝物的六类，照原窗口的分法。买卖宝物、挑宝物和日志这一页共用：一排签，手机上另起一行，没有的那一类暗着、点不动
static int gdKind(int k){return k==2?1:k==3?2:k==4?3:k==1||k==5?4:k==0||k==7?5:6;}
static void sortRow(const LBItem *v,int all,int at,int base,CGFloat x,CGFloat y){
    static NSString *const T[7]={@"全部",@"武器",@"防具",@"装备品",@"航海用具",@"其他",@"地图和证"};CGFloat all_=0;for(int i=0;i<7;i++)all_+=widthOf(T[i],KAI,24)+26;
    if(phone){const CGFloat X=MAX(44*Z,canvas.left),k=MIN(Z,(paperL-14*Z-X)/all_);put(k,X-MX-x*k,(98+28)*Z-MY-(y+28)*k);}else pin(EDGE_TOP|EDGE_LEFT,CGRectMake(x,y,620,56));lift(1,6,.95);      // 手机上从返回底下写起；窄屏整排收小，不伸到纸底下
    
    for(int i=0;i<7;i++){int n=0;for(int k=0;k<all;k++)n+=!i||gdKind(v[k].kind)==i;const int on=i==at;const CGFloat w=text(T[i],x,y+36,KAI,24,on?GILT:n?HEX(0xf2e4c0,.92):fade(HEX(0xf2e4c0,1),.35),L_);if(on)rule(x,y+48,x+w,y+48,GILT,2.4);if(n)spot(CGRectMake(x-10,y,w+20,56),HIT_TAB,base+i);x+=w+26;}unpin();
}
// 日志的宝物页按类看（内测 某位玩家）：gsList 是这一类在 lb.items 里的第几件，手上选着的仍记在 sel[GOODS]
enum{SORT_HIT=20};static int gsTab,gsN,gsList[LB_ITEMS+8];
static int gsAt(void){for(int i=0;i<gsN;i++)if(gsList[i]==sel[GOODS])return i;return 0;}
static void gsFill(void){                                    // 这一类没有了（交了、毁了）就回到全部；手上选着的不在这一类，换成头一件
    for(int go=0;go<2;go++){gsN=0;for(int i=0;i<lb.nItems;i++)if(!gsTab||gdKind(lb.items[i].kind)==gsTab)gsList[gsN++]=i;if(gsN||!gsTab)break;gsTab=0;}if(gsN)sel[GOODS]=gsList[gsAt()];
}
static void gsTurn(int d){const int o=gsTab;for(int k=0;k<7;k++){gsTab=(gsTab+7+d)%7;int n=0;for(int i=0;i<lb.nItems;i++)n+=!gsTab||gdKind(lb.items[i].kind)==gsTab;if(n)break;}if(o!=gsTab){gsFill();sel[GOODS]=gsList[0];top[GOODS]=0;dirty=1;lb_sound(SE_PAGE);}}
static void gsPick(int k){if(k!=gsTab){gsTab=k;gsFill();sel[GOODS]=gsList[0];top[GOODS]=0;dirty=1;lb_sound(SE_PAGE);}}
static void gsStep(int d){int at=gsAt();const int o=at;at=MAX(0,MIN(gsN-1,at+d));if(at!=o){sel[GOODS]=gsList[at];dirty=1;lb_sound(SE_MOVE);}}
static void drawGoods(void){
    gsFill();
    if(!lb.nItems){onStage(590,paperLeft(PG));scene(@"drawer");text(@"还没有宝物",590,520,KAI,34,HEX(0xf2e4c0,1),C_);{const Ink c=HEX(0xf2e4c0,.8);if(phone)text(@"在市场淘货、寻访遗迹、",590,580,KAI,22,c,C_),text(@"完成委托，都可能得到",590,626,KAI,22,c,C_);else text(@"在市场淘货、寻访遗迹、完成委托，都可能得到宝物",590,570,KAI,22,c,C_);}offStage();onPaper(PG);vellum9(PG);text(@"宝物会记在这一页",(PA+PB)/2,560,KAI,24,SEPIA,C_);offPaper();return;}
    LBItem *q=&lb.items[sel[GOODS]];if(mode==PICK_SHIP){drawMount(q);return;}
    if(mode==PICK_PERSON){                                 // 交给谁：回到船长桌，看各人拿到以后的本事
        LBPerson *p=&lb.people[pick];int k=lb_slot_for(p->id,q->id),v[10],full=0;if(k==6){k=q->kind==2?0:q->kind==3?1:-1;full=k<0;}int ok=lb_can_change(p->id);if(ok&&k>=0)lb_preview(p->id,k,q->id,v);
        crewStage(pick,lb.nPeople,aboard);gear(p,0);const int *u=ok&&k>=0?v:NULL;onPaper(PG);stayed(F(@"给%d",p->id),^{crewSheet(p,u,NULL);of(pick,lb.nPeople);});offPaper();
        if(!toast)word(!ok?cantChange(p):full?F(@"%@ 的饰品格满了，要先选换下哪一件",zh(p->name)):F(@"把「%@」%@交给%@",zh(q->name),effect(q).length?F(@"（%@）",effect(q)):@"",zh(p->name)));return;
    }
    velvetDrop=phone?0:24;velvet(gsN,gsAt(),&top[GOODS],^LBItem*(int i){return &lb.items[gsList[i]];},HIT_ROW);velvetDrop=0;sortRow(lb.items,lb.nItems,gsTab,SORT_HIT,62,94);
    static int told=-1;if(told<0)told=getenv("HIT_LOG")!=NULL;if(told)fprintf(stderr,"GOODSORT 类=%d 件=%d 第=%d 号=%d 归=%d 带队=%d\n",gsTab,gsN,gsAt(),q->id,gdKind(q->kind),*q->fleet!=0);      // 走查用
    onPaper(PG);CGFloat y=itemSheet(q);if(q->id>=LB_HEIR){y=para(U(gem_says(q->id-LB_HEIR,q->bonus)),PA,y,PB-PA,300,25,38,LEAF)+24;entry(@"存放",zh(q->holder),PA,PB,y,INK);y+=26;para(zh(q->text),PA,y,PB-PA,952-y,21,32,HEX(0x4a2f1a,1));offPaper();return;}      // 赌场赢来的：只给看，管什么用、放在哪、哪来的
    y=itemFacts(q,PA,PB,y);
    entry(q->ship>=0?@"装在":@"存放",q->owner>=0||*q->holder?zh(q->holder):@"仓库",PA,PB,y,INK);y+=46;if(*q->fleet){entry(q->ship>=0?@"船编在":@"带着舰队",zh(q->fleet),PA,PB,y,INK);y+=46;}else if(*q->dock){entry(@"船停在",F(@"%@的船坞",zh(q->dock)),PA,PB,y,INK);y+=46;}if(q->id==lb.owed){entry(@"委托",F(@"要交给%@的行会",zh(lb.owedTo)),PA,PB,y,WINE);y+=46;}entry(@"估价",num(q->value),PA,PB,y,INK);y+=26;if(q->id==LB_DEMON&&q->ship>=0)y=para(F(@"这尊像拆下来就毁了。拆掉它，%@才能再进船厂改造。",zh(q->holder)),PA,y,PB-PA,140,23,34,WINE)+14;if(*q->fleet||*q->dock)y=para(q->ship<0?F(@"%@领着%@在外，东西带在身上。解散这支舰队，才能收回来换给别人。",zh(q->holder),zh(q->fleet)):farFigure(q),PA,y,PB-PA,140,23,34,WINE)+14;para(zh(q->text),PA,y,PB-PA,952-y,21,32,HEX(0x4a2f1a,1));offPaper();
}
