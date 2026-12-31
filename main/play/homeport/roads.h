// 黄金航线分得清大本营和真江户。大本营借的是江户的牌位，原程序在货上、航线上记的都是 95 号，光看号分不出是哪一处。
// 原程序写一条航线只走 167390 这一个函数，goldPut 整个接过来：照原样写完，当场认这一条的产地、卖出地是不是大本营，记进大本营自己的账（跟着存档的那份走，原版存档一个字节不多）。
// 怎么认：
//   卖出地：在自己家店里卖的就是大本营。
//   产地：每座城只卖写死的那五样，别处来的货原程序不记产地。所以真江户不卖的货记着 95，只能是家里买的；两边都卖的，看这批货在不在下面那张单子上。
//   单子：在家里买下的、两边都卖的货，记货号、进价、几舱。每做成一笔前后各数一遍船舱；和真江户买的同货同价混在一起、分不开了，就划掉，照旧算江户。
// 以前评出来的（这本账还没有 mark）：真江户没到过也没打听过，或者那样货真江户不卖，才认作大本营；别的认不准，照旧写江户。账和档对不上、拿最近一份顶上时也照这样重认。
#pragma once
enum{HW_LOTS=11,HW_GOODS=0x69,HW_MARK=1};
typedef struct{uint8_t mark,stake,from[14],to[14];struct{uint8_t good,n,cost[3];}lot[HW_LOTS];}HomeRoads;      // stake：在家投过资（盖出船厂的不看它，都算），见 play/shells/door.h
_Static_assert(sizeof(HomeMore)+sizeof(HomeRoads)<=sizeof hpMore&&sizeof(HomeRoads)==85,"大本营的账放不下，或者变了样子");
#define HW ((HomeRoads*)(hpMore+sizeof hpMore-sizeof(HomeRoads)))
static int hwSells(int home,int good){const uint8_t *f=!home==!hp.on?hpFix(hp.city):hp.fix;for(int k=0;k<5;k++)if(f[0x3c+k*6]==good)return 1;return 0;}      // 大本营（真江户）卖不卖这样货
static uint32_t hwCost(const uint8_t *c){return c[0]|c[1]<<8|c[2]<<16;}
static int hwLot(int good,int64_t cost){for(int i=0;i<HW_LOTS;i++)if(HW->lot[i].n&&HW->lot[i].good==good&&hwCost(HW->lot[i].cost)==(cost&0xffffff))return i;return -1;}
static int hwHome(int good,int64_t cost){return hwSells(1,good)&&(!hwSells(0,good)||hwLot(good,cost)>=0);}
static void hwSet(uint8_t *b,int i,int on){b[i>>3]=(uint8_t)((b[i>>3]&~(1<<(i&7)))|(on!=0)<<(i&7));}
static int hwRoad(int good,int to){const uint8_t *b=to?HW->to:HW->from;return hp.has&&b[good>>3]>>(good&7)&1;}
static int goldPut(uint8_t *g,int from,int to,int64_t cost,int64_t sell){      // 原函数 167390：给一样货记下最赚的路。定了的（星 3 以上）不再改
    if(*(int*)(g+0x18)>2)return 0;*(int*)(g+0x20)=from;*(int*)(g+0x24)=to;*(int64_t*)(g+0x28)=cost;*(int64_t*)(g+0x30)=sell;*(uint64_t*)(g+0x18)=0x1800000001ull;const int w=((int)sell-(int)cost)*4;*(uint64_t*)(g+0x38)=(uint32_t)(w<0?-w:w);
    const int id=(int)((g-W(0x1df80))/0x48);if(hp.has&&id>=0&&id<HW_GOODS){hwSet(HW->from,id,from==hp.city&&hwHome(id,cost));hwSet(HW->to,id,to==hp.city&&hp.on);if(from==hp.city||to==hp.city)LOG("[航线] %d 号货：产地 %d%s，卖到 %d%s",id,from,hwRoad(id,0)?"（大本营）":"",to,hwRoad(id,1)?"（大本营）":"");}
    return 1;
}
// ---- 两边都卖的货，一笔前后各数一遍 ----
typedef struct{uint32_t cost;uint8_t good;uint16_t n;}HwPile;
static int hwCount(HwPile *p){                             // 名下的船里，产地记着 95、两边都卖的货，同货同价算一堆
    int m=0;for(int s=0;s<100;s++){const uint8_t *o=SHIP(s);if(o[0x51]==0x28)continue;for(int k=0;k<5;k++){const uint8_t *l=o+0x58+k*16;if(l[0]>=HW_GOODS||l[2]!=hp.city||!hwSells(0,l[0])||!hwSells(1,l[0]))continue;
        const uint32_t c=(uint32_t)*(const int64_t*)(l+8)&0xffffff;int i=0;while(i<m&&(p[i].good!=l[0]||p[i].cost!=c))i++;if(i==m)p[m++]=(HwPile){c,l[0],0};p[i].n++;}}
    return m;
}
static int hwIn(const HwPile *p,int m,int good,uint32_t cost){for(int i=0;i<m;i++)if(p[i].good==good&&p[i].cost==cost)return p[i].n;return 0;}
static void hwCheck(const HwPile *p,int m){for(int i=0;i<HW_LOTS;i++){__typeof__(HW->lot[0]) *l=&HW->lot[i];if(!l->n)continue;const int c=hwIn(p,m,l->good,hwCost(l->cost));l->n=c>l->n?0:c;}}      // 卖掉、丢掉的减下去；多出来的是真江户买的，分不开了
static HwPile hwWas[500];static int hwWasN;
static void hwBefore(void){if(hp.has)hwCheck(hwWas,hwWasN=hwCount(hwWas));}
static void hwAfter(void){
    if(!hp.has)return;static HwPile now[500];const int m=hwCount(now);
    for(int i=0;i<m&&hp.on;i++){                           // 在家里多出来的，就是刚买的
        const int was=hwIn(hwWas,hwWasN,now[i].good,now[i].cost);int k=hwLot(now[i].good,now[i].cost);if(now[i].n<=was||(k>=0?HW->lot[k].n:0)!=was)continue;      // 原来就有真江户的同货同价：不记
        if(k<0)for(k=0;k<HW_LOTS&&HW->lot[k].n;k++);if(k==HW_LOTS){memmove(HW->lot,HW->lot+1,sizeof HW->lot-sizeof *HW->lot);k--;LOG("[航线] 单子满了，最早的一条不记了");}
        HW->lot[k].good=now[i].good;HW->lot[k].n=now[i].n;for(int b=0;b<3;b++)HW->lot[k].cost[b]=now[i].cost>>b*8;
    }
    hwCheck(now,m);
}
static int stakeHad(void);                                 // play/shells/door.h
static void hwBorn(void){                                  // 读完档：以前评出来的认一遍，只认一回
    if(!hp.has||(HW->mark==HW_MARK&&hpFrom!=2))return;memset(HW,0,sizeof *HW);HW->mark=HW_MARK;HW->stake=stakeHad();const int been=CALL(int,0x143410,void*)(hpDyn(hp.city))&1;int n=0,edo=0;
    for(int i=0;i<HW_GOODS;i++){const uint8_t *g=W(0x1df80)+i*0x48;if(*(int*)(g+0x18)<1)continue;const int from=*(int*)(g+0x20)==hp.city,to=*(int*)(g+0x24)==hp.city;hwSet(HW->from,i,from&&(!been||(hwSells(1,i)&&!hwSells(0,i))));hwSet(HW->to,i,to&&!been);n+=hwRoad(i,0)+hwRoad(i,1);edo+=from+to;}
    LOG("[航线] 老账认一遍：记着 95 号的 %d 处，认出大本营 %d 处，其余照旧写江户；真江户%s",edo,n,been?"到过或打听过":"没到过也没打听过");
}
