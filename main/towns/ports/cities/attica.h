static StreetCue athens_cast(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=17};
    if(plate==11){
        watchmen(&q,0,1,178,457,18,-4.3,0.294f,8.6,4.1,26);
        watchmen(&q,26,27,830,619,19,-1.5,0.306f,9.3,3.17,27);
        watchmen(&q,30,28,986,608,18,2.6,0.296f,8.47,.4,28);
        watchmen(&q,29,6,859,773,26,2.3,0.407f,9.5,1.74,28);
        watchmen(&q,24,31,796,850,30,0.8,0.481f,8.4,5.71,28);
        parade(&q,ATHENS_QUAY);
    }else{
        // Original camera looks upwards. Keep the foreground actors
        // rooted below frame, as in the source, not on the windowsills.
        stage_ped(&q,(Pedestrian){735,723,.82f,response(t/12.9f+.19f),30,1,1,29});
        trade(&q,26,27,1185,971,1.27f,3,10.2,1.6);
        trade(&q,0,1,1010,974,1.29f,3,8.7,4.3);
        parade(&q,ATHENS_STREET);
    }
    return q;
}
