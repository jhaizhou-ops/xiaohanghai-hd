// 海上的音乐和天气声，全由原程序的声音引擎放：船在高清海面上时这边睡着，引擎照样醒着，循环点、音量、短乐句都是它自己的。
// 海面只在 coreAir 里写此刻在做什么（app/link.h 的 scene、port、mute），放哪一首照原函数 d58f0 选。场合对照在 coasts/sailing/sounds/README.md。
#include <time.h>
#include "../../app/options.h"
enum{NOTUNE=0x1b,FADE=600,SE_FIGHT=23,SE_MERMAID=31,SE_WON=75};
static int64_t scBusy;                                      // 到几时为止还要一拍一拍地走：换曲、淡出、调音量之后的一秒半；过了就整个睡下
static int scTale;                                         // 这一仗是剧情引出来的（舞台 +0x28，原程序据此置 3 号旗）
static int64_t scMs(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000ll+t.tv_nsec/1000000;}
static void scKeep(void){scBusy=scMs()+1500;}int lb_scoreBusy(void){return scMs()<scBusy;}
static uint8_t *scBank(void){return *AT(uint8_t**,0x549900);}
static void scVolume(int bus,float v){uint8_t *o=*(uint8_t**)(scBank()+0x78);void *dev=o?*(void**)(o+0x38):0;if(dev)VT(void,dev,0x580/8,void*,int,float,float)(dev,*(int*)(scBank()+bus),v,.25f);}
// 平时的曲子（城里、航行、选港）能单独关，剧情和海战的照放（作者 2026-12-30，内测 某位玩家）。原程序放曲只有 1302b0 一处，谁叫的就是哪一种：
// 剧情动画 488f0、48920，剧情脚本 4a100，听曲子 7a590；其余都是平时的（剧情完了接回原来那首的 3bff0、3c3b0 也算）。关着时曲子照走，只把音乐那一路的音量按到 0，打开就从走到的地方接着响
static int airOff=-1,tuneAsk=-1,tuneStory;static int airWas(void){const char *e=getenv("AIR_OFF");return e?atoi(e):getenv("QA_MONITOR")?0:option_get(OPTION_AIR_OFF);}      // 走查不读也不记玩家的选择
static void (*oldTuned)(float,int*,int,int,int);      // tuneAsk：我们自己叫的时候先说是哪一种，-1 是照旧
static float scLevel(int which);static void scHush(void){if(airOff<0)airOff=airWas();if(airOff&&!tuneStory&&scBank())scVolume(0xa0,0);}
static void tuned(float a,int *bank,int tune,int again,int b){
    const uint64_t at=(uint64_t)__builtin_return_address(0)-(uint64_t)lbBase;const int was=tuneStory;
    if(at<0x400000)tuneStory=(at>=0x488f0&&at<0x48a00)||(at>=0x4a100&&at<0x4a600)||(at>=0x7a590&&at<0x7aa00);else if(tuneAsk>=0)tuneStory=tuneAsk;
    oldTuned(a,bank,tune,again,b);scHush();static int all=-1;if(all<0)all=getenv("TUNE_LOG")!=NULL;if(all||was!=tuneStory)LOG("[曲子] %d 号（%llx），%s%s",tune,at<0x400000?at:0,tuneStory?"剧情、海战的":"平时的",airOff&&!tuneStory?"，关着":"");
}
int lb_air(int set){                                       // -1 只问。1 平时的曲子不放
    if(airOff<0)airOff=airWas();if(set>=0&&set!=airOff){airOff=set;if(!getenv("AIR_OFF")&&!getenv("QA_MONITOR"))option_set(OPTION_AIR_OFF,set);if(scBank())scVolume(0xa0,airOff&&!tuneStory?0:scLevel(0));LOG("[曲子] 平时的%s",set?"不放了":"放");}return airOff;
}
static void scPlay(int tune){tuneAsk=tune==20||tune==21;CALL(void,0x1302b0,float,void*,int,int,int)(0,scBank(),tune,0,1);tuneAsk=-1;}
static void scSound(int id,int kind){CALL(void,0x130430,float,void*,int,int,int)(0,scBank(),id,kind,1);}   // kind：1 天气这类长声，跟音乐音量；2 短乐句，跟音效音量
static float scLevel(int which){uint8_t *c=*AT(uint8_t**,0x549f38);return CALL(int,which?0x7bd20:0x7bcf0,void*)(c)&255?(CALL(int,which?0x7bd80:0x7bd50,void*)(c)+2)/9.f:0;}   // 日记页那两条，算法同 1302b0
// 日记页那两条告诉我们自己开的声音（coreAir）。内核醒着，每读一回手柄来一次：从前只在海上算，城里关了音效，赌桌、画纹章、黑市这些照响
void lb_levels(void){if(!*AT(uint8_t**,0x549f38))return;coreAir.loud=(uint32_t)(scLevel(1)*1000+.5f);coreAir.tune=(uint32_t)(scLevel(0)*1000+.5f);}
static int scHome(int port){int a=CALL(int,0x147490,void*)(TOWN(port>=0&&port<0x61?port:11));return a<7?a+4:NOTUNE;}             // 原函数 cdc60：曲子跟着出发的那个港所在的海域走，一趟定下，路上不换。不是城的（补给站、海上）照里斯本，原程序那一格的初值就是它
static int scSail(int port){return CALL(int,0xf27c0,void*)(POSTS)==0xd?NOTUNE:scHome(port);}                 // d58f0：传染病期间没有音乐
// 前一首用原程序自己的淡出收掉，再起下一首
static void scTune(int want){
    static int64_t until;const int now=*(int*)scBank();if(now==want)return;
    if(now!=NOTUNE){CALL(void,0x130590,void*,int)(scBank(),FADE);until=scMs()+FADE;scKeep();return;}
    scKeep();if(scMs()>=until){scPlay(want);LOG("[海上] 曲 %d",want);}
}
int lb_score(int here){                                    // 睡下、被叫醒、衔接那一秒半里，每走一拍来一次；返回该放的那首已经在放。续航醒来先等海面说从哪个港来的，存档里停的不一定是那儿
    CoreAir *g=&coreAir;if(!g->port&&logbook_afloat())return 0;static int was=SEA_SAIL,hush;const int now=g->scene,port=g->port&&g->port<=97?(int)g->port-1:here;
    if(now!=was){
        scKeep();
        if(now==SEA_FIGHT)scSound(SE_FIGHT,2);             // d8b10
        if(now==SEA_WON)scSound(SE_WON,2);                 // dff90
        if(was==SEA_WON)CALL(void,0x130f40,void*,int,int64_t)(scBank(),SE_WON,FADE);
        if(was==SEA_FIGHT)scTale=0;
        LOG("[海上] 场合 %d→%d",was,now);was=now;
    }
    const int before=*(int*)scBank();const int want=now==SEA_SAIL?scSail(port):now==SEA_FIGHT?scTale?21:20:NOTUNE;scTune(want);
    const int m=g->mute!=0;if(m!=hush||(m&&*(int*)scBank()!=before)){hush=m;scKeep();scVolume(0xa0,m?0:scLevel(0));scVolume(0xa4,m?0:scLevel(1));scVolume(0xa8,m?0:scLevel(0));LOG("[海上] 静音 %d",m);}
    scHush();lb_levels();return *(int*)scBank()==want;
}
void lb_scoreOut(void){CALL(void,0x130590,void*,int)(scBank(),FADE);CALL(void,0x1316a0,void*)(scBank());}     // 进港：天气声收掉（ce16c），音乐淡出，城里自己起自己的
static void scWeather(int now){                            // 海上的事一换（cfc00），前一种声音停；新的照 cffa0 起
    CALL(void,0x1316a0,void*)(scBank());if(now==0xd)CALL(void,0x130590,void*,int)(scBank(),FADE);if(now==0xc)scSound(SE_MERMAID,1);else CALL(void,0xd59b0,void)();
}
