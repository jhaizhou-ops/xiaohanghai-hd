// 大本营五级：价钱、月税、盖好能干什么。内核扣钱（deed.h）、海面那一页（page.h）、盖城的过程（raise.inc）都照这一张，别处不另写数。
// 价钱 作者 2026-12-24 晚改定：按当年物价（1 英镑约 9 金币，算法在 交接/创新/名胜与奇观.md 第五节），3/8/25/75/190 万；月税同比例，升满十六七年回本。买下就是第一级
#pragma once
enum{HR_LAST=5,HR_NAME=12,HR_MONTHS=3};                      // HR_NAME 城名最多几个字节，一个字两个；税箱最多攒三个月
enum{HD_BUY=1,HD_RAISE,HD_TAX,HD_DOOR,HD_TABLE};                      // 海面递给内核的单子：买下、升级、领税、推门进家（有戏先演，七件珍宝齐了开最后一桌）、在屋里点桌子再开一桌（LBWatch 的 what 17，arg 是哪张）
static const struct{long long cost;int tax;const char *name,*gain;}HRANK[HR_LAST+1]={{0,0,"",""},
    {  30000,  600,"荒滩","立旗起名，靠岸补水补粮"},
    {  80000, 2000,"渔村","酒馆开张，能招水手"},
    { 250000, 5000,"集镇","交易所、旅馆开张；自己的宅子盖好"},
    { 750000,10000,"港城","船厂开工；家里添院子和花园"},
    {1900000,15000,"名城","当地最好的船和炮、顶级货；宅子起楼"}};
static const char *const HSITE[6]={"narvik","karibib","cod","montevideo","tahiti","hainan"};      // 次序同 swap.h 的 HP_LIKE、guests.h 的 home_site()，进了存档，不许改
static const short HPORT[6]={112,106,103,104,108,121};      // 海图上的站号
// 一级一级盖的那段时刻（plan.py 的 START）：从哪一刻起演、盖好停在哪一刻
// 总开关：HOME_OFF=1 不卖岸。没买过的人看不见这一整套，六处的城一座也不装；已经买下的家照旧，不能把人家的城收走
static inline int home_open(void){static int on=-1;if(on<0){const char *s=getenv("HOME_OFF");on=!(s&&*s=='1');}return on;}
static const float HFROM[HR_LAST+1]={-9,-8,-.2f,19.6f,39.6f,59.6f},HDONE[HR_LAST+1]={-9,-.2f,19.6f,39.6f,59.6f,85.2f};
