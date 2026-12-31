// 推硬币：桌上刻六道线，隔出五格，当中五分、两边三分、最外一分。两人对坐，一人三枚轮着弹，压线不算，可以撞开别人的。
// 弹完看停在哪，分多的赢，平了算他赢。他快输时袖口带一下桌子，把你最值钱的那枚蹭到线上。只有数，不管画面。数值跑 界面/赌场/算硬币.c
#pragma once
#include <stdint.h>
#include <math.h>
enum{SHOVE_EACH=3,SHOVE_ALL=6,SHOVE_BEDS=5};
#define SHOVE_BED 1.f                                       // 一格深多少；桌面坐标以当中那格的中心为零，z 往他那边为正，x 往右为正
#define SHOVE_R .30f                                        // 硬币半径
#define SHOVE_FROM 3.7f                                     // 从离中心多远弹起
#define SHOVE_WIDE 2.7f                                     // 出了左右这么宽就掉下桌
#define SHOVE_DRAG 9.f                                      // 滑动时每秒慢多少
typedef struct{float x,z,vx,vz;int on;}Shoved;               // on 0 没出手或掉下桌
typedef struct{uint64_t seed;Shoved c[SHOVE_ALL];int thrown,bumped,won;}Shove;   // 偶数枚他的，奇数枚玩家的：他先手，玩家收尾
static struct{double hand,aim,bump;}shoveWay={.06,.03,.35};// 他的手抖多少（力道、方向）；快输时带桌子的机会
static const int SHOVE_WORTH[SHOVE_BEDS]={1,3,5,3,1};
static double shove_rnd(Shove *g){uint64_t z=(g->seed+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return ((z^z>>31)>>11)*0x1p-53;}
static double shove_bell(Shove *g){return sqrt(-2*log(shove_rnd(g)+1e-300))*cos(6.283185307179586*shove_rnd(g));}
static int shove_points(const Shoved *c){                   // 这一枚停在哪算几分；碰着线就是零
    if(!c->on)return 0;const float u=c->z/SHOVE_BED+SHOVE_BEDS*.5f;const int b=(int)floorf(u);if(b<0||b>=SHOVE_BEDS)return 0;const float off=(u-b)*SHOVE_BED;return off<SHOVE_R||off>SHOVE_BED-SHOVE_R?0:SHOVE_WORTH[b];
}
static int shove_score(const Shove *g,int me){int s=0;for(int i=!!me;i<SHOVE_ALL;i+=2)s+=shove_points(g->c+i);return s;}
static float shove_speed(float far){return sqrtf(2*SHOVE_DRAG*fmaxf(far,0));}                       // 要滑这么远得多快出手
static void shove_flick(Shove *g,float x,float far,float slant){                                    // 轮到的人弹一枚：从 x 处出手，滑多远，往右偏多少（弧度）
    const int i=g->thrown++,me=i&1;const float v=shove_speed(far),d=me?1:-1;g->c[i]=(Shoved){x,-d*SHOVE_FROM,v*sinf(slant),d*v*cosf(slant),1};
}
static int shove_move(Shove *g,float dt){                    // 走一小步；返回撞了没有（1）还有没有在动（2）
    int hit=0,live=0;for(int n=0;n<4;n++){const float h=dt/4;
        for(int i=0;i<SHOVE_ALL;i++){Shoved *c=g->c+i;if(!c->on)continue;const float v=hypotf(c->vx,c->vz);if(v<=SHOVE_DRAG*h){c->vx=c->vz=0;continue;}const float k=1-SHOVE_DRAG*h/v;c->vx*=k;c->vz*=k;c->x+=c->vx*h;c->z+=c->vz*h;if(fabsf(c->x)>SHOVE_WIDE||fabsf(c->z)>SHOVE_FROM+SHOVE_R)c->on=0;}
        for(int i=0;i<SHOVE_ALL;i++)for(int j=i+1;j<SHOVE_ALL;j++){Shoved *a=g->c+i,*b=g->c+j;if(!a->on||!b->on)continue;const float dx=b->x-a->x,dz=b->z-a->z,l=hypotf(dx,dz);if(l>=2*SHOVE_R||l<1e-6f)continue;
            const float nx=dx/l,nz=dz/l,push=(2*SHOVE_R-l)/2,in=(a->vx-b->vx)*nx+(a->vz-b->vz)*nz;a->x-=nx*push;a->z-=nz*push;b->x+=nx*push;b->z+=nz*push;if(in>0){const float p=in*.5f*1.9f;a->vx-=p*nx;a->vz-=p*nz;b->vx+=p*nx;b->vz+=p*nz;hit=1;}}}   // 两枚一样重，撞一下几乎不丢力
    for(int i=0;i<SHOVE_ALL;i++)live|=g->c[i].on&&(g->c[i].vx||g->c[i].vz);return hit|live<<1;
}
static float shove_shake(Shove *g,int k){return (float)(k?shoveWay.aim:shoveWay.hand)*(float)shove_bell(g);}
static void shove_his(Shove *g,float *x,float *far,float *slant){                                   // 他怎么弹（手在他右边，只从那一块出手，靠偏角找位置）：想几种，心里各试一遍，挑分差最好的，再按手抖弹出去
    const int me=g->thrown&1;float best=-1e9f;*x=0;*far=SHOVE_FROM;*slant=0;
    for(int t=0;t<40;t++){Shove q=*g;float X=(float)(me?shove_rnd(g)*3-1.5:shove_rnd(g)*.6-1.2),A=(float)(shove_rnd(g)-.5)*.5f,D=SHOVE_FROM;const int aim=(int)(shove_rnd(g)*SHOVE_ALL);if(t%2&&g->c[aim].on&&(aim&1)!=me){const float dz=fabsf(g->c[aim].z-(me?-1:1)*SHOVE_FROM);A=atan2f(g->c[aim].x-X,dz);D=dz+(float)shove_rnd(g)*1.6f;}
        float sum=0;for(int k=0;k<3;k++){Shove r=q;shove_flick(&r,X,D*(1+(k-1)*(float)shoveWay.hand),A+(k-1)*(float)shoveWay.aim);for(int n=0;n<200&&shove_move(&r,1/60.f)&2;n++){}sum+=shove_score(&r,me)-shove_score(&r,!me);}if(sum>best){best=sum;*x=X;*far=D;*slant=A;}}
    *far*=1+shove_shake(g,0);*slant+=shove_shake(g,1);
}
static int shove_tempted(Shove *g){return shove_score(g,1)>shove_score(g,0)&&shove_rnd(g)<shoveWay.bump;}   // 都弹完了，他要输
static int shove_bump(Shove *g){                             // 袖口带一下：你最值钱的那枚蹭到最近的线上。返回哪一枚，画面照着挪
    int k=-1,top=0;for(int i=1;i<SHOVE_ALL;i+=2){const int p=shove_points(g->c+i);if(p>top){top=p;k=i;}}if(k<0)return k;
    Shoved *c=g->c+k;const float u=c->z/SHOVE_BED+SHOVE_BEDS*.5f,off=(u-floorf(u))*SHOVE_BED;c->z+=off<SHOVE_BED/2?-(off-SHOVE_R*.55f):SHOVE_BED-off-SHOVE_R*.55f;g->bumped=1;return k;
}
static int shove_settle(Shove *g){return g->won=shove_score(g,1)<=shove_score(g,0);}
