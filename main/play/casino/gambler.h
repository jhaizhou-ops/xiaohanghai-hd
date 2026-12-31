// 七家赌场共用的底子：一城一个赌徒，每月初本钱回到二十万，每月只坐一次。
// 赢光他 → 终极一赌：他押传家的宝物。玩家输，还他二十万接着赌；玩家赢，拿走宝物，他从此戒赌，交个朋友：
// 往后只赌酒不赌钱，说得上话，可以请他到大本营做客。每家只换赌法（一个规则头文件）和人，这份不动。
#pragma once
#include <stdint.h>
enum{HAVANA,LONDON,VENICE,ELMINA,CALICUT,JAKARTA,OSAKA,GAMBLERS};
enum{GB_BETTING,GB_FRIEND};                                // 还在赌；戒了，是朋友。请没请到家里不记在这儿，问大本营的 home_guest()
enum{GB_PURSE=200000,GB_MOST=100000};                      // 每月的本钱；一把最多押多少（作者 2026-12-24 定：本钱二十万，一把最高十万）
typedef struct{int64_t purse;int32_t month,state;}Gambler; // purse 他手里的钱；month 上回押过钱是第几个月，0 没坐过，-1 坐过、只试了手；随档另存，原版存档不动
typedef struct{uint32_t version;Gambler who[GAMBLERS];}GamblerBook;
static int gambler_sit(Gambler *b,int month){              // 坐下：1 可以赌；0 这个月已经赌过。戒了的随时能坐
    if(b->state!=GB_BETTING)return 1;if(b->month==month)return 0;b->month=month;b->purse=GB_PURSE;return 1;
}
static int64_t gambler_most(const Gambler *b,int64_t gold){int64_t m=b->purse<GB_MOST?b->purse:GB_MOST;return gold<m?gold:m;}
static int gambler_broke(const Gambler *b){return b->state==GB_BETTING&&b->purse<=0;}
static void gambler_last(Gambler *b,int64_t *gold,int won){if(won)b->state=GB_FRIEND;else{*gold-=GB_PURSE;b->purse=GB_PURSE;}}   // 终极一赌的结果
static unsigned gambler_heirlooms(const GamblerBook *k){unsigned m=0;for(int i=0;i<GAMBLERS;i++)m|=(unsigned)(k->who[i].state!=GB_BETTING)<<i;return m;}   // 已经到手的宝物，一位一件；大本营陈列时来问的就是它
