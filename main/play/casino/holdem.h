// 最后一桌：德州扑克，八个人。0 是玩家，1–7 是七位赌徒（次序同 gambler.h 加一）。一人两张扣着，中间五张大家用，七张里挑五张比大小。
// 输光的留在旁边看，剩最后一个人为止。只有数，不管画面。规则自检和赢面跑 界面/赌场/算德州.c
#pragma once
#include <stdint.h>
#include <string.h>
enum{SEATS=8,HOLD_CHIPS=200,HOLD_BLIND=2,HOLD_RISE=4};                                       // 每人的筹码；头一轮小盲（大盲翻倍）；每几把盲注翻倍
enum{HOLD_FOLD,HOLD_CALL,HOLD_RAISE};                                                       // 没人押时 HOLD_CALL 就是过牌
enum{TELL_NONE,TELL_SHAKY,TELL_SURE};                                                       // 加注那一下的神色：心虚、有底
typedef struct{uint64_t seed;int deck[52],top,card[SEATS][2],board[5],shown,out[SEATS],fold[SEATS],acted[SEATS],tell[SEATS],button,turn,raiser,raises,hand;
    int stack[SEATS],bet[SEATS],in[SEATS],cur,step,small;}Hold;                              // stack 面前的；bet 这一轮押的；in 这一把一共押的；cur 这一轮要跟到多少；step 至少再加多少
static double hold_rnd(uint64_t *s){uint64_t z=(*s+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return ((z^z>>31)>>11)*0x1p-53;}
// ---- 比牌：牌 0–51，点数 c/4（0 是二，12 是 A），花色 c%4。返回的数越大牌越大，高四位是牌型 0–8
static int hold_top(unsigned m){return 31-__builtin_clz(m);}
static int hold_run(unsigned m){for(int t=12;t>3;t--)if((m>>(t-4)&31)==31)return t;return (m&0x100f)==0x100f?3:-1;}   // 顺子最大那张；A2345 算五最大
static int hold_kick(unsigned m,int n){int v=0;while(n--){const int t=m?hold_top(m):0;v=v<<4|t;m&=~(1u<<t);}return v;}
static int hold_rank(const int *c,int n){
    unsigned s[4]={0},all=0,two=0,three=0,four=0;
    for(int i=0;i<n;i++){const unsigned b=1u<<(c[i]>>2);s[c[i]&3]|=b;four|=three&b;three|=two&b;two|=all&b;all|=b;}
    int f=-1;for(int i=0;i<4;i++)if(__builtin_popcount(s[i])>=5)f=i;
    if(f>=0){const int t=hold_run(s[f]);if(t>=0)return 8<<20|t;}
    if(four){const int t=hold_top(four);return 7<<20|t<<4|hold_kick(all&~(1u<<t),1);}
    if(three){const int t=hold_top(three);const unsigned p=two&~(1u<<t);if(p)return 6<<20|t<<4|hold_top(p);}
    if(f>=0)return 5<<20|hold_kick(s[f],5);
    {const int t=hold_run(all);if(t>=0)return 4<<20|t;}
    if(three){const int t=hold_top(three);return 3<<20|t<<8|hold_kick(all&~(1u<<t),2);}
    if(two){const int t=hold_top(two);const unsigned p=two&~(1u<<t);if(p){const int u=hold_top(p);return 2<<20|t<<8|u<<4|hold_kick(all&~(1u<<t|1u<<u),1);}return 1<<20|t<<12|hold_kick(all&~(1u<<t),3);}
    return hold_kick(all,5);
}
static const char *hold_name(int v){static const char *const N[]={"散牌","一对","两对","三条","顺子","同花","葫芦","四条","同花顺"};return N[v>>20];}   // 写在牌旁边的那几个字
static int hold_hand(const Hold *h,int w,int *c){c[0]=h->card[w][0];c[1]=h->card[w][1];memcpy(c+2,h->board,h->shown*sizeof(int));return 2+h->shown;}
static int hold_value(const Hold *h,int w){int c[7];return hold_rank(c,hold_hand(h,w,c));}
// ---- 一把：发牌押盲注 → 一圈圈下注 → 翻三张、一张、一张 → 分钱
static int hold_in(const Hold *h){int n=0;for(int i=0;i<SEATS;i++)n+=!h->fold[i];return n;}           // 这一把还没弃的
static int hold_left(const Hold *h){int n=0;for(int i=0;i<SEATS;i++)n+=!h->out[i];return n;}          // 桌上还有筹码的
static int hold_pot(const Hold *h){int n=0;for(int i=0;i<SEATS;i++)n+=h->in[i];return n;}
static int hold_owes(const Hold *h,int w){                                                         // 轮得到他说话吗
    if(h->fold[w]||!h->stack[w])return 0;int any=0,top=0;
    for(int i=0;i<SEATS;i++)if(i!=w&&!h->fold[i]){any|=h->stack[i]>0;if(h->bet[i]>top)top=h->bet[i];}
    return any?h->bet[w]<h->cur||!h->acted[w]:h->bet[w]<top;                                        // 别人都押光了、又没押过他，就没得可说
}
static int hold_seek(const Hold *h,int from){if(hold_in(h)<2)return -1;for(int k=1;k<=SEATS;k++){const int i=(from+k)%SEATS;if(hold_owes(h,i))return i;}return -1;}
static int hold_after(const Hold *h,int i){do i=(i+1)%SEATS;while(h->out[i]);return i;}
static void hold_put(Hold *h,int w,int n){if(n>h->stack[w])n=h->stack[w];h->stack[w]-=n;h->bet[w]+=n;h->in[w]+=n;}
static void hold_open(Hold *h,uint64_t seed){memset(h,0,sizeof *h);h->seed=seed;for(int i=0;i<SEATS;i++)h->stack[i]=HOLD_CHIPS;h->button=(int)(hold_rnd(&h->seed)*SEATS);}
static void hold_deal(Hold *h){
    for(int i=0;i<52;i++)h->deck[i]=i;for(int i=51;i>0;i--){const int j=(int)(hold_rnd(&h->seed)*(i+1)),t=h->deck[i];h->deck[i]=h->deck[j];h->deck[j]=t;}
    h->top=h->shown=h->raises=0;h->raiser=-1;h->small=HOLD_BLIND<<h->hand++/HOLD_RISE;
    for(int i=0;i<SEATS;i++){h->out[i]=h->fold[i]=!h->stack[i];h->acted[i]=h->tell[i]=h->bet[i]=h->in[i]=0;}
    for(int k=0;k<2;k++)for(int i=0;i<SEATS;i++)if(!h->out[i])h->card[i][k]=h->deck[h->top++];
    h->button=hold_after(h,h->button);const int s=hold_left(h)==2?h->button:hold_after(h,h->button),b=hold_after(h,s);   // 只剩两个人时，庄家押小盲
    hold_put(h,s,h->small);hold_put(h,b,2*h->small);h->cur=h->step=2*h->small;h->turn=hold_seek(h,b);
}
static int hold_least(const Hold *h){return h->cur+h->step;}                                         // 加注至少加到
static int hold_most(const Hold *h,int w){return h->bet[w]+h->stack[w];}                             // 全押
static int hold_free(const Hold *h,int w){return !h->acted[w]&&hold_most(h,w)>h->cur;}               // 准不准加：说过话以后，别人只补了个零头，不能再加
static void hold_act(Hold *h,int act,int to){                                                       // 轮到的人说话；加注时 to 是加到多少，不够就算全押。turn 变成 -1 就是这一圈完了
    const int w=h->turn;if(act==HOLD_RAISE&&!hold_free(h,w))act=HOLD_CALL;
    if(act==HOLD_FOLD)h->fold[w]=1;else if(act==HOLD_CALL)hold_put(h,w,h->cur-h->bet[w]);
    else{const int all=hold_most(h,w);if(to<hold_least(h))to=hold_least(h);if(to>all)to=all;const int up=to-h->cur;hold_put(h,w,to-h->bet[w]);h->cur=to;h->raiser=w;h->raises++;
        if(up>=h->step){h->step=up;for(int i=0;i<SEATS;i++)h->acted[i]=0;}}
    h->acted[w]=1;h->turn=hold_seek(h,w);
}
static int hold_street(Hold *h){                                                                    // 翻下一次公共牌：0 没得翻了，该比牌
    if(h->shown==5||hold_in(h)<2)return 0;for(int n=h->shown?1:3;n--;)h->board[h->shown++]=h->deck[h->top++];
    memset(h->bet,0,sizeof h->bet);memset(h->acted,0,sizeof h->acted);h->cur=h->raises=0;h->raiser=-1;h->step=2*h->small;h->turn=hold_seek(h,h->button);return 1;
}
static void hold_settle(Hold *h,int won[SEATS]){                                                    // 分钱：谁押得少，只能赢每个人和他一样多的那部分；平分不尽的零头给庄家下手第一位
    int v[SEATS]={0},low=0;memset(won,0,SEATS*sizeof(int));if(hold_in(h)>1)for(int i=0;i<SEATS;i++)if(!h->fold[i])v[i]=hold_value(h,i);
    for(;;){int to=0,pot=0,best=-1,n=0;for(int i=0;i<SEATS;i++)if(!h->fold[i]&&h->in[i]>low&&(!to||h->in[i]<to))to=h->in[i];if(!to)break;
        for(int i=0;i<SEATS;i++){const int a=h->in[i]<to?h->in[i]:to;if(a>low)pot+=a-low;if(!h->fold[i]&&h->in[i]>=to&&v[i]>best)best=v[i];}
        for(int i=0;i<SEATS;i++)n+=!h->fold[i]&&h->in[i]>=to&&v[i]==best;int odd=pot%n;
        for(int k=1;k<=SEATS;k++){const int i=(h->button+k)%SEATS;if(!h->fold[i]&&h->in[i]>=to&&v[i]==best){won[i]+=pot/n+(odd>0);odd--;}}low=to;}
    for(int i=0;i<SEATS;i++)h->stack[i]+=won[i];
}
// ---- 七位的脾气。只看自己的两张、桌上的牌和别人押的钱，不偷看
typedef struct{double tight,push,bluff,honest,heat;}Nerve;   // tight 牌要好到多少才跟（1 照赔率）；push 有好牌时加注的机会；bluff 没牌硬吹；honest 加注时神色是真的；吹得太少，看人脸色就白看；heat 刚赢了一把，胆子多大几分
static const Nerve NERVE[SEATS]={{1,.6,.12,.5,0},
    {.80,.75,.44,.85,0},                                   // 哈瓦那 老海盗：什么牌都想看，爱吹，脸上藏不住
    {.70,.30,.10,.80,0},                                   // 伦敦 老绅士：要面子，不肯弃牌，难得加注
    {1.15,.65,.20,.65,0},                                  // 威尼斯 寡妇：坐过庄，照赔率算账，不容易看透
    {1.35,.45,.04,.90,0},                                  // 圣乔治 老人：耐得住，一出手就是真有
    {.95,.60,.50,.20,0},                                   // 卡利卡特 变戏法的：神色多半是反的
    {.95,.60,.24,.80,.35},                                 // 雅加达 养虫的：赢了一把就上头
    {1.10,.70,.24,.75,0}};                                 // 大阪 女赌徒：稳，出手准
static double hold_odds(const Hold *h,int w,uint64_t *seed,int times){                              // 照自己看得见的牌试着发完，赢的机会
    int d[52],c[7],n=0,had=hold_hand(h,w,c);uint64_t mine=0;for(int i=0;i<had;i++)mine|=1ull<<c[i];for(int i=0;i<52;i++)if(!(mine>>i&1))d[n++]=i;
    const int foes=hold_in(h)-1,need=5-h->shown;double win=0;
    for(int t=0;t<times;t++){for(int i=0;i<need+2*foes;i++){const int j=i+(int)(hold_rnd(seed)*(n-i)),x=d[i];d[i]=d[j];d[j]=x;}
        for(int i=0;i<need;i++)c[had+i]=d[i];const int me=hold_rank(c,7);int even=1,lost=0,o[7];memcpy(o+2,c+2,5*sizeof(int));
        for(int f=0;f<foes&&!lost;f++){o[0]=d[need+2*f];o[1]=d[need+2*f+1];const int v=hold_rank(o,7);lost=v>me;even+=v==me;}if(!lost)win+=1./even;}
    return win/times;
}
static int hold_think(Hold *h,const Nerve *p,int hot,double read,int *to){                           // 轮到的人怎么办。hot 上一把是他赢的；read 看别人神色看出来的把握，1 是没看
    const int w=h->turn,need=h->cur-h->bet[w],pot=hold_pot(h),n=hold_in(h),pay=need<h->stack[w]?need:h->stack[w];const double heat=hot?p->heat:0;
    const double e=hold_odds(h,w,&h->seed,160)*read,worth=e*n,odds=(double)pay/(pot+pay),dread=h->raises>1?1.15:1;   // worth：比平常人的牌好几倍
    int act=HOLD_CALL,size=h->cur+(int)((pot+pay)*(.45+.45*hold_rnd(&h->seed)));size-=size%h->small;const double r=hold_rnd(&h->seed);
    if(hold_free(h,w)&&h->raises<3&&worth>(need?1.75:1.45)-heat&&e>odds*1.15&&r<p->push+heat)act=HOLD_RAISE;
    else if(hold_free(h,w)&&h->raises<2&&n<=5&&r<(p->bluff+heat*.3)*(need?.6:1))act=HOLD_RAISE;
    else if(need&&e<odds*(p->tight-heat)*dread)act=HOLD_FOLD;
    if(act==HOLD_RAISE){if(size<hold_least(h))size=hold_least(h);if(size-h->bet[w]>h->stack[w]*.6)size=hold_most(h,w);*to=size;const int sure=worth>1.4;h->tell[w]=hold_rnd(&h->seed)<p->honest?sure?TELL_SURE:TELL_SHAKY:sure?TELL_SHAKY:TELL_SURE;}
    return act;
}
