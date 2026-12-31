// 每条船上一仗布阵时定的打法：怎么走、先打谁。下回开战布阵，她默认就是这样，不用重新设（内测 某位玩家，作者 2026-12-28）。
// 认船不认人：记在船籍号上，换舰长、换编队都跟着她；船籍簿上新写一条船，这个号的旧账先清掉（door.h 的 enter），卖了再买同型的是新船。
// 随档另存一个 order_几，做法同 door.h 的 keel。只有真在布阵屏上签过的才记，战中临时下的令不记。由 bridge.c 引入，排在 door.h 前头
#pragma once
#include "../../app/sidebook.h"
typedef struct{uint32_t version;uint8_t at[100];}OrderBook;      // 0 没定过；别的见 app/rules.h 的 order_pack
static const OrderBook orderNone={.version=1};static OrderBook orderBk={.version=1};
static int orderOf(int id){return id>=0&&id<100?orderBk.at[id]:0;}
static void orderPut(int id,int v){if(id>=0&&id<100&&order_sound(v))orderBk.at[id]=(uint8_t)v;}
static void order_slot_none(void){orderBk=orderNone;}
static void order_slot_saved(int slot){side_save("order",slot,&orderBk,memcmp(&orderBk,&orderNone,sizeof orderBk)?sizeof orderBk:0);}      // 都没定过就不留
static void order_slot_loaded(int slot){
    OrderBook b;order_slot_none();const long n=side_load("order",slot,&b,sizeof b);if(n<0)return;int ok=n==sizeof b&&b.version==1;for(int i=0;ok&&i<100;i++)ok=order_sound(b.at[i]);
    if(ok)orderBk=b;else fprintf(stderr,"[打法] 第 %d 格的记录坏了，当作没定过\n",slot+1);
}
