// 最后一桌：德州扑克。规则、七位怎么下注在 holdem.h。一张全桌的景从头打到尾，镜头不切：每人的牌、筹码、这一轮做了什么、公共牌、池子一直看得见。
// 座位照玩家左手起顺时针：卡利卡特、哈瓦那、伦敦、威尼斯、圣乔治、大阪、雅加达，说话也照这个次序轮。
#include "holdem.h"
enum{LS_DEAL=100,LS_THINK,LS_ME,LS_STREET,LS_CALL,LS_OPEN,LS_SHOW,LS_POT,LS_OVER,LS_TALK,LS_RULE,LS_BYE};
enum{LK_FOLD=40,LK_CALL,LK_RAISE,LK_LESS,LK_MORE,LK_ALL,LK_AGAIN};
static const int LS_WHO[SEATS]={0,CALICUT+1,HAVANA+1,LONDON+1,VENICE+1,ELMINA+1,OSAKA+1,JAKARTA+1};
static const struct{float cx,cy,sx,sy,bx,by,wx,wy;}LS_AT[SEATS]={{1560,1348,1130,1322,1330,1225,0,0},{725,1110,500,1146,985,1125,470,905},{868,1002,1125,1030,1130,1060,770,800},{1165,905,985,870,1290,968,1085,735},{1560,890,1395,890,1560,968,1560,735},{2010,905,1840,900,1890,975,2030,735},{2230,985,2470,962,2060,1050,2370,800},{2385,1095,2630,1146,2150,1125,2650,905}};   // 底图上：牌、筹码、押出去的、说话的纸条
enum{LS_PX=2010,LS_PY=1178};                                 // 池子的筹码，摆在公共牌右边，堆高了也挡不着牌
static struct{Hold h;int won[SEATS],mine,rank[SEATS],show,quick,best,held;double next;NSString *word[SEATS];float up[SEATS];int open[SEATS],line[SEATS],nl,big[SEATS];double said[SEATS],knock[SEATS],rap;int heap;struct{simd_float3 from,to;double t0;int out;float yaw;}m[SEATS*2+5];}ls;      // heap 弃牌堆里几张；out 这张是第几张进堆的，0 没进
static int lsLast;static double lsRobotAt;
static float lsYaw(int s){const simd_float3 a=spot(LS_AT[s].cx,LS_AT[s].cy),o=spot(1560,1120);return s?atan2f(a.x-o.x,a.z-o.z):0;}      // 牌冲着谁：从桌子正中指向他
static simd_float3 lsPair(int i,float up){const int s=i/2;const float y=lsYaw(s)*(1-up),d=(i%2?1:-1)*(s?.355f:.36f);return spot(LS_AT[s].cx,LS_AT[s].cy)+simd_make_float3(d*cosf(y),0,-d*sinf(y));}      // 两张并排冲着主人；摊牌（up 到 1）时转过来朝玩家
static simd_float3 lsSpot(int i){return i<SEATS*2?lsPair(i,0):spot(1560+(i-SEATS*2-2)*150,1085);}
static void lsMove(int i,simd_float3 from,simd_float3 to,double wait){ls.m[i]=(typeof(ls.m[0])){from,to,clock_+wait};}
static simd_float3 lsHeap(void){return spot(1692,986);}    // 弃牌堆、也是发牌的牌垛：公共牌后头空着的那块
static void lsToss(int i){                     // 扣着扔进弃牌堆，横七竖八摞着，一把打完才收走
    if(!ls.m[i].t0||ls.m[i].out)return;simd_float3 at=card[i].at;at.y=0;const int k=++ls.heap;lsMove(i,at,lsHeap()+simd_make_float3((rnd()-.5)*.75f,0,(rnd()-.5)*.55f),0);ls.m[i].out=k;ls.m[i].yaw=(rnd()-.5)*2.4f;
}
static int lsChips(int n,int each,int most){const int k=(n+each-1)/each;return k>most?most:k;}
static void lsPiles(void){for(int s=0;s<SEATS;s++)stack[s]=(Stack){LS_AT[s].sx,LS_AT[s].sy,LS_AT[s].sx,LS_AT[s].sy,0,0,lsChips(ls.h.stack[s],20,16)};}
static void lsBet(int s){const int had=stack[SEATS+s].n;lsPiles();push(SEATS+s,had?LS_AT[s].bx:LS_AT[s].sx,had?LS_AT[s].by:LS_AT[s].sy,LS_AT[s].bx,LS_AT[s].by,lsChips(ls.h.bet[s],4,12),0);ring(N_SLIDE,.7f);}
// 各人的话，次序同 LS_WHO：过牌两句（带“过”字，听得明白）、喊开牌、赢了、吹牛被逮住
static const char *const LS_SAY[SEATS][5]={{"敲桌，过。","过。","开牌！","归我了！","……被你看穿了。"},
    {"敲桌，过。","不急，过。","开牌！别磨蹭。","拿来吧！","……算你狠。"},{"阁下请，过。","恕我旁观，过。","请开牌，阁下。","承让，承让。","……年纪大了，吹不圆了。"},{"让你一手，过。","过。","开牌吧。","庄家收钱。","……账算漏了一笔。"},
    {"不忙，过。","再看看，过。","翻开，让我瞧瞧。","慢慢来，都会有的。","……老人家也会吹牛嘛。"},{"嘿，过！","过……就过。","看好了，开牌！","变！钱飞过来了。","……手法露了。"},{"先过，先过！","听听声，过。","开！开！开！","咬住了！","……虫没叫，我先叫了。"},{"过。","请，过。","开牌。","承让。","……眼睛真尖。"}};
// 开场，作者 定稿，一字不改。谁说的用赌徒次序，-1 是七个人都不说话。七件集齐头一回开这桌时说一遍，点一下快进
static const struct{int who;const char *s;}LS_TALE[]={{HAVANA,"可算回来了。椅子给你留着，酒我们先喝了。"},{VENICE,"别捂钱袋。我们七个都戒了，今天不赌钱。"},{LONDON,"戒的是赌钱。没说戒打牌。"},{JAKARTA,"我路上碰见一个人，奇怪装束，自称叫小姜，教了我一种新玩法。"},
    {HAVANA,"巧了，我也碰见他了。裤子膝盖上破着两个洞。我问他是不是遭了海盗，他说新买的就这样，破洞的还贵些。"},{ELMINA,"他拿一块发亮的黑玻璃，说钱都在里头。我咬了一口，退给他了。"},{CALICUT,"那块玻璃我见过。他拿手指一划，里头的人就动起来。我变了四十年戏法，差点当场拜师。"},{LONDON,"他耳朵里塞着两颗白豆子，自己跟自己说话。我以为他病了，还给他让了座。"},
    {VENICE,"等等。你们都是哪天碰见他的？"},{HAVANA,"上月初三，在哈瓦那。"},{OSAKA,"上月初三，在大阪。"},{-1,"（七个人互相看了一眼，谁也不说话）"},{JAKARTA,"……先打牌，先打牌。"},{OSAKA,"他说这叫“德州扑克”。我问德州在哪儿，他说，现在还没有。"},{HAVANA,"一人两张扣着，中间五张大家用。七张里挑五张，谁大谁赢。"},{ELMINA,"记不住也不要紧，成了什么牌，旁边写着。"},{VENICE,"输光了不许走，坐边上看着。"},{LONDON,"坐吧。八把椅子，就差你。"}};
static const char *const LS_RULES[]={"一人两张扣着，中间五张大家用。七张里挑五张，谁大谁赢。你成了什么牌，旁边写着。","从大到小：同花顺、四条、葫芦（三条带一对）、同花、顺子、三条、两对、一对、散牌。","轮着说话。没人押，可以敲桌过；有人押，就跟、往上加，或者弃牌。","庄家下手两位先垫一点筹码，每四把翻一倍。","输光筹码就下桌，剩最后一个人为止。只用筹码，不赌钱。"};
enum{LS_TALES=sizeof LS_TALE/sizeof*LS_TALE};static int lsMet,lsLine;              // lsMet 听过了；接进游戏时跟着存档走
static const char *const LS_BUST[SEATS]={"","我就知道！我就知道下一把能赢回来！","我是让着你们。","账没算错，是牌错了。","也好，我眼睛早花了。","看，筹码变没了。这个不收钱。","我的虫都比我会打。","……再来。"};      // 输光时，次序同 NERVE
static int lsSeat(int who){for(int s=1;s<SEATS;s++)if(LS_WHO[s]==who+1)return s;return 0;}
static void lsWord(int s,NSString *w){ls.word[s]=w;ls.big[s]=0;ls.said[s]=clock_;dirty_=1;}
static void lsSay(int s,int k,int big){lsWord(s,@(LS_SAY[LS_WHO[s]][k]));ls.big[s]=big;}
static NSString *lsSee(int s){const int v=hold_value(&ls.h,s)>>20;return v>=2&&v>hold_rank(ls.h.board,5)>>20?@"开你！":@"抓鸡！";}      // 最后一圈跟别人的注：手里有货（两对往上、还不是桌上现成的）是“开你”，没什么、赌他在吹才是“抓鸡”
static void lsKnock(int s){ls.knock[s]=ls.rap=clock_;ring(N_KNOCK,1);}      // 指节敲两下：声音隔 0.17 秒，面前的牌和筹码跟着跳
static float lsHop(int s,double t){float y=0;for(int j=0;j<SEATS;j++){if(!ls.knock[j])continue;const float near_=j==s?1:abs(j-s)==1||abs(j-s)==SEATS-1?.30f:.08f;for(int k=0;k<2;k++){const float u=(t-ls.knock[j]-.17*k)/.15f;if(u>0&&u<1)y+=near_*(k?.7f:1)*.16f*sinf(u*M_PI);}}return y;}
static NSString *lsHand(int v){static NSString *const R[]={@"2",@"3",@"4",@"5",@"6",@"7",@"8",@"9",@"10",@"J",@"Q",@"K",@"A"};static const int at[]={16,12,8,8,0,16,4,4,0};const int k=v>>20;return F_(@"%@ %@",@(hold_name(v)),R[v>>at[k]&15]);}      // 一对 K、葫芦 7……后头是最大的那张
static void lsGather(void){for(int s=0;s<SEATS;s++)if(stack[SEATS+s].n)push(SEATS+s,LS_AT[s].bx,LS_AT[s].by,LS_PX,LS_PY,stack[SEATS+s].n,0);ring(N_SLIDE,.6f);}
static void lsTurn(void){                                  // 轮到谁
    if(ls.h.turn<0){lsGather();ls.next=clock_+(ls.quick?.35:.75);go(LS_STREET);return;}
    if(ls.h.turn==0){ls.mine=hold_least(&ls.h);if(ls.mine>hold_most(&ls.h,0))ls.mine=hold_most(&ls.h,0);go(LS_ME);return;}
    ls.next=clock_+(ls.quick?.18:.55+.45*rnd());go(LS_THINK);
}
static void lsDeal(void){
    memset(ls.rank,0,sizeof ls.rank);for(int i=0;i<SEATS;i++){ls.word[i]=nil;ls.up[i]=0;stack[SEATS+i].n=0;}stack[SEATS*2].n=0;ls.show=ls.quick=ls.nl=ls.heap=0;ls.best=-1;memset(ls.open,0,sizeof ls.open);memset(ls.knock,0,sizeof ls.knock);memset(ls.m,0,sizeof ls.m);for(int i=SEATS*2;i<SEATS*2+5;i++){const int k=++ls.heap;const simd_float3 h=lsHeap()+simd_make_float3(.02f*k,0,.01f*k);ls.m[i]=(typeof(ls.m[0])){h,h,clock_-1,k,.08f*k};}      // 牌垛：还没翻的公共牌就在里头
    
    hold_deal(&ls.h);int k=0;for(int c=0;c<2;c++)for(int j=1;j<=SEATS;j++){const int s=(ls.h.button+j)%SEATS;if(!ls.h.out[s])lsMove(s*2+c,lsHeap(),lsSpot(s*2+c),.07*k++);}ring(N_CARD,.8f);lsPiles();
    for(int s=0;s<SEATS;s++)if(ls.h.bet[s])lsBet(s);for(int s=1;s<SEATS;s++)if(ls.h.out[s])ls.word[s]=@"旁观";ls.next=clock_+.07*k+.5;go(LS_DEAL);
}
static void lsDo(int act,int to){                          // 轮到的人说话，桌上跟着动
    const int s=ls.h.turn,had=ls.h.bet[s],cur=ls.h.cur;hold_act(&ls.h,act,to);const int all=!ls.h.stack[s];
    if(ls.h.fold[s]){lsWord(s,@"弃牌");lsToss(s*2);lsToss(s*2+1);ring(N_CARD,.5f);if(!s)ls.quick=1;}
    else if(ls.h.cur>cur)lsWord(s,all?F_(@"全押 %d",ls.h.bet[s]):F_(cur?@"加到 %d":@"押 %d",ls.h.bet[s]));else {if(ls.h.bet[s]>had){const int catch_=ls.h.shown==5;lsWord(s,catch_?F_(@"%@跟 %d",lsSee(s),ls.h.bet[s]):F_(all?@"全押 %d":@"跟 %d",ls.h.bet[s]));ls.big[s]=catch_;}else lsSay(s,rnd()<.5,0);}
    if(ls.h.bet[s]>had)lsBet(s);else if(!ls.h.fold[s]){lsKnock(s);ls.next=clock_+(ls.quick?.35:.75);go(LS_DEAL);return;}lsTurn();
}
static void lsSettle(void){                                // 分钱，赢家说话；最后押的人手里什么都没有，就是被抓了鸡
    const int cards=hold_in(&ls.h)>1,last=ls.h.raiser;for(int s=0;s<SEATS;s++)if(cards&&!ls.h.fold[s])ls.rank[s]=hold_value(&ls.h,s);const int bare=cards?hold_rank(ls.h.board,5)>>20:0;
    hold_settle(&ls.h,ls.won);int top=0;for(int s=0;s<SEATS;s++)if(ls.won[s]>top){top=ls.won[s];ls.best=s;}
    const int caught=cards&&last>=0&&!ls.won[last]&&ls.rank[last]>>20<=bare;
    for(int s=0;s<SEATS;s++)if(ls.won[s]){lsWord(s,F_(@"%@　+%d",caught&&s==ls.best?@"抓到鸡了！":@(LS_SAY[LS_WHO[s]][3]),ls.won[s]));ls.big[s]=1;}if(caught)lsSay(last,4,0);
    ls.next=clock_+(cards?2.0:1.1);go(LS_SHOW);
}
static void lsStreet(void){                                // 收筹码、翻下一次；翻完了比牌
    for(int s=0;s<SEATS;s++){stack[SEATS+s].n=0;if(!ls.h.fold[s]&&!ls.h.out[s])ls.word[s]=ls.h.stack[s]?nil:@"全押";}const int was_=ls.h.shown;
    if(hold_street(&ls.h)){stack[SEATS*2]=(Stack){LS_PX,LS_PY,LS_PX,LS_PY,0,0,lsChips(hold_pot(&ls.h),12,10)};for(int i=was_;i<ls.h.shown;i++)lsMove(SEATS*2+i,simd_make_float3(card[SEATS*2+i].at.x,0,card[SEATS*2+i].at.z),lsSpot(SEATS*2+i),.16*(i-was_));ring(N_CARD,1);
        if(ls.h.turn>=0){ls.next=clock_+(ls.quick?.35:.7);go(LS_DEAL);}
        else{if(hold_in(&ls.h)>1&&!ls.show){ls.show=1;for(int s=0;s<SEATS;s++)if(!ls.h.fold[s])ls.open[s]=1;ring(N_CARD,1);}ls.next=clock_+(ls.h.shown==5?1.3:1.5);go(LS_STREET);}return;}      // 都押光了：牌先亮，公共牌一张张慢慢翻
    stack[SEATS*2]=(Stack){LS_PX,LS_PY,LS_PX,LS_PY,0,0,lsChips(hold_pot(&ls.h),12,10)};const int first=ls.h.raiser>=0&&!ls.h.fold[ls.h.raiser]?ls.h.raiser:-1;ls.nl=0;
    if(hold_in(&ls.h)<2){lsSettle();return;}for(int k=0;k<SEATS;k++){const int s=((first>=0?first:ls.h.button+1)+k)%SEATS;if(!ls.h.fold[s])ls.line[ls.nl++]=s;}      // 最后押的人先亮；没人押，庄家下手先亮
    if(ls.show){lsSettle();return;}int who=ls.line[ls.nl-1];if(!who)who=ls.line[0];lsSay(who,2,1);ring(N_THUMP,.9f);ls.next=clock_+1.15;go(LS_CALL);
}
static void lsOpenNext(void){                              // 一家一家翻
    int k=0;while(k<ls.nl&&ls.open[ls.line[k]])k++;if(k==ls.nl){lsSettle();return;}
    const int s=ls.line[k];ls.open[s]=1;ls.show=1;lsWord(s,lsHand(hold_value(&ls.h,s)));ls.big[s]=1;ring(N_CARD,1);ls.next=clock_+(k==ls.nl-1?1.1:.95);go(LS_OPEN);
}
static void lsPress(int k){
    if(k==K_LEAVE){if(!asking_&&phase<LS_OVER){asking_=1;dirty_=1;}else if(phase<LS_OVER){asking_=0;for(int s=0;s<SEATS;s++)ls.word[s]=nil;lsWord(lsSeat(HAVANA),@"这就走？椅子给你留着。");ls.big[lsSeat(HAVANA)]=1;go(LS_BYE);}else quit_=1;return;}if(k==K_STAY){asking_=0;dirty_=1;return;}
    if(phase==LS_TALK){if(held()>.25){if(++lsLine<LS_TALES)go(LS_TALK);else go(LS_RULE);}return;}
    if(phase==LS_RULE){if(held()>.4){if(lsMet)go(LS_ME);else{lsMet=1;lsDeal();}}return;}if(phase==LS_BYE){if(held()>.3)quit_=1;return;}if(phase==LS_ME&&k==K_RULE){go(LS_RULE);return;}
    if(phase==LS_OVER&&k==LK_AGAIN){hold_open(&ls.h,ls.h.seed);lsDeal();return;}if(phase!=LS_ME)return;const int lo=hold_least(&ls.h),hi=hold_most(&ls.h,0),jump=2*ls.h.small;
    if(k==LK_LESS){ls.mine-=jump;if(ls.mine<lo)ls.mine=lo<hi?lo:hi;dirty_=1;}else if(k==LK_MORE){ls.mine+=jump;if(ls.mine>hi)ls.mine=hi;dirty_=1;}
    else if(k==LK_FOLD)lsDo(HOLD_FOLD,0);else if(k==LK_CALL)lsDo(HOLD_CALL,0);else if(k==LK_RAISE)lsDo(HOLD_RAISE,ls.mine);else if(k==LK_ALL)lsDo(HOLD_RAISE,hi);
}
static int lsKey(unsigned b){if(!(b&(PAD_UP|PAD_DOWN))||!hasHit(LK_MORE))return 0;lsPress(b&PAD_UP?LK_MORE:LK_LESS);ring(N_CLICK,.35f);return 1;}      // 上下键加减要押的数
static void lsStep(double t,float dt){
    clock_=t;if(ls.rap&&t>ls.rap+.17){ls.rap=0;ring(N_KNOCK,.72f);}for(int i=0;i<SEATS;i++)stackHop[i]=lsHop(i,t);if(phase==LS_BYE){if(held()>1.8)quit_=1;}else if(phase==LS_TALK){if(held()>1.2+.105*[@(LS_TALE[lsLine].s) length])lsPress(K_NONE);}
    else if(phase==LS_DEAL&&t>ls.next)lsTurn();
    else if(phase==LS_THINK&&t>ls.next){int to=0;const int s=ls.h.turn,a=hold_think(&ls.h,NERVE+LS_WHO[s],s==lsLast,1,&to);lsDo(a,to);}
    else if(phase==LS_STREET&&t>ls.next)lsStreet();
    else if((phase==LS_CALL||phase==LS_OPEN)&&t>ls.next)lsOpenNext();
    else if(phase==LS_SHOW&&t>ls.next){stack[SEATS*2].n=0;for(int s=0;s<SEATS;s++)if(ls.won[s])push(SEATS+s,LS_PX,LS_PY,LS_AT[s].sx,LS_AT[s].sy,lsChips(ls.won[s],8,20),0);ring(N_SLIDE,1);ring(N_COIN,.9f);lsLast=ls.best;for(int s=0;s<SEATS;s++)ls.word[s]=nil;int gone=!ls.h.stack[0];for(int s=1;s<SEATS;s++)if(!ls.h.stack[s]&&!ls.h.out[s]){lsWord(s,@(LS_BUST[LS_WHO[s]]));gone=1;}
        if(!ls.h.stack[0]&&ls.h.stack[lsSeat(OSAKA)])lsWord(lsSeat(OSAKA),@"坐。看我替你赢回来。");else if(ls.h.stack[0]==SEATS*HOLD_CHIPS)lsWord(lsSeat(HAVANA),@"这小姜到底是教我们的，还是教你的？");ls.next=t+1.7+gone*.9;go(LS_POT);}
    else if(phase==LS_POT&&t<ls.next){static double at_;if(held()>.55&&(t-at_>.03||t<at_))for(int i=0;i<SEATS*2+5;i++)if(ls.m[i].t0&&!ls.m[i].out){if(!(i%4))ring(N_CARD,.5f);lsToss(i);at_=t;break;}}      // 收牌：一张接一张扫进牌堆
    else if(phase==LS_POT){for(int s=0;s<SEATS;s++)stack[SEATS+s].n=0;if(!ls.h.stack[0]||ls.h.stack[0]==SEATS*HOLD_CHIPS)go(LS_OVER);else lsDeal();}
    for(int i=0;i<SEATS*2+5;i++){typeof(ls.m[0]) *m=ls.m+i;Card *c=card+i;const int s=i/2,pub=i>=SEATS*2;const float u=(t-m->t0)/.30f;if(!m->t0||u<0){c->show=0;continue;}
        const float e=easeS(u),in_=m->out?e:0,up=pub?0:easeS(ls.up[s])*(1-in_);c->show=1;c->at=m->from+(m->to-m->from)*e;if(!pub&&!m->out)c->at+=(lsPair(i,easeS(ls.up[s]))-lsPair(i,0))*e;c->at.y=.012f+.0035f*m->out+.12f*sinf(fminf(u,1)*M_PI)+(pub||m->out?0:lsHop(s,t)*(i%2?.8f:1));
        const int f=pub?ls.h.board[i-SEATS*2]:ls.h.card[s][i%2],mine=pub||!s;c->face=f;c->under=m->out||(!pub&&s)?up-1:0;c->lit=m->out>3?-1:0;      // 堆里只有底下几张落影子，不然越摞越黑
        if(!pub&&s&&!m->out)ls.up[s]+=((ls.open[s]?1:0)-ls.up[s])*(i%2?fminf(1,dt*5):0);const float turned=m->out?M_PI*(mine||ls.open[s]?e:1):mine?M_PI*(1-easeS((u-1)/.8f)):M_PI*(1-up),stand=pub?0:s?.80f*up:.16f*(1-in_);      // 进堆的时候翻成扣着
        const float yaw=(pub?0:lsYaw(s)*(1-easeS(ls.up[s]))+(i%2?-.04f:.05f))*(1-in_)+m->yaw*in_;c->at.y+=.30f*fabsf(sinf(turned))+.53f*sinf(stand);c->q=simd_mul(spin(yaw,0,1,0),simd_mul(spin(-stand,1,0,0),spin(turned,0,0,1)));}      // 摊牌时对面的牌朝玩家立起来，才看得清
}
static CGPoint lsPt(float x,float y){return onScreen(x,y);}
static void lsTag(NSString *w,float x,float y,CGFloat z,uint32_t p,uint32_t c){const CGPoint a=lsPt(x,y);const CGFloat W=span(w,z,1)+z*.9;slip(CGRectMake(a.x-W/2,a.y-z*.72,W,z*1.44),p,(unsigned)w.hash,.96);text(w,a.x,a.y+z*.36,z,c,1,1);}
static simd_float2 lsTagMove(int s){return (simd_float2){1+.38f*(1-easeS((clock_-ls.said[s])/.20f)),s?-58*easeS(ls.up[s])*cK/cH:0};}      // 刚说出口时大一圈再收住；摊牌时跟着牌往上让
static void lsPaper(void){
    const CGFloat R0=cW-brim;
    if(phase==LS_TALK){asking_=0;leaveDraw(nil);const int w=LS_TALE[lsLine].who;NSString *t=@(LS_TALE[lsLine].s);const CGFloat z=46,most=700,W=MIN(most,span(t,z,1))+z*1.2;const CGPoint a=w<0?CGPointMake(cW/2,onScreen(0,1010).y):onScreen(LS_AT[lsSeat(w)].cx,LS_AT[lsSeat(w)].cy-10);words(t,MAX(safe,MIN(R0-W,a.x-W/2)),a.y,z,most,w<0?PAPER:FRESH,w<0?SEPIA:INK,1);return;}
    if(phase==LS_RULE){leaveDraw(nil);const CGFloat W=MIN(cW-2*safe,1560);rulePaper("德州扑克",LS_RULES,5,cW/2-W/2,W,K_NONE+15);return;}
    if(phase!=LS_BYE)leaveDraw(@"不打了，离桌");if(phase==LS_ME&&!asking_)ruleSlip();
    const CGFloat R=cW-safe,h=cH;for(int s=0;s<SEATS;s++){const int turn=phase>=LS_THINK&&phase<=LS_ME&&ls.h.turn==s;if((!ls.h.out[s]&&(s||phase<LS_POT))||ls.h.stack[s])lsTag(F_(ls.h.button==s?@"庄 %d":@"%d",ls.h.stack[s]),LS_AT[s].sx,LS_AT[s].sy+(s?48:66),s?38:44,turn?FRESH:PAPER,turn?WINE:INK);
        if(s&&ls.word[s]){const int loud=ls.big[s]||[ls.word[s] containsString:@"加到"]||[ls.word[s] containsString:@"+"]||[ls.word[s] containsString:@"押"],dim=phase<LS_POT&&ls.h.fold[s]&&!ls.won[s];tagOpen(s,lsPt(LS_AT[s].wx,LS_AT[s].wy-(ls.big[s]?14:0)));lsTag(ls.word[s],LS_AT[s].wx,LS_AT[s].wy-(ls.big[s]?14:0),ls.big[s]?56:46,dim?0xb9ab90:loud?FRESH:PAPER,dim?SEPIA:loud?WINE:INK);tagShut();}
        if(s&&turn)lsTag(@"…",LS_AT[s].wx,LS_AT[s].wy,40,FRESH,WINE);}
    if(phase!=LS_POT&&phase!=LS_OVER)lsTag(F_(@"池子 %d",hold_pot(&ls.h)),1860,1172,44,PAPER,INK);
    if(ls.h.shown>=3&&!ls.h.fold[0]&&phase<LS_POT)lsTag(@(hold_name(hold_value(&ls.h,0))),1900,1340,46,FRESH,WINE);
    if(ls.word[0]&&phase!=LS_ME){const CGFloat z0=ls.big[0]?54:46;const float half=(span(ls.word[0],z0,1)+z0*.9)/2/cK;const float x0=fminf(1130,1405-half);tagOpen(0,lsPt(x0,1212));lsTag(ls.word[0],x0,1212,z0,FRESH,WINE);tagShut();}
    if(phase==LS_ME){const int lo=hold_least(&ls.h),hi=hold_most(&ls.h,0),need=ls.h.cur-ls.h.bet[0],can=hold_free(&ls.h,0);CGFloat x=R;const CGFloat y=h-150;NSString *c=need?need>=ls.h.stack[0]?F_(@"全押跟 %d",ls.h.stack[0]):ls.h.shown==5?F_(@"%@跟 %d",lsSee(0),need):F_(@"跟 %d",need):@"敲桌，过";
        if(can&&hi>lo){x=keysFrom(x,y,44,1,(NSString*[]){@"全押"},(int[]){LK_ALL},PAPER);}
        if(can){x=keysFrom(x,y,44,1,(NSString*[]){hi>lo?@"＋":@"全押"},(int[]){hi>lo?LK_MORE:LK_ALL},PAPER);if(hi>lo){x=keysFrom(x,y,44,2,(NSString*[]){F_(ls.h.cur?@"加到 %d":@"押 %d",ls.mine),@"－"},(int[]){LK_RAISE,LK_LESS},FRESH);cap(@"↑ ↓",x+44+span(@"－",44,1)+44*1.35+(span(F_(ls.h.cur?@"加到 %d":@"押 %d",ls.mine),44,1)+44*1.35)/2+16,y-4,INK);      /* 压在要加减的那个数上头，偏右一点，给红签让开 */}}
        keysFrom(safe+44*1.35*2+span(c,44,1)+span(@"弃牌",44,1)+22,y,44,2,(NSString*[]){c,@"弃牌"},(int[]){LK_CALL,LK_FOLD},FRESH);}
    if(phase==LS_OVER){NSString *w=ls.h.stack[0]?@"满桌的筹码都归你了":@"筹码输光了，坐边上看吧";const CGFloat W=span(w,56,1)+68;words(w,onScreen(1880,0).x-W/2,h*.72,56,1200,FRESH,WINE,1);keysFrom(R,h-150,46,1,(NSString*[]){@"再来一桌"},(int[]){LK_AGAIN},FRESH);}
}
static void lsRobot(double t){if(phase==LS_RULE&&held()>5){lsPress(K_NONE);return;}static const Nerve me={1,.65,.16,.5,0};if(phase==LS_ME&&held()>.9){int to=0;const int a=hold_think(&ls.h,&me,0,1,&to);lsDo(a,to);}}
static unsigned lsHave=0xfff;                              // 柜子上摆哪几件：0–6 七位赌徒的宝物，位子同大本营的 home_shown()：7 怪鱼的长颌骨、8 大墨鱼的嘴、9 鲨鱼的颌、10 白鲸的尾（依次是原存档 35ac 的 24–27 位，读法照 hunt.h 的 trophies()），11 霸者之证。接进游戏时照存档给，样本里默认全有
static NSString *lsHome=@"hainan";                              // 家在哪一处：hainan、narvik、karibib、cod、montevideo、tahiti，各有自己的屋子、桌子和窗外
static id<MTLTexture> lsThing(NSString *p){                // 柜子上的一件。预乘着透明存，边上才不发白
    CGImageSourceRef q=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:p],NULL);if(!q){NSLog(@"[RED] 赌场缺素材 %@，这处会空着",p);return nil;}CGImageRef m=CGImageSourceCreateImageAtIndex(q,0,NULL);const size_t w=CGImageGetWidth(m),h=CGImageGetHeight(m);uint8_t *px=calloc(w*h,4);CGColorSpaceRef c=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef x=CGBitmapContextCreate(px,w,h,8,w*4,c,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);CGContextDrawImage(x,CGRectMake(0,0,w,h),m);id<MTLTexture> t=target((int)w,(int)h,MTLPixelFormatBGRA8Unorm,0);[t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:px bytesPerRow:w*4];CGContextRelease(x);CGColorSpaceRelease(c);CGImageRelease(m);CFRelease(q);free(px);return t;
}
static void lsRoom(void){                                  // 空架底图，有哪件贴哪件
    NSString *d=[home stringByAppendingString:@"/art/last/"];tBase=must(F_(@"room_%@.jpg",lsHome));NSDictionary *at=[NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:F_(@"%@%@.json",d,lsHome)]?:[NSData dataWithBytes:"{}" length:2] options:0 error:nil];if(!at.count)NSLog(@"[RED] 赌场缺素材 %@，这处会空着",F_(@"art/last/%@.json",lsHome));
    for(NSString *k in at)if(lsHave>>k.intValue&1&&nShelf<12){NSArray *b=at[k];id<MTLTexture> t=lsThing(F_(@"%@%@_%02d.webp",d,lsHome,k.intValue));if(t)shelf[nShelf++]=(typeof(shelf[0])){{[b[0] floatValue],[b[1] floatValue]-sc.top,[b[2] floatValue],[b[3] floatValue]},t};}
}
static void lsOpen(void){clock_=.5;quit_=asking_=0;sceneOpen((Scene){"last",470,3.15f,809,.top=520,.tall=2340,.cards=1});lsRoom();tagMove=lsTagMove;cardCols=13;chipKind=4;for(int i=0;i<STACKS;i++)stack[i].n=0;hold_open(&ls.h,luck_);lsLast=-1;if(lsMet)lsDeal();else{memset(ls.m,0,sizeof ls.m);lsLine=0;go(LS_TALK);}}
