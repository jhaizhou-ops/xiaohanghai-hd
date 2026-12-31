// 大本营对外的口子：家在不在、叫什么、几级，请了谁，摆了哪几件珍宝。赌场、酒馆都走这里，别处不另存一份。
// 都写在大本营的账里，跟着存档走：读回旧档，那时还没请的人就还没请。在城镇内核里用，跟在 swap.h 后面。
#pragma once
enum{HG_GAMBLER=0,HG_MAID=8,HG_MATE=29,HG_ALL=64};                    // 号码：0–6 七位赌徒（哈瓦那、伦敦、威尼斯、圣乔治、卡利卡特、雅加达、大阪），8–28 二十一位女招待（立绘号减 57），29–31 另三位伴侣（卡米尔、杭州男掌柜、委拉克鲁斯男掌柜），后面空着。进过存档，只许往后加，不许改次序
typedef struct{uint8_t level,site,months,met;int32_t owed;uint8_t build[56];uint64_t guests;uint32_t shown;}HomeMore;       // level 盖好的是第几级，site 在六处的哪一处（次序同 swap.h 的 HP_LIKE，它直接读这一格），owed 税箱里攒了多少、months 攒了几个月，build 留着
_Static_assert(sizeof(HomeMore)<=sizeof hpMore,"大本营的账放不下");
static HomeMore homeMore(void){HomeMore m;memcpy(&m,hpMore,sizeof m);return m;}
static void homeKeep(HomeMore m){memcpy(hpMore,&m,sizeof m);}
// 没有大本营返回 NULL；还没起名叫“大本营”。借牌期间名字在台上那份记录里
static const char *home_name(void){static char s[25];if(!hp.has)return NULL;memcpy(s,hp.on?hpFix(hp.city):hp.fix,24);return *s?s:"大本营";}
// 安在哪一处：-1 没有大本营；0 纳尔维克 1 卡里比布 2 鳕角 3 孟特维的亚 4 塔希提 5 海南。号码进了存档，次序不许改
static int home_site(void){return hp.has?homeMore().site:-1;}
// 盖好到第几级：0 没有大本营；1 立旗、2 渔村、3 集镇、4 港城、5 名城。正在盖的不算，盖完才算
static int home_level(void){const int n=homeMore().level;return !hp.has?0:n<1?1:n>5?5:n;}
static void home_rise(int level){HomeMore m=homeMore();if(hp.has&&level>m.level&&level<=5){m.level=(uint8_t)level;homeKeep(m);}}   // 盖完那一刻由大本营自己调，只升不降
// 最后一桌开场那段话听过没有（小姜的事只讲一遍）。赌场的最后一桌问、说完了记
static int home_met(void){return hp.has&&homeMore().met;}
static void home_meet(void){HomeMore m=homeMore();if(hp.has){m.met=1;homeKeep(m);}}
static int home_guest(int who){return hp.has&&who>=0&&who<HG_ALL&&homeMore().guests>>who&1;}
static int home_invite(int who){                           // 请到家里：1 请到了（请过的再请也算）；0 还没有大本营，或者号码不对
    if(!hp.has||who<0||who>=HG_ALL)return 0;HomeMore m=homeMore();m.guests|=1ull<<who;homeKeep(m);return 1;
}
// 陈列只管画面上摆在哪，不管生效：珍宝到手就全生效（作者 2026-12-24）。位子：0–6 赌徒的七件，7–10 怪鱼、大墨鱼、鲨鱼、白鲸的收藏（次序同 hunt.h 的 trophies() 24–27 位），11 霸者之证
static unsigned home_shown(void){return hp.has?homeMore().shown:0;}                 // 家里正摆着哪几件，一位一件
static int home_show(int piece,int on){                    // 摆上、收起：由家里的陈列处调，手里有没有这件由它先问赌场
    if(!hp.has||piece<0||piece>=32)return 0;HomeMore m=homeMore();m.shown=on?m.shown|1u<<piece:m.shown&~(1u<<piece);homeKeep(m);return 1;
}
