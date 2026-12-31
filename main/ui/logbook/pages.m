// 航海日志：海员 / 船只 / 舰队 / 宝物 四页合一，常用操作不离开本页。
#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>
#import <ImageIO/ImageIO.h>
#import <QuartzCore/QuartzCore.h>
#import <AVFoundation/AVFoundation.h>
#import <Metal/Metal.h>
#include "bridge.h"
#include "canvas.h"
#include "layout.h"
#include "../../app/display.h"
#include <mach/mach_time.h>
enum{CREW,SHIPS,FLEETS,GOODS,RUMORS,SHELF,TABS};
enum{PLAIN,PICK_ITEM,PICK_PERSON,MORE,PICK_SHIP};
enum{A_=1,B_=2,X_=4,Y_=8,PINCH_=16,FOLD_=16,TL=64,TR=128,ZL_=256,ZR_=512,PLUS=1024,MINUS=2048,LEFT=0x1000,UP=0x2000,RIGHT=0x4000,DOWN=0x8000};
enum{HIT_KEY,HIT_TAB,HIT_ROW,HIT_SLOT,HIT_PICK,HIT_SHIP};
static int tab,sel[TABS],top[TABS],focus,slot,mode,pick,pickTop,cand[LB_ITEMS+1],nCand,dirty;
static NSString *toast;static uint64_t toastAt;
static struct{CGRect r;int what,arg;}hit[160];static int nHit;
static void spot(CGRect r,int what,int arg){if(nHit<160){hit[nHit].r=onCanvas(r);hit[nHit].what=what;hit[nHit++].arg=arg;}}
static const char *const SKILL[10]={"生命力","统率力","驾驶术","测量术","会计术","剑术","命中力","说服力","谋略术","观察力"};
static const char *const STAT[6]={"体力","敏捷","魅力","智力","精神","运气"};      // 人物 +0xf 起六格，次序照原函数 e3600；e9e90 那六个名字是按雷达图的位置排的，不是这个
static NSString *U(const char *s){return @(s);}
static int count(int t){return t==CREW?lb.nPeople:t==SHIPS?lb.nShips:t==FLEETS?lb.nFleets:t==GOODS?lb.nItems:t==SHELF?53:lbRumors.n+(lbRumors.map>=0);}
static LBItem *itemOf(int id){for(int i=0;i<lb.nItems;i++)if(lb.items[i].id==id)return &lb.items[i];for(int i=0;i<lb.nWorn;i++)if(lb.worn[i].id==id)return &lb.worn[i];return NULL;}
static NSString *effect(LBItem *t){return t&&t->skill<10&&t->bonus?F(@"%@ +%d",zh(t->skillName),t->bonus):@"";}

static void topLine(void);static CGFloat lineWide(void);
static void purse(void){                                  // 右上角：日期与钱
    topLine();CGContextTranslateCTM(cx,phone?0:16,0);lift(1,7,.95);
    const CGFloat e=1484+lineWide(),w=text(num(lb.gold),e,65,NUM,30,GILT,R_),c=e-w-26;
    coin(c,56,12);
    text(F(DATE_SAY,lb.year,lb.month,lb.day),c-34,65,KAI,25,CREAM,R_);unpin();
}
// 触屏：返回不在底下，一律画在左上角同一个地方（backLeaf，在 scene.h）
#define KEY(k,w,b) {if((b)==B_&&byTouch())backLeaf(b);else PILL(k,w,b)}
static CGFloat keyInk(CGFloat x,int b);
#define PILL(k,w,b) {CGFloat o=x;keysIn();CGContextSaveGState(cx);CGContextSetAlpha(cx,keyInk(x,b));x=key(k,w,x,1052);CGContextRestoreGState(cx);spot(CGRectMake(x+24,1020,o-x-18,48),HIT_KEY,b);unpin();}
static void backLeaf(int b);
static void keysIn(void){const CGRect r=CGRectMake(1100,1022,784,50);if(phone)pinTo(EDGE_BOTTOM|EDGE_RIGHT,r,Z,14,4);else pinTo(EDGE_BOTTOM|EDGE_RIGHT,r,deskK(),36/deskK(),8/deskK());}   // 按键条，画完 unpin
static void backdrop(NSString *n,void (^draw)(void));
static void ground(void){backdrop(@"leather",^{onStage(960,canvas.w);spread(art(@"leather.jpg"));offStage();wash(HEX(0x150a05,.34));});}
static void row(CGRect r,int on,int dim){                  // 列表的一行：选中变羊皮纸色并亮红签
    if(on){plate(CGRectMake(r.origin.x,r.origin.y-1,r.size.width,r.size.height+3),1);if(dim)rim(CGRectInset(r,-4,-4),6,fade(GILT,.8),1.5);}
    else{box(r,4,HEX(0x0f0603,.42));rim(r,4,HEX(0xc89b56,.22),1);}
}
static void slide(int by,int *at,int *top,int n,int rows){if(n<=rows)return;*top=MAX(0,MIN(n-rows,*top+by));*at=MAX(*top,MIN(*top+rows-1,*at));}      // 手指、滚轮滚名单：选中的那行留在看得见的地方
static int keep(int s,int t,int n,int rows){if(s<t)t=s;if(s>=t+rows)t=s-rows+1;if(t>n-rows)t=n-rows;return t<0?0:t;}
static void slider(CGFloat x,CGFloat y,CGFloat h,int t,int n,int rows){if(n<=rows)return;box(CGRectMake(x,y,5,h),2.5,HEX(0x000000,.35));box(CGRectMake(x,y+h*t/n,5,h*rows/n),2.5,BRASS);}

static void hull(int type,CGRect r){inside(art(shipArt(type)),r);}
static void hullOf(int type,const char *name,CGRect r){      // 三艘终极船的小图是它自己，按船名认
    NSString *s=zh(name);for(int i=1;i<=LG_SHIPS;i++)if([s isEqualToString:U(LEGEND[i].name)]){inside(art(F(@"legend/%s.webp",LEGEND[i].art)),r);return;}hull(type,r);
}
#include "seal.h"
#include "scene.h"
#include "../../play/casino/gems.h"
static NSString *cantChange(const LBPerson *p);             // 下面
static NSString *farFigure(const LBItem *t){return *t->fleet?F(@"%@编在%@里。解散这支舰队，再把船编进自己的船队，才能拆下来。",zh(t->holder),zh(t->fleet)):F(@"%@停在船坞里。把它编进自己的船队，才能拆下来。",zh(t->holder));}      // 不在跟前的船上的船首像，怎样才拆得下来
#include "stage.h"
static void drawRumors(void),rmPress(unsigned b),drawShelf(void),shPress(unsigned b);static int rmPlate(int item);
static int shRow,shMax;static CGFloat shDrag=26;static void shRoll(int),shSlid(void);      // 收藏那页的纸滑下去几格、最多几格；一格在画布上多高
static NSString *said(void){                             // 日志这几页要说的话
    if(toast)return toast;if(mode||tab!=CREW||!focus)return nil;LBPerson *p=&lb.people[sel[CREW]];LBItem *t=p->item[slot]!=NOITEM?itemOf(p->item[slot]):NULL;return t?zh(t->text):lb_can_change(p->id)?@"这一格空着，挑一件换上":cantChange(p);
}
static int mountable(LBItem *t){return mineN()&&lb_can_mount(t->id);}
static void rite(int hull,int item,NSString *ship);         // figure/page.h：船头换上新像那一幕
static void foot(void){
    CGFloat x=!phone&&(mode==PICK_ITEM||(tab==GOODS&&mode!=PICK_PERSON&&mode!=PICK_SHIP))?1796:1868;   // 绒布盒右下有铜角，按键让开
    KEY(@"B",mode||focus?@"返回":@"合上日志",B_)
    if(mode==PICK_ITEM){if(lb.people[sel[CREW]].item[slot]!=NOITEM)KEY(@"Y",@"收回仓库",Y_)if(!byTouch())KEY(@"A",@"换上",A_)}else if(mode==PICK_PERSON||mode==MORE){if(!byTouch()&&(mode==MORE||lb_can_change(lb.people[pick].id)))KEY(@"A",mode==MORE?@"打开":@"交给",A_)}else if(mode==PICK_SHIP){KEY(@"A",@"装上",A_)}
    else{
        KEY(@"X",@"更多记录",X_)
        if(atomic_load(&lbGlass)&&!focus){if(tab==CREW)KEY(@"−",@"上甲板",MINUS)if(tab==SHIPS)KEY(@"−",@"分配水手",MINUS)}
        if(tab==CREW&&lb.nPeople&&lb_can_change(lb.people[sel[CREW]].id)){if(focus){if(lb.people[sel[CREW]].item[slot]!=NOITEM)KEY(@"Y",@"收回仓库",Y_)if(!byTouch())KEY(@"A",@"更换",A_)}else if(!byTouch())KEY(@"A",@"装备",A_)}     // 手指直接点桌上那一格。换不了的不给钮，纸上写着怎样才能换
        if(tab==GOODS&&lb.nItems&&lb.items[sel[GOODS]].id<LB_HEIR){LBItem *t=&lb.items[sel[GOODS]];if(lb_usable(t->id))KEY(@"A",@"使用",A_)else if(!*t->fleet&&t->kind>=2&&t->kind<=4)KEY(@"A",t->owner>=0?@"转交":@"交给海员",A_)else if(t->ship>=0&&!*t->fleet&&!*t->dock)KEY(@"A",t->id==LB_DEMON?@"拆掉":@"收回仓库",A_)else if(mountable(t))KEY(@"A",@"装到船上",A_)if(sageName())KEY(@"Y",F(@"问问%@",sageName()),Y_)}
        if(tab==GOODS&&lb.nItems&&!byTouch())KEY(@"ZR",@"换一类",ZR_)      // 手指点那排签、横着划
        if(tab==SHELF&&shMax&&!byTouch())KEY(@"A",shRow<shMax?@"往下看":@"回到开头",A_)
        if(tab==FLEETS&&lb.nFleets)KEY(@"A",@"详细",A_)
        if(tab==RUMORS&&lbRumors.map>=0&&!sel[RUMORS])KEY(@"A",@"看残片",A_)
        else if(tab==RUMORS&&lbRumors.n){LBRumor *q=&lbRumors.list[sel[RUMORS]-(lbRumors.map>=0)];if(q->plate)KEY(@"A",q->found?@"再看海图":@"去对海岸",A_)}
    }
    word(said());
}
static int moreN(void){return 3;}static int moreAt(int i){return i?i:LB_DUES;}      // 头一行原先是“委托信息”，没接委托就打不开；委托、伴侣托的事都并进“还没办完的事”，那一页什么时候都能翻
static void drawMore(void){
    static NSString *const N[3]={@"还没办完的事",@"黄金航线",@"古老地图"},*const D[3]={@"谁托的，还差什么，去哪儿",@"找到货品的最佳产地后开放",@"得到霸者之证的线索后开放"};const int rows=moreN();const CGFloat tall=170+rows*110;
    nHit=0;wash(HEX(0x0b0502,.45));pin(0,CGRectMake(600,290,720,tall));      // 底下那页的框不算了，不然点空白处会点着人
    vellum9(CGRectMake(600,290,720,tall));text(@"更多记录",652,378,BRUSH,50,INK,L_);rule(652,400,1268,400,HEX(0x8a6030,.45),1);
    for(int i=0;i<rows;i++){int on=i==pick,ok=lb_original_ok(moreAt(i));CGRect q=CGRectMake(644,416+i*110,632,102);if(on)hrGroove(q,1);else rule(656,q.origin.y+106,1264,q.origin.y+106,HEX(0x8a6030,.25),1);spot(q,HIT_PICK,i);text(N[i],672,q.origin.y+48,KAI,30,on?WINE:ok?INK:fade(SEPIA,.7),L_);text(D[i],672,q.origin.y+80,KAI,20,fade(SEPIA,ok?1:.7),L_);if(!ok)text(@"未开放",1248,q.origin.y+60,KAI,21,on?WINE:fade(SEPIA,.7),R_);}
    unpin();
}
static uint8_t *pix;_Atomic int lbPage,lbCamAt;float lbCam[5];pthread_mutex_t lbLock=PTHREAD_MUTEX_INITIALIZER;   // 画好的一页交给呈现端
static int pixW,pixH;
#include "ground.h"
LBGround lbGround;id<MTLTexture> lbGroundPic;const void *lbGroundPx[2];unsigned lbGroundVer[3];static LBGround groundNext;static void (^groundLend)(void);   // 这一页底下有没有整屏场景。先写在 groundNext，交画时换进去；groundLend 在锁里把图和几层一起交出去
static void groundHand(void){lbGround=groundNext;memset(&groundNext,0,sizeof groundNext);if(lbGround.has[0]){if(groundLend)groundLend();}else lbGroundPic=nil;}
int lb_lend(void (^use)(const void *px,int w,int h)){        // 呈现端来取：锁着借它看一眼，当场传进贴图，不另抄一份
    pthread_mutex_lock(&lbLock);const int ok=pix!=NULL;if(ok)use(pix,pixW,pixH);pthread_mutex_unlock(&lbLock);return ok;
}
static _Atomic int solid;int lb_solid(void){return atomic_load(&solid);}      // 交出去的这一页是不是处处不透：不透的，底下的画面就不用画。交画时在锁里看一遍，碰到头一个透的点就停
static void weighPage(void){
    int ok=pix!=NULL;const uint32_t *p=(const uint32_t*)pix;for(size_t i=0,n=(size_t)pixW*pixH;i<n&&ok&&!lbGround.has[0];i+=1024){uint32_t a=~0u;for(size_t k=i;k<MIN(n,i+1024);k++)a&=p[k];ok=a>>24==255;}atomic_store(&solid,ok);
}
static void surface(void){                                  // 每画一页先来这里：屏幕变了就换一张画布
    if(rowClear)rowClear();lowLine=0;tagY=28;tagH=66;backWas=backAt;backAt=0;if(cx&&!resized()&&seenHand==hand_turns())return;measure();seenHand=hand_turns();if(cx)CGContextRelease(cx);const int W=pxOf(canvas.w),H=pxOf(canvas.h);
    cx=freshPad(W,H);
    CGContextTranslateCTM(cx,MX*dens,H-MY*dens);CGContextScaleCTM(cx,dens,-dens);CGContextSetShouldSmoothFonts(cx,false);
}
const char *_Atomic lbWho="";                              // 最近走帧的是哪一屏
// HIT_LOG=1：走查用，每画完一页报一行：哪一屏、手上多少钱、能不能盖章，再是每处能点的：哪种、几号、在屏幕百分之几
static const char *hitsWho="";                            // 正在画的是哪一页，paintedBy 记；lbWho 要等翻开以后走帧才换，头一张会报成上一页
static void hitsTold(void){
    static int on=-1;if(on<0)on=getenv("HIT_LOG")!=NULL;if(!on)return;char t[6000];int n=snprintf(t,sizeof t,"HITS %s 钱=%lld 章=%s",hitsWho,(long long)lb.gold,sealLive()?seal_.key?seal_.key:"别的":"无");
    for(int i=0;i<nHit&&n<5900;i++)n+=snprintf(t+n,sizeof t-n," %d:%d:%.4f:%.4f",hit[i].what,hit[i].arg,(CGRectGetMidX(hit[i].r)+MX)/canvas.w,(CGRectGetMidY(hit[i].r)+MY)/canvas.h);fprintf(stderr,"%s\n",t);
}
#include "rows.h"
static void hand(void){
    if(backAt!=backWas)dirty=1;                             // 这一页有没有返回和上一页不一样：左上角让不让位要重排，马上再画一遍
    sealShown();hitsTold();rowsTold(hitsWho);moving=0;CGContextFlush(cx);const int W=pxOf(canvas.w),H=pxOf(canvas.h);pthread_mutex_lock(&lbLock);if(pixW!=W||pixH!=H){free(pix);pix=malloc((size_t)W*H*4);pixW=W;pixH=H;}
    memcpy(pix,CGBitmapContextGetData(cx),(size_t)W*H*4);lbGroundVer[2]++;groundHand();weighPage();pthread_mutex_unlock(&lbLock);atomic_fetch_add(&lbPage,1);
}
static void handAgain(void){pthread_mutex_lock(&lbLock);groundHand();weighPage();pthread_mutex_unlock(&lbLock);atomic_fetch_add(&lbPage,1);}   // 字没变，只有底下的场景动了
#include "../../play/crest/crest.h"
static void floatWork(void);static uint64_t floatWant;         // afloat.h：还差哪几型带纹章的船图，停稳了一格补一型
static void (*onStill)(void);                               // 这一页停稳了（四十格没重画）叫一回
static int turnAt(const char *who){atomic_store(&lbWho,who);int go=lb_pump();if(atomic_exchange(&lbStolen,0))memset(&seen,0,sizeof seen);if(resized()||seenHand!=hand_turns())dirty=1;static unsigned worn;CrestLook c;crest_look(&c);if(c.seq!=worn)worn=c.seq,dirty=1;static int page,calm;const int v=atomic_load(&lbPage);if(v!=page)page=v,calm=0;else if(calm<40&&++calm==40&&onStill)onStill();if(floatWant&&calm>4)floatWork();return go;}   // 走一帧；屏幕大小变了就重画
#define turnOver() turnAt(__func__)                        // 停在哪一屏，上岸没露面的红字要写（sealink.m）
static int tapOn(float *x,float *y){                        // 点一下。没正好点中的，指头大小以内最近的那个算点中
    if(!lb_tap(x,y))return 0;const uint64_t t=lb_tap_at();*x=*x*canvas.w-MX;*y=*y*canvas.h-MY;const CGPoint p=CGPointMake(*x,*y);
    if(tapWas.spent&&!tapLate(t)){tapWas.t=t;return 0;}sealWish.key=NULL;
    #define SEALED if(sealTap(*x,*y)){tapWas.t=t;tapWas.at=p;tapWas.arm=NULL;tapWas.spent=1;return 0;}      // 章盖下去了，这一串接着点的都不算
    SEALED CGFloat best=canvas.tap/2+.01;int to=-1;
    for(int i=nHit-1;i>=0;i--){const CGRect r=hit[i].r;const CGFloat d=hypot(MAX(MAX(r.origin.x-*x,*x-CGRectGetMaxX(r)),0),MAX(MAX(r.origin.y-*y,*y-CGRectGetMaxY(r)),0));if(d==0)return tapChain(t,i,p)&&!sealSpare(i,t);if(d<best){best=d;to=i;}}
    if(sealMiss(to))to=-1;if(to>=0){*x=CGRectGetMidX(hit[to].r);*y=CGRectGetMidY(hit[to].r);SEALED}return tapChain(t,to,p)&&!sealSpare(to,t);
    #undef SEALED
}
dispatch_queue_t core_brush(const char *name){static dispatch_queue_t one;static dispatch_once_t o;dispatch_once(&o,^{one=dispatch_queue_create("brush",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INITIATED,0));});return dispatch_queue_create_with_target(name,DISPATCH_QUEUE_SERIAL,one);}
static dispatch_queue_t easel(void){static dispatch_queue_t q;static dispatch_once_t o;dispatch_once(&o,^{q=core_brush("logbook");});return q;}   // 绘制放在宿主自己的线程，不占游戏线程的栈
// 画一页。fresh：刚翻开，或者换了一句话，要从头解图、缩图，几十到一百多毫秒；这时原程序照样走帧，街上的人不停，画好再换上。按键照样记着（lb_filter），原来那页留着不收（present.inc）。
// 接着上一页连着画的（印章落下、拖着转船）还是等它画完：每一帧本来就是新的一页，插一帧反而慢一半
static void paintNow(int fresh,void (^draw)(void)){
    if(!fresh){dispatch_sync(easel(),^{@autoreleasepool{draw();}});return;}
    dispatch_semaphore_t done=dispatch_semaphore_create(0);atomic_store(&lbPainting,1);
    dispatch_async(easel(),dispatch_block_create_with_qos_class(DISPATCH_BLOCK_ENFORCE_QOS_CLASS,QOS_CLASS_USER_INTERACTIVE,0,^{@autoreleasepool{draw();}static int slow=-1;if(slow<0)slow=getenv("PAINT_SLOW")?atoi(getenv("PAINT_SLOW")):0;if(slow)usleep(slow*1000);dispatch_semaphore_signal(done);}));      // PAINT_SLOW=毫秒：走查用，装作画得慢的机器
    for(int go=1;dispatch_semaphore_wait(done,go?dispatch_time(DISPATCH_TIME_NOW,4*NSEC_PER_MSEC):DISPATCH_TIME_FOREVER);)go=lb_pump();      // 程序要退出了就不走帧，只等画完
    atomic_store(&lbPainting,0);
}
// 画一张超过四分之一秒，日志里写一行：玩家说“这一页卡”时，看得出是哪一屏、多久。最多写六十行
static void sayAhead(void);                                // say.h
static void paintedBy(const char *who,int fresh,void (^draw)(void)){pageNo+=fresh!=0;hitsWho=who;
    const uint64_t t=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);paintNow(fresh,draw);const uint64_t took=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)-t;const int ms=(int)(took/1000000);static int told;lbSpent.paint+=took;lbSpent.worst=MAX(lbSpent.worst,took);lbSpent.pages++;pageSaid("整页",@(who),t);if(pageLog()){static uint64_t end;static int beats;fprintf(stderr,"[隔账] 隔 %.1f 走了 %d 帧 画 %.1f\n",(t+took-end)/1e6,lbSpent.beats-beats,took/1e6);end=t+took;beats=lbSpent.beats;}if(fresh)sayAhead();
    if(ms>=250&&told<60){told++;fprintf(stderr,"[慢页] %s %s画了 %d 毫秒，%d×%d\n",who,fresh?"头一张":"",ms,pxOf(canvas.w),pxOf(canvas.h));}
}
#define painted(fresh,...) paintedBy(__func__,fresh,__VA_ARGS__)
// 两张整屏的底稿（画着的、交出去的）十来兆一张：不看日志的时候不留，下回翻开 surface() 重开
void lb_rest(void){dispatch_async(easel(),^{if(cx)CGContextRelease(cx);cx=NULL;pthread_mutex_lock(&lbLock);free(pix);pix=NULL;pixW=pixH=0;atomic_store(&solid,0);memset(&lbGround,0,sizeof lbGround);lbGroundPic=nil;for(int i=0;i<2;i++)lbGroundPx[i]=NULL;pthread_mutex_unlock(&lbLock);});}
static void drawPage(void){
    if(tab==CREW)drawCrew();if(tab==SHIPS)drawShips();if(tab==FLEETS)drawFleets();if(tab==GOODS)drawGoods();if(tab==RUMORS)drawRumors();if(tab==SHELF)drawShelf();
    rail(1010);tabs();if(mode==MORE)drawMore();foot();
}
static void drawNow(void){surface();nHit=0;CGContextSaveGState(cx);drawPage();CGContextRestoreGState(cx);hand();}
static void say(NSString *s){toast=s;toastAt=mach_absolute_time();dirty=1;}
static void readKeep(void){int id=lb.nItems?lb.items[sel[GOODS]].id:-1;lb_read();for(int i=0;i<lb.nItems;i++)if(lb.items[i].id==id)sel[GOODS]=i;for(int t=0;t<TABS;t++)if(sel[t]>=count(t))sel[t]=MAX(0,count(t)-1);}
static void goTab(int t){lb_sound(SE_PAGE);tab=(t+TABS)%TABS;focus=mode=0;}
static void away(void (^go)(void)){lb_gesture(0,0);atomic_store(&lbOpen,0);go();readKeep();atomic_store(&lbOpen,1);dirty=1;}   // 去别的页一趟：手势还给它，回来 logbook_info 每一圈会再要回来
static void original(int which,int i){away(^{lb_original(which,i);});mode=0;}
// 换装备的候选：拿得来的在前，戴上就生效的在前，再按加多少从高到低；一样的照原程序的次序（内测 某位玩家）
static void candSort(int who){
    int key[LB_ITEMS+1];for(int i=0;i<nCand;i++)key[i]=lb_can_take(cand[i])*2000+lb_active(who,slot,cand[i])*1000+itemOf(cand[i])->bonus;
    for(int i=1;i<nCand;i++){const int c=cand[i],k=key[i];int j=i;for(;j&&key[j-1]<k;j--)cand[j]=cand[j-1],key[j]=key[j-1];cand[j]=c;key[j]=k;}
}
static NSString *cantChange(const LBPerson *p){             // 换不了装备，说清为什么：领着船队在外的，解散了才换得了
    for(int i=0;p->fleet>=0&&i<lb.nFleets;i++)if(lb.fleets[i].id==p->fleet)return F(@"%@ 领着%@在外，解散舰队后才能换装备",zh(p->name),zh(lb.fleets[i].name));return F(@"%@ 的装备眼下不能更换",zh(p->name));
}
static void refuse(int r,LBItem *t){say(r==1?F(@"%@ 靠这件宝物才能胜任现职，不能转走",zh(t->holder)):@"换下现有的宝物，此人就不能胜任现职了");}
static void step(int *v,int d,int n){int o=*v;*v=MAX(0,MIN(n-1,*v+d));if(*v!=o){dirty=1;lb_sound(SE_MOVE);}}
static int press(unsigned b){                              // 返回 1 表示合上
    if(!b)return 0;dirty=1;if(b&(A_|X_|Y_))lb_sound(SE_OK);else if(b&(B_|PLUS))lb_sound(SE_BACK);if(toast&&!(b&(UP|DOWN|LEFT|RIGHT)))toast=nil;
    if(b&MINUS&&!mode&&!focus&&atomic_load(&lbGlass)&&(tab==CREW||tab==SHIPS)){away(^{lb_aboard(tab==CREW?10:11,0);});return 0;}
    if(mode==MORE){
        if(b&B_)mode=0;if(b&UP)step(&pick,-1,moreN());if(b&DOWN)step(&pick,1,moreN());
        if(b&A_){if(lb_original_ok(moreAt(pick)))original(moreAt(pick),0);else say(@"这份记录还没有开放");}
        return 0;
    }
    if(mode==PICK_ITEM){
        LBPerson *p=&lb.people[sel[CREW]];
        if(b&B_)mode=0;if(b&LEFT)step(&pick,-1,nCand);if(b&RIGHT)step(&pick,1,nCand);if(b&UP&&pick>=velvetPer)step(&pick,-velvetPer,nCand);if(b&DOWN&&pick/velvetPer<(nCand-1)/velvetPer)step(&pick,velvetPer,nCand);
        if(b&Y_&&p->item[slot]!=NOITEM){mode=0;focus=1;return press(Y_);}
        if(b&A_&&nCand){LBItem t=*itemOf(cand[pick]);int r=lb_equip(p->id,slot,t.id);if(r)refuse(r,&t);else{mode=0;readKeep();say(F(@"%@ 换上了「%@」",zh(p->name),zh(t.name)));}}
        return 0;
    }
    if(mode==PICK_PERSON){
        LBItem t=lb.items[sel[GOODS]];
        if(b&B_)mode=0;if(b&LEFT)step(&pick,-1,lb.nPeople);if(b&RIGHT)step(&pick,1,lb.nPeople);if(b&UP)step(&pick,-4,lb.nPeople);if(b&DOWN)step(&pick,4,lb.nPeople);
        if(b&A_&&lb.nPeople){
            LBPerson *p=&lb.people[pick];
            if(!lb_can_change(p->id))say(cantChange(p));
            else if(t.owner==p->id)say(@"本来就在此人身上");
            else{int k=lb_slot_for(p->id,t.id);if(k==6)k=t.kind==2?0:t.kind==3?1:6;
                if(k==6){sel[CREW]=pick;goTab(CREW);focus=1;slot=2;say(@"饰品格已满，先选要换下的那一格");return 0;}
                int r=lb_equip(p->id,k,t.id);if(r)refuse(r,&t);else{mode=0;readKeep();say(F(@"「%@」交给了 %@",zh(t.name),zh(p->name)));}}
        }
        return 0;
    }
    if(mode==PICK_SHIP){                                     // 哪条船：左右换船，后果写在纸上，装上就演船头换像那一幕，和船厂里换的一样
        const int n=mineN();if(b&B_)mode=0;if(b&LEFT)step(&pick,-1,n);if(b&RIGHT)step(&pick,1,n);
        if(b&A_&&pick<n){const int id=lb.items[sel[GOODS]].id,ship=lb.ships[pick].id,was=lb.ships[pick].figure;NSString *it=zh(lb.items[sel[GOODS]].name),*on=shipCalled(&lb.ships[pick]),*old=was==NOITEM?nil:zh(lb.ships[pick].figureName);
            if(lb_mount(id,ship)){mode=0;away(^{rite(lb_hull(ship),id,on);});say(old?F(was==LB_DEMON?@"「%@」装上了%@，「%@」毁了":@"「%@」装上了%@，「%@」收回仓库",it,on,old):F(@"「%@」装上了%@",it,on));}}
        return 0;
    }
    if(b&TL){goTab(tab-1);return 0;}if(b&TR){goTab(tab+1);return 0;}
    if(b&X_){mode=MORE;pick=0;return 0;}
    if(b&PLUS)return 1;
    if(b&B_){if(focus){focus=0;return 0;}return 1;}
    if(tab==CREW&&lb.nPeople){
        LBPerson *p=&lb.people[sel[CREW]];
        if(!focus){if(b&LEFT)step(&sel[CREW],-1,lb.nPeople);if(b&RIGHT)step(&sel[CREW],1,lb.nPeople);if(b&(A_|DOWN)){focus=1;slot=0;if(b&DOWN)lb_sound(SE_MOVE);}}   // 左右换人，向下看桌上的装备
        else{
            if(b&LEFT)step(&slot,-1,5);if(b&RIGHT)step(&slot,1,5);if(b&UP){focus=0;lb_sound(SE_MOVE);}
            if(b&(A_|Y_)&&!lb_can_change(p->id))say(cantChange(p));
            else if(b&A_){nCand=lb_equip_list(p->id,slot,cand);candSort(p->id);if(nCand){mode=PICK_ITEM;pick=pickTop=0;}else say(slot==0?@"没有别的武器可换":slot==1?@"没有别的防具可换":@"没有别的饰品可换");}
            else if(b&Y_&&p->item[slot]!=NOITEM){NSString *n=zh(itemOf(p->item[slot])->name);int r=lb_unequip(p->id,slot);if(r)refuse(r,NULL);else{readKeep();say(F(@"「%@」已收回仓库",n));}}
        }
    }
    if(tab==SHIPS&&lb.nShips){int d=b&LEFT?-1:b&RIGHT?1:b&UP?-5:b&DOWN?5:0;if(d)step(&sel[SHIPS],d,lb.nShips);}
    if(tab==FLEETS&&lb.nFleets){int d=b&LEFT?-1:b&RIGHT?1:b&UP?-5:b&DOWN?5:0;if(d)step(&sel[FLEETS],d,lb.nFleets);if(b&A_)original(LB_FLEET,sel[FLEETS]);}
    if(tab==RUMORS)rmPress(b);if(tab==SHELF)shPress(b);
    if(tab==GOODS&&lb.nItems){
        gsFill();if(b&(ZR_|ZL_)){gsTurn(b&ZL_?-1:1);return 0;}if(b&LEFT)gsStep(-1);if(b&RIGHT)gsStep(1);if(b&UP&&gsAt()>=velvetPer)gsStep(-velvetPer);if(b&DOWN&&gsAt()/velvetPer<(gsN-1)/velvetPer)gsStep(velvetPer);
        LBItem *t=&lb.items[sel[GOODS]];if(t->id>=LB_HEIR){if(b&A_)say(@"到手就起作用，不用交给谁带着");return 0;}if(b&Y_){sageSay(t->id,^{drawPage();});dirty=1;return 0;}
        if(b&A_&&lb_usable(t->id)){if(t->id<24){const int id=t->id;away(^{lb_remedy(id);});}else{lb_gesture(0,0);rmPlate(t->id);}}
        else if(b&A_&&t->ship>=0&&(*t->fleet||*t->dock));      // 拆不下来的：右边纸上写着怎么才拆得下来，不再弹一条（弹了会留到换下一件，小屏上还盖住分类签）
        else if(b&A_&&t->ship>=0){NSString *n=zh(t->name),*on=zh(t->holder);const int r=lb_unship(t->id);if(r){readKeep();say(r==2?F(@"「%@」毁了，%@可以再进船厂改造",n,on):F(@"「%@」已收回仓库",n));}}
        else if(b&A_&&*t->fleet)say(F(@"%@ 领着%@在外，解散舰队后才能收回来",zh(t->holder),zh(t->fleet)));
        else if(b&A_&&mountable(t)){mode=PICK_SHIP;pick=0;}
        else if(b&A_){if(t->kind>=2&&t->kind<=4&&lb.nPeople){mode=PICK_PERSON;pick=pickTop=0;}else say(@"这件宝物不能佩戴");}
    }
    return 0;
}
static int tapped(CGFloat x,CGFloat y){                    // 点人、点船是看；别的点一下就办：打开一格装备、换上一件、交给一个人、翻开一行记录。换错了再点回来
    for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){
        int w=hit[i].what,a=hit[i].arg;if(mode==PICK_SHIP&&w==HIT_ROW){dirty=1;if(pick==a)return press(A_);pick=a;lb_sound(SE_MOVE);return 0;}if(mode&&w!=HIT_PICK&&w!=HIT_KEY)return 0;dirty=1;
        if(w==HIT_KEY)return press(a);
        if(w==HIT_TAB){if(a>=SORT_HIT)gsPick(a-SORT_HIT);else goTab(a);return 0;}
        if(w==HIT_PICK){pick=a;return press(A_);}
        if(w==HIT_SLOT){focus=1;slot=a;return press(A_);}
        if(w==HIT_ROW){if(tab==GOODS)a=gsList[MIN(a,gsN-1)];if(sel[tab]==a&&!focus)return press(A_);sel[tab]=a;focus=0;return 0;}
    }
    return mode?press(B_):0;
}
// 手指：横着甩是换一个人、一条船、一支舰队、一条传闻，宝物盒里换一类，和买卖宝物那页一样；竖着拖滚绒布盒
static int swiped(unsigned b){if(!byTouch()||!(b&(TL|TR)))return b;const int d=b&TR?RIGHT:LEFT;if(mode==PICK_ITEM||mode==MORE)return b&~(TL|TR);if(!mode&&tab==GOODS)return (b&~(TL|TR))|(b&TR?ZR_:ZL_);if(!mode)focus=0;return (b&~(TL|TR))|d;}
static void rolled(int r){
    if(r&&!mode&&tab==SHELF){shRoll(r);return;}
    if(r&&!mode&&tab!=GOODS&&count(tab)){sel[tab]=MAX(0,MIN(count(tab)-1,sel[tab]+(r>0?1:-1)));focus=0;dirty=1;return;}      // 鼠标滚轮：换一个人、一条船、一支舰队、一条传闻
    const int box=mode==PICK_ITEM,rows=velvetRows,per=velvetPer,n=box?nCand:gsN;int at=gsAt();int *v=box?&pick:&at,*t=box?&pickTop:&top[GOODS];if(!r||!(box||(!mode&&tab==GOODS))||n<=rows*per)return;
    *t=MAX(0,MIN((n+per-1)/per-rows,*t+r));while(*v/per<*t)*v+=per;while(*v/per>=*t+rows)*v-=per;*v=MIN(n-1,*v);if(!box)sel[GOODS]=gsList[at];dirty=1;      // 滚的是盒子，选中的那件留在看得见的地方
}
int logbook_info(void){
    lb_read();for(int t=0;t<TABS;t++)if(sel[t]>=count(t))sel[t]=top[t]=0;focus=mode=0;toast=nil;dirty=1;nHit=0;lb_pad();
    int shut=0,n=0;
    do{
        lb_gesture(mode==MORE?0:mode==PICK_ITEM?1:!mode&&(tab==GOODS||tab==SHELF)?3:2,!mode&&tab==SHELF?(int)shDrag:(int)((phone&&mode==PICK_ITEM?396:phone?264:212)*canvas.h/1080));rolled(lb_rolled());float x,y;unsigned b=swiped(lb_pad());
        @autoreleasepool{
            if(n&&b)shut=press(b);if(n&&!shut&&tapOn(&x,&y))shut=tapped(x,y);
            if(toast&&(mach_absolute_time()-toastAt)/24000000.>2.6){toast=nil;dirty=1;}
            if(dirty&&!shut){const int slid=n&&dirty==2&&tab==SHELF&&!mode;dirty=0;painted(!n,^{if(slid)shSlid();else drawNow();});}
        }
        if(!n++)atomic_store(&lbOpen,1);
    }while(!shut&&turnOver());
    lb_gesture(0,0);atomic_store(&lbOpen,0);return 0;
}

#include "say.h"
// 选择菜单：是、否写在问话的那张羊皮纸上，不另开窗口；没有问话的单子是一张纸，每项写清做什么，最后一项就是 B 键
static LBMenu *mn;static int mTop;static CGFloat mX;
static NSString *about(NSString *s){
    static NSDictionary *d;if(!d)d=@{
        @"交易":@"买卖货物",@"商业投资":@"提升这里的发展度",@"军事投资":@"提升这里的武装度",@"物价情报":@"打听各地行情",@"合约":@"签约后才能在此交易",
        @"募集水手":@"招人上船",@"购买宝物":@"看看有什么货",@"卖出宝物":@"把手上的宝物换成钱",@"接受委托":@"看看有什么差事",@"中断委托":@"放弃手上的委托",
        @"住宿一天":@"休息到明天",@"连续住宿":@"一次住上几天",@"出海":@"驶出港口",@"自动移动":@"选好目的地自动航行",@"分配货物":@"在各船之间调整",@"船坞":@"存放与取出船只",
        @"交换船舶":@"在舰队之间调换船只",@"任命舰长":@"给每艘船派人",@"变更队列":@"调整船的先后",@"解散地方舰队":@"船只与人员归队"};
    static NSDictionary *y;if(!y)y=@{@"购买":@"添一艘船",@"卖出":@"把船卖给船厂",@"修理":@"补好船的耐久",@"改造":@"换帆、换炮、改船舱",@"船坞":@"编组船只、任命舰长",@"标准船体":@"从现有的船里挑",@"特别订造":@"照改造好的船再造一艘"};
    return mn->title&&!strcmp(mn->title,"造船厂")&&y[s]?y[s]:d[s];
}
static CGRect mBox(int *lines){                            // 问话那张羊皮纸里能写字的地方。lines：主角开口，一句一行；否则答话排在纸的最底下一行
    *lines=mn->own;if(!mn->talk||mn->n>4||!saying())return CGRectZero;CGRect r=sayBox();
    CGFloat w=0;for(int i=0;i<mn->n;i++)w+=widthOf(zh(mn->item[i].text),KAI,34)+108;return mn->own||w<r.size.width?r:CGRectZero;
}
static void mAnswers(CGRect r,int lines){                  // 答话就写在问话的纸上，指着的压一圈凹槽
    CGFloat x=CGRectGetMaxX(r),h=lines?MIN(60,r.size.height/mn->n):50,y=lines?r.origin.y+(r.size.height-h*mn->n)/2:CGRectGetMaxY(r)-46,most=0;for(int i=0;i<mn->n;i++)most=MAX(most,widthOf(zh(mn->item[i].text),KAI,34));
    for(int j=0;j<mn->n;j++){
        int i=lines?j:mn->n-1-j,on=i==mn->at,ok=mn->item[i].on,back=mn->item[i].id==mn->cancel;NSString *s=zh(mn->item[i].text),*k=on?@"A":back?@"B":nil;CGFloat w=widthOf(s,KAI,34);
        CGRect q=lines?CGRectMake(r.origin.x,y+j*h,MIN(r.size.width,most+100),h-6):CGRectMake(x-w-88,y,w+88,h);if(!lines)x-=w+108;const int tip=byTouch();if(on||tip)hrGroove(q,on&&!tip);if(ok)spot(q,HIT_PICK,i);      // 手指没有“指着的那个”：每句都是一样的框，字居中
        CGFloat base=CGRectGetMidY(q)+12;if(k)knob(k,q.origin.x+30,CGRectGetMidY(q));fit(s,tip&&!lines?CGRectGetMidX(q):q.origin.x+(tip?24:lines?64:56),base,KAI,34,!ok?fade(SEPIA,.55):on&&!tip?WINE:INK,tip&&!lines?C_:L_,q.size.width-(tip?40:60));
    }
}
static int mRows=11;static CGFloat mRowH=64;
static void mFit(const LBMenu *m){                         // 一屏几行、一行多高。单独一张单子在手机上放大 Z 倍，行高到手指那么大；摆不下的滚
    mRowH=m->n>8?56:64;mRows=MIN(m->n,m->talk?8:11);if(m->talk||canvas.tap<=0)return;
    const CGFloat least=canvas.tap/Z;if(least<=mRowH)return;mRowH=least;mRows=MIN(m->n,MAX(4,(int)(((canvas.h-50)/Z-(m->title?160:88))/least)));if(mRows<m->n)mRows=MAX(4,(int)(((canvas.h-50)/Z-(m->title?160:88))/least-.45));
}
static void drawMenu(void){
    int lines;if(saying()&&mn->talk&&!mn->own){CGFloat all=0;for(int i=0;i<mn->n;i++)all+=widthOf(zh(mn->item[i].text),KAI,34)+108;sayRoom(all);}
    CGRect say_=mBox(&lines);if(saying()&&mn->talk){sayOpen();if(say_.size.width>0)mAnswers(say_,lines);unpin();if(say_.size.width>0)return;}
    mFit(mn);const int rows=mRows;const CGFloat h=mRowH,more=rows<mn->n&&!mn->talk?h*.45:0;CGFloat w=0;
    for(int i=0;i<mn->n;i++){NSString *s=zh(mn->item[i].text),*a=about(s);w=MAX(w,widthOf(s,KAI,29)+(a?widthOf(a,KAI,20)+60:0)+(mn->item[i].id==mn->cancel?60:0)+60);}
    CGFloat title=mn->title?116:44,W=MIN(1000,MAX(mn->title?460:380,w+100)),H=title+rows*h+44+more,y=mn->talk?MAX(24,652-H):(1080-H)/2-20,x=mX-W/2;
    CGRect r=CGRectMake(x,y,W,H);if(mn->talk)CGContextSaveGState(cx);else{const CGFloat k=MIN(Z,(canvas.h-50)/H);put(k,x+W/2-(x+W/2)*k,y+H/2-(y+H/2)*k);}sheet(r);   // 单独一张单子：手机上原地放大；压在原程序问话上的不动
    if(mn->title){NSString *t=@(mn->title),*last=zh(mn->item[mn->n-1].text);if([last hasPrefix:@"离开"])t=[last substringFromIndex:2];text(t,x+50,y+78,BRUSH,46,INK,L_);rule(x+48,y+98,x+W-48,y+98,HEX(0x8a6030,.45),1);}
    for(int j=0;j<rows;j++){
        int i=j+mTop,on=i==mn->at,ok=mn->item[i].on,back=mn->item[i].id==mn->cancel;CGRect q=CGRectMake(x+38,y+title+j*h,W-76,h-6);if(on)hrGroove(q,1);else if(j<rows-1)rule(q.origin.x+8,CGRectGetMaxY(q)+3,CGRectGetMaxX(q)-8,CGRectGetMaxY(q)+3,HEX(0x8a6030,.22),1);if(ok)spot(q,HIT_PICK,i);
        Ink c=!ok?fade(SEPIA,.55):on?WINE:INK;CGFloat base=CGRectGetMidY(q)+10,right=CGRectGetMaxX(q)-16;NSString *s=zh(mn->item[i].text),*a=about(s),*v=nil;
        NSRange g=[s rangeOfCharacterFromSet:NSCharacterSet.whitespaceCharacterSet options:NSBackwardsSearch];   // “名目  金额”拆成左右两栏
        if(g.length&&[[s substringFromIndex:g.location+1] rangeOfCharacterFromSet:[NSCharacterSet characterSetWithCharactersInString:@"0123456789"]].length){v=[s substringFromIndex:g.location+1];s=[[s substringToIndex:g.location] stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];}
        if(back){knob(@"B",right-14,CGRectGetMidY(q));right-=lead(44);}
        fit(s,q.origin.x+20,base,KAI,29,c,L_,W-110);
        if(v)text(v,right,base,NUM,28,c,R_);else if(a)text(a,right,base-1,KAI,20,fade(SEPIA,ok?1:.5),R_);
    }
    if(more&&mTop+rows<mn->n){CGContextSaveGState(cx);CGContextClipToRect(cx,YR(CGRectMake(x+38,y+title+rows*h,W-76,more)));CGContextSetAlpha(cx,.45);fit(zh(mn->item[mTop+rows].text),x+58,y+title+rows*h+h*.27+10,KAI,29,INK,L_,W-110);CGContextRestoreGState(cx);}      // 还有的，露半行
    slider(x+W-26,y+title,rows*h-8,mTop,mn->n,rows);unpin();
}
static void menuNow(void){surface();nHit=0;CGContextSaveGState(cx);CGContextClearRect(cx,whole());drawMenu();CGContextRestoreGState(cx);hand();}
int logbook_menu(LBMenu *m){
    LBMenu *outer=mn;mn=m;mTop=0;mX=m->mid?960:692;int done=0,got=-1,n=0,redraw=1;lb_pad();
    do{
        mFit(m);const int rows=mRows,wide=m->n>rows;lb_gesture(wide,(int)(mRowH*(m->talk?1:Z)));const int by_=lb_rolled();
        float x,y;unsigned b=lb_pad();int o=m->at;if(by_&&wide&&n){slide(by_,&m->at,&mTop,m->n,rows);redraw=1;}
        if(overdue(!n))got=m->cancel,done=1;
        else if(n){
            int d=b&(UP|(m->talk?LEFT:0))?-1:b&(DOWN|(m->talk?RIGHT:0))?1:0;if(d)for(int k=0;k<m->n;k++){m->at=(m->at+d+m->n)%m->n;if(m->item[m->at].on)break;}
            if(m->at!=o)lb_sound(SE_MOVE);
            int go=b&A_&&m->item[m->at].on;
            if(tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){m->at=hit[i].arg;go=1;break;}   // 菜单一点就进，不用点两次
            if(go){got=m->item[m->at].id;done=1;lb_sound(SE_OK);redraw=1;}
            else if(b&B_&&m->cancel>=0){got=m->cancel;done=1;lb_sound(SE_BACK);}
        }
        mTop=keep(m->at,mTop,m->n,rows);if(m->at!=o||resized())redraw=1;
        if(redraw){redraw=0;painted(!n,^{menuNow();});}
        if(!n++)atomic_store(&lbOpen,1);
    }while(!done&&turnOver());
    lb_gesture(0,0);atomic_store(&lbOpen,0);mn=outer;dirty=1;return got;
}
#include "trade.h"
static void (*under)(void);                                // 小页垫在哪一页上；空着就垫在游戏画面上
#include "keep.h"
#include "asked.h"
#include "func.h"
#include "slots.h"
#include "deck.h"
#include "chart.h"
#include "market.h"
#include "records.h"
#include "panel.h"
#include "dials.h"
#include "treasure.h"
#include "../../play/cheat/page.h"
#include "rumors.h"
#include "landing.h"
#include "picks.h"
#include "title.h"
#include "annex.h"
#include "heroes.h"
#include "names.h"
#include "part.h"
#include "../../figure/page.h"
static void pcShut(void);                                  // pinch.h
#include "slip.h"
#include "afloat.h"
#include "refit.h"
#include "gift.h"
#include "enlist.h"
#include "yard.h"
#import "../../play/crest/shelf.h"
#import "../../play/crest/page.h"
typedef struct Slipway Slipway;
#include "../../model/slipway.h"
// 晒船图、收图纸（pinch.h），晒纹章、收纹章：挑图、交图归外壳（core_photos），在主线程办，办完回一句。没给就不出这两个钮
static struct{void(*pick)(void(^)(NSString*));void(*give)(NSString*,void(^)(NSString*));}pcDoor;
void core_photos(void *pick,void *give){pcDoor.pick=pick;pcDoor.give=give;}
// 画纹章：盖在当前这一页上面，画完化回来。手指的事它自己收，这里只递键盘和手柄；缝完升帆出海时，把自己的旗舰一张张画给它
void logbook_crest(void){
    const int was=atomic_load(&lbOpen);float x,y;SlipAsk q;int drawn=0;lb_own_slip(&q);const Slipway *h=slipway+MAX(0,MIN(33,q.type));lb_pad();lb_sound(SE_OK);crest_page_open(crest_now(),^(NSData *d){crest_keep(d);logbook_dirty();});      // 画一笔叫存一份，离开画架留一份底：原来只记在内存里，画完什么也不办就关游戏，画就丢了（内测 2026-12-27）
    crest_page_past(^{return crest_spares();},^(NSData *d){crest_spare(d);});if(pcDoor.pick&&pcDoor.give)crest_page_door(^(void (^then)(NSString*)){pcDoor.pick(then);},^(NSString *p,void (^then)(NSString*)){pcDoor.give(p,then);});
    if(slipYard.paint)crest_page_hull(&(CrestHull){h->stern,h->bow,h->half});atomic_store(&lbOpen,1);
    while(crest_page_on()&&turnOver()){
        const unsigned b=lb_pad();lb_tap(&x,&y);if(b&(B_|MINUS))crest_page_key(CREST_BACK);else if(b&Y_)crest_page_key(CREST_UNDO);else if(b&PLUS)crest_page_key(CREST_SEW);else if(b&A_)crest_page_key(CREST_PICK);else if(b&TL)crest_page_key(CREST_LEFT);else if(b&TR)crest_page_key(CREST_RIGHT);else if(b&LEFT)crest_page_key(CREST_AIM_L);else if(b&RIGHT)crest_page_key(CREST_AIM_R);else if(b&UP)crest_page_key(CREST_AIM_U);else if(b&DOWN)crest_page_key(CREST_AIM_D);
        CrestSail s;if(!crest_page_wants(&s))continue;const float keel=h->keel-1.25f/h->metre,one=1.015f*1080/62*.92f*powf(h->metre/1.55f,.26f);   // 一个船身单位几个点，和 sea_slip.mm 的 slipPaint 同一个式子
        q.crest=q.afloat=drawn=1;q.look=0;q.close=0;q.turn=s.turn;q.time=s.time;q.top=s.top;q.slack=s.slack;q.unit=s.px/one;q.x=s.x;q.y=s.y-s.px*keel;const int w=canvas.w,H=canvas.h;const uint64_t t0=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);const uint8_t *m=slipYard.paint(&q,w,H);
        if(m&&s.look){size_t k=0;const size_t all=(size_t)w*H;while(k<all&&m[k*4+3]<40)k++;float at[4];crest_page_found(&s,k/w,slipYard.badge&&slipYard.badge(at)?at:NULL);continue;}
        crest_page_shipped(m,w,H,&s,(clock_gettime_nsec_np(CLOCK_UPTIME_RAW)-t0)/1e6);
    }
    crest_spare(crest_now());if(drawn){slipSeen.m=NULL;if(!slipOpen&&slipYard.clear)slipYard.clear();}lb_tap(&x,&y);atomic_store(&lbOpen,was);dirty=1;
}
#include "pinch.h"
#include "../../play/tavern/page.h"
#include "dues.h"
#include "grant.h"
#include "../../play/lantern/page.h"
#include "tavern.h"
#include "../../play/landmark/wonders.h"
#include "../../play/landmark/plate.h"
#include "../../play/lantern/shelf.h"
#include "relic.h"
#include "court.h"
#include "hall.h"
#include "games/play.h"
