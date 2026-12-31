// 斗蟋蟀：三只里挑一只，跟他那只斗。牙口最要紧，个头其次，叫声沉的有后劲。斗起来你的虫会起翅，看准那一下拿草须撩它：撩得正好就往前顶，早了惊着它，晚了没用。
// 场面五格：你输 -2、被顶 -1、对峙 0、顶住他 1、你赢 2，从 0 走起，一口一格。所以一口占上风的机会是 p，赢面就是 p²/(p²+q²)，不用跑模拟。
// 使坏：开斗前他往自己那只嘴边抹一点药，凶一截；按住那只手，赔双倍。只有数，不管画面。数值跑 界面/赌场/算蟋蟀.c
#pragma once
#include <stdint.h>
enum{CRK_JAW,CRK_SIZE,CRK_SONG,CRK_TRAITS};                 // 牙口、个头、叫声，各 1–3
enum{CRK_EARLY,CRK_LATE,CRK_FAIR,CRK_SHARP};                // 撩早了、撩晚了或没撩、还行、正好
typedef struct{uint64_t seed;int mine[3][CRK_TRAITS],his[CRK_TRAITS],pick,doped,at,bouts,won;}Cricket;
static struct{double base,step,dope,timing[4],give;}crkWay={.412,.022,.14,{-.20,-.09,.06,.15},.2};   // 旗鼓相当时一口占上风的机会；强一分加多少；抹了药减多少；撩得怎样加减多少；他使坏的机会
static const float CRK_OPEN=.0f,CRK_BEST=.42f,CRK_SHUT=.80f;                     // 起翅以后几秒内撩：到 BEST 算正好，到 SHUT 算还行
static double crk_rnd(Cricket *g){uint64_t z=(g->seed+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return ((z^z>>31)>>11)*0x1p-53;}
static int crk_worth(const int *t){return 3*t[CRK_JAW]+2*t[CRK_SIZE]+t[CRK_SONG];}      // 6–18 分
static void crk_deal(Cricket *g){                          // 你的三只随便长；他那只是养熟的，每样不会是最差
    for(int i=0;i<3;i++)for(int k=0;k<CRK_TRAITS;k++)g->mine[i][k]=1+(int)(crk_rnd(g)*3);for(int k=0;k<CRK_TRAITS;k++)g->his[k]=2+(int)(crk_rnd(g)*2);g->pick=-1;g->doped=g->at=g->bouts=g->won=0;
}
static int crk_tempted(Cricket *g){return crk_rnd(g)<crkWay.give;}
static int crk_timing(float after){return after<CRK_OPEN?CRK_EARLY:after<=CRK_BEST?CRK_SHARP:after<=CRK_SHUT?CRK_FAIR:CRK_LATE;}      // after 起翅以后几秒撩的，负的是还没起翅
static double crk_odds(const Cricket *g,int timing){const double p=crkWay.base+crkWay.step*(crk_worth(g->mine[g->pick])-crk_worth(g->his))-(g->doped?crkWay.dope:0)+crkWay.timing[timing];return p<.05?.05:p>.92?.92:p;}
static int crk_bout(Cricket *g,int timing){const int up=crk_rnd(g)<crk_odds(g,timing);g->at+=up?1:-1;g->bouts++;return up;}
static int crk_over(const Cricket *g){return g->at<=-2||g->at>=2;}
static int crk_settle(Cricket *g){return g->won=g->at<0;}
