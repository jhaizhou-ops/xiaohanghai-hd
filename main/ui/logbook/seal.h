// 红印章怎么盖。每页的循环都从 lb_pad、tapOn 收按键和点按，印章都由 sealBy 画，所以在这几处做一次，页页都一样：
// 点中印章（或按它的键）→ 印章抬起、落下、压实，当中再点多少下都不算 → 压完才真去办，只办一次。
// 办完人还留在原页的（一行一行花钱的那种），用 sealRow：盖过就收起来，重新点那一行才再出。
// 一页可以有两枚（回主菜单的“是”“否”）：seal_ 是后画的那枚，seal2 是先画的那枚，went 是正盖着的那枚的 mark。只动盖着的，另一枚、垫在底下那页的都不动（内测 某位玩家：点“否”两枚一起缩放）
static struct{uint64_t at,hush;int spot,thud;unsigned b,mark,went;CGRect r;const char *key;}seal_={.spot=-1};static struct{int spot;unsigned b,mark;CGRect r;}seal2={-1};static int sealShut;
enum{SEAL_MS=430,SEAL_HIT=170};                            // 全程；落到纸上那一刻
static double sealMs(void){return (mach_absolute_time()-seal_.at)/24e3;}
static int sealOn(int i,unsigned b,CGRect r){return i>=0&&i<nHit&&hit[i].what==HIT_KEY&&hit[i].arg==(int)b&&CGRectEqualToRect(hit[i].r,r);}
static int sealLive(void){return sealOn(seal_.spot,seal_.b,seal_.r);}      // 印章此刻在页上
static int sealTwo(void){return sealLive()&&seal2.spot<seal_.spot&&sealOn(seal2.spot,seal2.b,seal2.r);}      // 先画的那枚也在
// 连点两下就办（作者 2026-12-27，规矩在 交接/交互.md 第二节）：同一行连点两下，等于点一下选中、再盖一次章。只写在这里，页里各说两句：
//   点中花钱的行时叫 sealArm(名)：这一行挂上号，0.35 秒以内、在差不多的地方再点一下，就替玩家盖。
//   画完那一行对着的印章叫 sealFor(名)：名对得上才盖。章在同一页，或者第二下才翻到的下一页，都一样。没说的章（多问一句的、结总账的）永远盖不到。
// 第二下以后接着点的都不算，要停够 0.35 秒才重新认；翻开一页时手上还没停的那几下也挂不上号；按了键就作废。
enum{TWIN_MS=350};
static struct{uint64_t t;const char *arm;int what,arg,spent,late;unsigned page;CGRect r;CGPoint at;}tapWas;static unsigned pageNo;      // spent：这一串已经办过；late：这一下是跟着上一页的点来的；pageNo：翻开过几页（paintedBy）
static struct{const char *key;uint64_t by;}sealWish;static int sealLoose,looseNext,ghostPale;
static void sealArm(const char *key){if(!tapWas.late&&!tapWas.spent)tapWas.arm=key;}
static void sealFor(const char *key){seal_.key=key;}
static void sealOnly(void){seal_.key=NULL;}                // 这一枚只认亲手点：买船、照样再造、卖船（作者 2026-12-27，连点一直误买船）。那几行也不叫 sealArm
static int tapLate(uint64_t t){return tapWas.t&&(t<tapWas.t||(t-tapWas.t)/24e3>=TWIN_MS);}
static int tapChain(uint64_t t,int i,CGPoint p){           // 点中第 i 处，-1 是空地（头一下翻到了账单，第二下多半落在空处）。还回 0：这一下吃掉
    int there=0;for(int k=0;k<nHit&&!there;k++)there=hit[k].what==tapWas.what&&hit[k].arg==tapWas.arg&&hypot(CGRectGetMidX(hit[k].r)-CGRectGetMidX(tapWas.r),CGRectGetMidY(hit[k].r)-CGRectGetMidY(tapWas.r))<30;      // 刚才那一行还在不在页上：在，就得正点中它；翻到账单了，就看落点还在不在那一行原来的框里
    const int soon=tapWas.t&&!tapLate(t),same=soon&&i>=0&&tapWas.what==hit[i].what&&tapWas.arg==hit[i].arg&&CGRectEqualToRect(tapWas.r,hit[i].r);
    if(soon&&tapWas.arm&&tapWas.page==pageNo&&(same||!there)&&CGRectContainsPoint(tapWas.r,p)&&hypot(p.x-tapWas.at.x,p.y-tapWas.at.y)<MAX(canvas.tap,60)){sealWish.key=tapWas.arm;sealWish.by=mach_absolute_time()+(uint64_t)(24e6*3);tapWas.arm=NULL;tapWas.spent=1;tapWas.t=t;return same;}      // 章已经在眼前就不再点那一行
    const int late=soon&&(tapWas.page!=pageNo||tapWas.late);tapWas.t=t;tapWas.arm=NULL;tapWas.what=i<0?-1:hit[i].what;tapWas.arg=i<0?0:hit[i].arg;tapWas.r=i<0?CGRectNull:hit[i].r;tapWas.at=p;tapWas.spent=0;tapWas.late=late;tapWas.page=pageNo;return 1;
}
static void sealSet(unsigned b,unsigned mark){
    if(seal_.spot<nHit-1&&sealLive())seal2.spot=seal_.spot,seal2.b=seal_.b,seal2.mark=seal_.mark,seal2.r=seal_.r;else seal2.spot=-1;
    seal_.spot=nHit-1;seal_.b=b;seal_.mark=mark;seal_.key=NULL;sealLoose=looseNext;looseNext=0;seal_.r=nHit?hit[nHit-1].r:CGRectNull;
}      // 画完印章、登记过点按以后叫
static void sealDown(unsigned mark){seal_.went=mark;seal_.at=mach_absolute_time();seal_.thud=0;dirty=1;}
static void sealSound(int id){if(id==SE_OK&&seal_.hush&&mach_absolute_time()<seal_.hush){seal_.hush=0;return;}lb_sound(id);}      // 落下去那一刻已经响过，真去办时不再响一遍
static int ghostOver(void);
static unsigned sealPad(unsigned back){                    // 代替 lb_pad、lb_pad_as
    if(ghostPale&&ghostOver())ghostPale=0,dirty=1;         // 淡着的章压实了：重画一张深的
    const unsigned b=lb_pad_as(back);
    if(sealWish.key){if(b||mach_absolute_time()>sealWish.by)sealWish.key=NULL;else if(!seal_.at&&sealLive()&&seal_.key&&!strcmp(seal_.key,sealWish.key)){sealWish.key=NULL;sealDown(seal_.mark);return 0;}}
    const int two=sealTwo();if(!seal_.at){if(b&&sealLive()&&b&seal_.b){sealDown(seal_.mark);return 0;}if(b&&two&&b&seal2.b){sealDown(seal2.mark);return 0;}return b;}
    const int first=two&&seal_.went==seal2.mark;if(!first&&!(sealLive()&&seal_.went==seal_.mark)){seal_.at=0;return 0;}                  // 页换掉了，这一下作废
    dirty=1;if(!seal_.thud&&sealMs()>=SEAL_HIT)seal_.thud=1,lb_sound(SE_OK);
    if(sealMs()<SEAL_MS)return 0;
    seal_.at=0;seal_.hush=mach_absolute_time()+(uint64_t)(24e6*.2);return first?seal2.b:seal_.b;
}
// 章冒在手指底下：点一下翻出账单，章（或脚下那颗同一回事的钮）正好落在刚才点的地方，再点一下就把钱付了，账单都没看见（素材包线 2026-12-29，13 寸 iPad、大屏手机上的“全部修好”）。
// 所以每换一枚章，记下换出它来的那一下点在哪儿：离那儿一指以内的，章露面一秒以内不收；接着点的也不收，要停够 0.7 秒（黑市里点着对话往下翻，一下接一下，半秒来钟一下）。手挪过去点的照收，等都不用等。
// 不碰连点两下就办：那是行自己挂的号（sealArm），走 sealWish，不经过这里
enum{GHOST_MS=1000,GHOST_REST=700};
static struct{uint64_t by;CGPoint at;unsigned page,mark,mark2;int key;}ghost;static int payKey;      // mark：这枚章是哪一枚（写的字、按的键）；key：点了就付钱的是哪个键；by：到什么时候为止。两枚章的页，两枚都护着，mark2 是先画的那枚
static void payHere(int b){payKey=b;}                      // 花钱的钮不是火漆的页（黑市的“买下”、店里的“买这件”），画它以前叫一声，跟章一样管；画的时候浓淡照 ghostInk
static struct{uint64_t t;CGPoint at;}poked;                // 手指末一回真落在哪儿。对话那样不看点在哪、点了就往下翻的页也要记，所以记在取点按的这一处
static int tapTaken(float *x,float *y){if(!lb_tap(x,y))return 0;poked.t=lb_tap_at();poked.at=CGPointMake(*x*canvas.w-MX,*y*canvas.h-MY);return 1;}
#define lb_tap(x,y) tapTaken(x,y)
static void sealFree(void){looseNext=1;}                   // 画章以前叫：这一枚只是往下翻，不花钱，连着点也照收
static void sealShown(void){                               // 每画完一页叫一回（hand）
    const int live=sealLive();const unsigned m=live?seal_.mark|1:payKey?(unsigned)payKey<<1|1:0;ghost.key=live?(int)seal_.b:payKey;payKey=0;ghost.mark2=sealTwo()?seal2.mark|1:0;if(m==ghost.mark&&pageNo==ghost.page)return;ghost.mark=m;ghost.page=pageNo;const uint64_t t=mach_absolute_time();ghost.at=poked.at;ghost.by=m&&!(live&&sealLoose)&&poked.t&&t>=poked.t&&(t-poked.t)/24e3<4000?t+(uint64_t)(24e3*GHOST_MS):0;
}
static int ghostSame(void){return ghost.by&&hypot(poked.at.x-ghost.at.x,poked.at.y-ghost.at.y)<MAX(canvas.tap,60);}      // 手还停在翻出这一页的那一处
static int sealGhost(void){return ghostSame()&&mach_absolute_time()<ghost.by;}
static int ghostKey(int i){return i>=0&&hit[i].what==HIT_KEY&&(hit[i].arg==ghost.key||(sealTwo()&&i==seal2.spot));}
static int sealMiss(int i){return ghostKey(i)&&ghostSame();}      // 没点准、要凑给最近那处的：手没挪过，边上又正好冒出花钱的章，凑过去就是替人付钱，过多久都不凑
static int sealSpare(int i,uint64_t t){          // 这一下点中第 i 处，是不是该不算
    if(!ghostKey(i)||!sealGhost())return 0;ghost.by=MAX(ghost.by,t+(uint64_t)(24e3*GHOST_REST));return 1;
}
static int sealTap(CGFloat x,CGFloat y){                   // tapOn 里叫：这一下归印章就吃掉
    if(seal_.at)return 1;if(!sealLive()||sealGhost())return 0;for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){const int first=sealTwo()&&i==seal2.spot;if(!first&&i!=seal_.spot)return 0;sealDown(first?seal2.mark:seal_.mark);return 1;}return 0;
}
static int ghostOver(void){return !ghost.by||mach_absolute_time()>=ghost.by;}
// 点了不收，得看得出来：不收的那一阵章（钮）是淡的，压实了变深才认，不然手快的人以为没点上。r 按得着的那块，m 是哪一枚。只淡冒在手指底下的，别处冒出来的一露面就是深的
static CGFloat ghostInk(CGRect r,unsigned m,int loose){
    r=onCanvas(r);if(loose||seal_.at||sealWish.key)return 1;const uint64_t t=mach_absolute_time();const int fresh=(m!=ghost.mark&&m!=ghost.mark2)||pageNo!=ghost.page;const CGPoint p=fresh?poked.at:ghost.at;      // 头一张画的时候 sealShown 还没记，照它的算法先算
    if(fresh?!poked.t||t<poked.t||(t-poked.t)/24e3>=4000:ghostOver())return 1;const CGFloat d=MAX(canvas.tap,60)/2;if(!CGRectContainsPoint(CGRectInset(r,-d,-d),p))return 1;ghostPale=1;return .35;
}
// 底下那排键：花钱的（payHere），和页上那枚章同一回事的（桌面上脚下的“盖章”），跟着一样浓淡。章先画，键后画
static CGFloat keyInk(CGFloat x,int b){const int pay=payKey==b,twin=!pay&&sealLive()&&(int)seal_.b==b;return pay||twin?ghostInk(CGRectMake(x-200,1020,200,48),pay?(unsigned)b<<1|1:seal_.mark|1,twin&&sealLoose):1;}
// 画的时候，mark 这一枚：抬到多高（1 平放）、歪几度、影子多深
static void sealPose(unsigned mark,CGFloat *k,CGFloat *turn,CGFloat *high){
    *k=1;*turn=0;*high=1;if(!seal_.at||mark!=seal_.went)return;const double t=sealMs();      // 正画着，点按还没登记，不能问 sealLive
    if(t<90){const double u=t/90;*k=1+.24*u;*high=1+1.6*u;*turn=-3*u;}
    else if(t<SEAL_HIT){const double u=(t-90)/(SEAL_HIT-90),v=u*u;*k=1.24-.33*v;*high=2.6-2.4*v;*turn=-3-3*v;}
    else{const double u=MIN(1,(t-SEAL_HIT)/110);*k=.91+.05*u;*high=.2;*turn=-6;}
}
#define lb_pad() sealPad(B_)
#define lb_pad_as sealPad
#define lb_sound sealSound
