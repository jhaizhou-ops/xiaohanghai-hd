// Tracks in native 1672x941 plate coordinates. Each coast uses its own
// foreground layers. The shipyard always resolves from a confirmed action.
static StreetCue elmina(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=23};
    if(plate==11){
        // The left stones are reserved for the connected handling rig.
        watchmen(&q,0,1,593,657,42,-1,0.591f,8.51,.9,51);
        watchmen(&q,29,28,830,801,58,3.7,0.91f,8.7,4.9,52);
        watchmen(&q,26,27,692,783,45,3.2,0.87f,9.3,3.7,52);
        watchmen(&q,30,6,937,858,70,-2,1.049,10.68,2.78,52);
        // Carry the load round the row of casks, not through it.
        parade(&q,ELMINA_QUAY);
    }else{
        // Porters have a direct sight line to the distant turning.
        // Truncate visually at the sunlit right-hand buttress.
        trade(&q,0,1,701,740,1.08f,6,10.3,.8);
        trade(&q,26,27,1018,614,0.688f,-5,9.8,4.4);
        trade(&q,30,28,956,843,1.33f,2,11.4,3.1);
        trade(&q,29,6,414,823,1.28f,4,8.67,5.23);
        parade(&q,ELMINA_STREET);
    }
    return q;
}
static StreetCue sofala_cast(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=25};
    if(plate==11){
        receiving(&q,602,763,900,769,.618f,2.15f);
        watchmen(&q,26,28,231,774,36,2,.593,9.8,2.4,53);
        watchmen(&q,29,27,386,672,29,0,.486,8.4,5.2,54);
        watchmen(&q,30,6,1043,766,31,2.6,0.585f,10.4,6.3,53);
        parade(&q,SOFALA_QUAY);
    }else{
        trade(&q,0,28,618,773,1.37f,3,9.8,1.42);
        trade(&q,26,27,963,633,0.825f,5,9.56,3.1);
        trade(&q,30,6,1180,539,0.409f,-6,10.7,4.2);
        parade(&q,SOFALA_STREET);
    }
    return q;
}
static StreetCue basra_cast(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=27};
    if(plate==11){
        receiving(&q,685,675,838,733,.712f,.42f);
        watchmen(&q,26,27,485,608,21,9.3,0.45f,10.9,2.1,56);
        watchmen(&q,29,28,728,589,24,3.5,0.397f,10.58,.4,57);
        watchmen(&q,30,6,940,855,61,12,.891,10.41,2,56);
        parade(&q,BASRA_QUAY);
    }else{
        trade(&q,0,28,409,833,2.06f,1,10.23,.2);
        trade(&q,26,27,796,754,1.6f,4,9.68,4.68);
        trade(&q,30,6,1218,650,1.13f,8,9.68,6.2);
        stage_ped(&q,(Pedestrian){943,647,1.12f,response(t/8.45f),1,1,1,ROAD});
        parade(&q,BASRA_STREET);
    }
    return q;
}
