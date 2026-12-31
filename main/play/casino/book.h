// 赌场对外的口子：大本营、女招待线、原版存读档都走这里，别处不另存一份。总开关：环境变量 CASINO=0 是关，平时开着；关着时全当没有这回事。
#pragma once
#include "gambler.h"
#include "gems.h"
int casino_on(void);
GamblerBook *casino_book(void);
unsigned casino_have(void);                                // 到手的珍宝，一位一件，次序同 gambler.h（也同大本营的 HG_GAMBLER 0–6）。大本营的架子、女招待线的 .gems 都用它
// 跟着存档走：原版第几格旁边放一个 casino_几，原版存档一个字节不动。旧档没有就算没赌过
void casino_slot_saved(int slot),casino_slot_loaded(int slot),casino_slot_none(void);
// 最后一桌该不该开：七件齐了、开场那段话还没听过。met 问大本营的 home_met()
int casino_due(int met);
// 下面两个的实现在 door.h，在游戏线程上叫，都是坐到离桌才返回
void casino_sit(int who);                                  // 跟哪位赌，0–6，各城酒馆里叫
int casino_last(int site,unsigned have,int met);           // 最后一桌。have 架子十二位，由大本营算好给；返回开场那段话听完没有，听完了大本营记 home_meet()
