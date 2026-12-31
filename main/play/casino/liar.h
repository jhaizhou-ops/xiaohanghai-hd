// 吹牛骰的规则和对手的脑子。只有数，不管画面。两人各五颗；轮流喊“几个几”，不信就开。
// 1 点当什么都算；这一把里只要有人喊过 1，1 就只当 1（plain）。同样的个数，6 比 5 大，1 最大。
// 对手只看自己的五颗骰子和喊过的话，从不看玩家的。数值都是跑 界面/赌场/算赢面.c 定的，要改先跑它。
#pragma once
#include <math.h>
#include <stdint.h>
enum{LIAR_DICE=5};
typedef struct{int n,face;}Bid;                            // n 个 face；n 是 0 就是还没人喊
typedef struct{
    uint64_t seed;int die[2][LIAR_DICE];                   // 0 是玩家，1 是他
    int64_t stake;Bid bid;int turn,last;                   // 押了多少；轮到谁；上一个喊的是谁
    int plain,bluff,swapped,won;                            // 刚喊的那句有没有底；这一把换过骰子没有；谁赢
}Liar;
static double liar_rnd(Liar *g){uint64_t z=(g->seed+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return ((z^z>>31)>>11)*0x1p-53;}
typedef struct{double doubt,trust,bluff,swap;}LiarWay;     // 低于几成把握就开；信你手里有你喊的点数几分；硬吹几成；觉得要输时换骰子几成
static LiarWay liarWay={.36,.50,.15,.9};
static int liar_count(const int *d,int face,int plain){int n=0;for(int i=0;i<LIAR_DICE;i++)n+=d[i]==face||(d[i]==1&&!plain);return n;}
static int liar_total(const Liar *g,int face){return liar_count(g->die[0],face,g->plain)+liar_count(g->die[1],face,g->plain);}
static double liar_odds(int k,int plain){                  // 对面五颗里至少有 k 颗算数的几率：1 当什么都算时每颗三分之一，只当 1 时六分之一
    static const double p[2][6]={{1.000000,0.868313,0.539095,0.209877,0.045267,0.004115},{1.000000,0.598122,0.196245,0.035494,0.003344,0.000129}};return k<=0?1:k>5?0:p[plain][k];
}
static int liar_rank(int face){return face==1?7:face;}
static int liar_least(Bid b,int face){return b.n?b.n+(liar_rank(face)<=liar_rank(b.face)):2;}   // 喊这个点数，最少要喊几个
static double liar_sure(const int *d,Bid b,int plain){plain|=b.face==1;return liar_odds(b.n-liar_count(d,b.face,plain),plain);}   // 只看自己这五颗，这句话成真的几率
static void liar_shake(Liar *g){for(int k=0;k<2;k++)for(int i=0;i<LIAR_DICE;i++)g->die[k][i]=1+(int)(liar_rnd(g)*6);g->bid=(Bid){0,0};g->plain=g->swapped=g->bluff=0;}
static void liar_call(Liar *g,Bid b){g->bid=b;g->plain|=b.face==1;g->last=g->turn;g->turn=!g->turn;}
static double liar_wobble(Liar *g){return (liar_rnd(g)-.5)*.1;}
// 轮到他：返回 1 是不信，要开；0 是接着喊，喊什么在 *to 里
static int liar_think(Liar *g,Bid *to){
    const int *d=g->die[1];const Bid b=g->bid;
if(b.n){const double p=liar_sure(d,b,g->plain),q=liar_sure(d,(Bid){b.n-1,b.face},g->plain);if(p+(q-p)*liarWay.trust+liar_wobble(g)<liarWay.doubt||b.n>=2*LIAR_DICE)return 1;}
    double best=-1;for(int f=1;f<=6;f++){const int n=liar_least(b,f);if(n>2*LIAR_DICE)continue;const double v=liar_sure(d,(Bid){n,f},g->plain)+liar_wobble(g)-.02*n;if(v>best){best=v;*to=(Bid){n,f};}}
    if(best<0)return 1;
    if(liar_rnd(g)<liarWay.bluff){const int f=1+(int)(liar_rnd(g)*6),n=liar_least(b,f);if(n<=2*LIAR_DICE)*to=(Bid){n,f};}   // 硬吹
    g->bluff=liar_sure(d,*to,g->plain)<.5;return 0;
}
static int liar_tell(Liar *g){return liar_rnd(g)<(g->bluff?.75:.12);}      // 吹牛时多半露出来；说真话偶尔也会摸鼻子
// 有人喊开、还没掀盅：觉得自己要输，六成会换一颗。返回 1 就是要换，真换在 liar_swap
static int liar_tempted(Liar *g){
    const int mine=g->last==1,n=liar_count(g->die[1],g->bid.face,g->plain);const double p=liar_sure(g->die[1],g->bid,g->plain),good=mine?p:1-p;
    return good<.5&&(mine?n<LIAR_DICE:n>0)&&liar_rnd(g)<liarWay.swap;
}
static void liar_swap(Liar *g){
    const int f=g->bid.face;int *d=g->die[1];g->swapped=1;
    if(g->last==1){for(int i=0;i<LIAR_DICE;i++)if(d[i]!=f&&(d[i]!=1||g->plain)){d[i]=f;return;}}
    else{for(int k=0;k<2-(g->plain||f==1);k++)for(int i=0;i<LIAR_DICE;i++)if(d[i]==(k?1:f)){d[i]=f==6?5:f+1;return;}}
}
static int liar_settle(Liar *g){return g->won=liar_total(g,g->bid.face)>=g->bid.n?g->last:!g->last;}   // 够数，喊的人赢
