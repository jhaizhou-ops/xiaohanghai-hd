// 古老地图的残片：离下一块还差几回进港（+190，头一块 20–29，往后 10–14）。原程序全程只在海面循环认出进了港那一下减一（cdc60 里的 ce150），手动靠港、自动移动到港是同一句；
// 我们换了自己的海面，那个循环不跑了，一直没人减，残片谁也没得过（内测 某位玩家）。2026-12-31 起在 ashore 里接上。到零以后给哪一块、画那幅画，都是原函数 b7370 自己的事，进城时它自己来问。
// 从前那些年白进的港要补：照他玩过的日子估该有几块，往后每进一回港给一块，补齐了照原版的数走。八天一回港是从玩家日志里数的（104 份、1984 段，按人算的中位），头一块按 25 回、往后 12 回；封顶四张图，够把四种海怪打齐。
// 手上那张拼成了还没挖到宝，b7370 自己就不给，欠着的等下一张。欠几块随档另存一个 scrap_几，原版存档不动。由 bridge.c 引入
#pragma once
enum{SCRAP_DAYS=8,SCRAP_FIRST=25,SCRAP_NEXT=12,SCRAP_MOST=16};
typedef struct{int32_t version,owed;}ScrapBook;            // version 0：这一局还没算过欠几块
static ScrapBook scrapBk;static int scrapTold=-1;          // scrapTold：剧情直接送进城的那座，原程序不走 ce150，不减
static void scrap_slot_none(void){scrapBk=(ScrapBook){0};}
static void scrap_slot_saved(int slot){side_save("scrap",slot,&scrapBk,scrapBk.version?sizeof scrapBk:0);}
static void scrap_slot_loaded(int slot){
    ScrapBook b;scrap_slot_none();const long n=side_load("scrap",slot,&b,sizeof b);if(n<=0)return;
    if(n==sizeof b&&b.version==1&&b.owed>=0&&b.owed<=SCRAP_MOST)scrapBk=b;else fprintf(stderr,"[残片] 第 %d 格的记录坏了，当作没算过\n",slot+1);
}
static int scrapDue(int days){const int n=days/SCRAP_DAYS;return n<SCRAP_FIRST?0:1+(n-SCRAP_FIRST)/SCRAP_NEXT>SCRAP_MOST?SCRAP_MOST:1+(n-SCRAP_FIRST)/SCRAP_NEXT;}
static void scrapLanded(void){                             // 从海上进了一座港，城还没开始走
    uint8_t *b=questBook();int *left=(int*)(b+0x190),got=*(int*)(b+0x19c);
    if(!scrapBk.version){const int due=scrapDue(*(int*)W(0x10)/48)-got;scrapBk=(ScrapBook){1,due>0?due:0};if(due>0)LOG("[残片] 玩了 %d 天，欠 %d 块",*(int*)W(0x10)/48,due);}
    --*left;if(scrapBk.owed>0&&*left>0)*left=0;
}
static void scrapGiven(int was){if(scrapBk.owed>0&&*(int*)(questBook()+0x19c)>was)scrapBk.owed--;}      // b7370 真给了一块
