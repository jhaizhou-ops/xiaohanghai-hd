// 奇观和名胜的账：七座奇观、两条运河各到哪一步、哪天付的钱，名胜望见过哪几处。随档另存一个 wonder_几，原版存档一个字节不动，做法同 play/tavern/love.c。由 bridge.c 引入
#pragma once
#include "wonders.h"
#include <stddef.h>
#include "../../app/sidebook.h"
typedef struct{uint32_t version;struct{int32_t state,since;}w[WONDERS];uint32_t found,toll[WONDERS-GRANDS];}WonderBook;      // toll：开通到现在一共收了多少过河税
static const WonderBook wonderNone={.version=4};static WonderBook wonderBk={.version=4};
static int wonderDay(void){return *(int*)W(0x10)/48;}
static void wonderTick(void);                              // 盖好了没有，见 wonder.h
static int wonder_on(void){static int on=-1;if(on<0){const char *s=getenv("WONDER");on=!(s&&*s=='0');}return on;}      // 总开关：WONDER=0 是关，王宫里不多那一行，存档旁边不放东西
static void wonder_slot_saved(int slot){if(wonder_on())side_save("wonder",slot,&wonderBk,memcmp(&wonderBk,&wonderNone,sizeof wonderBk)?sizeof wonderBk:0);}      // 没开过头就不留前一位的
static void wonder_slot_none(void){wonderBk=wonderNone;}
static void wonder_slot_loaded(int slot){
    WonderBook b;wonder_slot_none();memset(&b,0,sizeof b);const long n=wonder_on()?side_load("wonder",slot,&b,sizeof b):-1;if(n<0)return;int ok=n==sizeof b&&b.version==4;
    enum{OLD=4+8*GRANDS};if((n==OLD&&b.version==1)||(n==OLD+4&&b.version==2)){uint32_t f=0;if(b.version==2)memcpy(&f,(char*)&b+OLD,4);memset(&b.w[GRANDS],0,sizeof b-offsetof(WonderBook,w[GRANDS]));b.found=f;b.version=4;ok=1;}if(n==offsetof(WonderBook,toll)&&b.version==3){memset(b.toll,0,sizeof b.toll);b.version=4;ok=1;}      // 头一版没有名胜那一格，第二版没有运河那两格，第三版没有过河税
    if(ok)for(int k=0;k<WONDERS;k++)ok&=b.w[k].state>=WS_NONE&&b.w[k].state<=WS_SEEN;ok&=!(b.found>>SIGHTS);if(ok)wonderBk=b;else fprintf(stderr,"[奇观] 第 %d 格的记录坏了，当作没开过头\n",slot+1);
}
