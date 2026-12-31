// 三条终极收集线的规则和账：七位黑市商人和七件宝贝、三艘终极船、各处听来的闲话。设计见 交接/创新/终极收集.md，台词在 words.inc，数在 goods.h。
// 这里只有规则，不碰原程序、不画画、不出声：要知道的都由参数递进来，能单独编、单独验（qa/验灯.c）。海面和内核都问它。
#pragma once
#include <stdint.h>
#include "goods.h"
#ifdef __cplusplus
extern "C" {
#endif
enum{LAMP_FROM=2,LAMP_TILL=3};                             // 哪座城都是大雨、凌晨两点
enum{LAMP_SAY=48,LAMP_FOE=0x100,LAMP_MATE=0x140,LAMP_LORD=202,LAMP_BUST=220};      // 一段最多几句；我们的船队从这个号起，不进原版的船队表；太平洋那一位的人物号，原版没有这个人
enum{PIC_QUAY,PIC_NEAR,PIC_DARK,PIC_WHOLE,PIC_GHOST,PIC_CLOSE,PIC_LETTER,PIC_ICE,PIC_CABIN,PIC_FORK,PIC_FORKS,PIC_FLEET,PIC_EVERY,PIC_REEF,PIC_BEAR,PIC_THRONE,PIC_DRAW};      // 第几张画，见 page.h：荷兰人号远远的、近了、那包信、冻在冰里、船长室；一支鱼叉、四支鱼叉、五条船、埃夫里；开战前：礁石上的旗、君王号压过来、他坐在王冠底下、拔刀
enum{LL_NIGHT,LL_SOLD,LL_BYE,LL_WHOLE,LL_GHOST,LL_CLOSE,LL_LETTER,LL_ICE,LL_FORK1,LL_FORK2,LL_FORK3,LL_FORKS,LL_FLEET,LL_WON,LL_LOST,LL_SMALL};      // 哪一段话：见面；成交以后；没买就走；七样买齐；荷兰人号一回、两回、拿到信、冰里；鱼叉一支、两支、三支、四支；太平洋正中、打赢、没打赢、开着小船去没打赢
typedef struct{const char *who,*say;int pic;}LampSay;      // who："H" 主角，"M" 提灯的人，"" 旁白
enum{HK_LAMP,HK_GOOD,HK_RETURN=HK_GOOD+7,HK_DUTCH,HK_BEAST,HK_KING,HK_SIGHT,HK_RUIN=HK_SIGHT+15,HK_ALL=HK_RUIN+25};      // 闲话说的是哪一件事
enum{FAR_NONE,FAR_ONCE,FAR_TWICE,FAR_TOLD,FAR_DONE};       // 天涯：荷兰人号远远见过一回、两回；拿到那包信，知道去哪儿；船到手
enum{DEEP_NONE,DEEP_TOLD,DEEP_DONE};                       // 四只海怪：鱼叉认出来了，太平洋上有人等；打赢了
typedef struct{
    uint32_t version;uint8_t met,bought,ships,far,deep,first,forks,spare;      // met、bought 一片海一位；ships 到过手的终极船，一艘一位；first 头一回见灯的那几句说过了；forks 说到第几支鱼叉
    int16_t hull[4];int32_t back[4];                       // 三艘船眼下在船籍簿上是几号，加一，0 不在；沉了的，哪天回来
    int32_t since,owed;                                    // 郑和宝船的开销付到哪天；欠几个月
    uint8_t heard[HK_ALL];                                 // 每件事听到第几句
    int32_t last,met_,isle;                                // 最近听来的是哪件，加一；哪天和埃夫里交过手；复活节岛哪天送过东西
}LampBook;                                                 // 随档存
typedef struct{uint32_t sights,ruins;int beasts;uint8_t sight[15],ruin[25];}LampSeen; // 名胜、遗迹走过哪几处（一处一位），海怪打赢过哪几种（四位）；sight、ruin 各在哪片海。问的时候由内核填

int lamp_on(void);                                         // LAMP=0 整套关掉，只给测试
void lamp_seas(const uint8_t area[97]);                    // 内核交来：每座城在哪片海
static const uint8_t MAP_RUIN[12]={0,6,8,10,12,13,14,16,17,18,19,20};      // 去遗迹的十二张图（162–173 号）各去哪一处
void lamp_maps(int ruin,const char *town);                 // 去这座遗迹的地图眼下在哪座城的公会卖，NULL 不在市面上
int lamp_sea(int town);
int lamp_sky(int town,int sky);                            // 这种天色对不对得上这座城的暗号，-1 这会儿没有灯。风暴（2）和风暴云隙（4，海上真闹暴风雨就是它）都算
int lamp_hour(double hour);                                // 钟点对不对
int lamp_scene(void);                                      // 刚说的那段是哪位商人，画跟着他走
int lamp_say(int part,int town,LampSay to[LAMP_SAY]);      // 返回几句
void lamp_met(int town);                                   // 见面那几句说完了
long long lamp_price(int town);                            // 这位手上那件多少钱
int lamp_buy(int town,long long gold);                     // 买得起就记下，返回 1；钱由叫的人扣
int lamp_count(void);                                      // 买了几件
int lamp_tier(int good,int flag);                          // 这件眼下几档：0 没有 1 平时 2 翻倍。flag 旗舰是哪艘终极船
int lamp_pct(int good,int flag);
int lamp_flags(int flag);                                  // 旗舰标志字高位那几格，见 goods.h
void lamp_ship(int which,int hull,int day);                // 终极船到手，船籍簿上是 hull 号
int lamp_which(int hull);                                  // 船籍簿上这一号是哪艘终极船，0 不是。负数是船籍簿以外的（船厂现货、标准图纸），一律不是
void lamp_sunk(int hull,int day);                          // 沉了、被俘了：过些天回来
int lamp_home(int day);                                    // 有没有该回来的，返回哪艘，0 没有
int lamp_month(int day,long long gold,long long *pay);     // 郑和宝船的开销：1 付了 2 付不起 3 补上了欠的 0 还没到日子。pay 从钱里扣多少
int lamp_owed(void);
const char *lamp_hear(int town,int day,const LampSeen *s,int *what);      // 酒馆里漏的一句，没有是 NULL。what 是 HK_*
const char *lamp_heard(int what,int nth);                  // 听过的第几句，没有是 NULL。收藏册里翻得到
int lamp_next(const LampSeen *s,int open);                 // 海上这会儿该演哪一段（LL_*），-1 没有。open 四周开阔
uint32_t lamp_doors(const LampSeen *s);                    // 哪几座遗迹的门该开着，一处一位。前四位主角开局二十四座全关，剧情只开十九座
int lamp_guard(int have,int beasts,int dice);              // 新起头的古老地图该由哪种海怪守：have 原程序抽到的（-1 没有守卫），beasts 打赢过哪几种。返回 0–3，-1 不用换
int lamp_places(const LampSeen *s);                        // 名胜加遗迹走过几处，满是 39
enum{LAMP_PLACES=39};
LampBook *lamp_book(void);
void lamp_slot_saved(int slot),lamp_slot_loaded(int slot),lamp_slot_none(void);   // 原版第几格旁边放一个 lamp_几，原版存档一个字节不动
#ifdef __cplusplus
}
#endif
