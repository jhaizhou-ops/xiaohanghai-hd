// 哈瓦那 · 吹牛骰。规则在 liar.h。
#include "liar.h"
enum{HV_SHAKE=OWN,HV_TRUE,HV_BLUFF,HV_PEEK,HV_SWAP,HV_UNSWAP,HV_GLANCE,HV_LIFT,HV_DROP};
static const Take HV_TAKE[]={SHARED(1),{"caught",56},{"doubt",39},{"shake",73},{"callTrue",56},{"callBluff",56},{"peek",56},{"swap",39},{"unswap",39},{"glance",73},{"lift",22,0,1},{"drop",39,0,1}};
enum{HP_SHAKE=P_OWN,HP_TURN,HP_BEAT,HP_LIFT,HP_COUNT};
enum{HK_FACE=K_OWN,HK_LESS=24,HK_MORE,HK_CALL,HK_OPEN};     // HK_FACE+点数
static struct{Liar g;int first,face,want,cheat,matched,total,jug;double told,hop[DICE];float yaw[DICE];}hv={.face=6,.want=2};
static float mineX(void){return fminf(1500,cX+(cW-safe-panel()-24)/cK-200);}                      // 自己的盅放哪：给纸条让开
static NSString *said(Bid b){return F_(@"%@个%@",CN(b.n),b.face==2?@"二":CN(b.face));}
static void hvClear(void){for(int i=0;i<DICE;i++)die[i].show=0;}
// 两颗平放的圆角方块在桌面上隔多远：照两边的四条轴量，圆角算进去。负的是碰着了
static float hvGap(simd_float3 a,simd_float3 b,float h){
    const float r=h*.26f,s=h-r;const simd_float2 d={b.x-a.x,b.y-a.y},x[4]={{cosf(a.z),-sinf(a.z)},{sinf(a.z),cosf(a.z)},{cosf(b.z),-sinf(b.z)},{sinf(b.z),cosf(b.z)}};
    float best=-9;for(int i=0;i<4;i++){float w=0;for(int j=0;j<4;j++)w+=s*fabsf(simd_dot(x[i],x[j]));best=fmaxf(best,fabsf(simd_dot(d,x[i]))-w-2*r);}return best;
}
// 五颗骰子扣在一只盅里：先摆成十字（最省地方的一种，一定放得下），再一颗颗随手挪、随手转。会碰着别人、会出盅口的不挪；后一半只往更松的地方挪，点数才好认。h 骰子半边长，room 盅口里头多大。横、深、转了多少写进 p
static void hvScatter(simd_float3 *p,float h,float room){
    const float turn_=rnd()*6.2832f,gap=.02f,far=2*h+gap,r=h*.26f;for(int i=0;i<LIAR_DICE;i++){const float a=turn_+i*M_PI_2;p[i]=(simd_float3){i<4?far*cosf(a):0,i<4?-far*sinf(a):0,turn_};}
    for(int k=0;k<1600;k++){const int i=k%LIAR_DICE;simd_float3 q=p[i]+(simd_float3){(rnd()-.5)*.12f,(rnd()-.5)*.12f,(rnd()-.5)*.9f};int ok=1;float was_=9,to=9;
        for(int c=0;c<4&&ok;c++){const float a=q.z+M_PI_4+c*M_PI_2,s=(h-r)*M_SQRT2;ok=hypotf(q.x+s*cosf(a),q.y-s*sinf(a))+r<=room;}
        for(int j=0;j<LIAR_DICE&&ok;j++)if(j!=i){to=fminf(to,hvGap(q,p[j],h));was_=fminf(was_,hvGap(p[i],p[j],h));ok=to>=gap;}if(ok&&(k<800||to>=was_))p[i]=q;}
}
// 桌上离 o 横 x、深 z 的一点。画的时候每样东西都照屏幕正中的样子画（见 casino.metal 的 sit），不在正中的地方，往里挪得跟着往边上斜，画出来才还是横 x、深 z：不补这一笔，窄屏上骰子会挤到一起
static simd_float3 hvBeside(simd_float3 o,float x,float z){return o+simd_make_float3(x+o.x/o.z*z,0,z);}
static simd_float3 hvRest(void){return spot(fmaxf(mineX()+322,1600),1282);}      // 开的时候自己的盅扣到哪：右后方，两堆骰子都不挡
static void hvDeal(void){
    cup.show=1;hv.g.seed=luck_^(uint64_t)(rnd()*1e15);liar_shake(&hv.g);hv.g.turn=hv.first;hv.matched=hv.cheat=0;hv.total=-1;
    simd_float3 p[2][LIAR_DICE];hvScatter(p[0],DIE_MINE,.42f);hvScatter(p[1],DIE_HIS,.44f);const simd_float3 at[2]={spot(mineX(),1345),spot(1276,1100)};
    for(int w=0;w<2;w++)for(int i=0;i<LIAR_DICE;i++){const simd_float3 q=p[w][i];const int k=w*LIAR_DICE+i;hv.yaw[k]=q.z;die[k]=(Die){hvBeside(at[w],q.x,q.y),faceUp(w?1:hv.g.die[0][i],q.z),0,0,w};}
    int best=2;for(int f=2;f<=6;f++)if(liar_count(hv.g.die[0],f,0)>=liar_count(hv.g.die[0],best,0))best=f;hv.face=best;act(HV_SHAKE,1.7f);hv.jug=0;go(HP_SHAKE);
}
static void hvOpen(int who){
    if(who)say(@"不信，开！",60);else myWord=@"不信，开！";hv.cheat=!trial_&&liar_tempted(&hv.g);const int fake=!hv.cheat&&rnd()<.35;
    act(who&&!hv.cheat&&!fake?DOUBT:hv.cheat?HV_SWAP:fake?HV_GLANCE:HV_PEEK,hv.cheat?1.25f:fake?1.5f:1.6f);ring(N_CLOTH,1);go(HP_BEAT);
}
static void hvCall(Bid b){
    const int who=hv.g.turn;liar_call(&hv.g,b);if(who){say(said(b),76);act(liar_tell(&hv.g)?HV_BLUFF:HV_TRUE,1.2f);}else{myWord=said(b);ring(N_CLICK,1);}until_=clock_+(who?.55:.45+.9*rnd());
    if(hv.g.turn==0){hv.want=liar_least(b,hv.face);if(hv.want>10){for(int f=1;f<=6;f++)if(liar_least(b,f)<=10)hv.face=f;hv.want=liar_least(b,hv.face);}}go(HP_TURN);
}
static void hvPress(int k){
    if(phase==HP_TURN&&hv.g.turn==0){const int least=liar_least(hv.g.bid,hv.face);
        if(k>HK_FACE&&k<=HK_FACE+6){hv.face=k-HK_FACE;const int n=liar_least(hv.g.bid,hv.face);if(n<=10)hv.want=n;ring(N_CLICK,.6f);}
        if(k==HK_LESS&&hv.want>least)hv.want--;if(k==HK_MORE&&hv.want<10)hv.want++;if(k==HK_CALL&&hv.want>=least)hvCall((Bid){hv.want,hv.face});if(k==HK_OPEN&&hv.g.bid.n)hvOpen(0);dirty_=1;}
    else if(phase==HP_BEAT&&k==K_HAND&&!caught_&&!wrong)caught(hv.cheat);
}
static int hvKey(unsigned b){                               // 左右换点数，上下加减个数，确定键喊，主操作键开
    if(phase!=HP_TURN||hv.g.turn)return 0;const int to=b&PAD_LEFT?-1:b&PAD_RIGHT?1:0;
    if(to){for(int r=liar_rank(hv.face)+to;r>=2&&r<=7;r+=to)for(int f=1;f<=6;f++)if(liar_rank(f)==r&&liar_least(hv.g.bid,f)<=10){press(HK_FACE+f);return 1;}}
    else if(b&(PAD_UP|PAD_DOWN)){press(b&PAD_UP?HK_MORE:HK_LESS);ring(N_CLICK,.35f);}else if(b&PAD_X&&hv.g.bid.n)press(HK_OPEN);else if(b&PAD_A&&ready())press(HK_CALL);return 1;
}
static void hvStep(double t,float dt){
    const simd_float3 seat_=spot(mineX(),1345);const int seen=caught_||wrong;
    if(phase==P_TALK||phase==P_BET){cup.show=1;const float k=1-expf(-dt*9);if(cup.at.z<.1f)cup.at=seat_,cup.q=spin(0,1,0,0);cup.at+=(seat_-cup.at)*k;cup.q=simd_slerp(cup.q,spin(0,1,0,0),k);}      // 盅推回跟前
    if(phase==HP_SHAKE){                                   // 他摇他的，我摇我的，两只盅差不多一起落桌
        if(held()<1){const float up=sinf(held()*M_PI),r=sinf(held()*34)*up;cup.at=seat_+simd_make_float3(r*.10f,up*.55f,0);cup.q=simd_mul(spin(r*.22f,0,0,1),spin(-.12f*up,1,0,0));if(hv.jug<(int)(held()/.115f)){hv.jug=(int)(held()/.115f);ring(N_RATTLE,.6f+.4f*up);}}
        else{if(hv.jug<90){hv.jug=99;ring(N_CUP,1);ring(N_DICE,.8f);}for(int i=0;i<5;i++)die[i].show=held()>1.17f;const float a=1.12f*easeS((held()-1.12f)/.38f),r=.5f;cup.q=spin(a,1,0,0);cup.at=seat_+simd_make_float3(0,r*sinf(a),r-r*cosf(a));}   // 靠那边的盅沿不动，这边掀起来：自己看得见，他看不见
        if(held()>1.55f&&hisTake==HV_SHAKE&&acted(.1f)){if(hv.g.turn==0){hv.want=liar_least(hv.g.bid,hv.face);const int n=liar_count(hv.g.die[0],hv.face,0);if(n>hv.want)hv.want=n;}idle();until_=t+.5+.6*rnd();go(HP_TURN);}
    }
    if(phase==HP_TURN&&!hv.g.turn&&hisTake>=OWN&&acted(.02f))idle();      // 他喊完等你喊：别定在最后一格
    if(phase==HP_TURN&&hv.g.turn==1&&t>until_){Bid b;if(liar_think(&hv.g,&b))hvOpen(1);else hvCall(b);}
    if(phase==HP_BEAT){
        if(hv.cheat&&!caught_&&hisTake==HV_SWAP&&acted(.02f)){liar_swap(&hv.g);act(HV_UNSWAP,1.35f);}
        else if(seen&&held()>1.5f){hv.first=caught_?1:0;settle(!caught_,0,nil);act(mood_,1.15f);}
        else if(!seen&&hisTake!=HV_SWAP&&acted(.05f)){for(int i=0;i<5;i++){die[i+5].q=faceUp(hv.g.die[1][i],hv.yaw[i+5]);}hisWord=myWord=nil;act(HV_LIFT,1.25f);ring(N_ROLL,.8f);go(HP_LIFT);}
    }
    if((phase==HP_LIFT||phase==HP_COUNT||(phase==P_PAY&&settled_))&&!seen){const float u=phase==HP_LIFT?easeS(held()/.5f):1,a=1.12f*(1-u);cup.q=spin(a,1,0,0);const float v=1-(1-u)*(1-u);cup.at=seat_+(hvRest()-seat_)*v+simd_make_float3(0,.5f*sinf(a)+.35f*sinf(u*M_PI),.5f-.5f*cosf(a));}   // 自己的盅端到右后方扣下：先挪开再落，不从骰子身上擦过去
    if(phase==HP_LIFT&&held()>.15f)for(int i=5;i<DICE;i++)die[i].show=1;      // 盅离了桌才露出来，不然前排的会从盅底下漏一线白边
    if(phase==HP_LIFT&&held()>.85f){hv.total=liar_total(&hv.g,hv.g.bid.face);hv.matched=0;until_=t+.12;go(HP_COUNT);}
    if(phase==HP_COUNT&&t>until_){int k=-1,n=0;for(int i=0;i<DICE;i++){const int v=hv.g.die[i/5][i%5];if((v==1&&!hv.g.plain)||v==hv.g.bid.face){if(n++==hv.matched){k=i;break;}}}
        if(k>=0){hv.matched++;hv.hop[k]=t;die[k].lit=1;ring(N_THUMP,.7f+.05f*hv.matched);until_=t+.2;dirty_=1;}else if(t>until_+.45){hv.first=!liar_settle(&hv.g);settle(hv.g.won,0,nil);act(HV_DROP,1.7f);}}
    if(phase==HP_COUNT||phase==P_PAY)for(int i=0;i<DICE;i++){const float u=(t-hv.hop[i])/.26f;die[i].at.y=die[i].lit&&u<1&&u>0?.16f*sinf(u*M_PI):0;}
    if(phase==P_PAY&&hisTake==HV_DROP&&clock_-now->at>.46&&die[5].show)for(int i=5;i<DICE;i++)die[i].show=0;      // 盅落了桌就收
    if(phase==P_PAY&&hisTake==HV_DROP&&acted(.04f)){ring(N_CUP,.7f);act(mood_,1.15f);}
}
// 他的五颗离得远、又是斜着看，朝上那面压得很扁：开了以后平着再摆一遍，小的在前，一最大，数中的描红。结账那几秒也留着，他把盅扣回去了还数得过来
static void hvHis(void){
    if(hv.total<0||caught_||wrong)return;const CGPoint a=onScreen(1056,872);const CGFloat p=440*cK/5,q=p*.9;int n=0;
    for(int f=2;f<=7;f++)for(int i=0;i<5;i++)if(liar_rank(hv.g.die[1][i])==f)ivory(CGRectMake(a.x+p*n++,a.y,q,q),hv.g.die[1][i],die[i+5].lit>0,1);
}
static void hvDraw(CGFloat R){
    const int h=cH;
    if(myWord&&!caught_&&!wrong&&!(phase==HP_TURN&&hv.g.turn==0)){const CGPoint p=onScreen(mineX(),1345);words(myWord,p.x+190,p.y-210,54,600,0xf4ead2,INK,1);}
    if(hv.g.plain&&(phase==HP_TURN||phase==HP_BEAT)){const CGPoint p=onScreen(1800,150);words(@"喊过一了，一只当一",p.x,p.y+(hisSize>50?150:0),36,700,PAPER,SEPIA,0);}
    if(phase==HP_TURN&&hv.g.turn==0){
        const CGFloat Z=tight(),W=panel(),x0=R-W,q=Z?76:90,p=Z?84:102,y=h-(Z?282:298),s0=x0+6*p+(Z?4:10),half=(W-24)/2,big=Z?50:60;
        for(int f=1;f<=6;f++){const int ok=liar_least(hv.g.bid,f)<=10;const CGRect r=CGRectMake(x0+(liar_rank(f)-2)*p,y-(f==hv.face?8:0),q,q);ivory(r,f,f==hv.face,ok?1:.35);if(ok)spotHit(CGRectInset(r,-(p-q)/2,-12),HK_FACE+f);}
        slip(CGRectMake(s0,y,R-s0,q),PAPER,61,1);const int can=hv.want>liar_least(hv.g.bid,hv.face);text(@"－",s0+46,y+q*.69,big*.86,can?INK:0xb7a27e,1,1);text(CN(hv.want),(s0+R)/2,y+q*.73,big*1.1,WINE,1,1);text(@"＋",R-46,y+q*.69,big*.86,hv.want<10?INK:0xb7a27e,1,1);spotHit(CGRectMake(s0-4,y-10,104,q+20),HK_LESS);spotHit(CGRectMake(R-100,y-10,114,q+20),HK_MORE);
        const CGRect c=CGRectMake(R-half,h-166,half,116);slip(c,0xf8efd9,77,1);text(F_(@"喊 %@",said((Bid){hv.want,hv.face})),CGRectGetMidX(c),c.origin.y+78,big,INK,1,1);spotHit(CGRectInset(c,-6,-8),HK_CALL);hit[nHit-1].cap=CGPointMake(c.origin.x+12,c.origin.y+2);lead=HK_CALL;grab=HK_OPEN;cap(@"← →",x0+3*p,y-34,INK);cap(@"↑ ↓",(s0+R)/2,y-34,INK);
        if(hv.g.bid.n){const CGRect o=CGRectMake(x0,h-166,half,116);slip(o,0xd9b9a0,78,1);text(@"不信，开！",CGRectGetMidX(o),o.origin.y+78,big,WINE,1,1);spotHit(CGRectInset(o,-6,-8),HK_OPEN);cap(keyWord(ACT_MAIN),o.origin.x+12,o.origin.y+2,INK);}
    }
    if(phase==HP_COUNT)hvHis();
    hisHand(1100,860,1700,1190,phase==HP_BEAT);
    if((phase==HP_COUNT||phase==HP_LIFT)&&hv.matched)telling(F_(@"喊的 %@　数到 %@",said(hv.g.bid),CN(hv.matched)),48,INK);
}
static void hvRobot(double t){                             // 录片用：会算、也看得懂他的玩家
    if(t<robotAt)return;
    if(phase==HP_TURN&&hv.g.turn==0&&t>until_+.25&&t-since>.5){
        const Bid b=hv.g.bid;const int *d=hv.g.die[0];if(b.n){double p=liar_sure(d,b,hv.g.plain);p+=(liar_sure(d,(Bid){b.n-1,b.face},hv.g.plain)-p)*.45;const double o=p/(1-p+1e-6)*(hisTake==HV_BLUFF?.16:3.5);if(o/(1+o)<.4){press(HK_OPEN);robotAt=t+.6;return;}}
        double best=-9;Bid to={0,0};for(int f=1;f<=6;f++){const int n=liar_least(b,f);const double v=n>10?-9:liar_sure(d,(Bid){n,f},hv.g.plain)-.02*n;if(v>best){best=v;to=(Bid){n,f};}}
        if(hv.face!=to.face){press(HK_FACE+to.face);robotAt=t+.4;return;}if(hv.want>to.n){press(HK_LESS);robotAt=t+.25;return;}press(HK_CALL);robotAt=t+.5;}
    else if(phase==HP_BEAT&&hv.cheat&&hisTake==HV_SWAP&&t-now->at>1.05){if(robotSeen++%2==1)press(K_HAND);robotAt=t+3;}
}
static const City CITY_HAVANA={HAVANA,{"havana",517,2.36f,1027,{620,0,2420,1200},{580,0,2740,1440},{620,1060,760,380},{1056,880,440,308},160,112,.rim=1040},HV_TAKE,hvDeal,hvPress,hvStep,hvDraw,hvClear,hvRobot,
    .name="吹牛骰",.rule={"一人五颗骰子，扣在盅里，你只看得见自己的。",
        "轮流喊“几个几”，说的是两人的骰子合起来至少有这么多，头一句最少喊两个。后喊的，个数更多，或者个数一样、点数更大；一算最大。",
        "不信就喊“开”。数够了，喊的人赢；不够，开的人赢。",
        "一点当什么都算。这把里谁喊过“几个一”，一就只当一。",
        "他吹牛的时候，多半会露出一点样子来。觉得他手脚不干净，就按住他的手：抓着了赔你双倍，抓错了，这把算你输。"},
    .key=hvKey,.greet="坐。一人五颗骰子，喊大了我可要开你。",.trial={"光说没用。先来一把，不算钱。","会了？下一把，掏钱。"},.bye={"赢了就走？行。钱是你的，下回可不一定。","不赌了？也好，留点钱买朗姆酒。","走啦？下回带酒来。"},.again={"又来了？正好，这个月的钱刚到手。","二十万，看你拿不拿得走。"},.once="这个月赌过了。手气要养，下个月再来。",.poor="没钱了？回船上去吧，攒够了再来。",
    .broke={"……二十万，一个子儿都不剩。","先别走。","我年轻的时候跟人下海，捞那年沉在佛罗里达外头的银船。银子一块没见着，就从沙里摸出这个。","三十年了，饿肚子的时候我都没舍得当。","最后一把。你赢了，它归你。我赢了，那二十万还我。"},.regain={"哈！老天爷还认得我。","钱回来了，十字架我也收好。来，接着赌。"},
    .quit={"拿走吧。它也该换个主人了。","我这辈子赢过一条船，也输过一条船。输掉的那条，就是赢来的那条。","人家说我手气不好，其实是我不肯下桌。输了想翻本，赢了还想多赢。","你今天赢了，就到这儿。别学我，更别再找我这样的人赢钱。","骰子我留着。往后你来，咱们赌酒，不赌钱。"},
    .friend_={"来啦，朋友。","规矩没变，只赌酒。谁输谁喝。"},.guest={"%@那口酒，我到现在还惦记着。","坐，今天谁输谁喝。"},.homeless={"请我去家里？你连个家都没有。","等哪天你有了自己的城，再来喊我。我一准到。"},.coming={"%@？听跑船的说起过，说是你一砖一瓦盖起来的。","我这辈子，还没人请我去家里坐过。","成。下个月我搭船过去，酒你备着，骰子我带着。"},
    .slipped="……手滑，手滑。",.wronged="看清楚，手是空的。这把算你的。",.early={"嗯？你手伸过来干什么？","别急，一把一把来。"},.toast={"他仰头喝干一杯","这杯你喝"},.last="押二十万，赌他的十字架",.gem="沉船里的祖母绿十字",.gemWon="沉船里的祖母绿十字，归你了",.about={"西班牙银船上的东西。","一六二二年沉在","佛罗里达外海，","让他下海捞了上来。"}};
