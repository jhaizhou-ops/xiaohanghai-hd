#include "coast/settlements.h"
// Positions are on the painted rail and quay, not the reflection plane.
static StreetCue coast_cast(unsigned source,float t){
    StreetCue c={.seconds=t,.place=13,.pad=source};
    if(source==46){
        trade(&c,0,1,550,699,.115,1,11.8,4);
        trade(&c,26,27,709,661,.163,0,8.4,.5);
        trade(&c,30,28,994,690,.119,0,10.8,4.7);
        parade(&c,COAST_GUINEA);
    }else if(source==47){
        // The pier passes behind both vessels. The two exposed spans
        // are clipped by their silhouettes in coast/weather.metal.
        // The pier joins the beach. Walk on along it instead of ending
        // on the last plank.
        trade(&c,0,1,864,602,.192,0,10.4,.07);
        trade(&c,26,27,543,601,.208,0,9.7,3.2);
        trade(&c,30,28,233,614,.152,0,11.3,5.2);
        parade(&c,COAST_LEVANT);
    }else if(source==48){
        // Starboard deckhands pass behind the aft gallery. Walkers on the
        // far shore stay on the thin chalk quay and below its parapet.
        trade(&c,26,27,925,657,.176,0,9.3,2.7);
        trade(&c,0,1,365,717,.096,0,10.2,6);
        parade(&c,COAST_MONSOON);
    }else if(source==49){
        trade(&c,26,27,878,793,.224,0,11.3,1.16);
        parade(&c,COAST_FUJIAN);
    }else if(source==50){
        trade(&c,26,27,1243,655,.143,0,11.6,3.1);
        parade(&c,COAST_JAPAN);
    }else if(source==51){
        // A low quay separates the eye from the hull. All crossing lanes
        // extend past both screen edges. Keep feet away from the bollards.
        receiving(&c,354,868,731,869,.866f,7.9f);
        trade(&c,26,27,753,795,.23,0,10.5,2.9);
        parade(&c,COAST_INDIES);
    }
    return c;
}
