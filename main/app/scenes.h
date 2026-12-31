// 四个场景进场给什么、离场交回什么。规则上的事都在 rules.h；这里只有画面要接得上的那些。
// 字段的来历和谁填、谁用，见 交接/接口.md。C、C++、Objective-C 都能包含。
#pragma once
#include "rules.h"
#ifdef __cplusplus
extern "C" {
#endif
// 一片海此刻的样子。航海、海战、白刃战之间照它接，水面、天色、镜头才不跳
typedef struct{
    double x,y,course,view;                                // 海图坐标、航向、视线，弧度
    float speed,sail,hour,wind,gust;int weather,flag;      // speed 用海面单位；weather 0–5；flag 船队纹饰 0–9
    float lens[4],sky[9],tide,air[4],ripple[4];            // 旗舰在镜头里的位置；天气的钟；涌浪的钟；云和细浪走了多远
}SeaMoment;
typedef struct{float ahead,abeam,turn,way,set[3];}ShipPlace;   // 从我方旗舰量：前后、左右、转角；航速；下帆、上帆、要张多少
typedef struct ShipScar ShipScar;                          // 船身的伤，只管样子。海战定义，别的场景只收着

// ---------- 城镇 ----------
typedef struct{int port;bool fromSea;}TownEnter;           // 离场没有要交的：在城里出港，内核报 RULES_TO_SEA

// ---------- 海战 ----------
typedef struct{
    const RulesFight *with;SeaMoment at;
    ShipPlace mine[RULES_FLEET],foe[RULES_FLEET],ally[RULES_FLEET];   // 次序同 rules_view()->ship、with->foe.ship、with->ally.ship
    const ShipScar *scar[RULES_FLEET];                     // 我方各船，NULL 是没伤
}BattleEnter;
typedef struct{
    RulesOutcome end;SeaMoment at;float seconds;           // 打了多久，算进航程
    ShipPlace mine[RULES_FLEET],foe[RULES_FLEET],ally[RULES_FLEET];
    ShipScar *scar[RULES_FLEET];                           // 归收下的一方，用 battle_scar_free 放
    uint8_t *shot;int shotW,shotH;                         // 打海怪、打港口时留的一张画，BGRA，归收下的一方，free 放；没有是 NULL
    bool apart,hush;                                       // FIGHT_LEFT 里是两队拉开过远、不是我方驶离，战报的话不同；海战里按了静音，战报也不出声
}BattleLeave;
void battle_scar_free(ShipScar*);

// ---------- 航海 ----------
typedef struct{const BattleLeave *fought;}SeaEnter;        // NULL：从港口出来或续航，船在 rules_view() 说的地方。非空：从那一仗原地接着走
// 离场交回：去打仗时填好 BattleEnter；进城不用交，位置已经随 rules_enter 之前的 rules_sail 交了

// ---------- 白刃战 ----------
enum{MELEE_DUEL,MELEE_FLAGSHIP,MELEE_CONSORT};             // 单挑；全员一对一，对敌提督旗舰，逐对打；全员一对一，对敌僚舰，同时打
typedef struct{
    int mode;unsigned seed;                                // 同样的 seed 结果一样
    int me,nMine;RulesPerson mine[RULES_HANDS];            // 我方旗舰上的人，me 是主角的序号。谁上场由白刃战照原版挑
    RulesPerson lord;                                      // 敌提督
    int type[2],crew[2],fatigue[2];                        // 0 我方旗舰 1 敌船：甲板号（船型，或 33＋船壳号，见 battle50.h 的 deck105）、水手、舰队疲劳
    int fought;                                            // 这一局自己打过几场单挑，头几场手下留情（melee/heft.h）
    bool night;float swell;                                // 只管画面，不算进胜负：是不是夜里，浪多大（0–1）
}MeleeEnter;
typedef struct{
    bool fought;                                           // 全员一对一我方不到 4 人就没打成，其余各项为 0
    int wins[2];                                           // 单挑 1:0 或 0:1；全员一对一是各胜几对
    bool duel;                                             // 打过单挑，全员一对一接出来的也算
    int crewLost[2],tired[2];                              // 要从现在的水手里扣多少、舰队疲劳添多少
    bool hand;                                             // 单挑是玩家自己打的，不是一直自动、也不是一上来就跳过
    int nHurts;RulesHurt hurt[2];                          // 单挑的两个人打完怎样
}MeleeLeave;
int melee_call(const MeleeEnter*,bool flagship,int(*dice)(void *from,int n),void *from);   // 我方旗舰每贴上一条有提督的敌船问一次：打哪一种，-1 不打。不看 mode；flagship 对面是敌提督旗舰；dice 用海战自己的骰子，回 0…n−1
void melee_judge(const MeleeEnter*,MeleeLeave*);           // 只算结果，不碰画面、不读时钟，哪个线程都能调。自动、跳过、演不了都用这个结果；玩家手动打的以 melee_over 交回的为准
bool melee_staged(const MeleeEnter*);                      // 有没有画面可演。只管演不演，打不打、结果如何都不看它
void melee_plan(const MeleeEnter*);                        // 趁还没贴上先在后台排好这一局，只占一点内存，不占显卡；NULL 是不要了
#ifdef __cplusplus
}
#endif
