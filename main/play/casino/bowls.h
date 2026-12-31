// 三碗藏珠：珠子先亮给你看，扣进当中那只，然后两只两只地换，越换越快，停下来指一只。猜中赢，猜不中输。
// 使坏：换完那一下他冲你笑，左手把珠子捏走了，三只碗都是空的，怎么猜都输；按住那只手，赔双倍。只有数，不管画面。
// 眼力 q、使坏 c，赢面就是 q(1-c)：盯得住八成也只有五成二，蒙的只有两成二。不用跑模拟。
#pragma once
#include <stdint.h>
enum{BOWL_L,BOWL_M,BOWL_R,BOWLS_MOST=10};
typedef struct{uint64_t seed;int at,moves[BOWLS_MOST],n,palmed,won;}Bowls;     // at 珠子在哪只底下；moves 每一下换哪两只：0 左中、1 中右、2 左右、3 假动作，凑近了又分开，谁也没换
static struct{double palm,slow,fast,laugh;}bowlsWay={.35,.85,2.5,.4};                  // 使坏的机会；第一下和最后一下放多快（1 是原速，换一下 0.8 秒）
static double bowls_rnd(Bowls *g){uint64_t z=(g->seed+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return ((z^z>>31)>>11)*0x1p-53;}
static void bowls_deal(Bowls *g){                          // 换几下、怎么换：七到九下，不连着换同两只（那等于没换）
    g->at=BOWL_M;g->palmed=0;g->n=7+(int)(bowls_rnd(g)*3);for(int i=0,last=-1;i<g->n;i++){int m;if(i&&i<g->n-1&&last!=3&&bowls_rnd(g)<.14)m=3;else do m=(int)(bowls_rnd(g)*3);while(m==last);g->moves[i]=last=m;}
}
static float bowls_rate(const Bowls *g,int i){const float u=g->n>1?(float)i/(g->n-1):1;return (float)(bowlsWay.slow+(bowlsWay.fast-bowlsWay.slow)*u);}
static int bowls_after(int at,int move){static const int A[4][3]={{BOWL_M,BOWL_L,BOWL_R},{BOWL_L,BOWL_R,BOWL_M},{BOWL_R,BOWL_M,BOWL_L},{BOWL_L,BOWL_M,BOWL_R}};return A[move][at];}   // 珠子跟着碗走
static int bowls_tempted(Bowls *g){return bowls_rnd(g)<bowlsWay.palm;}
static int bowls_settle(Bowls *g,int pick){return g->won=g->palmed||pick!=g->at;}
