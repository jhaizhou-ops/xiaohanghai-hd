static StreetCue constantinople(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=19};
    if(plate==11){
        watchmen(&q,0,1,111,544,30,0,.442,9.7,.8,31);
        watchmen(&q,29,28,264,527,26,-2.7,0.405f,8.8,5.2,31);
        watchmen(&q,26,27,1036,490,21,-2,.302,10.4,.19,32);
        watchmen(&q,30,6,955,915,56,-24.7,0.905f,8.34,3.43,33);
        watchmen(&q,24,31,1236,872,64,5,.933,10.76,3.7,34);
        parade(&q,ISTANBUL_QUAY);
    }else{
        // Positions follow the strip between stalls and foreground parapet.
        watchmen(&q,30,6,923,866,50,12.7,0.802f,11.3,4.82,35);
        watchmen(&q,1,29,1217,937,58,12.5,1.04f,9.73,2.89,35);
        watchmen(&q,24,31,848,664,56,0,.80,12.,.5,37);
        parade(&q,ISTANBUL_STREET);
    }
    return q;
}
