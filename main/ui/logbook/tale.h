// 剧情按住跳过、按住快进（内测 某位玩家，补3），由 bridge.c 引入。做法见 交接/剧情跳过.md
// 跳的时候留住起跳那一屏，站住了再化到新画面，中间换过几张画都不闪出来（两秒还没跳完就露出来，见 present.inc）
// 原程序的剧情是一串指令，3e4c0 一条条走，头三位分七类：0 流程 1 问话 2 话和画面 3 音乐 4 条件 5 动作 6 进屋、小游戏、收场。给船、宝物、钱、开关的全在 5，
// 跳过、快进都不碰它，只管 1、2、3 和等。看过没有按句记：一句一个散列，所有存档、所有主角共用一本，跟着大本营的账走（存档页导出时一起装走）
#pragma once
enum{TALE_MOST=1<<16};                                      // 七份剧本不重样的话两万五千句
static uint32_t seenBook[TALE_MOST];static int taleN,taleRead;static uint32_t taleNew[512];static int taleNews;
static void turnKeep(int,int,float),turnGo(void);static int taleOn,taleKind,taleRush;                        // 正演着一段；摊着的这一句：1 看过 2 没看过 0 不是剧情里的话；1 跳着 2 按着快进
static struct{unsigned who,side;int kind;const char *s;}taleLast;static uint16_t taleTunes[2][2];static uint64_t taleFrom;static int taleTook;      // 起跳的时刻；上一跳花了几毫秒
_Atomic int lbTaleLift,lbTaleTurn;extern _Atomic unsigned lbDown;                           // 站住以后手还没松开过，不算又按（松手在 bridge.c 的 lb_filter 里每帧看，没有页开着也看得见）；站住过几回
static uint32_t taleHash(const char *s){uint32_t h=2166136261u;for(;*s;s++)h=(h^(uint8_t)*s)*16777619u;return h?h:1;}
static const char *talePath(void){static char f[1200];const char *d=getenv("DM_SAVE");if(!d)return NULL;snprintf(f,sizeof f,"%s.homeport",d);mkdir(f,0755);snprintf(f,sizeof f,"%s.homeport/seen",d);return f;}
static uint32_t *taleSlot(uint32_t h){unsigned i=h%TALE_MOST;while(seenBook[i]&&seenBook[i]!=h)i=(i+1)%TALE_MOST;return seenBook+i;}
static void taleOpen(void){
    if(taleRead)return;taleRead=1;const char *f=talePath();FILE *i=f?fopen(f,"rb"):NULL;if(!i)return;uint32_t h;while(fread(&h,4,1,i)==1&&taleN<TALE_MOST*3/4)if(h){uint32_t *q=taleSlot(h);if(!*q)*q=h,taleN++;}fclose(i);LOG("[跳过] 看过的话 %d 句",taleN);
}
static int taleKnown(uint32_t h){taleOpen();return *taleSlot(h)!=0;}
static void taleSave(void){                                  // 只往后添。写到一半断了，尾巴上不满四个字节的下回补齐成一个不认识的数，不碍事
    if(!taleNews)return;const char *f=talePath();FILE *o=f?fopen(f,"ab"):NULL;const int ok=o&&fwrite(taleNew,4,taleNews,o)==(size_t)taleNews;if((o&&fclose(o))||!ok)LOG("[RED] 看过的话没记下 %d 句 errno=%d",taleNews,errno);taleNews=0;
}
static void taleSee(uint32_t h){taleOpen();uint32_t *q=taleSlot(h);if(*q||taleN>=TALE_MOST*3/4)return;*q=h;taleN++;taleNew[taleNews++]=h;if(taleNews==512)taleSave();}
int lb_tale(void){return taleKind;}
int lb_taleRush(void){return taleRush;}
int lb_taleGlow(void){const uint32_t once=0xfffffffeu;if(taleKnown(once))return 0;taleSee(once);return 1;}      // 头一回见这张签，亮一下
void lb_taleSet(int r){if(r==taleRush)return;if(r==1)turnKeep(2,0,.35f),memset(taleTunes,0,sizeof taleTunes),taleFrom=now_ns(),LOG("[跳过] 从这一句起跳");taleRush=r;}
static void (*oldTune)(void*);static void taleTune(void *vm){      // 原函数 4a100，音乐音效：0 停曲子 1 起曲子 2 停音效 3 响一声。跳着的时候只记住最后停的、最后起的，站住了再照办
    const uint16_t *op=*(uint16_t**)((uint8_t*)vm+8);const int sub=*op>>8&31;if(taleRush!=1||sub==2){oldTune(vm);return;}if(sub<2){if(sub)taleTunes[1][0]=*op;else taleTunes[0][0]=*op,taleTunes[1][0]=0;}
}
static void taleStop(void){                                  // 站住：曲子接上，手松开以后再按才算
    if(taleRush==1)for(int k=0;k<2;k++)if(taleTunes[k][0]){void *vm[2]={NULL,taleTunes[k]};oldTune(vm);}
    if(taleRush==1)turnGo(),taleTook=(int)((now_ns()-taleFrom)/1000000),LOG("[跳过] 站住，跳了 %d 毫秒",taleTook);memset(taleTunes,0,sizeof taleTunes);taleRush=0;atomic_store(&lbTaleLift,1);atomic_fetch_add(&lbTaleTurn,1);
}
static int taleLine(unsigned who,int kind,unsigned side,const char *s){      // 剧情里的一句要说了。跳着又是看过的，还 1，不说
    const uint32_t h=taleHash(s);const int known=taleKnown(h);taleLast=(typeof(taleLast)){who,side,kind,s};
    if(taleRush==1){if(known)return 1;LOG("[跳过] 碰到没看过的一句，站住");taleStop();}taleKind=!taleOn||(kind==2&&who!=0xfe)?0:known?1:2;static int tell=-1;if(tell<0)tell=getenv("TALE_SAY")!=NULL;if(tell)LOG("[话] %s",s[0]?hpSay(s):"");return 0;      // TALE_SAY：走查数句子用
}
static void taleSaid(const char *s){taleKind=0;if(taleOn)taleSee(taleHash(s));}
static int (*taleChoose)(void*);                            // 只有对账用（swaptest.h 的 tales）：替玩家选，也替他玩小游戏
static int taleWait;                                         // 正等着玩家按键。原程序这时候每帧都在掷骰子，对账时要分开数
static void talePause(void *clock,int ms){if(!taleRush)CALL(void,0x171b70,void*,int)(clock,taleChoose?ms/8:ms);}      // 停几拍、等一下键：跳着、快进着都不等
static void taleKey(void *box,int at,void *off){if(taleRush)return;taleWait=1;CALL(void,0x8eb60,void*,int,void*)(box,at,off);taleWait=0;}
static int taleHeld(void){return (atomic_load(&lbDown)&4||atomic_load(&lbPen)>>63)&&!atomic_load(&lbTaleLift);}
static void taleCaption(void *box,int at,void *off){         // 画外音（223 句）不走我们那张纸，是原程序自己的字幕（90bb0，一屏一屏翻，末一屏另等），上头没有签。按着快进：四分之一秒就过，松了手就停在这句
    if(taleRush==1)return;const uint64_t t0=now_ns(),beat=(getenv("TALE_MS")?atoi(getenv("TALE_MS")):250)*1000000ull;while(taleRush==2&&taleHeld())if(now_ns()-t0>=beat)return;else if(!lb_pump())return;
    if(taleRush)taleRush=0;taleWait=1;CALL(void,0x8eb60,void*,int,void*)(box,at,off);taleWait=0;
}
static void taleVeil(void *glass,int in,int steps){CALL(int,0x10e390,void*,int,int)(glass,in,taleRush?1:steps);}      // 黑场拉上、拉开：一步到位
static void taleUnveil(void *glass,int in,int steps,void *with){CALL(int,0x10e3f0,void*,int,int,void*)(glass,in,taleRush?1:steps,with);}
static void taleFilm(void *scene,int which){                  // 剧情当中放一部片子，全剧本只有九处。跳着就不放；快进着照常速放，准不准按键略过照原版那部片子自己的规矩。对账时不放
    if(taleRush==1||taleChoose)return;const int was=taleRush;taleRush=0;CALL(void,0x411a0,void*,int)(scene,which);taleRush=was;
}
static void taleGlide(void *scene,void *how){if(taleRush!=1)CALL(void,0x41030,void*,void*)(scene,how);}      // 画面慢慢移过去，全剧本只有一处，四秒半
static void storyLine(unsigned,int,unsigned,const char*);
static int taleAsk(void *ask){                               // 要玩家选了。问的那句刚才没让人看清，先重新摊出来，再问
    if(taleRush){const typeof(taleLast) q=taleLast;taleStop();LOG("[跳过] 要选了，站住");if(q.s){const int on=taleOn;taleOn=0;storyLine(q.who,q.kind,q.side,q.s);taleOn=on;}}taleLast.s=NULL;return taleChoose?taleChoose(ask):menu(ask);
}
static uint64_t taleHands(void *vm,int *step){if(taleRush&&(**(uint16_t**)((uint8_t*)vm+8)>>8&31)==1){taleStop();LOG("[跳过] 要动手了，站住");}if(taleChoose&&(**(uint16_t**)((uint8_t*)vm+8)>>8&31)==1)return (uint64_t)(taleChoose(NULL)!=0)<<32|2;return CALL(uint64_t,0x4a370,void*,int*)(vm,step);}      // 小游戏
static void (*oldTale)(void*,int,void*,int);static void taleRun(void *scene,int at,void *event,int met){      // 原函数 3e4c0：从头到尾演一段
    const int was=taleOn;taleOn=1;taleLast.s=NULL;oldTale(scene,at,event,met);if(taleRush)taleStop();taleOn=was;if(!was)taleSave();
}
// ---------- 老存档补记 ----------
// 原版每一段演过没有，在事件那个字的第 30 位。读档时把演过的段里的话补成看过；有岔路、有问话的只补到头一个岔口，不知道当初走的是哪条。每段只补一回。字的高半截是头一回演的那套从哪儿起，低半截是演过以后再碰上的，七份剧本里全空着
static int taleStep(const uint16_t *p){                      // 一条指令几个字节；到岔口、到头还 0
    const int c=p[0]>>13,s=p[0]>>8&31;const char *z;
    if(c==0)return s==5?2:0;if(c==1)return s?0:2;if(c==3)return 2;if(c==5)return s?2:p[1]==0xffff?8:4;if(c==6)return s==1||s==5?0:s==3?4:2;if(c!=2)return 0;
    switch(s){case 0:if(p[1]!=0xffff)return 6;z=(const char*)(p+3);return (int)((z+strlen(z)+1-(const char*)p+1)&~1);
        case 1:{int far=-1;for(int k=0;k<9;k++)if(!(p[1]>>(15-k)&1))far=MAX(far,p[2+k]);if(far<0)return 24;z=(const char*)p+24+far;return (int)((z+strlen(z)+1-(const char*)p+1)&~1);}
        case 5:case 10:return 6;case 6:return 4;case 8:return p[1]&0x8000?4:8;default:return 2;}
}
static void taleBackfill(void){
    uint8_t *c=*AT(uint8_t**,0x5496f8);if(!c||!*(void**)(c+0x40)||hero()>6)return;const uint8_t *base=*(uint8_t**)(c+0x40)+0x60;const uint64_t t0=now_ns();int segs=0,was=taleN;
    const uint16_t *list=(const uint16_t*)(base+(uint32_t)CALL(int,0x3cf90,void*,int)(c+8,0));const uint32_t *said=(const uint32_t*)(base+(uint32_t)CALL(int,0x3cf90,void*,int)(c+8,1));int all=0;for(int k=0;k<9;k++)all+=CALL(int,0x3cf70,void*,int)(c+8,k);
    for(int e=0;e<all;e++){const uint32_t *w=taleAt(e);if(!w||!(*w>>30&1))continue;const uint32_t once=(0x7a1e0000u^(uint32_t)hero()<<12^(uint32_t)e)|1u<<31;if(taleKnown(once))continue;taleSee(once);segs++;
        for(int i=*w>>16&0x3fff,most=0;i&&i!=0x3fff&&most<64;i++,most++){const int v=list[i];if((v>>12&3)==2&&CALL(int,0x3e3d0,void*,int)(c+0xa0,v&0xfff)&&*(uint8_t**)(c+0xb0)){
                const uint16_t *p=(const uint16_t*)(*(uint8_t**)(c+0xb0)+8);for(int n=0,k;n<4000&&(k=taleStep(p));n++,p=(const uint16_t*)((const uint8_t*)p+k))if(*p>>8==0x40){const uint32_t *t=p[1]==0xffff?NULL:(const uint32_t*)((const uint8_t*)said+said[p[1]]);taleSee(taleHash(t?(const char*)t+(*t&0xfffff):(const char*)(p+3)));}}
            if(!(v&0x8000))break;}}      // 最高位亮着，后头还接着一块
    if(segs)taleSave(),LOG("[跳过] 照存档补记 %d 段，添了 %d 句，共 %d 句，%.0f 毫秒",segs,taleN-was-segs,taleN,(now_ns()-t0)/1e6);
}
