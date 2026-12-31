// 听来的话的小账：随档另存一个 heard_几，原版存档一个字节不动，做法同 play/landmark/wonderbook.h。由 bridge.c 引入
// 只记原程序第几句话、谁说的、在哪座城、哪天，和话里填进去的几样各是几号；翻到传闻页时照号现查现拼（hunt.h），不存整句
#pragma once
#include "../../app/sidebook.h"
#include "taletold.h"
// HA_SPOT：第几号宝物埋在哪的经纬度。一句最多填五个词：酒馆姑娘那句“离这里稍远的北方或稍近的东方”正好五个，从前只留四个，记不下（内测 某位玩家）
// HEARD_MATE：旅馆里的水手说“我想试着找出%s。好像在%s”，头一个是宝物，第二个是它的经纬度
// HEARD_TALE：剧情里的话，不在话表里。头一个数是剧本第几段，第二个是话在段里第几个字节，只认 taletold.h 里列着的
enum{HA_NONE,HA_NUM,HA_ITEM,HA_AREA,HA_TOWN,HA_MAN,HA_TEXT,HA_SPOT,HA_ALL,HEARD_ARGS=5,HEARD_ITEMS=231,HEARD_EACH=3,HEARD_LINES=4170,HEARD_TALE=0xfffe,HEARD_MATE=0x58e,HEARD_TEXT0=0x3e0000,HEARD_TEXT1=0x549000};      // HA_TEXT：原程序里写死的字，记它在程序里的位置
typedef struct{uint16_t item,line;int16_t who,town;uint32_t when;int32_t order;struct{uint32_t kind,n;}arg[HEARD_ARGS];}Heard;      // who -1：没有说话的人；town -1：在海上；when：原程序的钟；order：第几个听说的，页上照它排
enum{HEARD_OLD=offsetof(Heard,arg)+4*8};                  // 第一版小账每句只有四个词，别的一样
typedef struct{uint32_t version,n;Heard h[HEARD_ITEMS*HEARD_EACH];}HeardBook;
static Heard heard[HEARD_ITEMS][HEARD_EACH];static int nHeard[HEARD_ITEMS],heardAt[HEARD_ITEMS],heardN;static Heard heardLast={.item=0xffff};      // heardLast：说起了、原程序还没记「听说过」的那一句
static void heard_slot_none(void){memset(nHeard,0,sizeof nHeard);memset(heardAt,0,sizeof heardAt);heardN=0;heardLast.item=0xffff;}
static void heard_slot_saved(int slot){                   // 已经到手的不记：页上不再有它
    static HeardBook b;b.version=2;b.n=0;for(int i=0;i<HEARD_ITEMS;i++)if((ITEM(i)[0x4c]&3)==1)for(int k=0;k<nHeard[i];k++){b.h[b.n]=heard[i][k];b.h[b.n++].order=heardAt[i];}
    side_save("heard",slot,&b,b.n?offsetof(HeardBook,h)+b.n*sizeof *b.h:0);
}
static int heardGood(const Heard *h){
    int ok=h->item<HEARD_ITEMS&&(h->line<HEARD_LINES||h->line==HEARD_TALE)&&h->who>=-1&&h->who<0xec&&h->town>=-1&&h->town<0x61&&h->order>0&&nHeard[h->item<HEARD_ITEMS?h->item:0]<HEARD_EACH;
    static const uint32_t most[HA_ALL]={[HA_NONE]=1,[HA_NUM]=UINT32_MAX,[HA_ITEM]=HEARD_ITEMS,[HA_AREA]=7,[HA_TOWN]=0x61,[HA_MAN]=0xec,[HA_TEXT]=HEARD_TEXT1,[HA_SPOT]=HEARD_ITEMS};
    for(int k=0;k<HEARD_ARGS;k++)ok=ok&&h->arg[k].kind<HA_ALL&&h->arg[k].n<=most[h->arg[k].kind]-(h->arg[k].kind!=HA_NUM)&&(h->arg[k].kind!=HA_TEXT||h->arg[k].n>=HEARD_TEXT0);
    if(ok&&h->line==HEARD_TALE){ok=0;for(size_t i=0;i<sizeof TALETOLD/sizeof *TALETOLD;i++)if(TALETOLD[i].item==h->item&&TALETOLD[i].block==h->arg[0].n)for(int k=0;k<3;k++)ok|=TALETOLD[i].at[k]&&TALETOLD[i].at[k]==h->arg[1].n;}return ok;
}
static void heard_slot_loaded(int slot){
    static HeardBook b;heard_slot_none();const long n=side_load("heard",slot,&b,sizeof b);if(n<0)return;const size_t one=b.version==1?HEARD_OLD:sizeof *b.h;int ok=n>=(long)offsetof(HeardBook,h)&&(b.version==1||b.version==2)&&b.n<=HEARD_ITEMS*HEARD_EACH&&n==(long)(offsetof(HeardBook,h)+b.n*one);
    if(ok&&b.version==1)for(int i=(int)b.n-1;i>=0;i--){Heard h;memset(&h,0,sizeof h);memcpy(&h,(char*)b.h+i*one,one);if(h.town>=0x61)h.town=-1;b.h[i]=h;}      // 从前在海上听的记成 98 号城，读回来整本当坏的丢掉
    for(uint32_t i=0;ok&&i<b.n;i++){Heard *h=b.h+i;if(h->line==HEARD_MATE&&h->arg[0].kind==HA_ITEM&&h->arg[1].kind!=HA_SPOT)h->arg[1].kind=HA_SPOT,h->arg[1].n=h->arg[0].n;}      // 0.1.4705 起记坏过一批：“好像在”后头本该是坐标，记成了人名（内测 某位玩家）。那儿只会是这件宝物的位置，改回来
    for(uint32_t i=0;ok&&i<b.n;i++)if((ok=heardGood(b.h+i))){const Heard *h=b.h+i;heard[h->item][nHeard[h->item]++]=*h;heardAt[h->item]=h->order;if(heardN<h->order)heardN=h->order;}
    if(ok)LOG("[传闻] 第 %d 格旁边记着 %d 句",slot+1,(int)b.n);
    if(!ok){heard_slot_none();fprintf(stderr,"[传闻] 第 %d 格的记录坏了，当作没听过\n",slot+1);}
}
