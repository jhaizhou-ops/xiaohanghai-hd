static StreetCue havana(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=41};
    if(plate==11){
        // The pennant stay and sail clew have different work stations.
        stage_ped(&q,(Pedestrian){1169,534,1.2,response(t/9.3f),6,1,1,54});
        stage_ped(&q,(Pedestrian){1027,544,1.2,t/7.29f+.47f,28,1,1,54});
        receiving(&q,455,912,826,913,1.28,5.42);
        trade(&q,26,27,1290,899,1.32f,7,9.13,4.17);
        parade(&q,HAVANA_QUAY);
    }else{
        trade(&q,26,27,711,741,0.736f,-4,9.33,1.88);
        trade(&q,0,1,903,547,0.439f,-6,10.66,3.05);
        trade(&q,29,6,985,640,0.58f,-2,9.32,5.72);
        trade(&q,30,28,1229,762,0.789f,-4,8.86,1.75);
        trade(&q,24,31,484,913,1.04f,1,9.45,4.77);
        parade(&q,HAVANA_STREET);
    }
    return q;
}
static StreetCue veracruz(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=43};
    if(plate==11){
        stage_ped(&q,(Pedestrian){238,592,1.0,response(t/9.32f+.1f),6,1,1,54});
        stage_ped(&q,(Pedestrian){181,593,1.00,response(t/9.32f+.57f),0,1,1,54});
        watchmen(&q,26,28,873,643,13,-2,.213,9.51,3.1,51);
        watchmen(&q,1,27,964,643,16,1,.22,10.52,4.62,51);
        parade(&q,VERACRUZ_QUAY);
    }else{
        stage_ped(&q,(Pedestrian){362,905,1.1f,response(t/9.14f),24,1,1,0});
        trade(&q,0,27,837,805,0.827f,3,10.16,2.51);
        trade(&q,29,1,890,902,1.17f,-5,9.87,3.58);
        trade(&q,30,28,670,967,1.47f,-2,10.62,5.19);
        parade(&q,VERACRUZ_STREET);
    }
    return q;
}
