static StreetCue hangzhou(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=35};
    if(plate==11){
        watchmen(&q,26,6,335,808,57,-16.6,1.16f,8.74,1.35,51);
        stage_ped(&q,(Pedestrian){608,655,.858f,response(t/9.2f+.2f),31,1,1,0});
        trade(&q,0,28,903,755,1.16,-5,9.68,2.);
        trade(&q,27,1,1118,603,.706,-5,10.82,1.37);
        trade(&q,30,29,1560,578,0.68f,1,9.61,3.83);
        stage_ped(&q,(Pedestrian){950,590,0.653f,response(t/7.8f),24,1,1,52});
        parade(&q,HANGZHOU_QUAY);
    }else{
        watchmen(&q,0,6,232,511,53,-1.7,0.82f,8.97,2.44,54);
        watchmen(&q,29,28,1324,522,81,0,1.076,10.78,1.77,54);
        stage_ped(&q,(Pedestrian){151,733,0.906f,response(t/9.26f),30,1,1,55});
        stage_ped(&q,(Pedestrian){216,849,1.12f,response(t/9.73f+.34f),1,1,1,56});
        watchmen(&q,26,27,1166,889,127,2.9,1.21f,8.7,3.07,55);
        stage_ped(&q,(Pedestrian){1297,978,1.43f,response(t/9.27f),24,1,1,56});
        trade(&q,31,25,530,735,0.95f,-3,10.12,1.18);
        parade(&q,HANGZHOU_STREET);
    }
    return q;
}
static StreetCue hanseong(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=37};
    if(plate==11){
        receiving(&q,720,656,978,656,.31,7.11);
        trade(&q,29,27,812,678,0.324f,-2,9.94,2.46);
        watchmen(&q,26,6,881,500,15,1.6,0.206f,9.11,1.25,54);
        watchmen(&q,30,28,304,756,31,-3.8,0.375f,9.1,2.89,56);
        watchmen(&q,24,31,423,598,20,-5.7,0.271f,8.9,4.7,56);
        parade(&q,HANSEONG_QUAY);
    }else{
        trade(&q,26,6,903,563,0.36f,2,8.74,1.63);
        trade(&q,0,1,1021,715,1.4f,7,9.48,3.47);
        parade(&q,HANSEONG_STREET);
    }
    return q;
}
static StreetCue osaka(int plate,float t){
    StreetCue q={.seconds=t,.place=plate,.pad=39};
    if(plate==11){
        receiving(&q,249,562,419,562,.226,2.13);
        trade(&q,6,28,288,589,0.268f,-2,8.29,.89);
        watchmen(&q,26,29,1000,267,32,3,.487,9.66,1.4,54);
        watchmen(&q,27,30,1258,333,35,1,.492,9.3,4.56,55);
        stage_ped(&q,(Pedestrian){904,796,0.95f,response(t/8.4f+.3f),24,1,1,56});
        trade(&q,31,25,235,800,0.76f,-3,10.29,4.58);
        parade(&q,OSAKA_QUAY);
    }else{
        trade(&q,29,1,522,809,1.9f,-6,9.34,.62);
        trade(&q,26,6,991,648,0.652f,-6,8.94,3.54);
        watchmen(&q,30,28,766,723,66,-4,1.24f,10.42,3.09,57);
        parade(&q,OSAKA_STREET);
    }
    return q;
}
