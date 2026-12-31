static StreetCue alexandria(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=21};
    if(plate==11){
        // Four working depths. The gang hauling crates owns the middle
        // diagonal, leaving the shaded columns and the far quayside clear.
        trade(&q,26,27,154,765,0.802f,2,8.44,1.8);
        trade(&q,0,1,379,724,0.729f,-8,10.52,3.7);
        trade(&q,30,28,821,564,.302,2,9.8,6.14);
        trade(&q,29,6,885,662,0.613f,1,8.04,4.31);
        stage_ped(&q,(Pedestrian){778,843,1.06f,response(t/8.8f+.3f),31,-1,1,0});
        // Round the corner of the house, clear of the clerks.
        parade(&q,ALEX_QUAY);
    }else{
        // Feet below the bottom of the canvas for the near shop customers.
        watchmen(&q,0,1,377,965,98,1.8,1.64f,10.22,2,40);
        watchmen(&q,26,27,725,954,83,7.5,1.52f,8.6,4.9,40);
        watchmen(&q,30,28,574,881,40,0,0.702f,8.21,.47,40);
        stage_ped(&q,(Pedestrian){192,935,1.31f,response(t/9.41f),29,1,1,41});
        parade(&q,ALEX_STREET);
    }
    return q;
}
