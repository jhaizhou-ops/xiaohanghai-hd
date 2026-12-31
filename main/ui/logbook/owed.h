// 打完一仗，战损和战利品当场记账；“跟谁打、怎么收的场”要等玩家点掉战报、挑完货才由海面报来（watch.h 的 parted）。中间关了游戏，账存下了，这句话没了：
// 讨伐的委托不算，剧本里“抓到他”不演，人还在海上（内测 某位玩家）。所以结账那一刻先记在这里，随档另存一个 owed_几；报来了就销，重开时还挂着的由头一班补办。由 bridge.c 引入，做法同 play/shells/orders.h
#pragma once
#include "../../app/sidebook.h"
typedef struct{int32_t version,foe,result;uint32_t lost;int32_t struck;}OwedBook;      // foe 第几支船队，-1 没有；result、lost 同 parted；struck：沉了的已经除过名，只差剧情
static const OwedBook owedNone={1,-1};static OwedBook owedBk={1,-1};static int owedLate;      // owedLate：这笔是从存档里读回来的，海面不会再报
static void owed_slot_none(void){owedBk=owedNone;owedLate=0;}
static void owed_slot_saved(int slot){side_save("owed",slot,&owedBk,owedBk.foe>=0?sizeof owedBk:0);}
static void owed_slot_loaded(int slot){
    OwedBook b;owed_slot_none();const long n=side_load("owed",slot,&b,sizeof b);if(n<=0)return;
    if(n==sizeof b&&b.version==1&&b.foe>=0&&b.foe<=61&&b.result>=0&&b.result<=3&&b.lost<32)owedBk=b,owedLate=1;else fprintf(stderr,"[战果] 第 %d 格的记录坏了，当作没有\n",slot+1);
}
static void owedPut(int foe,const RulesOutcome *q){         // 怪物、幽灵船（62）和不在船队表里的另有去处
    owed_slot_none();if(foe<0||foe>61)return;owedBk.foe=foe;owedBk.result=q->result==FIGHT_WON&&q->foe[0].fate==SHIP_AFLOAT?FIGHT_FLED:q->result;      // 攻港时炮台降了、守港的旗舰还在，不算打赢这支船队
    for(int k=0;k<RULES_FLEET;k++)if(q->foe[k].fate!=SHIP_AFLOAT)owedBk.lost|=1u<<k;
}
