#include "../ports/probes.h"
// 广场状态来自游戏内存（main/ui/logbook/bridge.c 的 lb_plaza），不读画面颜色，界面换皮不影响。
typedef struct{int port,count,focus,talk,errand;int goods[5],kind[5];}LBPlaza;
int lb_plaza(LBPlaza *p),lb_plaza_soon(LBPlaza *p);
int lb_hero(void);
typedef struct{int on,serial,woman,fighter,hero;}LBPasser;   // 广场的路人，见 bridge.h
enum{LB_MEET=1,LB_BYE,LB_OPEN,LB_FOE,LB_COME,LB_STAY,LB_WON,LB_LOST,LB_LEAVE,LB_SHUT};
extern int lb_street(int *place,int *gone);                   // ui/logbook/bridge.c
static int townPack;
static int streetFocus=-1,streetPlace=-1;             // 街上的焦点、最后去过的建筑，每帧开头从规则里读
static uint64_t ls_entered;
static int ls_on_yard;
// 换建筑时标题会先画一帧空底图：这几帧留着上一座城和上一张画
static _Atomic uint64_t portGap[8],facilityLead[8];
// 规则里的建筑号 → 画上的次序：0 广场 1 交易所 2 船厂 3 港口 4 酒馆 5 行会 6 王宫或官邸 7 客店 8 遗迹、教堂、城门
static int signRow(int id){return id<0||id>11?-1:id<7?id:id==7?6:id==8?7:8;}
static int ls_resolve_place(int native) {
    const PortSpec *spec=portSpec+townPack;
    int primary=townPack?spec->primary:11,row=signRow(streetPlace);
    unsigned mask=townPack?spec->facilities:1u<<2;    // 哪几座建筑和主景共用原版底图、却有自己的画
    ls_on_yard=native==primary&&row>=0&&(mask>>row&1);
    return ls_on_yard&&!centerPort(townPack)?13:native;
}
static BOOL ls_leaving(uint64_t now){                 // 刚进建筑的 9 帧
    static int was;int place,gone;streetFocus=lb_street(&place,&gone);if(place>=0)streetPlace=place;
    if(gone&&!was)ls_entered=now;
    was=gone;return gone&&now-ls_entered<=9;
}
