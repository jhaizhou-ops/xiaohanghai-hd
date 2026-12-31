// 大本营借牌。大本营没有原版的城号，盖起来的城要让原版的店铺照常跑，就借江户（95）那条记录：
// 进店换上我们的，出店换回。平时台上一直是真江户，广场、走动、进出港都不借，原程序根本不知道有大本营。
// 规矩：
//   一、只有 hpVisit 会换牌，进哪间店由 HPS 那张单子定；店铺函数怎么退出来都回到它这里，一处换回就够（原程序没有长跳，也不抛异常）。
//   二、店里走日子、写存档，世界必须是真的：1779a0、72dc0 两个口子包着换回去。
//   三、店里 95 号只指大本营。和真江户有牵连的（停着的舰队和船、开往那里的、送往那里的委托、旅馆里的消息）先藏起来，出店原样放回。
//   四、店里能翻别处的两个入口（交易所的物价情报、船厂的地方舰队）不开。
// 船停在大本营，存档里写成“不在任何城、也不在任何船队”。原程序自己不会留下这样的船，所以不用另外记账，账本丢了船也在。
#pragma once
enum{HP_DYN=0x88,HP_FIX=0xa8,HP_HEAD=16,HP_NOWHERE=0x62,HP_NOBODY=0x1a,HP_IDLE=7,HP_HIDE=400};   // HP_HEAD：记录头上是原程序的指针，每次开局都变，不换
static struct{int has,on,city;uint8_t dyn[HP_DYN],fix[HP_FIX];uint8_t at[16],dock,sea,area,base;}hp;   // dyn、fix：不在台上的那一份，店外就是我们的城。at、dock、sea、area 是船停在大本营外海时的样子，base 是进店时玩家商会的根据地
static int hpPlace;                                         // 正在哪间店里，0 没进店
static void homeTax(void);                                  // 每月收税，见 deed.h
static uint8_t *hpDyn(int i){return W(0xf568)+8+i*HP_DYN;}
static uint8_t *hpFix(int i){return lbBase+0x37953d0+i*HP_FIX;}
static void hpTrade(uint8_t *a,uint8_t *b,int n){while(n--){uint8_t t=*a;*a++=*b;*b++=t;}}
// 城名不在记录里，在四种语言各一张的名单上（17a120）。我们的名字放在 fix 头上那 24 字节，原程序不看那里
static void hpCall(int ours){static char name[25];static const char *real;const char **cell=NULL;const uint32_t L[4]={0x5321e8,0x5324f0,0x5327f8,0x532b00};
    const char *now=CALL(const char*,0x17a120,unsigned)(hp.city);for(int k=0;k<4;k++){const char **c=AT(const char**,L[k])+hp.city;if(*c==now)cell=c;}
    if(!cell)return;if(ours&&now!=name){memcpy(name,hpFix(hp.city),24);if(*name){real=now;*cell=name;}}else if(!ours&&now==name)*cell=real;}
static void hpFlip(void){hpTrade(hpDyn(hp.city)+HP_HEAD,hp.dyn+HP_HEAD,HP_DYN-HP_HEAD);hpTrade(hpFix(hp.city),hp.fix,HP_FIX);}
static uint8_t *hpArea(void){return CALL(uint8_t*,0x177bf0,void)()+0x1e;}
static uint8_t *hpHouse(void){return CALL(uint8_t*,0x177ca0,void)()+meHouse()*0x60+8;}
static int hpNaive(void){static int n=-1;if(n<0){const char *s=getenv("HP_NAIVE");n=s?atoi(s):0;}return n;}   // 只给测试，故意做错看测不测得出来：1 该换回时不换回，2 不藏，3 船不认领，4 账本坏了也照读，5 收拾账本时不管还在的档

// ---- 和真江户有牵连的，店里藏起来 ----
static struct{uint8_t *p,was,now;}hpHid[HP_HIDE];static int hpHids;
static void hpHide(uint8_t *p,uint8_t now){if(hpHids<HP_HIDE&&*p!=now){hpHid[hpHids].p=p;hpHid[hpHids].was=*p;hpHid[hpHids++].now=now;*p=now;}}
static int hpSailing(int ship){for(int i=0;i<69;i++){uint8_t *g=FLEET(i);if(!(g[0x98]&1))for(int k=0;k<5;k++)if(g[0x20+k*0x10]==ship)return 1;}return 0;}   // 舰队的 98 第 0 位：这一格空着
static int hpLoose(int s){uint8_t *o=SHIP(s);return o[0x51]!=0x28&&o[0x54]==HP_NOWHERE&&*(int16_t*)(o+0x4e)>=0&&!hpSailing(s);}   // 停在大本营的船：有这条船，不在城里、不在船队、也不是正在造
static void hpCast(void){
    const int c=hp.city;int mine[100],n=0;hpHids=0;for(int s=0;s<100;s++)if(hpLoose(s))mine[n++]=s;hp.base=hpHouse()[0xa];
    if(hpNaive()!=2){
        for(int s=0;s<100;s++)if(SHIP(s)[0x51]!=0x28&&SHIP(s)[0x54]==c)hpHide(SHIP(s)+0x54,HP_NOWHERE);
        for(int i=0;i<69;i++){uint8_t *g=FLEET(i);if(i==meFleet()||g[0x98]&1)continue;if(g[0x7b]==c)hpHide(g+0x7b,HP_NOWHERE);if(!(g[0x98]&8)&&g[0x78]==c)hpHide(g+0x98,g[0x98]|1);}   // 不能改成“在海上”：每半小时查沉船的 63490 会来收拾它
        uint8_t *job=CALL(uint8_t*,0x177d80,void)()+0x680,*news=CALL(uint8_t*,0x177ca0,void)();if(job[0xf]==c)hpHide(job+9,HP_IDLE);     // 委托：店里谁也不认的那一类
        for(int k=0;k<12;k++){uint8_t *t=news+(k<7?0x968+k*16:0x9d8+(k-7)*16);if(t[0xa]==c)hpHide(t+8,HP_NOBODY);}                       // 旅馆里聊的：七片海各一条、各家胜负五条
    }
    if(hpNaive()!=3)for(int i=0;i<n;i++)SHIP(mine[i])[0x54]=c;
}
static void hpStrike(void){                                // 收场：新买的、刚停下的船归大本营；再把藏的放回去
    if(hpNaive()!=3)for(int s=0;s<100;s++)if(SHIP(s)[0x51]!=0x28&&SHIP(s)[0x54]==hp.city)SHIP(s)[0x54]=HP_NOWHERE;
    while(hpHids){hpHids--;if(*hpHid[hpHids].p==hpHid[hpHids].now)*hpHid[hpHids].p=hpHid[hpHids].was;}
    uint8_t *h=hpHouse();if(h[0xa]==hp.city&&hp.base!=hp.city)h[0xa]=hp.base;                                                                // 没有根据地的商会头一次拿到份额，原程序会把根据地记在这座城
}
static void hpOff(void){hpStrike();hpCall(0);hpFlip();}              // 台上换成真江户
static void hpOn(void){hpFlip();hpCall(1);hpCast();}
// 跟船同行的那位，原程序每天把 TA 的所在写成玩家停的城。对外只能说“在海上”
static uint8_t *hpMate(void){uint8_t *m=W(0xf568)+0x3398;return CALL(uint8_t*,0x177c40,void)()[0x35ac]>>2&1&&*m==hp.city?m:NULL;}
static void hpShip(void){                                  // 船队的位置：真外海 ↔ 借来的城
    uint8_t *g=FLEET(meFleet());hpTrade(g+0x68,hp.at,16);hpTrade(g+0x78,&hp.dock,1);const uint8_t was=g[0x98]>>3&1;g[0x98]=(g[0x98]&~8)|hp.sea<<3;hp.sea=was;hpTrade(hpArea(),&hp.area,1);
}

// ---- 城自己过日子：原程序只在每月头一格算投资、补货，它看不见大本营，照它那两个函数补一遍 ----
static void hpMonth(void){
    int64_t d[8]={0};CALL(void,0x1781c0,void*,uint64_t)(d,*(uint32_t*)W(0x10));if(((int*)d)[8])return;       // 头一格是 0，末一格是 2
    const int m=((int*)d)[3],odd=m&1,third=(m+1)%3==0;uint8_t due[19]={1,1,!odd,!odd,!odd,1,third,odd,1,odd,third,!odd,odd,third,!odd,odd,odd,1,odd};   // 哪几类货这个月上新，照 14a410
    const int out=!hp.on;if(out)hpFlip();uint8_t *y=hpDyn(hp.city);CALL(int,0x146dc0,void*)(y);CALL(void,0x148060,void*,void*)(y,due);
    if(y[0x80]==12)for(int k=0;k<19;k++){uint16_t *r=(uint16_t*)(y+0x56)+k;const int e=100-*r;*r+=e>0?(e+9)/10:e<0?(e-9)/10:0;}                     // 行情一月收一成，回到 100
    if(out)hpFlip();homeTax();
}
#include "books.h"

// ---- 两个口子 ----
static uint64_t (*oldBytes)(void*,void*);static uint64_t worldBytes(void *a,void *b){   // 72dc0 世界变成存档的字节（手动、自动、退出前，全走它）
    if(!hp.on||hpNaive()==1){const uint64_t r=oldBytes(a,b);hpBook();return r;}
    uint8_t *m=hpMate();if(m)*m=HP_NOWHERE;hpOff();hpShip();const uint64_t r=oldBytes(a,b);hpBook();hpShip();hpOn();if(m)*m=hp.city;return r;
}
// 走日子时船照样停在城里，只是那座城换成真江户。不能改成“不在任何城”：原程序会当成在海上，粮水耗光、水手死绝（验过）
static void hpDice(void);static void wonderToll(void);static void (*oldHour)(void*);static void homeHour(void *w);static void worldHour(void *w){homeHour(w);wonderToll();}      // 过河税见 play/landmark/wonder.h
static void homeHour(void *w){hpDice();                          // 1779a0 世界往前走半小时（物价、发展度、别家投资、月结，全走它）
    if(!hp.has){oldHour(w);return;}
    if(!hp.on||hpNaive()==1)oldHour(w);else{hpOff();oldHour(w);hpOn();}
    hpMonth();
}

static void (*oldNew)(void*,void*);static void worldNew(void *w,void *seed){hpLive=1;memset(&hp,0,sizeof hp);memset(hpMore,0,sizeof hpMore);hpHids=0;oldNew(w,seed);}   // 176600 世界重新来过：开新局、读档前都走它
// 读档（73890）的口子和纹章共用一个，在 bridge.c 的 slotFetch 里，读完叫 hpLoaded

// ---- 进店 ----
static void hpEnter(void){
    if(hp.on||!hp.has)return;uint8_t *g=FLEET(meFleet());memcpy(hp.at,g+0x68,16);hp.dock=g[0x78];hp.sea=g[0x98]>>3&1;hp.area=*hpArea();
    hpOn();hp.on=1;g[0x78]=hp.city;g[0x98]&=~8;*hpArea()=CALL(int,0x147490,void*)(hpDyn(hp.city));   // 不叫原版的靠港函数 503f0：它还会清掉六十九支舰队的见面标记
}
static void hpLeave(void){if(!hp.on)return;uint8_t *m=hpMate();if(m)*m=HP_NOWHERE;hpOff();hpShip();hp.on=0;}
// 店里的房间和掌柜：借的是江户的牌，可家不在日本。照同一片地方的真城来：纳尔维克照奥斯陆，卡里比布照圣乔治，鳕角照布里斯托尔，孟特维的亚照哈瓦那，塔希提照德尔纳特，海南照泉州
static const uint8_t HP_LIKE[6]={8,29,1,61,52,55};
static int hpLike(int town){return hp.on&&town==hp.city&&hpMore[1]<6?HP_LIKE[hpMore[1]]:town;}
static uint8_t *hpKeep(void *y,int k){return CALL(uint8_t*,0x1495d0,void*,int)(hp.on&&y==(void*)hpDyn(hp.city)?hpDyn(hpLike(hp.city)):y,k);}      // k：1 交易所 2 造船厂 4 酒馆 8 旅馆
static uint8_t *hpWho(uint8_t *who){static const uint8_t K[]={1,2,4,8};if(hp.on&&who)for(int i=0;i<4;i++)if(who==CALL(uint8_t*,0x1495d0,void*,int)(hpDyn(hp.city),K[i]))return hpKeep(hpDyn(hp.city),K[i]);return who;}      // 店里开口说话的人：江户的掌柜换成我们的
static int hpShop(void){return hp.on;}                     // 店里不开的两个入口拿它把关
// 能进的店，一共四间：造对象、进店、收对象。不在单子上的（广场、码头、行会、王宫、遗迹）都不借牌
static const struct{uint32_t make,run,drop;}HPS[9]={[1]={0x1543f0,0x158530,0x154410},[2]={0xb4880,0xb6ce0,0xb48a0},[4]={0x97510,0x9c4b0,0x97530},[8]={0xa5000,0xa6cd0,0xa5020},[5]={0x9e810,0xa4920,0x9e830},[6]={0xa7250,0xa8ae0,0xa7270},[7]={0xa7250,0xa8ae0,0xa7270}};   // 1 交易所 2 造船厂 4 酒馆 8 旅馆，号码是原程序的；6 王宫 7 总督府只给走查用，大本营不借
static void hpInside(int place){                           // 店铺函数要一个城镇场景来画右边那块牌子：搭个空架子给它，不跑它的主循环，剧情只在主循环里触发
    static uint8_t set[0x100];_Alignas(16) uint8_t o[0x800]={0};int slept=0;memset(set,0,sizeof set);*(void**)set=lbBase+0x5197e0;*(int*)(set+0x40)=place;
    CALL(void,0x14e790,void*)(set);CALL(void,HPS[place].make,void*)(o);CALL(void,HPS[place].run,void*,void*,void*)(o,set,&slept);if(logbook_atsea())atomic_store(&lbStay,1);      // 店里那一页留着，海面直接从它化过去，同码头出港（hallrules.h 的 dockIn）
    CALL(void,HPS[place].drop,void*)(o);CALL(void,0x14eb60,void*)(set);
}
static int hpVisit(int place){                             // 大本营进店只有这一个门
    if(!hp.has||hp.on||place<0||place>8||place==5||place==6||place==7||!HPS[place].run)return 0;
    uint8_t *stage=*AT(uint8_t**,0x549698);const int was=*(int*)(stage+0x18);*(int*)(stage+0x18)=place;hpPlace=place;hpEnter();hpInside(place);hpLeave();hpPlace=0;*(int*)(stage+0x18)=was;LOG("[大本营] 出店 %d",place);return 1;
}
// ---- 从高清海面上岸（bridge.c 的 ashore）----
static int hpSite(void){return hp.has?1+hpMore[1]:0;}      // 在哪一处＋1，0 还没有大本营
// 过几格日子：port 是停着的那座城；LAND_HOME 停在自己家，照店里过日子的办法，原程序眼里船停在借来的那座城，台上是真江户；其余一律在海上。海图上 97 往后的站号原程序没有，会写进船队 +78、查到城表外头，不许过这道门
static void hpRest(int ticks,int port){
    const int in=port==LAND_HOME&&hp.has;bookDays(ticks,in?hp.city:port>=0&&port<RULES_PORTS?port:-1);uint8_t *m=in?hpMate():NULL;if(m)*m=HP_NOWHERE;
}
#include "guests.h"
#include "roads.h"
#include "deed.h"
#include "swaptest.h"
