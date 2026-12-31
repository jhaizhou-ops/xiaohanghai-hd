// 剧情跳过对账（补3），由 swaptest.h 引入，只在验证台上跑：tales 从 到。
// 眼前这位主角的剧情一段段来，问话的每个选项都走，条件成立、不成立的两套话都演。每段从同一个局面演三遍：按着快进、一句句点、按住跳过。
// 演完逐字节比：原程序那一整块世界（钱、船、人、宝物、城全在里头）、剧情的记号、阶段，再比骰子下一把掷几
#pragma once
enum{TC_WORLD=0x1e400,TC_STAGE=0x200};
static const char *tcSeen[16];static int tcSeens;static int tcPick,tcAsked,tcMost;static _Atomic int tcHand;      // 手：0 不动 1 一直点 2 按着 X
static int (*tcReal)(void);static int tcIdle;static int tcRoll(void){static unsigned other=7;if(taleWait){tcIdle++;return rand_r(&other);}return tcReal();}      // 等按键时掷的另走一副，剩下的一把都不许差
static int tcChoose(void *d){tcAsked++;const int n=d?VT(int,d,0,void*)(d):2;if(n>tcMost)tcMost=n;return MIN(tcPick,n-1);}
static void *tcFinger(void *p){(void)p;for(;;){usleep(2000);if(taleRush==1&&atomic_load(&lbOpen)&&tcSeens<16){const char *w=atomic_load(&lbWho);int k=0;while(k<tcSeens&&strcmp(tcSeen[k],w?w:""))k++;if(k==tcSeens&&w)tcSeen[tcSeens++]=w,LOG("[验] 跳着的时候还摊开过：%s",w);}const int h=atomic_load(&tcHand);static int off;off=atomic_load(&lbTaleLift)?off+1:0;static unsigned beat;beat++;atomic_store(&lbFake,h==1?beat/20&1:h==2?off?0:lb_tale()?4:beat/20&1:0);if(h==1||(h==2&&!lb_tale()))atomic_fetch_or(&lbHits,1);}return NULL;}      // 按着 X 的时候，没有签的页（伙伴入队那一屏）照样要点；站住了就松一下再按
// 世界里 4748 起两张表，24 字节一格，头一个字节是数，后七个是补齐用的空档，原程序整格抄，把栈上的旧值也抄了进来：同样一句句点，点两遍也不一样。只认这七个
static int tcJunk(size_t i){return i>=0x4748&&i<0x5378&&(i-0x4748)%24&&(i-0x4748)%24<8;}
static void taleCheck(int lo,int hi){
    static int once;if(!once){once=1;pthread_t t;pthread_create(&t,NULL,tcFinger,NULL);}
    uint8_t *c=hpScene(),*world=*AT(uint8_t**,0x549d20),*stage=*AT(uint8_t**,0x549698);int all=0;for(int k=0;k<9;k++)all+=CALL(int,0x3cf70,void*,int)(c+8,k);hi=MIN(hi,all);
    uint8_t *ev=*(uint8_t**)(c+0x40)+0x60,*end=(uint8_t*)taleAt(all-1);end+=(*(uint32_t*)(end+4)&255)*4;const size_t E=end-ev,A=TC_WORLD+E+TC_STAGE;uint8_t *keep=malloc(A),*got[3];for(int k=0;k<3;k++)got[k]=malloc(A);
    #define TAKE(q) (memcpy(q,world,TC_WORLD),memcpy((q)+TC_WORLD,ev,E),memcpy((q)+TC_WORLD+E,stage,TC_STAGE))
    #define BACK(q) (memcpy(world,q,TC_WORLD),memcpy(ev,(q)+TC_WORLD,E),memcpy(stage,(q)+TC_WORLD+E,TC_STAGE))
    void (*seed)(unsigned)=*AT(void(**)(unsigned),0x549078);int (**hand)(void)=AT(int(**)(void),0x549080);tcReal=*hand;tcIdle=0;*hand=tcRoll;int (*roll)(void)=tcReal;
    *(int*)(c+0x88)=7;*(int*)(c+0x8c)=portNow();*(int*)(c+0x90)=3;CALL(void,0x3bff0,void*,int)(c,0);CALL(int,0x8c4e0,int)(2);TAKE(keep);taleChoose=tcChoose;
    static const char *const HOW[3]={"快进","一句句点","跳过"};int segs=0,runs=0,bad=0,slow=0,lines=0,worst=0,junk=0;double spent[3]={0};
    for(int e=lo;e<hi;e++)for(int met=1;met>=0;met--){
        const uint32_t w=*taleAt(e);const int at=w&0x8000?met?w&0x3fff:0:met?w>>16&0x3fff:w&0x3fff;if(!at||at==0x3fff)continue;segs++;tcMost=0;
        for(tcPick=0;tcPick<MAX(1,tcMost);tcPick++){int next[3],asked[3];runs++;
            for(int k=0;k<3;k++){                       // 快进要没看过的，跳过要全看过的：先忘光；一句句点完，自然都看过了
                if(!k){memset(seenBook,0,sizeof seenBook);taleN=taleNews=0;taleRead=1;}
                BACK(keep);seed(1000+e);roll();tcAsked=taleTook=0;atomic_store(&tcHand,k==1?1:2);const uint64_t t0=now_ns();const int had=taleN;
                CALL(void,0x3e4c0,void*,int,void*,int)(c,at,taleAt(e),met);const double s=(now_ns()-t0)/1e9;spent[k]+=s;if(k==0)lines+=taleN-had;if(getenv("TALE_LOG"))LOG("[验] 第 %d 段 %d 选 %d %s %.2f 秒，%d 句",e,met,tcPick,HOW[k],s,taleN-had);
                atomic_store(&tcHand,0);usleep(6000);lb_pump();lb_pump();next[k]=roll();asked[k]=tcAsked;TAKE(got[k]);if(k==2){if(taleTook>worst)worst=taleTook;if(taleTook>500)slow++,LOG("[验] 慢 第 %d 段 %d 选 %d：跳了 %d 毫秒",e,met,tcPick,taleTook);}}
            for(int k=0;k<3;k+=2){size_t first=A;int n=0;for(size_t i=0;i<A;i++)if(got[k][i]!=got[1][i]){if(tcJunk(i)){junk++;continue;}if(!n)first=i;n++;if(getenv("TALE_LOG")&&n<4000)fprintf(stderr,"%s%zx:%02x/%02x",n>1?" ":"[差] ",i,got[k][i],got[1][i]);}if(n&&getenv("TALE_LOG"))fprintf(stderr,"\n");
                if(n||next[k]!=next[1]||asked[k]!=asked[1])bad++,LOG("[验] RED 第 %d 段 %d 选 %d：%s和一句句点差 %d 字节，头一处 %s+%zx，骰子 %d/%d，问了 %d/%d 回",e,met,tcPick,HOW[k],n,first<TC_WORLD?"世界":first<TC_WORLD+E?"记号":"阶段",first<TC_WORLD?first:first<TC_WORLD+E?first-TC_WORLD:first-TC_WORLD-E,next[k],next[1],asked[k],asked[1]);}
        }}
    BACK(keep);taleChoose=NULL;*hand=tcReal;CALL(void,0x3c3b0,void*)(c);LOG("[验] 主角 %d，第 %d 到 %d 段（共 %d），两套话算 %d 段，连选项 %d 趟，%d 句，对不上 %d，跳过半秒的 %d，最久 %d 毫秒，空档里的旧值 %d 字节，等按键时原程序自己掷了 %d 把；快进 %.0f 秒，点完 %.0f 秒，跳过 %.0f 秒",hero(),lo,hi-1,all,segs,runs,lines,bad,slow,worst,junk,tcIdle,spent[0],spent[1],spent[2]);
    free(keep);for(int k=0;k<3;k++)free(got[k]);
    #undef TAKE
    #undef BACK
}
