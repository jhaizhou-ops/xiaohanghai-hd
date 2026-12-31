// 运河通了以后，内核这一侧只有一件事：自动航线多一条走运河的路可选。原版判陆地的 be800 不用管，我们这套航行从来不问它（量过，218 班 0 次）。由 ledger.h 引入
#pragma once
static int wonderDug(int k){return wonder_on()&&k<WONDERS&&wonderBk.w[k].state==WS_SEEN;}      // 坝掘开、那一屏看过了才算通，和海面 mark.inc 的 dig 同一个口径
// 过运河的航段：运河口上那座港 → 对面各港，长短用原版航路表的单位（1/16 格，照海图量的：qa/运河/尺.cpp）。原版那张表 200 行占满了，不动它，只在给玩家排路时多比一条；别家船照走老路
typedef struct{unsigned char to;int len;}CanalLeg;
static const CanalLeg SUEZ_LEG[]={{34,8430},{35,10950},{36,6930},{37,5130},{38,6800},{39,3100},{40,5380},{41,5850},{42,6470},{43,6270},{44,6990},{45,8820},{46,9160},{47,9780},{48,11060},{49,12480},{50,10570},{51,10390},{52,13190},{53,13210},{54,14370},{55,13510},{56,12740},{57,15010},{58,14950},{59,15380},{60,14090},{74,6960},{75,6000},{76,3990},{77,6060},{78,7570},{79,8040},{80,9140},{81,11240},{82,11430},{83,12030},{84,11510},{85,14840},{89,13490},{93,12950},{94,14970},{95,15820}},
    PANAMA_LEG[]={{46,23070},{47,21340},{48,20040},{49,19460},{50,20740},{51,21060},{52,18180},{53,18380},{54,19240},{55,19290},{56,19900},{57,19090},{58,18600},{59,17830},{60,18520},{80,22000},{81,20430},{82,20020},{83,19510},{84,20050},{85,19500},{89,19260},{93,18380},{94,18690},{95,17210}};
static const struct{int wonder,port,n;const CanalLeg *leg;}CANAL_WAY[]={{7,25,sizeof SUEZ_LEG/sizeof *SUEZ_LEG,SUEZ_LEG},{8,67,sizeof PANAMA_LEG/sizeof *PANAMA_LEG,PANAMA_LEG}};
// 原函数 102fa0 找出来的一条：依次停哪几座港，写进 leg，返回几段；多长写进 len。找不到是 -1
static int laneFind(int from,int to,int house,unsigned char *leg,long long *len){
    *len=0;if(from==to)return 0;_Alignas(16) uint8_t o[0x80]={0};int n=0;CALL(void,0x102950,void*)(o);
    if(CALL(int,0x102fa0,void*,int,int,int)(o,from,to,house)&255){
        int e[28];while(n<28&&o[0x18+n]<200)e[n]=o[0x18+n],n++;if(from>to)for(int a=0,b=n-1;a<b;a++,b--){int t=e[a];e[a]=e[b];e[b]=t;}      // 表里总是从小号排到大号
        int at=from;for(int k=0;k<n;k++){const uint8_t *r=AT(uint8_t*,0x3770128)+e[k]*0x20;const int a=*(uint32_t*)(r+8)&0xffffff,b=*(uint32_t*)(r+0x1c)&0xffffff;at=a==at?b:a;leg[k]=(unsigned char)at;*len+=*(int64_t*)r;}
        if(at!=to)LOG("[航线] %d→%d 走到了 %d",from,to,at);}
    CALL(void,0x1025b0,void*)(o);return n?n:-1;
}
static int laneHeld(int port,int house){return CALL(int,0x144270,void*,int)(TOWN(port),house)>0;}      // 在这座港有没有份额，原函数找路时问的同一句
// 从 from 出发、只停自家有份额的港，到每座港最近怎么走，运河的航段也算进来：一遍算完全部。come 上一站，cut 这一路过没过运河
static void laneAll(int from,int house,long long *far,unsigned char *come,unsigned char *cut){
    unsigned char held[97];for(int k=0;k<97;k++)far[k]=INT64_MAX,come[k]=255,cut[k]=0,held[k]=laneHeld(k,house);if(!held[from])return;far[from]=0;
    for(int more=1,turn=0;more&&turn<97;turn++){more=0;
        #define LANE(a,b,l,c) if((a)<97&&(b)<97&&held[a]&&held[b]&&far[a]<INT64_MAX&&far[a]+(l)<far[b])far[b]=far[a]+(l),come[b]=(unsigned char)(a),cut[b]=(c)||cut[a],more=1
        for(int k=0;k<200;k++){const uint8_t *r=AT(uint8_t*,0x3770128)+k*0x20;const int a=*(uint32_t*)(r+8)&0xffffff,b=*(uint32_t*)(r+0x1c)&0xffffff;const long long l=*(int64_t*)r;LANE(a,b,l,0);LANE(b,a,l,0);}
        for(int w=0;w<(int)(sizeof CANAL_WAY/sizeof *CANAL_WAY);w++)if(wonderDug(CANAL_WAY[w].wonder))for(int k=0;k<CANAL_WAY[w].n;k++){const int a=CANAL_WAY[w].port,b=CANAL_WAY[w].leg[k].to;const long long l=CANAL_WAY[w].leg[k].len;LANE(a,b,l,1);LANE(b,a,l,1);}
        #undef LANE
    }
}
// 过运河去 to 有没有比 most 更近的：有就把 leg 换掉、返回几段；没有返回 -1。不过运河的一律用原函数给的那条
static int laneCut(int to,long long most,const long long *far,const unsigned char *come,const unsigned char *cut,unsigned char *leg){
    if(!cut[to]||far[to]>=most)return -1;int n=0;unsigned char back[28];for(int at=to;come[at]!=255;at=come[at]){if(n==28)return -1;back[n++]=(unsigned char)at;}
    for(int k=0;k<n;k++)leg[k]=back[n-1-k];return n;
}
