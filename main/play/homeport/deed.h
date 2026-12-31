// 买下、升级、领税：海面递单子（LBWatch what 17），这里问钱、扣钱、改城。海面那一页先算过够不够，这里再把一道关；不成就一样不动，海面从账上看得出来。
// 买下就是一生一处，没有卖、没有换。跟在 guests.h 后面
#pragma once
#include "ranks.h"
// 一级一个规模。店铺的门牌：1 交易所 2 造船厂 4 酒馆 8 旅馆。发展度、武装度只往上提，玩家自己投资长出来的不会被压回去
static const struct{uint8_t doors;uint16_t grown,arms;}HP_SIZE[HR_LAST+1]={{0,0,0},{0,600,0},{4,1500,300},{4|1|8,4000,1200},{4|1|8|2,7000,3000},{4|1|8|2,9500,6000}};
static void hpGrow(int level){
    uint8_t *y=hp.dyn;*(uint32_t*)(y+0x14)=(*(uint32_t*)(y+0x14)&~0xfu)|HP_SIZE[level].doors;uint16_t *g=(uint16_t*)(y+0x1e);for(int k=0;k<2;k++){const uint16_t v=k?HP_SIZE[level].arms:HP_SIZE[level].grown;if(g[k]<v)g[k]=v;}
    uint8_t all[19];memset(all,1,sizeof all);hpFlip();CALL(void,0x148060,void*,void*)(hpDyn(hp.city),all);hpFlip();      // 柜台照新规模上一回货
}
// 立一座城：底子照同一片地方的真城抄（特产、现货、文化都是当地的），再换上我们的名字、位置和规模。借的牌位还是江户
static void hpFound(int site,const char *name){
    const int like=HP_LIKE[site];hp.has=1;hp.city=95;memcpy(hp.dyn,hpDyn(95),HP_DYN);memcpy(hp.dyn+HP_HEAD,hpDyn(like)+HP_HEAD,HP_DYN-HP_HEAD);memcpy(hp.fix,hpFix(like),HP_FIX);uint8_t *y=hp.dyn,*f=hp.fix;memset(hpMore,0,sizeof hpMore);
    memset(f,0,24);snprintf((char*)f,24,"%s",name);*(uint16_t*)(y+0x10)|=3;y[0x18]=meHouse();y[0x19]=100;y[0x1a]=y[0x1c]=HP_NOBODY;y[0x1b]=y[0x1d]=0;*(uint16_t*)(y+0x1e)=*(uint16_t*)(y+0x20)=0;*(int64_t*)(y+0x28)=*(int64_t*)(y+0x30)=0;   // 开着港，全是自家的，没有别家的份额和存款
    for(int k=0;k<19;k++)((uint16_t*)(y+0x56))[k]=100;
    HomeMore m={.level=1,.site=(uint8_t)site};homeKeep(m);HW->mark=HW_MARK;
}
static int hpPay(int64_t n){int64_t *g=(int64_t*)ledgerGold();if(*g<n)return 0;*g-=n;return 1;}
static int hpDeed(int what,int arg,const char *name){       // 1 办成了
    HomeMore m=homeMore();int ok=0;
    if(what==HD_BUY&&home_open()&&!hp.has&&arg>=0&&arg<6&&hpPay(HRANK[1].cost)){
        char s[HR_NAME+2]="";CFStringRef t=CFStringCreateWithCString(NULL,name,kCFStringEncodingUTF8);if(t){CFStringGetCString(t,s,sizeof s,kCFStringEncodingGB_18030_2000);CFRelease(t);}
        hpFound(arg,*s?s:townName(HP_LIKE[arg]));hpGrow(1);ok=1;
    }else if(what==HD_RAISE&&hp.has&&!hp.on&&arg==m.level+1&&arg<=HR_LAST&&hpPay(HRANK[arg].cost)){home_rise(arg);hpGrow(arg);ok=1;}
    else if(what==HD_TAX&&hp.has&&m.owed>0){*(int64_t*)ledgerGold()+=m.owed;m.owed=0;m.months=0;homeKeep(m);ok=1;}
    if(ok)saveSoon=1;LOG("[大本营] %s %d：%s，身上 %lld，第 %d 级",what==HD_BUY?"买下":what==HD_RAISE?"升到":"领税",arg,ok?"成":"不成",(long long)*(int64_t*)ledgerGold(),home_level());return ok;
}
// 每月头一格收一回税，进税箱，等人回家来领。在旅馆里一住几十天的不算，不然躺着就能刷钱
static void homeTax(void){HomeMore m=homeMore();if(!hp.has||hpPlace==8||m.months>=HR_MONTHS)return;m.owed+=HRANK[home_level()].tax;m.months++;homeKeep(m);LOG("[大本营] 月税 %d，税箱 %d",HRANK[home_level()].tax,m.owed);}
