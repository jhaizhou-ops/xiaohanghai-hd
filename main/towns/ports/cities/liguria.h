static StreetCue genoa_cast(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=15};
    if(plate==11){
        trade(&q,0,1,718,850,0.59f,4,9.2,1.9);
        trade(&q,26,27,529,673,.362,5,8.6,5.4);
        trade(&q,29,6,1028,685,.33,-2,7.32,3.45);
        trade(&q,30,28,733,681,.301,0,9.2,.6);
        trade(&q,24,25,716,585,0.199f,-4,10.4,6.4);
        parade(&q,GENOA_QUAY);
    }else{
        trade(&q,0,1,739,778,0.853f,-8,8.74,4.9);
        trade(&q,26,27,1024,725,0.537f,3,10.8,7.2);
        trade(&q,30,6,1105,778,.83f,5,10.5,.5);
        parade(&q,GENOA_STREET);
    }
    return q;
}
