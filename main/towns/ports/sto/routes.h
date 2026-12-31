#pragma once
// Painting coordinates, before the 1920x1080 display transform. All walls
// and railings below refer to the silhouettes of the Swedish plates.
enum { DECK=5, STERN, LANDING, BELFRY, OLD_TOWN };
static void watchmen(StreetCue *q,int a,int b,float x,float y,float dx,float dy,float size,float period,float offset,int layer){
    float u=(q->seconds+offset)/period;
    stage_ped(q,(Pedestrian){x,y,size,response(u),a,1,1,layer});
    stage_ped(q,(Pedestrian){x+dx,y+dy,size*.97f,response(u-.32f),b,1,1,layer});
}
static StreetCue sto_cast(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=1};
    if(plate==11){
        // A lookout above, a call and reply across the mizzen, two deckhands
        // at the foot of the mainmast. None walk out across the gunwale.
        watchmen(&q,30,31,612,773,74,-17,.82f,8.8f,2.2f,DECK);
        watchmen(&q,0,6,747,681,63,-14,.76f,9.7f,3.6f,STERN);
        watchmen(&q,29,28,350,894,111,-16,.95f,8.2f,5.f,DECK);
        watchmen(&q,26,27,1220,864,44,-4,.66f,9,3,LANDING);
        parade(&q,STO_QUAY);
    }else if(plate==12){
        // Keep the line of the main entrance clear. The near pair stands in
        // shadow while an errand boy and merchants cross the open paving.
        watchmen(&q,26,1,582,843,32,-0.9,0.4f,9.2f,1.5f,BELFRY);
        watchmen(&q,0,28,894,843,25,-2.7,0.4f,7.5f,3.f,BELFRY);
        watchmen(&q,30,6,1000,892,27,3.3,0.46f,10.f,1.f,BELFRY);
        parade(&q,STO_STREET);
    }else{
        // The guild road bends out of sight behind the half-timbered house.
        watchmen(&q,0,1,591,822,32,4.7,0.532f,8.2f,1.4f,OLD_TOWN);
        watchmen(&q,30,28,901,835,34,3,.57f,10.8f,5.2f,OLD_TOWN);
        watchmen(&q,26,27,680,885,42,3.5,0.683f,8.1f,5.5f,OLD_TOWN);
        parade(&q,HAM_STREET);
    }
    return q;
}
