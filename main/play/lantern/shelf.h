// 航海日志第六页「收藏」：三座船模的架子、七宝、海怪、天下三十九处。没到手的只有影子；挑一格，右边纸上是它的样子和酒馆里听来的话。
// 由 pages.m 引入，跟在 page.h 后面。小图 art/legend/seen.webp、shade.webp 由 界面/终极/收藏.py 拼，船模由 界面/终极/船.py 装。
#include "../landmark/ruins.h"
enum{SH_SHIPS=0,SH_GOODS=3,SH_BEASTS=SH_GOODS+7,SH_PLACES=SH_BEASTS+4,SH_ALL=SH_PLACES+LAMP_PLACES,SH_ROW=10};
extern LampSeen lbSeen;                                    // 走过哪些地方，翻开日志时内核填
static int shPlace(int i){return i<15?i:i==15?15:i+1;}      // 第几处 → 小图上第几格（遗迹 1 号空着）
static int shOwn(int i){
    const LampBook *b=lamp_book();if(i<SH_GOODS)return b->ships>>(i+1)&1;if(i<SH_BEASTS)return b->bought>>(i-SH_GOODS)&1;if(i<SH_PLACES)return lbSeen.beasts>>(i-SH_BEASTS)&1;
    const int k=shPlace(i-SH_PLACES);return k<15?lbSeen.sights>>k&1:lbSeen.ruins>>(k-15)&1;
}
static const char *shName(int i){
    static const char *const B[4]={"怪鱼","大墨鱼","大鲨鱼","白鲸"};if(i<SH_GOODS)return LEGEND[i+1].name;if(i<SH_BEASTS)return GOOD[i-SH_GOODS].name;if(i<SH_PLACES)return B[i-SH_BEASTS];
    const int k=shPlace(i-SH_PLACES);return k<15?SIGHT[k].name:RUIN_NAME[k-15];
}
static int shHeard(int i,int *to){                          // 这一格跟哪几件闲话有关
    int n=0;if(i==0)to[n++]=HK_RETURN;else if(i==1)to[n++]=HK_DUTCH;else if(i==2)to[n++]=HK_BEAST,to[n++]=HK_KING;else if(i<SH_BEASTS)to[n++]=HK_GOOD+i-SH_GOODS,to[n++]=HK_LAMP;else if(i<SH_PLACES)to[n++]=HK_BEAST;
    else{const int k=shPlace(i-SH_PLACES);to[n++]=k<15?HK_SIGHT+k:HK_RUIN+k-15;}return n;
}
static void shInk(CGImageRef m,CGRect in,CGFloat a){        // 一件东西的影子。a 0 全黑 1 看清
    if(!m)return;in=YS(in);const CGFloat w=CGImageGetWidth(m),h=CGImageGetHeight(m),k=MIN(in.size.width/w,in.size.height/h);const CGRect z=CGRectMake(CGRectGetMidX(in)-w*k/2,CGRectGetMaxY(in)-h*k,w*k,h*k);
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,z.origin.x,CGRectGetMaxY(z));CGContextScaleCTM(cx,1,-1);const CGRect q=CGRectMake(0,0,z.size.width,z.size.height);if(a>0)CGContextDrawImage(cx,q,m);if(a<1){CGContextSetAlpha(cx,1-a);CGContextClipToMask(cx,q,m);fill(HEX(0x0d0805,1));CGContextFillRect(cx,q);}CGContextRestoreGState(cx);
}
static NSString *shModel(int i){return F(@"legend/%s.webp",LEGEND[i+1].art);}
static void shPic(int k,int own,CGRect r){r=YS(r);const CGFloat w=MIN(240,150*r.size.width/r.size.height);part(art(own?@"legend/seen.webp":@"legend/shade.webp"),CGRectMake(k%8*240+(240-w)/2,k/8*150,w,150),r);}      // 装满格子，多的裁两边，不挤扁
static void shTotals(int i,int *n,int *all){*n=i==0?lamp_count():i==1?lamp_places(&lbSeen):__builtin_popcount(lbSeen.beasts&15);*all=i==0?7:i==1?LAMP_PLACES:4;}
static void shNiche(int i,CGRect r,int on){                 // 一座船模的格子：暗木格，底下一盏灯照着
    const int own=shOwn(i);box(r,8,HEX(0x140b06,.90));CGContextSaveGState(cx);CGContextClipToRect(cx,YR(r));const CGPoint c=CGPointMake(CGRectGetMidX(r),r.origin.y+r.size.height*.44);hrGlow(c,10,own?230:200,own?HEX(0xc98d3e,.62):HEX(0xa98050,.62),HEX(0x140b06,0));CGContextRestoreGState(cx);
    CGContextSaveGState(cx);lift(0,own?14:0,own?.7:0);shInk(art(shModel(i)),CGRectMake(r.origin.x+20,r.origin.y+12,r.size.width-40,r.size.height-96),own);CGContextRestoreGState(cx);rim(r,8,on?GILT:HEX(0x9b7238,.55),on?3:1.4);
    int n,all;shTotals(i,&n,&all);static NSString *const T[3]={@"七宝",@"天下",@"海怪"};const CGFloat x=r.origin.x+20,x2=CGRectGetMaxX(r)-20,y=CGRectGetMaxY(r);
    fit(own?U(LEGEND[i+1].name):@"？？？",x,y-40,BRUSH,own?34:36,own?GILT:HEX(0xcdb58a,.8),L_,(x2-x)*(own?1:.5));if(!own)text(F(@"%@ %d / %d",T[i],n,all),x2,y-42,KAI,20,HEX(0xe6d2a2,.9),R_);
    box(CGRectMake(x,y-24,x2-x,7),3.5,HEX(0x000000,.55));if(n)box(CGRectMake(x,y-24,(x2-x)*n/all,7),3.5,n==all?GILT:BRASS);spot(r,HIT_ROW,i);
}
// 纸上名字底下那一段能上下滑：手指竖着拖、滚轮、点箭头、确认键都行。一格 SH_STEP，露出半行、淡下去，底下一个箭头，表示还有
enum{SH_STEP=26,SH_FOOT=966};static int shAt=-1,shPage;                 // 眼下是哪一格；一屏几格。滑到哪（shRow、shMax、shDrag）在 pages.m
static void shRoll(int by){const int o=shRow;shRow=MAX(0,MIN(shMax,shRow+by));if(o!=shRow)dirty=dirty==1||(!byTouch()&&(o==shMax)!=(shRow==shMax))?1:2;}      // 2：别的都没变，只重画纸上那一段（shSlid）。到底了键名要换，整页画
static void shScroll(int at,CGFloat top,int slid,CGFloat (^draw)(CGFloat y)){
    if(shAt!=at)shAt=at,shRow=0;
    CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectZero);const CGFloat tall=draw(top)-top;CGContextRestoreGState(cx);      // 先空写一遍，量出多长
    const int more=tall>SH_FOOT-top;const CGFloat end=more?SH_FOOT-34:SH_FOOT,x=PA,x2=PB;shMax=more?ceil((tall-(end-top))/SH_STEP):0;shPage=MAX(1,(end-top)/SH_STEP-3);shRow=MIN(shRow,shMax);shDrag=SH_STEP*tightK*Z;
    if(!more){draw(top);return;}
    const CGRect r=YR(CGRectMake(x-8,top,x2-x+16,end-top));CGContextSaveGState(cx);CGContextClipToRect(cx,r);CGContextBeginTransparencyLayerWithRect(cx,r,NULL);draw(top-shRow*SH_STEP);
    CGContextSetBlendMode(cx,kCGBlendModeDestinationOut);const Ink no=HEX(0,0),yes=HEX(0,1);const CGFloat f=MIN(54,r.size.height*.3);
    if(shRow)rampRaw(CGRectMake(r.origin.x,r.origin.y,r.size.width,f*.7),yes,no,0);if(shRow<shMax)rampRaw(CGRectMake(r.origin.x,CGRectGetMaxY(r)-f,r.size.width,f),no,yes,0);
    CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
    const CGFloat m=(x+x2)/2,y=YY(SH_FOOT-10);const int up=shRow>=shMax,d=up?-1:1;CGContextSaveGState(cx);CGContextSetLineCap(cx,kCGLineCapRound);CGContextSetLineJoin(cx,kCGLineJoinRound);ink(WINE,3.4);CGContextMoveToPoint(cx,m-17,y-5*d);CGContextAddLineToPoint(cx,m,y+6*d);CGContextAddLineToPoint(cx,m+17,y-5*d);CGContextStrokePath(cx);CGContextRestoreGState(cx);
    if(!slid)spot(CGRectMake(m-60,SH_FOOT-34,120,46),HIT_KEY,A_);
}
static void shPaper(int at,int slid){                       // 右边那张纸。slid：只是滑了一下，名字以上不动
    onPaper(PG);CGContextSaveGState(cx);const CGFloat x=PA,x2=PB,m=(x+x2)/2,top=at<SH_PLACES?578:584;if(slid)CGContextClipToRect(cx,YR(CGRectMake(x-8,top,x2-x+16,SH_FOOT+4-top)));
    vellum9(PG);const int own=shOwn(at);if(!slid)of(at,SH_ALL);CGFloat y=0;
    if(at<SH_PLACES){CGContextSaveGState(cx);CGContextClipToRect(cx,YR(CGRectInset(PG,8,8)));hrGlow(CGPointMake(m,YY(330)),20,280,HEX(0xfff8dc,.9),HEX(0xfff8dc,0));CGContextRestoreGState(cx);y=560;if(!slid){CGContextSaveGState(cx);if(own)lift(4,12,.45);shInk(art(at<SH_GOODS?shModel(at):at<SH_BEASTS?goodArt(at-SH_GOODS):F(@"hunt/wall/%d.webp",at-SH_BEASTS+1)),CGRectMake(m-250,176,500,320),own);CGContextRestoreGState(cx);}}
    else if(slid)y=566;else{const CGRect q=CGRectMake(x,186,x2-x,320);const int k=shPlace(at-SH_PLACES);CGImageRef m_=own?art(F(k<15?@"wonder/%s.jpg":@"wonder/ruin%02d.jpg",k<15?(void*)SIGHT[k].key:(void*)(long)(k-15))):art(@"legend/shade.webp");const CGRect d=YR(q);const CGFloat was=tightK;tightK=1;const CGFloat f=d.size.height/d.size.width;      // 装满框：照框在屏上的长宽比裁，手机上竖的方向是压过的
        if(m_&&own){const CGFloat w=CGImageGetWidth(m_)*.86,h=MIN(w*f,CGImageGetHeight(m_)*.80);part(m_,CGRectMake((CGImageGetWidth(m_)-h/f)/2,MAX(0,CGImageGetHeight(m_)*.42-h/2),h/f,h),d);}else if(m_){const CGFloat h=MIN(150,240*f);part(m_,CGRectMake(k%8*240+(240-h/f)/2,k/8*150+(150-h)/2,h/f,h),d);}rim(d,4,HEX(0x6b4a2c,.8),2);tightK=was;y=566;}
    if(!slid)fit(own?U(shName(at)):@"？？？",m,y,BRUSH,54,INK,C_,x2-x);y+=30;NSString *say_=nil,*sub=nil;
    if(at<SH_GOODS){sub=own?F(@"成就　%@",U(LEGEND[at+1].feat)):nil;say_=own?F(@"%@。",U(LEGEND[at+1].gift[0])):@"谁也没见过它的全貌。";if(own&&!at)say_=[say_ stringByAppendingString:lamp_owed()?F(@"每月要花十五万金币养船，已经拖欠 %d 个月，补齐以前作用不翻倍。",lamp_owed()):@"每月要花十五万金币养船，到现在没有拖欠。"];}
    else if(at<SH_BEASTS){const int g=at-SH_GOODS;sub=own?nil:U(GOOD_SEA[g]);say_=own?F(@"%@。",U(GOOD[g].say[lamp_tier(g,lbFlag)>1])):nil;}
    else if(at>=SH_PLACES&&own){const int k=shPlace(at-SH_PLACES);say_=U(k<15?SIGHT[k].say:RUIN_SAYS[k-15]);}
    shScroll(at,top,slid,^CGFloat(CGFloat y){
        y+=12;if(sub){text(sub,m,y+(phone?26:14),KAI,26,WINE,C_);y+=phone?56:44;}if(say_)y=para(say_,x,y,x2-x,900,27,40,INK)+8;
        if(!own||at<SH_GOODS){
            int what[3],n=shHeard(at,what),k=0;y+=36;head(@"听来的话",x,y,x2);y+=20;
            for(int i=0;i<n;i++)for(int j=0;;j++){const char *s=lamp_heard(what[i],j);if(!s)break;y=para(U(s),x,y,x2-x,400,25,37,INK)+14;k++;}
            if(!k)text(@"还没听人提起过。去酒馆多坐坐，会有人说的。",m,y+44,KAI,24,SEPIA,C_),y+=60;
        }
        return y-28;                                         // 末一行往下就是空的
    });
    CGContextRestoreGState(cx);offPaper();
}
static void drawShelf(void){
    const int at=sel[SHELF];onStage(590,paperLeft(PG));scene(@"cabin");wash(HEX(0x0c0603,.58));const CGFloat big=unitOf().a,l=MAX(stageL+(phone?0:40/big),40),r=MIN(stageR-24/big,1148),W=r-l,w3=(W-2*14)/3;      // 左边和返回对齐，右边离纸一条缝，都按屏幕算：偏方的屏上场景是放大的
    const CGFloat down=phone?74:0;for(int i=0;i<3;i++)shNiche(i,CGRectMake(l+i*(w3+14),116+down,w3,336-down),at==i);      // 手机上钱和日子写在页名底下，让开
    // 七宝和海怪一排，中间隔开
    const CGFloat e=(W-26)/11,y1=494,d=MIN(45,e*.47);for(int i=SH_GOODS;i<SH_PLACES;i++){const int j=i-SH_GOODS,own=shOwn(i);const CGPoint c=CGPointMake(l+e*(j+.5)+(j>=7?26:0),y1+48);goodDisc(c,d,own?HEX(0x4a3018,.95):HEX(0x0d0805,.80),at==i?GILT:own?HEX(0xc89b56,.9):HEX(0x8a6a3a,.4),at==i?3:1.3);
        CGImageRef m=art(i<SH_BEASTS?goodArt(j):F(@"hunt/wall/%d.webp",j-6));if(!own){goodDisc(c,d-1,HEX(0x5a4026,.5),HEX(0,0),0);}shInk(m,CGRectMake(c.x-d*.71,c.y-d*.71,d*1.42,d*1.42),own);spot(CGRectMake(c.x-e/2,c.y-50,e,100),HIT_ROW,i);}
    // 天下三十九处
    const CGFloat gx=W/SH_ROW,gy=88,y2=612;text(F(@"天下　%d / %d",lamp_places(&lbSeen),LAMP_PLACES),l+4,y2+8,KAI,24,HEX(0xe6d2a2,.95),L_);
    for(int j=0;j<LAMP_PLACES;j++){const int i=SH_PLACES+j,own=shOwn(i);const CGRect q=CGRectMake(l+j%SH_ROW*gx+3,y2+24+j/SH_ROW*gy,gx-6,gy-8);shPic(shPlace(j),own,q);rim(q,3,at==i?GILT:own?HEX(0xc89b56,.75):HEX(0x8a6a3a,.35),at==i?3:1.2);spot(CGRectInset(q,-3,-4),HIT_ROW,i);}
    offStage();
    shPaper(at,0);
}
static void shSlid(void){CGContextSaveGState(cx);shPaper(sel[SHELF],1);CGContextRestoreGState(cx);hand();}
static void shPress(unsigned b){
    if(b&A_&&shMax){if(shRow<shMax)shRoll(shPage);else shRow=0,dirty=1;return;}      // 翻到底，再按回到开头
    int *v=&sel[SHELF],i=*v;const int was=i;
    if(b&LEFT)i--;if(b&RIGHT)i++;
    if(b&DOWN)i=i<SH_GOODS?SH_GOODS+i*4:i<SH_PLACES?SH_PLACES+MIN(SH_ROW-1,i-SH_GOODS):i+SH_ROW<SH_ALL?i+SH_ROW:i;
    if(b&UP)i=i<SH_GOODS?i:i<SH_PLACES?MIN(2,(i-SH_GOODS)/4):i-SH_ROW>=SH_PLACES?i-SH_ROW:SH_GOODS+i-SH_PLACES;
    *v=MAX(0,MIN(SH_ALL-1,i));if(*v!=was)dirty=1,lb_sound(SE_MOVE);
}
