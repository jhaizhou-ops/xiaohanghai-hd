// Actor feet and occlusion groups live in painting coordinates (1672 x 941).
// Three float4s per actor match Ped in north.metal.
#pragma once
#include <math.h>
#include "stature.h"
typedef struct { float x,y,scale,phase,role,flip,opacity,layer,away,pad[3]; } Pedestrian;   // away：给说话的纸让开了多少，0～1
typedef struct { float seconds,place; unsigned count,pad; Pedestrian actor[40]; float lens[4]; } StreetCue;
#include "crowd/scenes.h"
static void parade(StreetCue *q,int scene);           // cities/parade.h：按时刻表走路的人
enum { ROAD=0, BRIDGE, UPPER, FAR_QUAY, LOWER };
static void stage_ped(StreetCue *q, Pedestrian a){
    if(a.opacity<=0||q->count>=40)return;
    unsigned j=q->count++;
    while(j && q->actor[j-1].y>a.y){q->actor[j]=q->actor[j-1];--j;}
    q->actor[j]=a;
}
static float ease01(float v){v=fminf(1.f,fmaxf(v,0.f));return v*v*(3-2*v);}
static float response(float u){
    // Concentrate the hand gesture within a two second speaking turn.
    u-=floorf(u);
    return .64f*u+.36f*ease01((u-.38f)/.24f);
}
static void trade(StreetCue *q,int a,int b,float x,float y,float scale,float angle,float period,float offset){
    float t=(q->seconds+offset)/period;
    float u=t+.026f*sinf(t*2.38f);
    stage_ped(q,(Pedestrian){x,y,scale,response(u),a,1,1,ROAD});
    stage_ped(q,(Pedestrian){x+scale*61,y+scale*angle,scale*.98f,response(u-.34f),b,1,1,ROAD});
}
static const Ground *groundOf(const StreetCue *q,int layer,float x){
    // Villages 52..59 are painted in pairs, with and without the new building.
    return groundAt(q->pad>=52?q->pad&~1u:q->pad,q->place,layer,x);
}
static StreetCue north_cast(int plate,float t){
    StreetCue q={.seconds=t,.place=plate};
    if(plate==12){
        trade(&q,0,1,675,798,0.71f,12,7.5f,1.1f);
        trade(&q,30,6,772,526,0.459f,4,9.1f,5);
        trade(&q,26,27,985,627,0.553f,-9,8.1f,3);
        trade(&q,29,28,213,463,0.342f,6,8.7f,2);
        parade(&q,AMS_STREET);
    }else if(plate==11){
        // The lower pier is reserved for the crate, porters and two clerks.
        trade(&q,26,27,590,592,0.31f,1,7.8f,4.1f);
        trade(&q,0,28,703,647,0.349f,9,9.3f,1.2f);
        trade(&q,30,1,128,875,0.488f,13,8.2f,2);
        trade(&q,29,6,678,507,0.258f,3,8.5f,6);
        parade(&q,AMS_QUAY);
    }else{
        trade(&q,0,1,300,718,0.53f,4,8.3f,2.2f);
        trade(&q,26,28,549,633,.49f,-8,7.3f,5);
        trade(&q,30,6,1002,787,0.398f,-9,8.9f,1);
        trade(&q,29,27,1051,684,0.308f,7,8.6f,3.1f);
        parade(&q,HAM_QUAY);
    }
    return q;
}

// Narrow landing: two tally clerks calling the count, one at either end.
static void receiving(StreetCue *q,float x0,float y0,float x1,float y1,float h,float offset){
    float call=(q->seconds+offset)/9.7f;
    stage_ped(q,(Pedestrian){x0-75*h,y0-4*h,h,response(call+.285f),0,1,1,ROAD});
    stage_ped(q,(Pedestrian){x1+75*h,y1+(y1-y0>20?18:-3)*h,h,response(call+.785f),1,1,1,ROAD});
}
