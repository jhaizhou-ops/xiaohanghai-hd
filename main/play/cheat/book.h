// 金手指的小账：开着哪几样，用没用过。随档另存一个 cheat_几，做法同 play/landmark/wonderbook.h。由 bridge.c 引入
#pragma once
#include <string.h>
#include "cheat.h"
#include "../../app/sidebook.h"
typedef struct{uint32_t version;uint8_t used,on[CH_SWITCH],rest[3];}CheatBook;
static const CheatBook cheatNone={.version=1};static CheatBook cheatBk={.version=1};
static int cheatOn(int what){return cheatBk.on[what];}
static int cheatSound(const CheatBook *b,long n){if(n!=sizeof *b||b->version!=1||b->used>1)return 0;for(int k=0;k<CH_SWITCH;k++)if(b->on[k]>CH_MOST[k])return 0;return 1;}
static void cheat_slot_saved(int slot){side_save("cheat",slot,&cheatBk,memcmp(&cheatBk,&cheatNone,sizeof cheatBk)?sizeof cheatBk:0);}      // 没碰过就不留前一位的
static void cheat_slot_none(void){cheatBk=cheatNone;}
static void cheat_slot_loaded(int slot){
    CheatBook b;cheat_slot_none();const long n=side_load("cheat",slot,&b,sizeof b);if(n<0)return;if(cheatSound(&b,n))cheatBk=b;else fprintf(stderr,"[金手指] 第 %d 格的记录坏了，当作没用过\n",slot+1);
}
static int cheat_slot_used(int slot){CheatBook b;const long n=side_load("cheat",slot,&b,sizeof b);return n>=0&&cheatSound(&b,n)&&b.used;}      // 存档页上写不写“小金手”
