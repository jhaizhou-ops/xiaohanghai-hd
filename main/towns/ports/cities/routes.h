// Both the dock and confirmed shipyard use the town's own waterfront.
// Native street: 12. Native waterfront: 11. No third backdrop.
#include "cities/parade.h"
#include "cities/liguria.h"
#include "cities/attica.h"
#include "cities/golden_horn.h"
#include "cities/nile.h"
#include "cities/littoral.h"
#include "cities/monsoon.h"
#include "cities/east.h"
#include "cities/caribbean.h"
static StreetCue city_cast(unsigned key,int plate,float t){
    if(plate!=11&&plate!=12)return (StreetCue){0};
    if(key==61)return havana(plate,t);
    if(key==65)return veracruz(plate,t);
    if(key==54)return hangzhou(plate,t);
    if(key==57)return hanseong(plate,t);
    if(key==59)return osaka(plate,t);
    if(key==42)return calicut(plate,t);
    if(key==47)return malacca(plate,t);
    if(key==50)return jakarta(plate,t);
    if(key==34)return sofala_cast(plate,t);
    if(key==38)return basra_cast(plate,t);
    if(key==29)return elmina(plate,t);
    if(key==25)return alexandria(plate,t);
    if(key==22)return constantinople(plate,t);
    if(key==19)return athens_cast(plate,t);
    if(key==15)return genoa_cast(plate,t);
    if(key==5){
        if(plate==11)return north_cast(13,t+9.75f);
        return sto_cast(13,t+14.61f);
    }
    if(key==13){
        StreetCue q={.seconds=t,.place=plate,.pad=13};
        if(plate==11){
            watchmen(&q,0,1,146,387,14,-.1,.204,9.66,2,20);
            watchmen(&q,29,28,852,644,37,6,.59,8.2,1.3,21);
            watchmen(&q,26,27,1395,563,44,1,.6f,10.72,1.97,24);
            watchmen(&q,30,6,1300,559,41,2.8,.6f,11.93,5.7,24);
            stage_ped(&q,(Pedestrian){1238,556,.6f,response(t/9.2f+.3f),31,1,1,24});
            parade(&q,SEVILLE_QUAY);
        }else{
            trade(&q,0,1,391,776,.80,-2.4,9.7,1.46);
            trade(&q,26,27,590,772,.79,2,10.56,4.16);
            parade(&q,SEVILLE_STREET);
        }
        return q;
    }
    return (StreetCue){.seconds=t,.place=plate};
}
