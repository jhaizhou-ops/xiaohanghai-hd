// Two large foreground speakers share the same feet and depth sorting
// as the walking cast. Slot 70 selects the high-resolution rig.
static void barter(StreetCue *q,float x,float y,float space,float dy,float h,float period){
    watchmen(q,32,33,x,y,space,dy,h,period,period*.29f,70);
}
static StreetCue calicut(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=29};
    if(plate==11){
        watchmen(&q,26,28,312,674,38,-2,.621,10.21,4.53,51);
        watchmen(&q,30,1,854,680,41,1.1,0.616f,9.53,.56,52);
        stage_ped(&q,(Pedestrian){416,900,1.65f,response(t/9.1f+.4f),31,1,1,53});
        watchmen(&q,0,27,684,915,112,0.8,1.75f,8.26,2.86,53);
        watchmen(&q,29,6,1051,767,58,12,0.959f,10.9,1.91,52);
        parade(&q,CALICUT_QUAY);
    }else{
        trade(&q,26,1,548,766,1.24,5,9.46,1.52);
        trade(&q,0,28,791,686,.86,-11,10.3,4.71);
        trade(&q,30,27,1116,616,0.586f,-6,10.82,1.56);
        watchmen(&q,29,6,1150,886,79,6,1.7f,9.27,2.7,53);
        parade(&q,CALICUT_STREET);
    }
    return q;
}
static StreetCue malacca(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=31};
    if(plate==11){
        watchmen(&q,0,28,524,419,19,-1,.287,8.63,1.56,51);
        watchmen(&q,29,27,682,442,21,2,.319,9.63,3.26,52);
        watchmen(&q,26,1,1012,915,50,17,0.98f,8.8,1.38,53);
        watchmen(&q,30,6,1290,830,37,2,.72f,8.4,2.3,53);
        parade(&q,STRAIT_BEACH);
    }else{
        watchmen(&q,27,1,190,719,73,-5.6,1.52f,8.52,3.12,54);
        watchmen(&q,0,6,888,629,84,-5,1.40f,9.96,1.13,55);
        trade(&q,30,28,946,752,1.33f,-6,9.32,2.31);
        parade(&q,STRAIT_STREET);
        barter(&q,690,1089,186,-3,4.63,10.66);
    }
    return q;
}
static StreetCue jakarta(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=33};
    if(plate==11){
        watchmen(&q,0,1,261,456,112,-8,1.82f,9.33,1.9,54);
        watchmen(&q,30,27,1339,377,53,16,.866,10.48,5.82,55);
        watchmen(&q,29,28,730,301,17,1,.25,8.89,.3,51);
        // Foot separation .655*2m and a .392m step down to the canoe.
        stage_ped(&q,(Pedestrian){587,839,2.46f,response(t/9.4f),26,1,1,71});
        stage_ped(&q,(Pedestrian){736,884,2.46f,response(t/9.4f+.45f),6,1,1,71});
        parade(&q,JAKARTA_QUAY);
    }else{
        watchmen(&q,27,0,365,768,41,-1,.74,10.4,1.49,55);
        stage_ped(&q,(Pedestrian){1136,718,1.62f,response(t/8.4f),1,1,1,54});
        watchmen(&q,28,30,575,921,68,3,1.3f,9.47f,3.9f,56);
        watchmen(&q,29,26,795,982,76,4,1.65f,8.43,3.02,56);
        parade(&q,JAKARTA_STREET);
    }
    return q;
}
