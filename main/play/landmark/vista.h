// 那张全幅画上写什么：what 0–6 是第几座奇观落成，7、8 是运河开通，VISTA_SIGHT 往后是第几处名胜（sights.h）；found 以前望见过哪几处；grand 落成几座了（连这座）。海面和离屏出图共用
#pragma once
#include "wonders.h"
static int sightCount(unsigned found){return __builtin_popcount(found&((1u<<(SIGHT_GRAND-1))-1))+((found>>(SIGHT_GRAND-1)&3)!=0);}      // 马夫拉两张算一处
static SVSight vistaOf(int what,unsigned found,int grand){
    static const char *const ART[WONDERS]={"slottet","pharos","kilwa","konark","borobudur","tenshu","tulum","suez","panama"};SVSight p;memset(&p,0,sizeof p);
    #define PUT(TO,...) snprintf(TO,sizeof TO,__VA_ARGS__)
    if(what<WONDERS){const Wonder &w=WONDER[what];p.built=1;PUT(p.art,"%s",ART[what]);PUT(p.name,"%s",w.name);PUT(p.say,"%s",w.done);if(isCanal(what))PUT(p.gain[0],"势力值上升 %d，每月收税 %d,%03d 金币",WONDER_FAME,CANAL_TOLL[what-GRANDS]/1000,CANAL_TOLL[what-GRANDS]%1000);else PUT(p.gain[0],"势力值上升 %d",WONDER_FAME);PUT(p.gain[1],"%s",w.gift);PUT(p.why,"从今往后");
        if(isCanal(what))PUT(p.tag,"运河开通了");else if(grand>=GRANDS)PUT(p.tag,"奇观落成　七座全都盖好了");else PUT(p.tag,"奇观落成　第 %d 座，共 %d 座",grand,GRANDS);}
    else{const int k=what-VISTA_SIGHT;const Sight &s=SIGHT[k];p.built=k==SIGHT_GRAND;PUT(p.art,"%s",s.key);PUT(p.name,"%s",s.name);PUT(p.say,"%s",s.say);PUT(p.gain[0],"势力值上升 %d",s.fame);PUT(p.gain[1],"%s",SIGHT_GAIN[s.gift]);PUT(p.why,"%s",s.gain);
        if(p.built)PUT(p.tag,"亲眼看着它盖好了");else PUT(p.tag,"发现名胜　第 %d 处，共 %d 处",sightCount(found|1u<<k),SIGHT_PLACES);}
    #undef PUT
    return p;
}
