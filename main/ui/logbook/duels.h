// 这一局玩家自己打过几场单挑。头几场对手不出假动作、不多防，先让人学会（melee/heft.h）；换一局、读别的档，跟着那一格走。随档另存一个 duel_几，原版存档一个字节不动。由 bridge.c 引入
#pragma once
#include "../../app/sidebook.h"
typedef struct{int32_t version,n;}DuelBook;static DuelBook duelBk={.version=1};
static void duel_slot_none(void){duelBk=(DuelBook){.version=1};}
static void duel_slot_saved(int slot){side_save("duel",slot,&duelBk,duelBk.n?sizeof duelBk:0);}
static void duel_slot_loaded(int slot){DuelBook b;duel_slot_none();const long n=side_load("duel",slot,&b,sizeof b);if(n==sizeof b&&b.version==1&&b.n>=0)duelBk=b;}      // 没有、坏了，都当一场没打过
