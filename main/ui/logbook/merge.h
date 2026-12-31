// 合图的规则一侧，由 bridge.c 引入。两件谜之小物合成一张海域地图，原程序写在码头的剧情里：几个人商量，说“好，试试看”，接着就惊叹图显出来了，最后收走小物、给地图。
// 这里只在“试试看”那句说完以后插一屏（relic.h 的 logbook_merge），让玩家亲手做；收东西、给地图、记“得知那件证”都照原程序，一样不碰。
static const struct{uint32_t line;int map;}MERGE[]={
#include "merge.inc"
};
static int mergeDone,mergeGave;                              // 各张图：演过了；小物刚被剧情收走一件、两件
static int mine(int i){const int k=ownerOf(i).kind;return k==0||k==2||k==3;}
static int taleRush;static int mergeShow(int map){                               // 图上的地点取那片海的证埋在哪，和“使用”地图时一样
    if(taleRush==1){mergeDone|=1<<(map-155);return 1;}      // 看过的剧情按住跳过：图照给
    const int from=CALL(int,0xf6880,void*)(CALL(uint8_t*,0x177c40,void)()+0x3530);const uint8_t *o=ITEM(from+map-155);static LBItem t;readItem(&t,map);mergeDone|=1<<(map-155);const int ok=logbook_merge(&t,(double)*(const int64_t*)(o+0x38),(double)*(const int64_t*)(o+0x40));
    LOG("[合图] %d 号，证在 %lld,%lld：%s",map,(long long)*(const int64_t*)(o+0x38),(long long)*(const int64_t*)(o+0x40),ok?"演过":"没演成");return ok;
}
static void mergeSaid(const char *s){                        // 每说完一句都来问一声。空格、换行、半角不算
    uint32_t v=2166136261u;const uint8_t *p=(const uint8_t*)s;while(*p){if(*p<0x81||!p[1]){p++;continue;}if(p[0]!=0xa1||p[1]!=0xa1)for(int k=0;k<2;k++)v=(v^p[k])*16777619u;p+=2;}
    for(int i=0;i<(int)(sizeof MERGE/sizeof *MERGE);i++)if(MERGE[i].line==v){const int m=MERGE[i].map;if(!(mergeDone>>(m-155)&1)&&mine(m+19)&&mine(m+26))mergeShow(m);return;}
}
static void mergeMoved(int i,int kind){                      // 剧情动了哪件东西（gains.h 的 belongTo）。那句话没认出来的，给地图的时候补上
    if(i>=174&&i<188&&kind!=0){mergeGave|=1<<(i-174);return;}if(i<155||i>161||kind)return;const int k=i-155,both=mergeGave>>k&1&&mergeGave>>(k+7)&1;if(both&&!(mergeDone>>k&1))mergeShow(i);mergeDone&=~(1<<k);mergeGave&=~(0x81<<k);
}
