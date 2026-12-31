// 折角牌：一副二十四张，A K Q J 10 9 各四张。你押一样，她一对一对翻：左边那张归她，右边那张归你，先翻到你押的那样，在谁那边谁赢；一对两张都是，算她的。
// 赢了可以收钱，也可以折起牌角接着押：赢的连本带利全压上，一倍、三倍、七倍、十五倍，输一回全没。翻过的牌摊在桌上，哪样剩几张看得见：剩得越少，越不容易撞上“两张都是”。
// 使坏：你折了角，她就可能从牌底抽一张，左边准是你那张；按住她的手，赔双倍。只有数，不管画面。数值跑 界面/赌场/算折角.c
#pragma once
#include <stdint.h>
enum{FARO_KINDS=6,FARO_CARDS=24,FARO_CORNERS=3};            // 最多折三回角
typedef struct{uint64_t seed;int deck[FARO_CARDS],top,left[FARO_KINDS],pick,corner,cheat,won;}Faro;       // deck 里是牌号：点数 = c/4（0 是 A，5 是 9），花色 c%4；left 每样还剩几张；corner 折了几回
static struct{double under[FARO_CORNERS+1];int rest;}faroWay={{0,.15,.25,.35},8};           // 折了几回角，她从牌底抽的机会；牌剩得比这少就重新洗
static double faro_rnd(Faro *g){uint64_t z=(g->seed+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return ((z^z>>31)>>11)*0x1p-53;}
static void faro_shuffle(Faro *g){for(int i=0;i<FARO_CARDS;i++)g->deck[i]=i;for(int i=FARO_CARDS-1;i>0;i--){const int j=(int)(faro_rnd(g)*(i+1)),t=g->deck[i];g->deck[i]=g->deck[j];g->deck[j]=t;}g->top=0;for(int k=0;k<FARO_KINDS;k++)g->left[k]=4;}
static int faro_rest(const Faro *g){return FARO_CARDS-g->top;}
static void faro_bet(Faro *g,int kind){g->pick=kind;g->corner=0;g->cheat=0;}
static int faro_stale(const Faro *g){return faro_rest(g)<faroWay.rest||!g->left[g->pick];}      // 牌剩得太少，或者你那样翻光了：重新洗
static void faro_take(Faro *g){g->left[g->deck[g->top]/4]--;g->top++;}
static int faro_tempted(Faro *g){return g->cheat=faro_rnd(g)<faroWay.under[g->corner];}            // 这一轮她使不使坏
static int faro_pair(Faro *g,int c[2]){                    // 翻一对。返回 0 都不是，1 归你，2 归她
    if(g->cheat)for(int i=FARO_CARDS-1;i>g->top;i--)if(g->deck[i]/4==g->pick){const int t=g->deck[i];g->deck[i]=g->deck[g->top];g->deck[g->top]=t;break;}
    c[0]=g->deck[g->top];faro_take(g);c[1]=g->deck[g->top];faro_take(g);return c[0]/4==g->pick?2:c[1]/4==g->pick?1:0;
}
static int faro_worth(int corner){return (2<<corner)-1;}    // 折了 corner 回以后赢下来，净赚几倍：1、3、7、15
