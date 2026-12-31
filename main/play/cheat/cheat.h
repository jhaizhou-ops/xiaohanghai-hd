// 金手指（作者 2026-12-26 点名要的）：四样开关，三样点一下办一次。默认全关，一样都没碰过时和没有这个功能完全一样。
// 开着哪几样、用没用过，记在存档旁边的 cheat_几（book.h），原版存档一个字节不动。规则在 rules.h，那一页在 page.h，瞬间移动在 leap.inc
#pragma once
#include <stdint.h>
#include <stddef.h>
enum{CH_TIRED,CH_STORES,CH_EXP,CH_LEAP,CH_SWITCH,            // 开关：水手不累、水粮不减、经验加倍、瞬间移动。次序进了存档，不许改
     CH_GOLD=CH_SWITCH,CH_FLEET,CH_HEAL,CH_CREW,CH_ALL};     // 点一下办一次：加钱、修船补人、养伤；末一样翻到改船员那一页（crew.h）
static const uint8_t CH_MOST[CH_SWITCH]={1,1,2,1};           // 开关各有几档。经验：1 两倍，2 五倍
static const int CH_TIMES[3]={1,2,5};
enum{CH_PURSE=1000000};                                     // 加一次多少钱
typedef struct{int on[CH_SWITCH],hp,hpMax,crew,cap,hurt,glum,folk;int64_t gold;}LBCheat;     // 眼下的样子：开关各在第几档；全队耐久、水手；几个人带着伤病，几个人只是心情没到最好；船上几个能改的人；身上的钱
void cheat_read(LBCheat *to);
void cheat_set(int what,int step);                           // 拨开关
int cheat_do(int what,char *say,size_t n);                   // 办一次，说一句（UTF-8）。还回 0：本来就用不着，什么都没动
// 改船员。八个数：战斗等级、体力、敏捷、魅力，航海等级、智力、精神、运气；前一种等级带着紧跟它的三项长
enum{CF_WAR,CF_SEA=4,CF_ALL=8};
int cheat_folk(int *id,int (*v)[CF_ALL],int most);           // 能改的人：主角和跟着主舰队的，照人物页的次序。没入伙的、带着别的船队的不在里头
int cheat_remake(int id,const int want[CF_ALL]);             // 改成这样，还回 0：本来就是
void logbook_cheat(void);                                    // 那一页，翻完才回来
