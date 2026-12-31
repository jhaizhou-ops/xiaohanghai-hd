static StreetCue outpost_cast(unsigned source,float t){
    StreetCue c={.seconds=t,.place=13,.pad=source};
    // Paired paintings share projections but have independent occluders.
    int built=source&1;
    source&=~1u;
    if(source==52){
        // Left front footpath passes behind the unfinished roof edge.
        // 尖塔村这块地上多一道栅栏：远处两人站栅栏里侧，近处两人站栅栏外侧
        trade(&c,0,1,60,792,1.30f,-1,11.2,1.3);
        trade(&c,26,27,built?212:175,built?553:570,0.75f,3,8.41,4.6);
        trade(&c,30,28,1126,563,0.747f,2,10.1,.36);
        trade(&c,29,6,1470,810,1.38f,6,9.66,5.4);
        parade(&c,built?TOWN_STEEPLE:TOWN_BELFRY);
    }else if(source==54){
        trade(&c,0,1,680,574,0.337f,4,9.1,1.36);
        trade(&c,26,27,built?935:1030,613,.356,4,11.4,6.72);
        trade(&c,28,30,760,850,.646,2,9.17,.9);
        parade(&c,built?TOWN_WATCH:TOWN_SIENNA);
    }else if(source==56){
        // The five small trees stand between us and the road.
        trade(&c,26,27,690,752,0.72f,2,11.2,1.25);
        trade(&c,0,1,1570,815,0.93f,4,8.61,2.72);
        stage_ped(&c,(Pedestrian){1041,754,0.763f,response(t/8.85f),30,1,1,ROAD});
        stage_ped(&c,(Pedestrian){1092,757,.755f,response(t/8.85f-.34f),28,1,1,ROAD});
        trade(&c,29,6,520,638,.53,2,12.63,.7);
        parade(&c,built?TOWN_BRIDGE:TOWN_WILLOW);
    }else if(source==58){
        trade(&c,6,0,560,690,0.90f,-18,10.7,.13);
        trade(&c,1,26,462,872,1.37f,1,9.6,2.3);      // 在货车前头谈货。左边房子的墙脚从 (0,905) 斜到 (285,833)，别站到它上面去
        // Foreground labourers cross in front of the handcart, never
        // through the wall or the footpath on the cliff above.
        parade(&c,built?TOWN_RIDGE:TOWN_COVE);
    }
    return c;
}
