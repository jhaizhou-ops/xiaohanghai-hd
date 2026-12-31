// 花牌凑九点：一到十月各四张，加起来只看个位，九最大，平了算她赢。各两张，自己的亮着，她的扣着；可再要一张；然后弃牌赔一半、跟、或者加倍，再开。
// 看得懂她：牌拿齐以后她再看一眼，那一下的神色五次有四次是真的（要没要第三张人人看得见，底牌好坏不用看脸）。快输时会从桌布底下抽一张换进来。只有数，不管画面。数值跑 界面/赌场/算花牌.c 定。
#pragma once
#include <stdint.h>
enum{NINE_FOLD,NINE_STAY,NINE_TWICE};
typedef struct{uint64_t seed;int deck[40],top,card[2][3],n[2],glad,swapped,won;int64_t stake;}Nine;   // card、n：0 玩家 1 她；glad 她脸上是高兴的
static struct{double honest,swap;}nineWay={.8,.1};
static double nine_rnd(Nine *g){uint64_t z=(g->seed+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return ((z^z>>31)>>11)*0x1p-53;}
static int nine_of(const Nine *g,int w){int s=0;for(int i=0;i<g->n[w];i++)s+=g->card[w][i];return s%10;}
static void nine_take(Nine *g,int w){g->card[w][g->n[w]++]=g->deck[g->top++];}
static void nine_deal(Nine *g){
    for(int i=0;i<40;i++)g->deck[i]=i/4+1;for(int i=39;i>0;i--){const int j=(int)(nine_rnd(g)*(i+1)),t=g->deck[i];g->deck[i]=g->deck[j];g->deck[j]=t;}
    g->top=g->n[0]=g->n[1]=g->swapped=0;for(int i=0;i<2;i++){nine_take(g,0);nine_take(g,1);}
}
static void nine_look(Nine *g){const int good=nine_of(g,1)>=7;g->glad=nine_rnd(g)<nineWay.honest?good:!good;}   // 牌拿齐了，她的神色
static int nine_wants(Nine *g){const int v=nine_of(g,1);return v<=4||(v==5&&nine_rnd(g)<.5);}      // 她要不要第三张
static int nine_tempted(Nine *g){return nine_of(g,0)>nine_of(g,1)&&nine_rnd(g)<nineWay.swap;}        // 开牌前：她算得出自己要输
static void nine_swap(Nine *g){const int k=g->n[1]-1,rest=nine_of(g,1)-g->card[1][k],aim=nine_rnd(g)<.6?9:nine_of(g,0);int c=((aim-rest)%10+10)%10;g->card[1][k]=c?c:10;g->swapped=1;}   // 换掉最后一张，凑成九点或者平
static int nine_settle(Nine *g){return g->won=nine_of(g,0)<=nine_of(g,1);}
