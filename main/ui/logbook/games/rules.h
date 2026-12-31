// 小游戏的规则一侧：窗口照原程序建、照原程序算，只是不显示；它的等待循环换成我们的，玩家的手势翻成它认的指令。由 bridge.c 包含一次，挂钩在 hooks.h，规则见 交接/未完/小游戏/规则.md。
// 窗口对象：虚表第 8 格收指令（窗口，发的人，编号）。底座在 +*(虚表-0x20)：+0x40 还在等，+0x48 结果，+0x20 起一串子按钮（+0x10 下一个，+0x38 编号）。
#include "den.h"
Den den;pthread_mutex_t denLock=PTHREAD_MUTEX_INITIALIZER;_Atomic int denOn;
static int dOn;static uint8_t *denView;static int denBeat;  // 正在我们的等待循环里；窗口对象，没有是空；它的“动作还剩几拍”在窗口里的偏移
void den_open(int game){DEN_EDIT{const unsigned m=den.moods;memset(&den,0,sizeof den);den.game=game;den.moods=m+1;den.focus=-1;den.talk=1;}veilOn();atomic_store(&denOn,1);}
void den_close(void){atomic_store(&denOn,2);veilOff();}
static uint8_t *denOf(uint8_t *dlg){return dlg+*(int64_t*)(*(uint8_t**)dlg-0x10);}   // 底座 → 整个对象
static uint8_t *denBase(uint8_t *v){return v+*(int64_t*)(*(uint8_t**)v-0x20);}
static uint8_t *denChild(int id){uint8_t *c=*(uint8_t**)(denBase(denView)+0x20);while(c&&*(int64_t*)(c+0x38)!=id)c=*(uint8_t**)(c+0x10);return c;}
static void denOut(uint8_t *sprite){CALL(void,0x111d0,void*)(sprite);}   // 从显示表里撤下来
static void denSweep(void){                                // 小游戏自己那一层（画布 +0xc0）里原来的棋子、按钮全撤掉，只留后来的说话框。窗口自己那张大图不能撤，拍子是跟着它数的；它没显示，看不见。也别另起一层去盖，盖住的那层拍子会停。
    // 只摘链子（ea30），不能用 111d0：表里不全是贴图，杯子的 +0x70 是标签指针，111d0 当标志清掉一个字节就闪退
    uint8_t *l=*(uint8_t**)(*AT(uint8_t**,0x5496e8)+0xc0);const uint8_t *own=denView+*(int64_t*)(*(uint8_t**)denView-0x18);if(l)for(uint8_t *s=*(uint8_t**)(l-0x10),*n;s;s=n){n=*(uint8_t**)(s+0x10);if(s!=own)CALL(int,0xea30,void*)(s);}
}
static uint64_t denSkip(void){return 1;}
static void denMood(int k){DEN_EDIT{den.mood=k;den.moods++;}}
static void denSpeak(int on){if(on)denSweep();atomic_store(&lbOpen,!on);DEN_EDIT den.talk=on;}   // 要说话了：整页放下，原程序那一层露出来；说完拿回来
// 走一帧。拍子是原程序自己在数，窗口不显示也照数，别替它数；数到零那一帧判输赢，也只有这时会有人说话
// 让开的那一帧里按下的键会漏给原程序：没人说话（一帧就回来）的话，下一帧照还按着的补上
int den_turn(void){
    static unsigned was;static int mend;const int last=denBeat&&!*(int*)(denView+denBeat);if(last){was=lb_held();denSpeak(1);}
    const uint64_t t=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);const int go=lb_pump();if(last){denSpeak(0);mend=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)-t<60000000;}else if(mend){mend=0;atomic_fetch_or(&lbHits,lb_held()&~was);}return go;
}
int den_over(void){return !denBase(denView)[0x40];}
void den_do(int cmd,int who){den.last=who;VT(void,denView,8,void*,void*,int64_t)(denView,who<0?NULL:denChild(who),cmd);}
void den_say(int cmd){denSpeak(1);den_do(cmd,-1);denSpeak(0);}
#include "coins.h"
#include "nim.h"
#include "clock.h"
#include "jugs.h"
#include "church.h"
#include "wall.h"
#include "ferry.h"
// ---- 七个共用的进、显示、等、出 ----
static void denShow(uint8_t *dlg){                         // 建好了，本来要显示：不显示
    uint8_t *v=denOf(dlg);denBeat=0;
    if(den.game==DEN_COINS)coinShow(v);if(den.game==DEN_NIM)nimShow(v);if(den.game==DEN_CLOCK)clockShow(v);if(den.game==DEN_JUGS)jugShow(v);if(den.game==DEN_FERRY)ferryShow(v);if(den.game==DEN_CHURCH)(*AT(uint8_t**,0x5496e0))[0x78]=0;   // 教堂：原版那支羽毛笔指针不要
    DEN_EDIT denView=v;denSweep();
}
static uint64_t denWait(uint8_t *dlg,int64_t none){
    static const char *const N[]={"","移硬币","拿硬币","过河","量水","追人","教堂","石墙"};
    *(int64_t*)(dlg+0x48)=none;dlg[0x40]=1;LOG("[小游戏] %s，开玩",N[den.game]);DEN_EDIT{den.lesson=0;den.talk=0;}dOn=1;logbook_den(den.game);dOn=0;
    DEN_EDIT{den.talk=1;den.focus=-1;if(den.game!=DEN_NIM)denView=NULL;}return *(uint64_t*)(dlg+0x48);   // 拿硬币轮流等好几回，窗口由 nimHide 放掉
}
static uint64_t denPlay(int game,uint32_t at){             // 从头到尾一局，返回值原样交回剧情
    den_open(game);DEN_EDIT den.set=game==DEN_FERRY?(ferryHero()==4?0:ferryHero()==6?2:1):0;const uint64_t r=CALL(uint64_t,at,void)();DEN_EDIT{den.solo=1;denView=NULL;}
    const int won=(r&255)!=0;DEN_EDIT den.end=won?1:*(int16_t*)(*AT(uint8_t**,0x5496f8)+0x3e)==1?2:3;if(running())switch(game){
        case DEN_NIM:denMood(won?1:2);logbook_curtain(1.6,4.6);break;
        case DEN_JUGS:if(won){denMood(1);logbook_curtain(1.8,5.2);}break;
        case DEN_CLOCK:if(won){denMood(1);logbook_curtain(1.6,4.8);}break;
        case DEN_FERRY:if(won)logbook_curtain(1.5,9);break;
        case DEN_CHURCH:if(den.end<3)logbook_curtain(won?3.2:1.2,won?6.5:2.6);break;
        case DEN_WALL:if(won)denMood(1);if(den.end<3)logbook_curtain(won?4:2.6,won?7:3.4);break;
    }
    den_close();return r;
}
static uint64_t coinGame(void){return denPlay(DEN_COINS,0x1b910);}
static uint64_t nimGame(void){return denPlay(DEN_NIM,0xbe160);}
static uint64_t jugsGame(void){return denPlay(DEN_JUGS,0x174b50);}
static uint64_t ferryGame(void){return denPlay(DEN_FERRY,0x2b60);}
static uint64_t churchGame(void){return denPlay(DEN_CHURCH,0x18790);}
static uint64_t wallGame(void){return denPlay(DEN_WALL,0x1330e0);}
static uint64_t clockGame(void){return denPlay(DEN_CLOCK,0x14e80);}
void den_frame(double now,float dt){
    den.cards=den.cups=0;den.shake=den.gloom=0;if(!denView&&!den.solo)return;
    switch(den.game){case DEN_COINS:coinFrame();break;case DEN_NIM:nimFrame();break;case DEN_CLOCK:clockFrame(now,dt);break;case DEN_JUGS:jugsFrame(now,dt);break;case DEN_FERRY:ferryFrame(now,dt);break;case DEN_CHURCH:churchFrame(now,dt);break;case DEN_WALL:wallFrame(now,dt);break;}
}
// 验证台（HP_TEST 的 den 1–7）：直接开一局，次序同 DEN_COINS 起
static int denTry(int k){static uint64_t (*const G[])(void)={coinGame,nimGame,ferryGame,jugsGame,clockGame,churchGame,wallGame};if(k<1||k>7)return -1;LOG("[验] 小游戏 %d 开局",k);const int r=(int)(G[k-1]()&255);LOG("[验] 小游戏 %d 完了，返回 %d",k,r);return r;}
