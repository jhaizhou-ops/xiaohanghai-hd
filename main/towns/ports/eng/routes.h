// The quay and the gunwale must remain separate despite similar screen y.
enum { THAMES_DECK=9, THAMES_STAGE, THAMES_YARD, STRAND, ESTUARY };
static StreetCue eng_cast(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=plate>12?45:2};   // 标尺按 pad 取，走路的人进场前就要对
    if(plate==11){
        // A buyer in front of the barrels and two men calling the load across.
        stage_ped(&q,(Pedestrian){587,1000,2.90f,response(t/8.6f),24,1,1,THAMES_YARD});
        watchmen(&q,29,28,971,579,64,-11,.84f,6.5f,.25f,THAMES_DECK);
        watchmen(&q,0,1,1312,766,67,-19,1.035f,9.2f,3.1f,THAMES_YARD);
        watchmen(&q,30,6,950,866,72,-20,1.18f,11.8f,1.4f,THAMES_YARD);
        parade(&q,LON_QUAY);
    }else if(plate==12){
        // The near bays project in front of the pavement.
        watchmen(&q,0,1,794,855,53,4,0.872f,7.5f,1.f,STRAND);
        watchmen(&q,30,28,956,857,54,-2.6,0.872f,8.3f,3.f,STRAND);
        watchmen(&q,26,27,1317,809,48,-6.9,0.774f,8.8f,1.7f,STRAND);
        parade(&q,LON_STREET);
    }else{
        parade(&q,COAST_ESTUARY);
        watchmen(&q,26,6,351,754,13,-0.9,0.202f,8.25f,1.2f,ESTUARY);
        watchmen(&q,0,28,1220,752,13,0,0.197f,7.4f,2.2f,ESTUARY);
    }
    return q;
}
