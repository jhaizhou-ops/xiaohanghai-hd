// 七件珍宝在游戏线程上怎么起作用，由 ui/logbook/bridge.c 引入。原程序的规则照旧，只在它算完的数上添减。
#include "gems.h"
#ifndef MAX
#define MAX(a,b) ((a)>(b)?(a):(b))
#endif
#ifndef MIN
#define MIN(a,b) ((a)<(b)?(a):(b))
#endif
int wonderBoon(int gem);                                    // play/landmark/wonder.h：这片海里落成的奇观，等于多一件
static int gem(int i){const int own=!casino_on()?0:love_gift()==i?2:casino_have()>>i&1;return own<2&&wonderBoon(i)?own+1:own;}   // 0 没有 1 到手 2 送给伴侣了，或者到手又有奇观
static int gemPct(int i){const int g=gem(i);return g?GEM_PCT[i][g-1]:0;}
static int64_t gemSpoils(int64_t worth){return worth*(gemPct(GEM_CROSS)+gemPct(GEM_DIAMOND))/100;}   // 多出来的不从对方商会扣
static int gemSaved(int lost){return lost>0?(lost*gemPct(GEM_BRACELET)+50)/100:0;}
static int64_t gemBack(int64_t paid){return paid*gemPct(GEM_BROTHERS)/100;}
static int64_t gemSale(int64_t sold){return sold*gemPct(GEM_GOLD)/100;}
static int fillStores(void){                               // 各船水粮补到能装的数，照码头上定的水粮比例。返回补了几桶
    uint8_t *q=FLEET(meFleet());int r=W(0xbfb0)[0x35b0],more=0;if(r<40||r>60)r=50;
    for(int k=0;k<5;k++){if(q[0x20+k*0x10]==NOSHIP)continue;LBShip s;readShip(&s,q[0x20+k*0x10],0);uint8_t *o=SHIP(q[0x20+k*0x10]);const int full=100*s.stores,w=MAX(s.water,MIN(s.stores*r,MAX(0,full-s.food))),f=MAX(s.food,MIN(full-s.stores*r,MAX(0,full-w)));
        more+=w-s.water+f-s.food;*(uint16_t*)(o+0x46)=w;*(uint16_t*)(o+0x48)=f;}
    return more;
}
static int gemStores(void){                                // 大汗的金牌
    if(!gem(GEM_PAIZA))return 0;uint8_t *q=FLEET(meFleet());const int more=fillStores();
    const int tired=q[0x79];if(gem(GEM_PAIZA)>1)q[0x79]=0;if(more||tired!=q[0x79])LOG("[珍宝] 金牌：补水粮 %d 桶，疲劳 %d→%d",more,tired,q[0x79]);return more;
}
static int ledgerBoot;static void gemPort(void){if(!ledgerBoot)gemStores();}      // 进城；读一格海上存的档也先过一下城，那不算
// 茶碗：海上的事每天从 4069d4 那张表里掷（二百份，一行一种，两套：出海三十天前后），把不该来的几行抽掉，别的事机会不变，抽掉的归平安无事
static void gemOmens(void){
    static int kept[2][20],on=-1;int *t=AT(int*,0x4069d4);if(on<0)memcpy(kept,t,sizeof kept),on=0;
    const int want=!gem(GEM_BOWL)?0:(W(0)[0x14]|1)==3?2:1;if(want==on)return;                     // 第 5 行春秋是雾、别的时候是极光，只抽雾
    int neu[2][20];for(int m=0;m<2;m++)for(int k=0,sum=0;k<20;k++){const int off=want&&(k==0||k==1||k==17||k==18||(k==5&&want==2));sum+=off?0:kept[m][k]-(k?kept[m][k-1]:0);neu[m][k]=sum;}
    memcpy(t,neu,sizeof neu);on=want;LOG("[珍宝] 茶碗：掷事的表换成第 %d 套，平安 %d 份",want,200-neu[0][19]);
}
static void gemCalm(void){                                 // 已经闹着的，茶碗一到就了结
    const int e=CALL(int,0xf27c0,void*)(POSTS);if(gem(GEM_BOWL)&&(e==0||e==1||e==7||e==0x17||e==0x18)){CALL(void,0xf2810,void*)(POSTS);LOG("[珍宝] 茶碗：事 %d 了结",e);}
}
// 钻石：敌对的船队隔得远些也会找上来。原函数 8be70 量两处隔多远，两轴都在 96 以内是碰上；d1860 办事的那一会儿，对敌船把 96 放大一倍半、两倍
static int gemWide;static int64_t gemFoe[3][2];static int (*oldNearby)(int*,int*,void*);
static int nearby(int *a,int *b,void *to){
    const int r=oldNearby(a,b,to);if(!gemWide||r<1)return r;const int64_t y=*(int64_t*)(b+2)-*(int64_t*)(a+2);int x=abs(*b-*a);if(x>20000)x=40000-x;
    for(int k=0;k<3;k++)if(gemFoe[k][0]==*b&&gemFoe[k][1]==*(int64_t*)(b+2)&&x<gemWide&&llabs(y)<gemWide){LOG("[珍宝] 钻石：隔 %d,%lld 就找上来了",x,(long long)y);return 0;}
    return r;
}
