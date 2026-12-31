// 大阪 · 花牌凑九点。规则在 nine.h。牌是真立体的薄片，从她手里的牌垛飞出来；她的手盖在牌前面时，照片段里抠出来的遮挡让开。
#include "nine.h"
enum{OS_DEAL=OWN,OS_DRAW,OS_GLAD,OS_SOUR,OS_FLIP,OS_SWAP,OS_UNSWAP,OS_SMILE};
static const Take OS_TAKE[]={SHARED(0),{"caught",56},{"doubt",56},{"deal",56,0,1},{"draw",39,0,1},{"glad",56,0,1},{"sour",56,0,1},{"flip",39,0,1},{"swap",39},{"unswap",39,0,1},{"smile",73}};
enum{OP_DEAL=P_OWN,OP_ASK,OP_HER,OP_DARE,OP_BEAT,OP_FLIP};
enum{OK_TAKE=K_OWN,OK_HOLD,OK_FOLD,OK_STAY,OK_TWICE};
static struct{Nine g;int cheat,drew,shown;struct{simd_float3 from,to;float t0,last,flipAt,lift;int rang;}m[6];}os_;   // m：每张牌从哪飞到哪、几时翻过来；0–2 我的，3–5 她的
static struct{int month,lost,said,folded;}osNight;            // 这一晚：连着跟输了几手、她提点过几回、弃过牌没有。换了月份就从头数
static const char *const OS_HINT[2]={"我刚上桌那年，什么牌都跟，输得最惨。这么小的牌就弃了吧，弃了只赔一半。","又是小牌，弃了吧。等拿到八点、九点，你再加倍。"};
static void osHint(void){                                 // 连输三手，手上又不到五点：她顺口说一句（内测 某位玩家）。不到五点跟到底，十把赢不到两把，弃了确实少输
    if(trial_||free_||final_||osNight.folded||osNight.said>1||osNight.lost<3||nine_of(&os_.g,0)>4)return;say(@(OS_HINT[osNight.said++]),38);osNight.lost=0;fprintf(stderr,"[花牌] 第 %.1f 秒提点第 %d 回，手上 %d 点\n",clock_,osNight.said,nine_of(&os_.g,0));
}
static float osShift(void){return fminf(0,cX+(cW-safe-(tight()?480:720))/cK-2010);}                            // 右下的纸条要占地方，窄屏把牌往左让
static simd_float3 osSpot(int i){return i<3?spot(1240+243*i+osShift(),1300):spot(1395+186*(i-3),1100);}
static void osFly(int i,double wait){                      // 从牌垛飞到位；自己的落下就翻开
    const simd_float3 deck=spot(1270,1040);os_.m[i]=(typeof(os_.m[0])){deck+simd_make_float3(0,.35f,0),osSpot(i),clock_+wait,.34f,i<3?clock_+wait+.40:1e9,0,0};card[i]=(Card){deck,spin(M_PI,0,0,1),0,0,os_.g.card[i/3][i%3]-1,i>=3};
}
static void osClear(void){for(int i=0;i<CARDS;i++)card[i].show=0;}
static void osDeal(void){
    if(osNight.month!=month_)memset(&osNight,0,sizeof osNight),osNight.month=month_;
    os_.g.seed=luck_^(uint64_t)(rnd()*1e15);nine_deal(&os_.g);os_.cheat=os_.drew=os_.shown=0;osFly(0,.20);osFly(3,.48);osFly(1,.76);osFly(4,1.04);act(OS_DEAL,1.55f);go(OP_DEAL);
}
static void osHers(void){                                  // 轮到她：要不要第三张，然后看牌
    if(nine_wants(&os_.g)){nine_take(&os_.g,1);os_.drew=1;osFly(5,.22);act(OS_DRAW,1.5f);}else os_.drew=0;nine_look(&os_.g);go(OP_HER);
}
static int64_t osMore(void){int64_t v=stake_;if(trial_)return v;if(v>gold)v=gold;if(v>him->purse)v=him->purse;return v;}      // 加倍还能再押多少
static void osPress(int k){
    if(phase==OP_ASK){if(k==OK_TAKE){nine_take(&os_.g,0);osFly(2,.2);act(OS_DRAW,1.5f);until_=clock_+1.05;phase=OP_DEAL;since=clock_;dirty_=1;}else if(k==OK_HOLD)osHers();return;}
    if(phase==OP_DARE&&k>=OK_FOLD&&k<=OK_TWICE){
        ring(k==OK_STAY||k==OK_TWICE?N_CLAP:N_CLICK,1);hisWord=nil;if(k==OK_FOLD){if(!trial_)osNight.folded=1;settle(1,1,nil);act(WIN,1.15f);return;}
        myWord=k==OK_TWICE?@"加倍！":@"跟，开牌！";if(k==OK_TWICE){const int64_t v=osMore();if(v>0)ante(v);}
        os_.cheat=!trial_&&nine_tempted(&os_.g);if(os_.cheat)act(OS_SWAP,1.2f);else if(rnd()<.3)act(OS_SMILE,1.7f);until_=clock_+.45;go(OP_BEAT);return;}
    if(phase==OP_BEAT&&k==K_HAND&&!caught_&&!wrong)caught(os_.cheat);
}
static void osStep(double t,float dt){(void)dt;
    const int seen=caught_||wrong;
    for(int i=0;i<6;i++){typeof(os_.m[0]) *m=os_.m+i;Card *c=card+i;if(phase<P_OWN&&phase!=P_PAY){c->show=0;continue;}const float u=(t-m->t0)/m->last;if(!m->last||u<0||i%3>=os_.g.n[i/3]){c->show=0;continue;}
        c->show=1;const float e=easeS(u);if(u<1&&!m->rang){m->rang=1;ring(N_CARD,1);}c->at=m->from+(m->to-m->from)*e;c->at.y=.012f+(1-e)*.35f+.10f*sinf(fminf(u,1)*M_PI);
        float turned=M_PI*(1-easeS((t-m->flipAt)/.26f));c->at.y+=.30f*fabsf(sinf(turned));if(t>m->flipAt&&m->rang==1){m->rang=2;ring(N_FLIP,1);}
        float peek=0;if(i==4&&(hisTake==OS_GLAD||hisTake==OS_SOUR)){const float q=(t-now->at)*now->rate;peek=.17f*easeS((q-.55f)/.25f)*(1-easeS((q-1.35f)/.25f));}      // 她掀起手底下那一张
        c->q=simd_mul(spin((i*37%7-3)*.012f+(1-e)*.9f,0,1,0),simd_mul(spin(-peek,1,0,0),spin(turned,0,0,1)));c->at.y+=.53f*sinf(peek);}
    if(phase==OP_DEAL&&held()>(os_.g.n[0]<3?1.95f:1.0f)&&(os_.g.n[0]<3||t>until_)){if(os_.g.n[0]<3){idle();go(OP_ASK);}else osHers();}
    if(phase==OP_HER){if(hisTake!=OS_GLAD&&hisTake!=OS_SOUR){if(held()>(os_.drew?1.0f:.15f))act(os_.g.glad?OS_GLAD:OS_SOUR,1.15f);}else if(acted(.75f)){go(OP_DARE);osHint();}}
    if(phase==OP_DARE&&(hisTake==OS_GLAD||hisTake==OS_SOUR)&&acted(.02f)){if(hisWord)act(TALK_A,1);else idle();}
    if(phase==OP_BEAT){
        if(seen){if(held()>1.6f){settle(!caught_,0,nil);act(mood_,1.15f);}}
        else if(hisTake==OS_SWAP){if(acted(.02f)){nine_swap(&os_.g);card[2+os_.g.n[1]].face=os_.g.card[1][os_.g.n[1]-1]-1;act(OS_UNSWAP,1.3f);}}
        else if((hisTake==OS_UNSWAP||hisTake==OS_SMILE)?acted(.04f):t>until_){myWord=nil;act(OS_FLIP,1.35f);for(int i=0;i<os_.g.n[1];i++)os_.m[3+i].flipAt=t+.42+.16*(os_.g.n[1]-1-i);go(OP_FLIP);}}
    if(phase==OP_FLIP&&held()>1.25f&&!os_.shown){os_.shown=1;dirty_=1;}
    if(phase==OP_FLIP&&held()>1.75f){nine_settle(&os_.g);if(!trial_)osNight.lost=os_.g.won?osNight.lost+1:0;NSString *w=F_(@"%d 点对 %d 点",nine_of(&os_.g,0),nine_of(&os_.g,1));settle(os_.g.won,0,w);act(mood_,1.15f);if(getenv("CASINO_DULL"))fprintf(stderr,"[花牌] %.1f 秒 %d 点对 %d 点，%s，连输 %d\n",clock_,nine_of(&os_.g,0),nine_of(&os_.g,1),trial_?"试打":os_.g.won?"输":"赢",osNight.lost);}
}
static void osScore(int w,int v){const int n=os_.g.n[w];const simd_float3 a=osSpot(w*3+n-1);const float z=a.z,x=X0+F*(a.x+.42f)/z,y=Y0+F*H/z;const CGPoint p=onScreen(x,y);words(F_(@"%d 点",v),p.x,p.y-44,w?40:48,300,w?PAPER:FRESH,WINE,1);}
static void osDraw(CGFloat R){
    const int h=cH,mine=phase==OP_ASK||phase==OP_HER||phase==OP_DARE||phase==OP_BEAT||phase==OP_FLIP;
    if(mine)osScore(0,nine_of(&os_.g,0));if(os_.shown)osScore(1,nine_of(&os_.g,1));
    if(myWord&&!caught_&&!wrong){const CGFloat w=span(myWord,54,1)+64;words(myWord,R-w,h-190,54,600,0xf4ead2,INK,1);}
    if(phase==OP_ASK){NSString *s[2]={@"再要一张",@"不要了"};const int k[2]={OK_TAKE,OK_HOLD};keysFrom(R,h-190,52,2,s,k,FRESH);}
    if(phase==OP_DARE){const int64_t more=osMore();NSString *s[3]={more<stake_?F_(@"再押 %@",cash(more)):@"加倍",@"跟",tight()?@"弃牌":@"弃牌，赔一半"};const int k[3]={OK_TWICE,OK_STAY,OK_FOLD};const int none=more<=0;      // 押到顶了就没有加倍这颗，免得按了什么也没变
        if(final_||free_)keysFrom(R,h-190,52,1,(NSString*[]){@"开牌"},k+1,FRESH);else{keysFrom(R,h-190,46,3-none,s+none,k+none,FRESH);lead=OK_STAY;}}
    hisHand(1880,940,2420,1210,phase==OP_BEAT);
}
static void osRobot(double t){                             // 录片用：看点数、也看她脸色
    if(t<robotAt)return;const int v=nine_of(&os_.g,0);if(phase==OP_ASK&&t-since>.8){press(v<=4?OK_TAKE:OK_HOLD);robotAt=t+.5;}
    else if(phase==OP_DARE&&t-since>.9){static int dull=-1;if(dull<0)dull=getenv("CASINO_DULL")?atoi(getenv("CASINO_DULL")):0;      // 查提点用：1 从不弃牌，2 听了劝就弃一回
        press(dull==2&&osNight.said&&!osNight.folded?OK_FOLD:final_||free_||dull?OK_STAY:v<=3&&os_.g.glad?OK_FOLD:v>=8||(v>=6&&!os_.g.glad)?OK_TWICE:v<=1?OK_FOLD:OK_STAY);robotAt=t+.5;}
    else if(phase==OP_BEAT&&os_.cheat&&hisTake==OS_SWAP&&t-now->at>.9){if(robotSeen++%2==0)press(K_HAND);robotAt=t+3;}
}
static const City CITY_OSAKA={OSAKA,{"osaka",517,2.36f,1027,{470,0,2480,1340},{470,0,2480,1340},{500,1040,820,340},{1100,1000,960,264},320,88,.cards=1},OS_TAKE,osDeal,osPress,osStep,osDraw,osClear,osRobot,
    .name="花牌凑九点",.rule={"各发两张花牌，几月的花算几点，加起来只看个位，九点最大。一样大，算她赢。",
        "嫌小，可以再要一张，她也一样。",
        "她掀牌看的那一眼，脸色五回有四回是真的。",
        "看完她的脸色再定：弃牌，只赔一半；跟，照押的算；加倍，押的翻一番，谁的钱不够就押到光。",
        "觉得她手脚不干净，就按住她的手：抓着了赔你双倍，抓错了，这把算你输。"},
    .greet="请坐。各两张花牌，加起来只看个位，九最大。",.trial={"先试一把，不收钱。看仔细。","规矩明白了，就来真的。"},.bye={"赢着起身的人不多。慢走。","收手也是本事。夜路当心。","改日再来，酒我温着。"},.again={"又来了。这个月的二十万，刚换成现钱。","坐吧。"},.once="这个月我和你赌过了。规矩就是规矩，下个月请早。",.poor="口袋空了就别硬撑。攒够了再来。",
    .broke={"……一枚都没剩下。","慢着，别起身。","大阪城破的那天，我曾祖是守城的。满城的火，别人抱孩子，他抱出来这只碗。","太阁大人的黄金茶室，就剩下它了。我家穷了三代，谁也没敢卖。","最后一把。你赢了，拿走。我赢了，那二十万还我。"},.regain={"……好险。手心全是汗。","钱回来了，碗我也收好。接着来。"},
    .quit={"拿去吧。它在我家藏了好几代，也该见见天日了。","我十六岁就上了牌桌，想替家里把债赢回来。债没还完，我倒离不开这张桌子了。","赌的人都说，赢够了就收手。我没见过谁赢够过。","你今天赢了，就别再坐到这种桌子前面来。","牌我留着。以后你来，我陪你玩，输的人喝酒。"},
    .friend_={"你来了。","还是老规矩，不赌钱。输的人喝。"},.guest={"%@的海风，比大阪的好闻。","坐，今天谁输谁喝。"},.homeless={"去你家？你的家在哪儿？","等你有了自己的城，再来请我。我会去的。"},.coming={"%@……是你自己盖起来的那座？","远是远了点。正好，我也想出去走走。","好。下个月的船，我带一副新牌过去。"},
    .slipped="……眼睛真尖。",.wronged="看好了，手里什么也没有。这一把算你输。",.early={"怎么了？","看牌，别看我的手。"},.toast={"她一口喝干","这杯你喝"},.last="押二十万，赌她的金碗",.gem="黄金茶室的茶碗",.gemWon="黄金茶室的茶碗，归你了",.about={"太阁秀吉的茶室，","连茶具都是金的。","一六一五年大阪城破，","火里只抱出来这一只。"}};
