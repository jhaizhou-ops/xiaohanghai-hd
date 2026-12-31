// 赌场和原程序接的地方，由 bridge.c 引入，跟在 tavernrules.h 前面。七座城的酒馆纸上多一行；坐下时把钱、月份、大本营抄给牌桌，散场按差额用原程序自己的函数收付。
// 开关关着（CASINO=0）时：酒馆不多那一行，存档旁边不放东西。
#pragma once
#include "room.h"
static const struct{short town;const char *game;}CASINOS[GAMBLERS]={[HAVANA]={61,"吹牛骰"},[LONDON]={0,"推硬币"},[VENICE]={18,"折角牌"},[ELMINA]={29,"播棋"},[CALICUT]={42,"三碗藏珠"},[JAKARTA]={50,"斗蟋蟀"},[OSAKA]={59,"花牌凑九点"}};
static int casinoHere(void){const int t=CALL(int,0x14ef40,void)();if(casino_on()&&!(hp.on&&hp.city==t))for(int i=0;i<GAMBLERS;i++)if(CASINOS[i].town==t)return i;return -1;}      // 这座城的赌徒是哪位，没有是 -1；大本营借着别的城的牌子时不算
static int casinoMonth(void){int64_t d[8]={0};CALL(void,0x1781c0,void*,uint64_t)(d,*(uint32_t*)W(0x10));return ((int*)d)[2]*12+((int*)d)[3]+1;}
static int casinoRun(int table,CasinoSeat *s){             // 坐到离桌为止。返回游戏还在不在跑
    lb_read();s->gold=lb.gold;s->month=casinoMonth();const char *home=home_name();s->home=home!=NULL;if(home)utf8(s->homeName,sizeof s->homeName,home);s->guests=homeMore().guests;const int64_t had=s->gold;
    float was=1;casino_open(table,s);atomic_store(&lbOpen,1);lb_pad();int go=1;while(!casino_over()&&go){go=lb_pump();const unsigned b=lb_pad();if(b&2)casino_leave();casino_keys(b&~2u,lb_held());      // 2 是返回键，见 pages.m
        const float k=casino_music();if(k!=was)scVolume(0xa0,scLevel(0)*(was=k));}
    casino_shut(s);scVolume(0xa0,scLevel(0));if(s->gold!=had)CALL(void,0x665a0,void*,int64_t)(purseOf(),s->gold-had);if(s->invited>=0)home_invite(s->invited);lb_read();
    LOG("[赌场] 桌 %d 第 %d 个月：钱 %lld → %lld，到手的宝物 %x，请了 %d",table,s->month,(long long)had,(long long)lb.gold,casino_have(),s->invited);return go;
}
void casino_sit(int who){CasinoSeat s={0};if(who>=0&&who<GAMBLERS)casinoRun(who,&s);}
int casino_last(int site,unsigned have,int met){CasinoSeat s={.site=site,.have=(int)have,.met=met};casinoRun(CASINO_LAST,&s);return s.met;}
static void casinoRow(LBTavern *t){                         // 酒馆纸上最底下那一行
    t->shown[TV_CASINO]=0;const int i=casinoHere();if(i<0)return;const Gambler *g=casino_book()->who+i;t->shown[TV_CASINO]=t->on[TV_CASINO]=1;t->pay[TV_CASINO]=0;
    snprintf(t->game,sizeof t->game,"%s",CASINOS[i].game);cp(t->gameAside,sizeof t->gameAside,g->state!=GB_BETTING?"老朋友在等你喝酒":g->month==casinoMonth()?"这个月已经赌过":"里头那桌缺个对手");
}
