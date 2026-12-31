// 选主角：七个人站在世界海图上各自的家乡，点谁就推近到他那座城，展开一张航海证书（小传、可改的三项、火漆＝启程）。
// 素材在 art/hero/，由 界面/选人/ 出；家乡坐标由 界面/选人/图准.py 按真实经纬度算出，改海图要一起改。
typedef struct{float x,y;const char *home;float tx,ty;const char *port;int ship;const char *type,*name;int gold;}HrSeat;   // 家乡在海图上的位置；启程处、船、本钱都是开场剧情走完、玩家真正接手那一刻的实况（qa/seed.c 的 LB_LOOK 读的）：伍丁剧情里得了十万，蒂雅被洗劫一空，杏太郎漂在北纬 13 东经 118
static const HrSeat HR[7]={
    {603,620,"里斯本",0,0,"里斯本",1,"小型三角帆船","卡鲁提拉",30000},{974,382,"斯德哥尔摩",0,0,"斯德哥尔摩",11,"中型大桅横方形帆船","维斯泰洛斯",45000},{797,470,"阿姆斯特丹",0,0,"阿姆斯特丹",1,"小型三角帆船","阿伦海姆",35000},
    {1552,704,"杭州",0,0,"杭州",28,"中国帆船","春申",40000},{1703,677,"九州丰后",1548,800,"吕宋外海",3,"中型双桅三角帆船","埃斯佩兰莎",30000},{1201,701,"巴士拉",0,0,"巴士拉",26,"巨型阿拉伯船","安娜希莉雅",170000},{230,940,"印加故地",202,820,"波托韦洛",3,"中型双桅三角帆船","拉乌卡",0}};
static const struct{short fx,fy,w,h,l,W,H;}HRM[7]={{81,401,164,400,30,472,486},{103,331,124,330,30,388,406},{129,346,152,345,30,425,423},{156,406,199,405,30,510,491},{118,393,159,392,30,462,476},{142,411,165,410,30,479,497},{166,456,199,455,30,541,548}};   // 小人图：脚点、身宽高、左边距、图宽高（合.py 打印）
static const uint8_t HRback[7]={1,2,0,4,5,3,6},HRway[7]={6,0,2,1,5,3,4};   // 从远到近的画法次序；从西到东的走法次序
enum{HR_MAP,HR_DEED,HR_ARTS};static const CGFloat HRZ=1.9;
static LBHeroes *hr;static int hrF,hrAt,hrGo,hrPen;static uint64_t hrHold;        // hrF：证书上的光标 0 火漆 1 姓名 2 势力名 3 生日；hrPen：正在证书上写哪一栏，2 姓名 3 势力名
static int hrPos(int h){for(int i=0;i<7;i++)if(HRway[i]==h)return i;return 0;}
static const CGRect HRP={{828,50},{1050,886}};              // 证书
#define HRK (phone?1.1:1)
static CGAffineTransform hrStage(int deed){return deed?stageFor(430,paperLeftBy(HRP,HRK),1,0):stageFor(960,canvas.w,1760,0);}   // 两页的海图各怎么铺；推近时要让两页对得上
static CGPoint hrCam(int h){                               // 推近后家乡落在画面哪里：尽量在人的脚下，海图不许露边
    const CGAffineTransform t=hrStage(1);const CGFloat l=MIN(0,-t.tx/t.a),r=MAX(1920,(canvas.w-t.tx)/t.a),u=MIN(0,-t.ty/t.a),d=MAX(1080,(canvas.h-t.ty)/t.a);
    CGFloat ox=MAX(r-1920*HRZ,MIN(l,430-HR[h].x*HRZ)),oy=MAX(d-1080*HRZ,MIN(u,800-HR[h].y*HRZ));return CGPointMake(ox+HR[h].x*HRZ,oy+HR[h].y*HRZ);
}
// ---- 海图 ----
static void hrMan(int h){const typeof(HRM[0]) *m=&HRM[h];image(art(F(@"hero/m%d.png",h)),CGRectMake(round(HR[h].x)-m->fx,round(HR[h].y)-m->fy,m->W,m->H));}
static void hrPlate(int h){
    int on=h==hr->at;static const signed char S[7]={0,0,0,-16,10,0,0};CGFloat x=HR[h].x+S[h],y=HR[h].y+12,w=MAX(146,widthOf(U(HR[h].home),KAI,19)+44);CGRect r=CGRectMake(round(x-w/2),round(y),round(w),phone?78:66);plate(r,on);
    NSString *n=zh(hr->h[h].first);CGFloat z=28;while(z>16&&widthOf(n,BRUSH,z)>w-34)z-=.5;spaced(n,x,y+31,z,1.5,inkOn(on));text(U(HR[h].home),x,y+(phone?61:53),KAI,19,on?HEX(0x6d3a1c,1):SEPIA,C_);
}
static void hrRoute(int h){                                // 家乡不是启程港的两位：一道朱线引到启程处；波托韦洛正在蒂雅身后，小签挪到身侧
    const HrSeat *s=&HR[h];if(!s->tx)return;CGPoint a={s->x,s->y},b={s->tx,s->ty},m=h==4?CGPointMake(1690,770):CGPointMake(120,870);
    CGContextSaveGState(cx);CGFloat d[2]={9,7};for(int k=0;k<2;k++){CGContextBeginPath(cx);CGContextMoveToPoint(cx,a.x,a.y);CGContextAddQuadCurveToPoint(cx,m.x,m.y,b.x,b.y);if(h==6)CGContextAddLineToPoint(cx,316,b.y);CGContextSetLineCap(cx,kCGLineCapRound);if(k){CGContextSetLineDash(cx,0,d,2);ink(WINE,3);}else ink(HEX(0xffeec4,.55),6);CGContextStrokePath(cx);}CGContextRestoreGState(cx);
    box(CGRectMake(b.x-9,b.y-9,18,18),9,HEX(0xffeec4,1));box(CGRectMake(b.x-6,b.y-6,12,12),6,WINE);
    NSString *t=F(@"从%@启程",U(s->port));CGFloat w=widthOf(t,KAI,20)+28,x=h==4?b.x-w/2:314;CGRect r=CGRectMake(x,h==4?b.y+14:b.y-17,w,34);CGContextSaveGState(cx);lift(2,8,.5);box(r,4,HEX(0xf8e8c0,.97));CGContextRestoreGState(cx);rim(r,4,WINE,1.4);text(t,CGRectGetMidX(r),r.origin.y+24,KAI,20,INK,C_);
}
static void hrMap(void){
    onStageIn(960,canvas.w,1760,0);backdrop(@"hero/map",^{spread(art(@"hero/map.jpg"));});int at=hr->at;
    for(int i=0;i<7;i++){int h=HRback[i];if(h!=at){hrMan(h);}}
    CGPoint c={HR[at].x,HR[at].y-HRM[at].h*.5};hrGlow(c,HRM[at].h*.55,1000,HEX(0x1d0f06,0),HEX(0x1d0f06,.27));
    for(int i=0;i<7;i++)if(HRback[i]!=at)hrPlate(HRback[i]);
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,HR[at].x,HR[at].y);CGContextScaleCTM(cx,1,.26);hrGlow(CGPointZero,20,150,HEX(0xffe7a6,.75),HEX(0xffe7a6,0));CGContextRestoreGState(cx);
    hrRoute(at);CGContextSaveGState(cx);CGContextTranslateCTM(cx,c.x,c.y);CGContextScaleCTM(cx,.62,1);hrGlow(CGPointZero,30,HRM[at].h*.62,HEX(0xfff0bd,.62),HEX(0xfff0bd,0));CGContextRestoreGState(cx);CGContextSaveGState(cx);{CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGFloat v[4]={1,.88,.56,.95};CGColorRef g=CGColorCreate(s,v);CGContextSetShadowWithColor(cx,CGSizeZero,26*dens,g);CGColorRelease(g);CGColorSpaceRelease(s);}hrMan(at);CGContextRestoreGState(cx);hrMan(at);hrPlate(at);
    for(int i=0;i<7;i++){int h=HRback[i];const typeof(HRM[0]) *m=&HRM[h];spot(CGRectMake(HR[h].x-m->w*.42,HR[h].y-m->h,m->w*.84,m->h+80),HIT_ROW,h);}
    offStage();pin(EDGE_TOP|EDGE_LEFT,CGRectMake(60,30,400,110));for(int k=0;k<2;k++)text(@"主角选择",66,k?98:99.6,BRUSH,66,k?INK:HEX(0xfff0c4,.9),L_);text(@"七位主角，各从自己的家乡出发",70,136,KAI,24,HEX(0x5b3a1e,1),L_);unpin();
    pin(EDGE_BOTTOM,CGRectMake(0,0,1920,1080));toEdge(956,HEX(0x120803,0),HEX(0x120803,.78));unpin();
    NSString *say_=[zh(hr->h[at].quip) stringByReplacingOccurrencesOfString:@"\n" withString:@""];const CGRect w=CGRectMake(430,1022,widthOf(zh(hr->h[at].first),BRUSH,30)+20+widthOf(say_,KAI,26),50);
    if(phone)pinTo(EDGE_TOP|EDGE_RIGHT,w,Z,24,18);else pinTo(EDGE_BOTTOM|EDGE_LEFT,w,Z,430,8);CGFloat q=430;   // 手机上底下要让给蒂雅的名牌，这句话写到右上角
    q+=text(zh(hr->h[at].first),q,1052,BRUSH,30,phone?WINE:GILT,L_)+20;text(say_,q,1052,KAI,26,phone?INK:CREAM,L_);unpin();
    CGFloat x=1868;KEY(@"B",@"返回",B_)KEY(@"A",@"展开小传",A_)
}
// ---- 航海证书 ----
static CGRect hrField(int i){return i==1?CGRectMake(926,662,606,74):i==2?CGRectMake(926,784,294,74):CGRectMake(1238,784,294,74);}
static const CGRect HRS={{1586,650},{220,279}};
static void hrShade(int h){                                // 推近后的海图：和海图页同一张图、同一个落点，转场时严丝合缝
    const CGAffineTransform t=hrStage(1);put(t.a,t.tx-MX,t.ty-MY);CGPoint c=hrCam(h);CGFloat ox=c.x-HR[h].x*HRZ,oy=c.y-HR[h].y*HRZ;image(art(@"hero/map2.jpg"),CGRectMake(ox,oy,1920*HRZ,1080*HRZ));
    hrGlow(CGPointMake(470,430),240,1250,HEX(0x2a1508,.10),HEX(0x1d0f06,.74));toEdge(760,HEX(0x120803,0),HEX(0x120803,.62));offStage();
}
static void hrBust(int h){
    CGImageRef m=art(F(@"hero/b%d.webp",h));if(!m)return;CGFloat w=876,H=w*CGImageGetHeight(m)/CGImageGetWidth(m);const CGFloat low=canvas.h-1080,hat=h==2&&byTouch()?MAX(0,MAX(tagY*Z,canvas.top)+tagH*Z+10-low-102):0;put(1,10-MX,low+hat-MY);      // 丽璐的帽顶在 102：返回键压得到，就往下让
    CGContextClipToRect(cx,CGRectMake(-10,-400,910,1480));CGContextBeginTransparencyLayer(cx,NULL);image(m,CGRectMake(-10,40,w,H));   // 立绘左、下两边是切断的，贴死屏幕的边，不让刘海和手势条；右边藏在证书下面，露出的一小条渐隐
    CGContextSetBlendMode(cx,kCGBlendModeDestinationIn);CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGFloat v[8]={0,0,0,1,0,0,0,0};CGGradientRef g=CGGradientCreateWithColorComponents(s,v,NULL,2);CGContextDrawLinearGradient(cx,g,CGPointMake(780,0),CGPointMake(864,0),kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);if(h==2){CGContextClipToRect(cx,YR(CGRectMake(-10,40,126,150)));CGContextDrawLinearGradient(cx,g,CGPointMake(0,YY(130)),CGPointMake(0,YY(44)),kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);}      // 她的羽毛梢在图的上沿是切断的，淡出去
    CGGradientRelease(g);CGColorSpaceRelease(s);CGContextEndTransparencyLayer(cx);unpin();pin(EDGE_BOTTOM,CGRectMake(0,0,1920,1080));toEdge(900,HEX(0x120803,0),HEX(0x120803,.86));unpin();
}
static void hrPaper(void){onPaperBy(HRP,HRK);CGContextSaveGState(cx);lift(14,44,.7);image(art(@"hero/deed.png"),HRP);CGContextRestoreGState(cx);}
static void hrOrn(CGFloat x,CGFloat y,CGFloat x2){CGFloat m=(x+x2)/2;rule(x,y,m-16,y,HEX(0x6f5a34,.55),1.2);rule(m+16,y,x2,y,HEX(0x6f5a34,.55),1.2);CGContextSaveGState(cx);CGContextTranslateCTM(cx,m,y);CGContextRotateCTM(cx,M_PI_4);box(CGRectMake(-4.5,-4.5,9,9),0,HEX(0x4f6a55,1));CGContextRestoreGState(cx);}
static void hrSeal(int on,NSString *what,int ready){
    if(on){CGPoint c={CGRectGetMidX(HRS),HRS.origin.y+108};hrGlow(c,70,150,HEX(0xffd98a,.85),HEX(0xffd98a,0));}
    CGContextSaveGState(cx);if(!ready)CGContextSetAlpha(cx,.42);lift(6,14,.55);image(art(@"hero/seal.png"),HRS);CGContextRestoreGState(cx);
    CGFloat z=34,x=CGRectGetMidX(HRS)-(widthOf(what,BRUSH,z)+lead(40))/2;knob(@"X",x+14,HRS.origin.y-26);text(what,x+lead(40),HRS.origin.y-15,BRUSH,z,ready?WINE:fade(SEPIA,.7),L_);spot(CGRectMake(HRS.origin.x-20,HRS.origin.y-54,HRS.size.width+40,HRS.size.height+60),HIT_KEY,X_);
}
static void hrTurn(void){                                  // 左右两边的人名：证书不用合上就能翻到下一位。左边按最长的名字留位，箭头不跟着挪，同一处能一直点下去
    pin(EDGE_BOTTOM|EDGE_LEFT,CGRectMake(40,1014,700,60));int p=hrPos(hr->at);CGFloat x=66;knob(@"L",x,1045);x+=26;text(zh(hr->h[HRway[(p+6)%7]].first),x,1052,KAI,23,CREAM,L_);CGFloat w=0;for(int i=0;i<7;i++)w=MAX(w,widthOf(zh(hr->h[i].first),KAI,23));x+=w+44;knob(@"R",x,1045);x+=26;x+=text(zh(hr->h[HRway[(p+1)%7]].first),x,1052,KAI,23,CREAM,L_);
    const CGFloat m=66+26+w+22;spot(CGRectMake(40,1014,m-40,60),HIT_KEY,TL);spot(CGRectMake(m,1014,x-m+20,60),HIT_KEY,TR);unpin();
}
static void hrDeed(void){
    int at=hr->at;LBHero *h=&hr->h[at];const HrSeat *s=&HR[at];hrShade(at);hrBust(at);hrPaper();CGFloat x=926,x2=1782;
    NSString *quip=[zh(h->quip) stringByReplacingOccurrencesOfString:@"\n" withString:@""];fit(zh(h->first),x-2,206,BRUSH,88,INK,L_,MIN(460,x2-x-widthOf(quip,KAI,24)-26));CGFloat w=text(U(s->home),1736,164,BRUSH,38,HEX(0x44614f,1),R_);text(@"生于",1736-w-12,162,KAI,22,SEPIA,R_);
    text(quip,x2,208,KAI,24,WINE,R_);hrOrn(x,232,x2);
    para([zh(h->about) stringByReplacingOccurrencesOfString:@"\n" withString:@""],x,248,x2-x,150,28,45,INK);
    box(CGRectMake(x,408,x2-x,190),0,HEX(0x8a6a3a,.13));rule(x,408,x2,408,HEX(0x6f5a34,.4),1);rule(x,598,x2,598,HEX(0x6f5a34,.4),1);
    CGContextSaveGState(cx);lift(3,8,.45);inside(art(F(@"ship/%02d.png",s->ship)),CGRectMake(x+18,412,250,180));CGContextRestoreGState(cx);
    CGFloat a=x+300;text(@"从",a,466,KAI,25,SEPIA,L_);CGFloat b=a+34+text(U(s->port),a+34,467,BRUSH,40,INK,L_)+10;text(@"启程",b,466,KAI,25,SEPIA,L_);
    b=a+text(U(s->name),a,519,KAI,29,INK,L_)+16;text(U(s->type),b,518,KAI,23,SEPIA,L_);coin(a+13,559,12);text(num(s->gold),a+36,569,NUM,30,INK,L_);
    NSString *full=F(@"%@%@%@%@%@",zh(h->first),*h->mid?@"·":@"",zh(h->mid),*h->last?@"·":@"",zh(h->last));NSString *K[3]={@"姓名",@"势力名",@"生日"},*V[3]={full,zh(h->house),F(@"%d 月 %d 日",h->month+1,h->day+1)};
    for(int i=1;i<4;i++){if(hrPen==i+1)continue;CGRect r=hrField(i);int on=hrF==i;hrGroove(r,on);spot(CGRectInset(r,-4,-10),HIT_TAB,i);CGFloat l=r.origin.x+4;l+=text(K[i-1],l,r.origin.y-12,KAI,21,on?WINE:SEPIA,L_);if(on)text(by(@"A",@"改"),CGRectGetMaxX(r)-4,r.origin.y-12,KAI,20,WINE,R_);
        CGFloat e=r.origin.x+22,o=20;if(i==3){image(art(F(@"zodiac/%02d.png",h->sign)),CGRectMake(e,r.origin.y+18,38,38));e+=50;o=text(zh(h->signName),CGRectGetMaxX(r)-20,r.origin.y+47,KAI,21,SEPIA,R_)+34;}fit(V[i-1],e,r.origin.y+48,KAI,30,on?WINE:INK,L_,CGRectGetMaxX(r)-e-o);}
    if(!(hrPen&&byTouch()))hrSeal(!hrF,@"从此启程",1);offPaper();hrTurn();      // 手指写名字的时候印先收起来，原地是“写好了”（names.h）
    if(hrPen)return;CGFloat x3=1868;{CGFloat x=x3;KEY(@"B",@"回海图",B_)KEY(@"A",hrF?@"改这一项":@"盖印启程",A_)}
}
// ---- 三样擅长：只有拉斐尔要选，原来是连弹三次菜单，现在一页点选 ----
static CGRect hrArt(int i){return CGRectMake(926+i%2*312,384+i/2*96,294,76);}
static int hrHas(int i){for(int k=0;k<hr->nArts;k++)if(hr->arts[k]==i)return k+1;return 0;}
static void hrToggle(int i){int k=hrHas(i);if(k){for(k--;k+1<hr->nArts;k++)hr->arts[k]=hr->arts[k+1];hr->nArts--;lb_sound(SE_BACK);}else if(hr->nArts<3){hr->arts[hr->nArts++]=i;lb_sound(SE_OK);}else lb_sound(SE_BACK);dirty=1;}
static void hrArts(void){
    int at=hr->at;hrShade(at);hrBust(at);hrPaper();CGFloat x=926,x2=1782;fit(zh(hr->h[at].first),x-2,206,BRUSH,88,INK,L_,460);text(F(@"%d / 3",hr->nArts),1736,200,NUM,46,hr->nArts==3?WINE:SEPIA,R_);hrOrn(x,232,x2);
    text(@"请选择３种熟练的技能",x,300,BRUSH,42,INK,L_);text(@"选满三样才能盖印",x,342,KAI,23,SEPIA,L_);
    for(int i=0;i<10;i++){CGRect r=hrArt(i);int on=hrAt==i,k=hrHas(i);if(k)box(r,0,HEX(0xb3392a,.13));hrGroove(r,on);text(zh(hr->artName[i]),r.origin.x+26,r.origin.y+51,KAI,31,k?WINE:INK,L_);if(k)seal(CGRectGetMaxX(r)-36,r.origin.y+39,38);spot(CGRectInset(r,-4,-8),HIT_SLOT,i);}
    hrSeal(hr->nArts==3,@"从此启程",hr->nArts==3);offPaper();CGFloat x3=1868;{CGFloat x=x3;KEY(@"B",@"回证书",B_)KEY(@"A",hrHas(hrAt)?@"不选这样":@"选这样",A_)}
}
static void heroNow(void){if(hr->view==HR_MAP)hrMap();else if(hr->view==HR_DEED)hrDeed();else hrArts();}
// ---- 走页 ----
extern float lbCam[5];extern _Atomic int lbCamAt;          // 推近：倍数、旧页落点、新页落点，由呈现端每帧算
static void hrOpen(int v){
    if(v!=hr->view&&(v==HR_MAP||hr->view==HR_MAP)){const CGAffineTransform m=hrStage(0),n=hrStage(1);const CGPoint a=upon(m,CGPointMake(HR[hr->at].x,HR[hr->at].y)),b=upon(n,hrCam(hr->at));const float z=HRZ*n.a/m.a;int in=v!=HR_MAP;lbCam[0]=in?z:1/z;lbCam[1]=in?a.x:b.x;lbCam[2]=in?a.y:b.y;lbCam[3]=in?b.x:a.x;lbCam[4]=in?b.y:a.y;atomic_store(&lbCamAt,atomic_load(&lbPage)+1);}
    hr->view=v;hrF=0;hrHold=mach_absolute_time();dirty=1;lb_sound(v==HR_MAP?SE_BACK:SE_PAGE);
}
static void hrStep(int d){hr->at=HRway[(hrPos(hr->at)+d+7)%7];hrF=0;dirty=1;lb_sound(hr->view?SE_PAGE:SE_MOVE);}
static void hrDo(int f){lb_sound(SE_OK);if(f){hrGo=1+f;return;}if(!hr->at){hr->nArts=hrAt=0;hrOpen(HR_ARTS);}else hrGo=1;}   // f：0 启程 1–3 改那一项
static void hrPress(unsigned b){
    if(hr->view==HR_MAP){if(b&B_){lb_sound(SE_BACK);hrGo=-1;}else if(b&(A_|X_))hrOpen(HR_DEED);else if(b&(LEFT|TL|DOWN))hrStep(-1);else if(b&(RIGHT|TR|UP))hrStep(1);return;}
    if(hr->view==HR_DEED){
        if(b&B_)hrOpen(HR_MAP);else if(b&X_)hrDo(0);else if(b&A_)hrDo(hrF);else if(b&(LEFT|TL))hrStep(-1);else if(b&(RIGHT|TR))hrStep(1);else if(b&(UP|DOWN)){hrF=(hrF+(b&UP?3:1))%4;dirty=1;lb_sound(SE_MOVE);}return;}
    int o=hrAt;if(b&B_){hrOpen(HR_DEED);return;}if(b&X_){if(hr->nArts==3){lb_sound(SE_OK);hrGo=1;}else lb_sound(SE_BACK);return;}if(b&A_){hrToggle(hrAt);return;}
    if(b&(LEFT|RIGHT))hrAt^=1;if(b&UP&&hrAt>1)hrAt-=2;if(b&DOWN&&hrAt<8)hrAt+=2;if(o!=hrAt){dirty=1;lb_sound(SE_MOVE);}
}
static void hrTap(int w,int a){
    if(w==HIT_KEY)hrPress(a);else if(w==HIT_ROW){hr->at=a;hrOpen(HR_DEED);}else if(w==HIT_TAB){hrF=a;hrDo(a);}else if(w==HIT_SLOT){hrAt=a;hrToggle(a);}
}
int logbook_heroes(LBHeroes *q){                           // 与 page() 同样走帧；点人要连带转场，所以单独一份
    hr=q;hrGo=hrPen=0;hrHold=0;under=NULL;int k=0;NSString *old=toast;toast=nil;nHit=0;dirty=1;lb_pad();
    do{
        float x,y;unsigned b=lb_pad();static mach_timebase_info_data_t t;if(!t.denom)mach_timebase_info(&t);int busy=hrHold&&(mach_absolute_time()-hrHold)*t.numer/t.denom<420000000;   // 镜头还在走，先不收键，免得连按误启程
        @autoreleasepool{
            if(k&&b&&!busy)hrPress(b);
            if(k&&!hrGo&&tapOn(&x,&y)&&!busy)for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){hrTap(hit[i].what,hit[i].arg);break;}
            if(dirty&&!hrGo){dirty=0;painted(!k,^{surface();nHit=0;CGContextSaveGState(cx);heroNow();CGContextRestoreGState(cx);hand();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!hrGo&&turnOver());
    if(hrGo<2)atomic_store(&lbOpen,0);else if(hrGo==4)under=hrDeed;else hrPen=hrGo;toast=old;dirty=1;return MAX(0,hrGo);   // 改哪一项都在证书上改，不收页
}
