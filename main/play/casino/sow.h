// 播棋：每人四个坑，每坑三颗籽，一共二十四颗。抓起自己一个坑里的籽，逆时针一路一坑撒一颗；最后一颗落在对方坑里、凑成两颗或三颗，就收走，前头挨着的对方坑也是两三颗就接着收。
// 收得过半（十三颗）就赢；谁没得走了，剩下的各归各家；十二颗平分算他赢。最多走二十四手，到了就收盘，各家坑里的归各家。对方那边空了，能喂得过去就得喂。只有数，不管画面。数值跑 界面/赌场/算播棋.c
#pragma once
#include <stdint.h>
#include <string.h>
enum{SOW_SIDE=4,SOW_PITS=8,SOW_SEEDS=24,SOW_LONG=24};       // 0–3 玩家的坑（从左到右），4–7 他的（从他那头右到左，接着逆时针转）
typedef struct{int pit[SOW_PITS],got[2],turn,moves,over;}Sow;                    // got、turn：0 玩家 1 他
static struct{int deep;double slip,palm;}sowWay={3,.22,.08};                    // 他看几步；走神的机会；落后时每一手藏籽的机会（一盘最多一回）
static double sow_rnd(uint64_t *s){uint64_t z=(*s+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return ((z^z>>31)>>11)*0x1p-53;}
static void sow_open(Sow *g,int first){memset(g,0,sizeof *g);for(int i=0;i<SOW_PITS;i++)g->pit[i]=SOW_SEEDS/SOW_PITS;g->turn=first;}
static int sow_home(const Sow *g,int w){int n=0;for(int i=0;i<SOW_SIDE;i++)n+=g->pit[w*SOW_SIDE+i];return n;}
static int sow_path(const Sow *g,int p,int *at){           // 从 p 抓起，依次落在哪些坑（转满一圈跳过原坑）；返回几颗
    const int n=g->pit[p];for(int k=0,q=p;k<n;k++){q=(q+1)%SOW_PITS;if(q==p)q=(q+1)%SOW_PITS;at[k]=q;}return n;
}
static int sow_feeds(const Sow *g,int p){int at[SOW_SEEDS],n=sow_path(g,p,at);for(int i=0;i<n;i++)if(at[i]/SOW_SIDE!=p/SOW_SIDE)return 1;return 0;}
static int sow_can(const Sow *g,int p){                    // 这个坑能不能走
    if(g->over||p/SOW_SIDE!=g->turn||!g->pit[p])return 0;if(sow_home(g,!g->turn))return 1;if(sow_feeds(g,p))return 1;for(int i=0;i<SOW_SIDE;i++){const int q=g->turn*SOW_SIDE+i;if(g->pit[q]&&sow_feeds(g,q))return 0;}return 1;
}
static void sow_close(Sow *g){for(int w=0;w<2;w++){g->got[w]+=sow_home(g,w);memset(g->pit+w*SOW_SIDE,0,SOW_SIDE*sizeof(int));}g->over=1;}
static int sow_reap(const Sow *g,int last,int me,int *take){    // 撒完以后收哪几坑；一口气收光对方不算，一颗不收
    int n=0,sum=0;for(int q=last;q>=0&&q/SOW_SIDE!=me&&(g->pit[q]==2||g->pit[q]==3);q--){take[n++]=q;sum+=g->pit[q];if(q%SOW_SIDE==0)break;}return sum==sow_home(g,!me)?0:n;
}
static void sow_next(Sow *g){                              // 轮到下一个；该收盘就收盘
    g->turn=!g->turn;g->moves++;if(g->got[0]>SOW_SEEDS/2||g->got[1]>SOW_SEEDS/2||g->moves>=SOW_LONG){if(g->moves>=SOW_LONG&&g->got[0]<=SOW_SEEDS/2&&g->got[1]<=SOW_SEEDS/2)sow_close(g);g->over=1;return;}
    int any=0;for(int i=0;i<SOW_SIDE;i++)any|=sow_can(g,g->turn*SOW_SIDE+i);if(!any)sow_close(g);
}
static int sow_move(Sow *g,int p){                         // 走一步，返回收了几颗。画面要一颗颗撒的话，自己照 sow_path、sow_reap 走，结果一样
    int at[SOW_SEEDS],take[SOW_SIDE],n=sow_path(g,p,at),sum=0;const int me=g->turn;g->pit[p]=0;for(int i=0;i<n;i++)g->pit[at[i]]++;const int k=sow_reap(g,at[n-1],me,take);for(int i=0;i<k;i++){sum+=g->pit[take[i]];g->pit[take[i]]=0;}g->got[me]+=sum;sow_next(g);return sum;
}
static int sow_worth(const Sow *g,int me,int deep,int a,int b){ // 往后看几步，me 比对方多收几颗
    if(g->over||!deep)return 4*(g->got[me]-g->got[!me])+(g->over?1000*((g->got[me]>g->got[!me])-(g->got[me]<g->got[!me])):sow_home(g,me)-sow_home(g,!me));
    const int mine=g->turn==me;for(int i=0;i<SOW_SIDE;i++){const int p=g->turn*SOW_SIDE+i;if(!sow_can(g,p))continue;Sow h=*g;sow_move(&h,p);const int v=sow_worth(&h,me,deep-1,a,b);if(mine){if(v>a)a=v;}else if(v<b)b=v;if(a>=b)break;}return mine?a:b;
}
static int sow_think(const Sow *g,uint64_t *seed,int deep,double slip){     // 走哪个坑
    int best=-1,top=-(1<<30);const int dull=sow_rnd(seed)<slip;for(int i=0;i<SOW_SIDE;i++){const int p=g->turn*SOW_SIDE+i;if(!sow_can(g,p))continue;Sow h=*g;sow_move(&h,p);int v=dull?0:16*sow_worth(&h,g->turn,deep-1,-(1<<29),1<<29);v+=(int)(sow_rnd(seed)*(dull?1000:16));if(v>top){top=v;best=p;}}return best;
}
static int sow_tempted(const Sow *g,uint64_t *seed){return g->got[0]>=g->got[1]+2&&g->got[0]<=SOW_SEEDS/2&&sow_rnd(seed)<sowWay.palm;}      // 他落后了
static int sow_palm(Sow *g){                               // 从你籽最多的坑里顺走一颗，藏进自己那堆。返回哪个坑
    int k=0;for(int i=1;i<SOW_SIDE;i++)if(g->pit[i]>g->pit[k])k=i;if(!g->pit[k])return -1;const int n=g->pit[k]>2?2:1;g->pit[k]-=n;g->got[1]+=n;return k;
}
static int sow_lost(const Sow *g){return g->got[1]>=g->got[0];}
