// 得到宝物的规则一侧，由 bridge.c 引入：什么东西到了手、该不该单独一屏。画面是 figure/page.h 的 logbook_gain。
// 归属全从原函数 7fc70 过。珍贵的分法用原程序自己的：船首像是单独一类；估价满十万的，寄存在王宫时王也舍不得还（a79e0），别的都随便拿。霸者之证登岸那边另有仪式，不在这里。
static int (*oldBelong)(uint8_t*,void*,int,int);static int gotNew=-1,gotOwed[4],gotOwes;
static int precious(int i){const uint8_t *o=ITEM(i);return o[0x2b]==5||(o[0x2b]!=8&&*(const uint64_t*)(o+0x30)>=100000);}
static void proofSweep(void);static void gathered(int i);                                // hunt.h：剧情里给的霸者之证，凑齐七件也演一回
// 埋在地里的宝物，不是挖出来而是剧情白给的（水壶、佩剑、短剑、香炉、小刀）：原程序不记“找到了”，掌柜、姑娘照样报它埋在哪，叫人白跑（内测 某位玩家）。到了自己手里就记上，势力值照原版不给；旧存档读进来也补。霸者之证本来就没人说，不动
static void inHand(int i){
    uint8_t *o=ITEM(i);const int k=ownerOf(i).kind;if((k!=0&&k!=2&&k!=3)||o[0x4c]&2||o[0x2b]==8||*(const int64_t*)(o+0x38)<0||*(const int64_t*)(o+0x40)<0)return;
    o[0x4c]=(o[0x4c]|2)&~0x20;LOG("[寻宝] %d 号没挖就到手了，记成找到",i);
}
static int belongTo(uint8_t *o,void *w,int slot,int flag){              // 原函数 7fc70。只认三处：剧情给的 4b040 起、珍品店买的 9e850、店家白送的 a95e0
    const uint64_t from=(uint64_t)__builtin_return_address(0)-(uint64_t)lbBase;const int kind=((int*)w)[2],i=(int)((o-ITEM(0))/0x50),story=from>=0x4b040&&from<0x4bc60,had=o[0x4c]&4;   // 4 这一位原程序在东西头一次归玩家时点上，跟着存档走：卖掉再买回来不再演
    if(story)mergeMoved(i,kind);
    const int r=oldBelong(o,w,slot,flag);if(i>=0&&i<LB_ITEMS)inHand(i);if(i>=0&&i<NOITEM&&o[0x2b]==8)proofSweep();if(story&&!kind&&i>=0&&i<NOITEM&&o[0x2b]==8)gathered(i);if(i>=0&&i<NOITEM&&!had&&(kind==0&&(story||(from>=0x9e850&&from<0x9ed70)||(from>=0xa95e0&&from<0xa9f00))||(kind==2&&story)))gotNew=i;return r;
}
static int taleRush;static void taleStop(void);                              // tale.h：看过的剧情正按住跳过
static int gainShow(int i,const char *how){if(taleRush==1)return 1;      // 东西照得，这一屏不再摊开
    LOG("[得到] %d 号，归属 %d",i,ownerOf(i).kind);const int ok=logbook_gain(i,how);LOG("[得到] %d 号，%s",i,ok?"看过了":"没演成");return ok;}
static void gainLater(int i){if(gotOwes<4)gotOwed[gotOwes++]=i;}         // 船在海上，画面归海面：等把画面交回来再演
static void gainOwed(void){for(int k=0;k<gotOwes&&running();k++)gainShow(gotOwed[k],NULL);gotOwes=0;}
static int gained(const char *how){                                      // 刚到手的那件要不要单独一屏。返回 1：演过了，原来那句「得到了什么」不用再弹
    const int i=gotNew;if(i<0||!precious(i))return 0;gotNew=-1;if(atomic_load(&lbGlass)){gainLater(i);return 0;}return gainShow(i,how);
}
#define TOLD(at) (((at)-(uint64_t)lbBase>=0x4b040&&(at)-(uint64_t)lbBase<0x4bc60)||((at)-(uint64_t)lbBase>=0xa95e0&&(at)-(uint64_t)lbBase<0xa9f00))      // 那句话是不是剧情、店家说的
static void giftTold(int,void(^)(void));
static int64_t bought(void *s){const int64_t r=CALL(int64_t,0x14f090,void*)(s);gained(NULL);return r;}      // 珍品店付完钱、刷新完数目的那一步
