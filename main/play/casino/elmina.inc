// 圣乔治 · 播棋。规则在 sow.h。二十四颗籽一颗颗真撒：抓起来的那几颗依次飞进坑里，凑成两三颗的飞到收它的人那边。
#include "sow.h"
enum{EL_SOW=OWN,EL_REAP,EL_THINK,EL_PALM,EL_UNPALM,EL_SMILE};
static const Take EL_TAKE[]={SHARED(0),{"caught",56,0,1},{"doubt",56,0,1},{"sow",56,0,1},{"reap",39,0,1},{"think",56},{"palm",39,0,1},{"unpalm",39,0,1},{"smile",56}};
enum{EP_MINE=P_OWN,EP_HIS,EP_SOW,EP_PALM,EP_END};
enum{EK_PIT=K_OWN};
enum{EL_HIS=SOW_PITS,EL_MINE};                              // 籽在哪：0–7 八个坑，8 他收的，9 我收的
static const float EL_AT[10][2]={{1120,1046},{1417,1046},{1705,1046},{1995,1046},{1953,960},{1691,960},{1432,960},{1171,960},{2360,930},{2430,1190}};
static struct{Sow g;uint64_t seed;int last,palmed,cheat,at[SOW_SEEDS],reap,took,mover,skip,why,voided;double skipAt,until;struct{int where,slot;simd_float3 from,to;double t0;}s[SOW_SEEDS];}el;
static simd_float3 elSpot(int w,int k){                     // 第 w 处的第 k 颗摆在哪：从正中往外绕着放，多了摞第二层
    const simd_float3 c=spot(EL_AT[w][0],EL_AT[w][1]);const int up=w<SOW_PITS?k/7:k/9;if(w<SOW_PITS)k%=7;else k%=9;const float r=.165f*sqrtf(k+.15f)*(up?.8f:1),a=k*2.4f+w;return c+simd_make_float3(r*cosf(a)*1.15f,up*.13f,r*sinf(a)*.95f);
}
static int elCount(int w){int n=0;for(int i=0;i<SOW_SEEDS;i++)n+=el.s[i].where==w;return n;}
static void elGo(int i,int w,double wait){const int k=elCount(w);el.s[i].from=seed[i].at;el.s[i].where=w;el.s[i].slot=k;el.s[i].to=elSpot(w,k);el.s[i].t0=clock_+wait;}
static void elClear(void){memset(seed,0,sizeof seed);}
static int elPick(int w){int b=-1;for(int i=0;i<SOW_SEEDS;i++)if(el.s[i].where==w&&(b<0||el.s[i].slot>el.s[b].slot))b=i;return b;}      // 从 w 处拿最上头那颗
static NSString *elWhy(void){                              // 为什么收盘。桌上还有籽就停下来的，不说一声就像没下完（内测 某位玩家）
    switch(el.why){case 1:return @"你收到十三颗，过半了，你赢";case 2:return @"他收到十三颗，过半了，他赢";case 3:return @"走满二十四手，收盘　剩下的各归各家";case 4:return @"你没有能走的籽了，收盘　剩下的各归各家";case 5:return @"他没有能走的籽了，收盘　剩下的各归各家";}return nil;
}
static void elTell(const char *w){static int on=-1;if(on<0)on=getenv("CASINO_TELL")!=NULL;if(on)fprintf(stderr,"[播棋] %.1f 秒 %s\n",clock_,w);}      // 走查找时候用
static void elTurn(void){if(el.g.over){elTell(elWhy().UTF8String?:"没说为什么");el.until=clock_+1.9;go(EP_END);return;}if(el.g.turn){el.until=clock_+.35+.5*rnd();if(rnd()<.35)act(EL_THINK,1.5f);go(EP_HIS);}else{idle();go(EP_MINE);}}
static void elDeal(void){
    memset(&el,0,sizeof el);el.seed=luck_^(uint64_t)(rnd()*1e15);sow_open(&el.g,rnd()<.5);for(int i=0;i<SOW_SEEDS;i++){const int w=i/3;el.s[i].where=w;el.s[i].slot=i%3;seed[i].at=spot(1560,840);el.s[i].from=seed[i].at;el.s[i].to=elSpot(w,i%3);el.s[i].t0=clock_+.02*i;seed[i].big=.100f;seed[i].tone=1;}ring(N_SCOOP,1);el.until=clock_+.9;el.took=-1;go(EP_SOW);el.reap=0;
}
static void elMove(int p){                                 // 抓起 p 坑，一颗颗撒；收子等撒完再收
    int n=sow_path(&el.g,p,el.at),mine[SOW_SEEDS],k=0;for(int i=0;i<SOW_SEEDS;i++)if(el.s[i].where==p)mine[k++]=i;for(int i=0;i<k;i++)el.s[mine[i]].where=-1;const double lead=el.g.turn?.45:.05;el.skip=-1;for(int i=0;i<k&&i<n;i++){const int far=i>=SOW_PITS-1;if(far&&el.skip<0)el.skip=p,el.skipAt=clock_+lead+.15*i;elGo(mine[i],el.at[i],lead+.15*i+(far?.35:0));}      // 转满一圈：原坑上写“跳过”，等人看见了再往下撒
    el.mover=el.g.turn;Sow h=el.g;h.pit[p]=0;for(int i=0;i<n;i++)h.pit[el.at[i]]++;int take[SOW_SIDE];const int r=sow_reap(&h,el.at[n-1],el.g.turn,take);el.reap=r;el.voided=0;if(!r){const int q=el.at[n-1],foe=!el.g.turn;int sum=0;for(int i=q;i>=0&&i/SOW_SIDE==foe&&(h.pit[i]==2||h.pit[i]==3);i--){sum+=h.pit[i];if(i%SOW_SIDE==0)break;}el.voided=sum>0;}      // 凑成了却没收：是一口气收光，不算数
    for(int i=0;i<r;i++)el.at[i]=take[i];const int who=el.g.turn;sow_move(&el.g,p);el.why=!el.g.over?0:el.g.got[0]>SOW_SEEDS/2&&!who?1:el.g.got[1]>SOW_SEEDS/2&&who?2:el.g.moves>=SOW_LONG?3:el.g.turn?5:4;el.took=0;el.until=clock_+lead+.15*n+.38+(el.skip>=0?.35:0)+(el.voided?1.3:0);if(el.mover)act(EL_SOW,1.7f);else ring(N_SCOOP,.6f);go(EP_SOW);
}
static void elPress(int k){
    if(phase==EP_MINE&&k>=EK_PIT&&k<EK_PIT+SOW_SIDE&&sow_can(&el.g,k-EK_PIT)){el.last=k-EK_PIT;elMove(k-EK_PIT);return;}
    if(phase==EP_PALM&&k==K_HAND&&!caught_&&!wrong)caught(el.cheat);
}
static void elSweep(void){for(int i=0;i<SOW_SEEDS;i++){const int w=el.s[i].where;if(w<SOW_PITS){el.s[i].where=-1;elGo(i,w<SOW_SIDE?EL_MINE:EL_HIS,.02*i);}}ring(N_SCOOP,1);}      // 收盘：各家坑里的归各家。过半就赢的那种不收，桌上的籽不算数
static void elStep(double t,float dt){(void)dt;
    if(phase<P_OWN&&phase!=P_PAY){for(int i=0;i<SOW_SEEDS;i++)seed[i].show=0;return;}
    for(int i=0;i<SOW_SEEDS;i++){const float u=(t-el.s[i].t0)/.24f;if(u<0){seed[i].show=1;continue;}const float e=easeS(u);const simd_float3 was_=seed[i].at;seed[i].show=1;seed[i].at=el.s[i].from+(el.s[i].to-el.s[i].from)*e;seed[i].at.y+=.42f*sinf(fminf(u,1)*M_PI);if(u>=1&&was_.y>el.s[i].to.y+.001f)ring(N_SEED,.9f);}
    static int was_;const int say_=phase==EP_SOW?(el.skip>=0&&t>=el.skipAt&&t<el.skipAt+1.1)|(el.voided&&t>el.until-1.5)<<1:0;if(say_!=was_){was_=say_,dirty_=1;if(say_)elTell(say_&1?"跳过原坑":"收光不算");}
    if(phase==EP_SOW&&t>el.until){
        if(el.took<0)elTurn();
        else if(el.took<el.reap){const int w=el.at[el.took++];for(int i;(i=elPick(w))>=0;){el.s[i].where=-1;elGo(i,el.mover?EL_HIS:EL_MINE,0);}ring(N_SCOOP,.9f);el.until=t+.32;dirty_=1;if(el.mover&&el.took==1)act(EL_REAP,1.6f);}
        else{if(el.g.over&&el.why>2&&elCount(EL_HIS)+elCount(EL_MINE)<SOW_SEEDS){elSweep();el.reap=el.took=0;el.until=t+1;}else elTurn();}}
    else if(phase==EP_HIS&&t>el.until){
        if(!el.palmed&&!trial_&&sow_tempted(&el.g,&el.seed)){el.palmed=el.cheat=1;act(EL_PALM,1.15f);go(EP_PALM);}else if(!el.palmed&&rnd()<.07){el.cheat=0;act(EL_SMILE,1.4f);go(EP_PALM);}
        else elMove(sow_think(&el.g,&el.seed,sowWay.deep,sowWay.slip));}
    else if(phase==EP_PALM){
        if(caught_||wrong){if(held()>1.7f){settle(!caught_,0,nil);act(mood_,1.15f);}return;}
        if(hisTake==EL_PALM&&acted(.02f)){const int had=el.g.got[1],p=sow_palm(&el.g);for(int n=el.g.got[1]-had;n>0&&p>=0;n--){const int i=elPick(p);if(i<0)break;el.s[i].where=-1;elGo(i,EL_HIS,0);el.s[i].from=el.s[i].to;}act(EL_UNPALM,1.4f);dirty_=1;}
        else if(hisTake!=EL_PALM&&acted(.05f)){el.cheat=0;if(el.g.over)elTurn();else elMove(sow_think(&el.g,&el.seed,sowWay.deep,sowWay.slip));}}
    else if(phase==EP_END&&t>el.until){settle(sow_lost(&el.g),0,F_(@"%d 颗对 %d 颗",el.g.got[0],el.g.got[1]));act(mood_,1.15f);}
}
static void elDraw(CGFloat R){
    const int mine=phase==EP_MINE;for(int w=0;w<SOW_PITS;w++){const int n=elCount(w);const CGPoint a=onScreen(EL_AT[w][0],EL_AT[w][1]+(w<SOW_SIDE?66:-80));const int can=mine&&w<SOW_SIDE&&sow_can(&el.g,w);NSString *s=F_(@"%d",n);int got=0;if(can){Sow h=el.g;got=sow_move(&h,w);if(got)s=F_(@"%d　收 %d",n,got);}      // 坑里几颗；走这一坑马上能收的，写出来
        const CGFloat z=34,W=span(s,z,1)+26;slip(CGRectMake(a.x-W/2,a.y-23,W,46),can?FRESH:PAPER,(unsigned)w+40,.94);text(s,a.x,a.y+z*.35,z,got?WINE:INK,1,1);if(can){const CGPoint c=onScreen(EL_AT[w][0],EL_AT[w][1]);spotHit(CGRectMake(c.x-140*cK,c.y-60*cK,280*cK,170*cK),EK_PIT+w);hit[nHit-1].cap=CGPointMake(a.x-W/2-22,a.y);}}
    for(int k=0;k<(square()&&mine&&el.g.moves<2?1:2);k++){const CGPoint a=onScreen(EL_AT[EL_HIS+k][0],EL_AT[EL_HIS+k][1]+(k?74:62));NSString *s=F_(k?@"你收了 %d":@"他收了 %d",elCount(EL_HIS+k));const CGFloat z=38,W=span(s,z,1)+34;const CGFloat x=MIN(a.x-W/2,R-W);slip(CGRectMake(x,a.y-26,W,52),k?FRESH:PAPER,(unsigned)k+50,.95);text(s,x+W/2,a.y+z*.35,z,k?WINE:INK,1,1);}
    if(phase==EP_SOW&&el.skip>=0&&clock_>=el.skipAt&&clock_<el.skipAt+1.1){const CGPoint a=onScreen(EL_AT[el.skip][0],EL_AT[el.skip][1]+(el.skip<SOW_SIDE?66:-80));NSString *s=@"原坑，跳过";const CGFloat z=36,W=span(s,z,1)+30;slip(CGRectMake(a.x-W/2,a.y-24,W,48),FRESH,70,1);text(s,a.x,a.y+z*.35,z,WINE,1,1);}
    lead=EK_PIT+el.last;int held_=0;for(int i=0;i<SOW_SIDE;i++)held_|=mine&&el.g.pit[i]&&!sow_can(&el.g,i);
    if(phase==EP_END&&el.why)telling(elWhy(),48,el.why==2?SEPIA:WINE);else if(phase==EP_SOW&&el.voided&&clock_>el.until-1.5)telling(@"一口气收光对方，不算数",48,WINE);
    else if(held_)telling(@"他那边空了，得撒一颗过去",48,INK);else if(mine&&el.g.moves<2)telling(keyed()?@"选你这排的一个坑":@"点你这排的一个坑",48,INK);
    else if(mine&&el.g.moves>=SOW_LONG-6)telling(F_(@"再走 %@ 手就收盘",CN(SOW_LONG-el.g.moves)),44,INK);
    hisHand(980,790,1420,1010,phase==EP_PALM);
}
static void elRobot(double t){                             // 录片用：看三步，偶尔走神；两回抓一回
    if(t<robotAt)return;if(phase==EP_MINE&&held()>.9f){press(EK_PIT+sow_think(&el.g,&el.seed,3,.08));robotAt=t+.4;}
    else if(phase==EP_PALM&&el.cheat&&hisTake==EL_PALM&&t-now->at>.9){if(robotSeen++%2==0)press(K_HAND);robotAt=t+3;}
}
static const City CITY_ELMINA={ELMINA,{"elmina",540,2.36f,803,{280,0,2290,1340},{280,0,2290,1340},{280,930,620,250},{960,880,1160,210},386,70,.bet={1192,1392,1328,1406}},EL_TAKE,elDeal,elPress,elStep,elDraw,elClear,elRobot,NULL,
    .name="播棋",.rule={"靠你这边四个坑是你的。轮着走，一回抓起自己一个坑里的籽，逆时针一坑撒一颗。",
        "最后一颗落在他的坑里，凑成两颗或三颗，就全归你；紧挨着的前一坑也是两三颗，接着收。",
        "先收到十三颗的赢。走到头都没到，坑里剩的各归各家，谁多谁赢；一样多，算他赢。",
        "觉得他手脚不干净，就按住他的手：抓着了赔你双倍，抓错了，这把算你输。"},
    .greet="坐，孩子。这盘棋，我爷爷的爷爷就在下。",.trial={"来，孩子，先下一盘玩玩，不算钱。","会下了。下一盘，咱们押点什么。"},.bye={"赢了就回家，好孩子。","输了不丢人。回去吃顿好的，睡一觉。","去吧。出海当心风浪。"},.again={"又来了。海边风大，正好下棋。","二十万，还是老数目。"},.once="这个月下过了。棋跟庄稼一样，得歇一季。",.poor="孩子，先把肚子填饱。棋盘又不会跑。",
    .broke={"……一颗也没给我剩下。","别急着走。","很早以前，这片地上有个大国，王有一块整的金子，大得拿来拴马。","我祖上给王牵马。国破那天，他拿斧子剁下一角，揣在怀里跑到海边。","传到我是第十一代。最后一盘，你赢了，它就归你。"},.regain={"祖宗保佑。胡子都要掉光了。","金子保住了，二十万也回来了。接着下。"},
    .quit={"拿去。这金子在我家藏了十一代，没给谁换过一顿饱饭。","我跟人下了五十年棋，赢了别人的牛，输了自己的船。","老了才想通，下棋就该图个高兴，别拿牛和船去押。","年轻人总想一把收光。你看，一把收光的，规矩里不算数。","往后不赌了。你来，咱们光下棋。输的人去打酒。"},
    .friend_={"来，孩子，棋盘给你摆好了。","输的人打酒。"},.guest={"%@的海，跟我们这边的一个味道。","坐下，来一盘。"},.homeless={"去你家？你的家在哪片海边？","等你有了自己的城，我带着棋盘去。"},.coming={"%@……你一块石头一块石头垒起来的？","好。坐船我不怕，我年轻时候也有过一条船。","棋盘我自己扛去。"},
    .slipped="……哈，老骨头，手不听使唤。",.wronged="孩子，看清楚，空的。这一盘算你输。",.early={"怎么了，孩子？","别急，孩子，看棋。"},.toast={"他笑着喝了一大口","这杯你打"},.last="押二十万，赌他的金子",.gem="加纳王的金块",.gemWon="加纳王的金块，归你了",.about={"书上说，加纳的王","有一块三十磅的整金，拿来拴马。","国破那天，被剁下一角，","传了十一代。"}};
