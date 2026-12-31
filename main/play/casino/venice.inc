// 威尼斯 · 折角牌。规则在 faro.h。六张牌亮在玩家面前，押哪张点哪张；她一对一对翻，左边归她、右边归你。赢了收钱，或者折起牌角接着押。
#include "faro.h"
enum{VN_DRAW=OWN,VN_UNDER,VN_UNUNDER,VN_SMILE,VN_SHUFFLE};
static const Take VN_TAKE[]={SHARED(0),{"caught",56},{"doubt",56},{"draw",39},{"under",39},{"ununder",39},{"smile",56},{"shuffle",56}};
enum{VP_PICK=P_OWN,VP_SHUFFLE,VP_TURN,VP_CHEAT,VP_WIN,VP_END};
enum{VK_CARD=K_OWN,VK_TAKE=K_OWN+8,VK_FOLD};
enum{VN_PILE=FARO_KINDS,VN_SHOWN=8};                        // 牌的编号：头六张是亮着让你押的，后头八张轮着当翻出来的
static struct{Faro g;int ready,pair[2],hit,n,seen;double t0;struct{simd_float3 to;double t0;int face,rang;}m[VN_SHOWN];}vn;   // hit 这一对的结果；n 这一轮翻到第几对；m 翻出来的牌，单数右、双数左
static int vnFace(int c){return (12-c/4)*4+c%4;}            // 规则里的牌号 → 扑克牌图上的格子
static float vnRow(void){return final_?1312:1196;}         // 终极一赌时宝物摆在左边，亮牌往下让一让
static simd_float3 vnSpot(int k){return spot(930+206*k,vnRow());}
static void vnClear(void){for(int i=0;i<CARDS;i++)card[i].show=0;memset(vn.m,0,sizeof vn.m);cardCols=13;}
static void vnFly(int side,int c,double wait){const int i=vn.seen++%4*2+side;vn.m[i].to=spot((side?1650:1410)+(vn.seen*37%5-2)*5,985+(vn.seen*23%5-2)*3);vn.m[i].t0=clock_+wait;vn.m[i].face=vnFace(c);vn.m[i].rang=0;}
static void vnTurn(void){                                  // 翻一对
    vn.hit=faro_pair(&vn.g,vn.pair);vn.n++;const float r=fminf(2.4f,1.55f+.2f*vn.n);vnFly(0,vn.pair[0],.58f/r);vnFly(1,vn.pair[1],.85f/r);vn.t0=clock_;act(VN_DRAW,r);go(VP_TURN);
}
static void vnRound(void){                                 // 一轮开始：她使不使坏
    vn.n=0;if(faro_stale(&vn.g)){faro_shuffle(&vn.g);memset(vn.m,0,sizeof vn.m);act(VN_SHUFFLE,1.7f);ring(N_SHUFFLE,1);go(VP_SHUFFLE);return;}
    if(!trial_&&faro_tempted(&vn.g)&&vn.g.left[vn.g.pick]){act(VN_UNDER,1.15f);go(VP_CHEAT);}else if(vn.g.corner&&rnd()<.3){act(VN_SMILE,1.4f);go(VP_CHEAT);}else vnTurn();
}
static void vnDeal(void){if(!vn.ready){vn.g.seed=luck_^(uint64_t)(rnd()*1e15);faro_shuffle(&vn.g);vn.ready=1;}vn.g.pick=-1;vn.g.corner=vn.g.cheat=0;idle();go(VP_PICK);}
static int64_t vnNet(int corner){return faro_worth(corner)*stake_;}            // 折了这么多回以后赢下来，净赚多少（她掏不出更多）
static void vnTake(void){bonus_=vnNet(vn.g.corner)-stake_;banked_=0;settle(0,0,vn.g.corner?F_(@"折角 %@ 回",CN(vn.g.corner)):nil);act(mood_,1.15f);}
static void vnPress(int k){
    if(phase==VP_PICK&&k>=VK_CARD&&k<VK_CARD+FARO_KINDS){faro_bet(&vn.g,k-VK_CARD);ring(N_COIN,.8f);const simd_float3 a=vnSpot(vn.g.pick);const float y=Y0+F*H/a.z,x=X0+F*a.x/a.z;Stack *s=stack+ST_BET_MINE;if(s->n)push(ST_BET_MINE,s->tx,s->ty,x+66,y+62,s->n<8?s->n:8,0);vnRound();return;}
    if(phase==VP_CHEAT&&k==K_HAND&&!caught_&&!wrong){bonus_=vn.g.corner?vnNet(vn.g.corner-1)-stake_:0;caught(vn.g.cheat);return;}
    if(phase==VP_WIN&&k==VK_TAKE)vnTake();else if(phase==VP_WIN&&k==VK_FOLD){banked_=0;vn.g.corner++;vn.g.cheat=0;ring(N_FLIP,.8f);dirty_=1;vnRound();}
}
static void vnStep(double t,float dt){(void)dt;
    const int on=phase>=P_OWN||phase==P_PAY;
    for(int i=0;i<FARO_KINDS;i++){Card *c=card+i;c->show=on;c->face=vnFace(i*4+(i*3+1)%4);c->at=vnSpot(i);c->at.y=.012f;c->under=0;c->lit=i==vn.g.pick;const float bend=i==vn.g.pick&&vn.g.corner?.10f*vn.g.corner:0;c->at.y+=.30f*bend;c->q=simd_mul(spin(.02f*(i%3-1),0,1,0),spin(-bend,.7f,0,.7f));}      // 折了角的那张翘起来
    for(int i=0;i<VN_SHOWN;i++){Card *c=card+VN_PILE+i;const float u=vn.m[i].t0?(t-vn.m[i].t0)/.26f:-1;if(!on||u<0){c->show=0;continue;}const float e=easeS(u);const simd_float3 a=spot(1800,900);c->show=1;c->at=a+(vn.m[i].to-a)*e;const int age=(vn.seen-1-(i%2)-i/2*2+64)%8/2;
        c->at.y=.012f+.004f*(4-age)+.22f*sinf(fminf(u,1)*M_PI);c->face=vn.m[i].face;c->lit=age>1?-1:c->face/4==12-vn.g.pick;c->under=-1;const float turned=M_PI*(1-easeS(u*1.15f-.15f));c->q=simd_mul(spin((i*37%7-3)*.02f,0,1,0),spin(turned,0,0,1));if(!vn.m[i].rang){vn.m[i].rang=1;ring(N_CARD,1);}}
    if(phase==VP_WIN&&hisTake==VN_DRAW&&acted(.02f))idle();      // 等你收钱还是折角：翻完牌别定在最后一格
    if(phase==VP_SHUFFLE&&acted(.05f))vnRound();
    else if(phase==VP_CHEAT){
        if(caught_||wrong){if(held()>1.7f){if(!caught_)bonus_=0;settle(!caught_,0,nil);act(mood_,1.15f);}return;}
        if(hisTake==VN_UNDER){if(acted(.02f))act(VN_UNUNDER,1.4f);}else if(acted(.04f))vnTurn();}
    else if(phase==VP_TURN){const double s=t-vn.t0;if(s>.95&&vn.hit){dirty_=1;if(vn.hit==2){vn.g.won=1;go(VP_END);}else{vn.g.won=0;const int more=vn.g.corner<FARO_CORNERS&&!final_&&!free_&&vnNet(vn.g.corner)<him->purse+stake_;if(more){banked_=1;go(VP_WIN);}else go(VP_END);}}
        else if(s>.85&&!vn.hit){if(faro_rest(&vn.g)<2){faro_shuffle(&vn.g);act(VN_SHUFFLE,1.7f);go(VP_SHUFFLE);}else vnTurn();}}
    else if(phase==VP_END&&held()>.7f){if(vn.g.won){settle(1,0,vn.pair[0]/4==vn.g.pick&&vn.pair[1]/4==vn.g.pick?@"两张都是，算她的":nil);act(mood_,1.15f);}else vnTake();}
}
static CGPoint vnAt(simd_float3 a,float dy){return onScreen(X0+F*a.x/a.z,Y0+F*H/a.z+dy);}
static void vnDraw(CGFloat R){
    const int h=cH;for(int i=0;i<FARO_KINDS;i++){const CGPoint a=vnAt(vnSpot(i),88);if(phase==VP_PICK){const CGPoint c=vnAt(vnSpot(i),0);spotHit(CGRectMake(c.x-100*cK,c.y-90*cK,200*cK,200*cK),VK_CARD+i);}
        NSString *s=F_(@"剩 %d",vn.g.left[i]);const CGFloat z=32,W=span(s,z,0)+24;slip(CGRectMake(a.x-W/2,a.y-22,W,44),i==vn.g.pick?FRESH:PAPER,(unsigned)i+60,.94);text(s,a.x,a.y+z*.34,z,i==vn.g.pick?WINE:INK,1,0);}
    if(vn.seen&&phase!=VP_PICK){const CGPoint a=onScreen(1410,1075),b=onScreen(1650,1075);text(@"归她",a.x,a.y,34,0xe8dcc0,1,1);text(@"归你",b.x,b.y,34,0xf3d58a,1,1);}
    if(phase==VP_PICK)telling(@"押哪一张？",52,INK);
    if(vn.g.corner&&phase!=VP_WIN&&!caught_&&!wrong){NSString *s=F_(@"折角 %@ 回，押着 %@",CN(vn.g.corner),cash(vnNet(vn.g.corner-1)+stake_));words(s,R-span(s,44,1)-53,h-170,44,900,PAPER,INK,1);}
    if(phase==VP_WIN){NSString *s[2]={F_(@"折角，再押 %@",cash(vnNet(vn.g.corner)+stake_)),F_(@"收钱 ＋%@",cash(vnNet(vn.g.corner)))};const int k[2]={VK_FOLD,VK_TAKE};keysFrom(R,h-150,46,1,s,k,FRESH);keysFrom(R,h-272,46,1,s+1,k+1,PAPER);lead=VK_TAKE;}      // 叠成两行，不盖牌
    hisHand(1420,790,1960,1000,phase==VP_CHEAT);
}
static void vnRobot(double t){                             // 录片用：挑剩得少的押，头一回赢了折个角，再赢就收；十回抓得住七回
    if(t<robotAt)return;if(phase==VP_PICK&&held()>.8f){int b=0;for(int i=1;i<FARO_KINDS;i++)if(vn.g.left[i]&&(vn.g.left[i]<vn.g.left[b]||!vn.g.left[b]))b=i;press(VK_CARD+b);robotAt=t+.5;}
    else if(phase==VP_WIN&&held()>1.2f){press(vn.g.corner<1?VK_FOLD:VK_TAKE);robotAt=t+.5;}
    else if(phase==VP_CHEAT&&vn.g.cheat&&hisTake==VN_UNDER&&t-now->at>.9){if(rnd()<.7)press(K_HAND);robotAt=t+3;}
}
static const City CITY_VENICE={VENICE,{"venice",520,2.36f,826,{520,0,2380,1240},{520,0,2380,1240},{600,940,640,290},{1100,800,900,240},300,80,.bet={1115,990,1230,1012},.tell=2085,.cards=1},VN_TAKE,vnDeal,vnPress,vnStep,vnDraw,vnClear,vnRobot,NULL,
    .name="折角牌",.rule={"桌上六样牌，点一样押上。每样一共四张，还剩几张写在底下；快翻完了，她就重新洗牌。",
        "她一对一对翻：左边归她，右边归你。先翻到你押的那样，在谁那边，谁赢。一对两张都是，算她的。",
        "赢了可以收钱，也可以折个角，连本带利接着押，最多折三回：一共赚三倍、七倍、十五倍，她的钱不够赔，就赔到光。输一回，全没。",
        "折了角，她就可能使坏，越折越要当心。觉得她手脚不干净，就按住她的手：抓着了赔你双倍，抓错了，这把算你输。"},
    .greet="请坐。六张牌，您押一张。左边归我，右边归您。",.trial={"第一把不记账，您试试手。","好了，账本翻开了。请押。"},.bye={"赢了知道走，您比我丈夫聪明。","账记下了。门在您身后。","慢走。甜酒给您留着。"},.again={"您又来了。这个月的账，刚开了新的一页。","二十万。请。"},.once="这个月的账已经合上了。下个月请早。",.poor="您的钱袋太轻，风一吹就走。攒够了再来。",
    .broke={"……输光了。账上一个子儿也不剩。","请等一等。","有一家人，祖上出过远门，走到大汗跟前。后来家败了，拿这个抵赌账，说是铜的。","我也一直当它是铜的，拿来压信纸。去年一个拓印的老先生看了，手抖得厉害。","这是大汗给的通行金牌。最后一把，拿您那二十万赌它。"},.regain={"……还好。信纸还有东西压。","钱回来了，牌子我也收好。请接着坐。"},
    .quit={"拿走吧。拿着它，从前走遍天下没人敢拦。","我丈夫坐了二十年庄。他死后我翻开账本，家产早就输光了。","我会算账，以为能比他强。结果照样输，就是输得慢一点。","我坐庄这些年，赚的都是输了还不肯走的客人。今天轮到我不肯走了。","往后我不坐庄了。您来，咱们只打牌，谁输谁请一杯甜酒。"},
    .friend_={"您来了。甜酒已经倒好。","不记账，谁输谁喝。"},.guest={"%@的窗子真大，看得见船回来。","请坐。今天谁输谁喝。"},.homeless={"请我去府上？府上在哪一条运河边？","等您有了自己的城，我一定去。"},.coming={"%@？您自己的城？","您那儿潮不潮？我的牌怕潮，得装在匣子里带去。","我把面具留在家里。"},
    .slipped="……您的眼睛，该去当庄家。",.wronged="我只是笑了笑。这一把算您输。",.early={"您有什么吩咐？","请看牌，别看我的手。"},.toast={"她举杯，一口喝尽","这杯您喝"},.last="押二十万，赌她的金牌",.gem="大汗的通行金牌",.gemWon="大汗的金牌，归你了",.about={"马可·波罗一家带回来的。","持牌的人走到哪里，","哪里就供马、供饭、供宿。","一三一〇年以后，下落不明。"}};
