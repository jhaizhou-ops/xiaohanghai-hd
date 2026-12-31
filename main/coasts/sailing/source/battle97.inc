    {
        // By the end of the run-in everyone lies where the voyage left them.
        if(met97&&frame==44){
            p.airOffset=metAir97;p.waveOffset=metRipple97;
            nav.pos=goal97;nav.course=nav.view-heading;lookRound112(true);oldPosition=nav.pos;      // 助跑没跑到位、这里一步跳过去的那段不算航程，不然别的船跟着整体偏
            auto f=bearing(heading),r=across(f);velocity=speed=metWay97[0];      // 照进来时的船速接着走，不从头起步
            for(int k=1;k<=count;k++){
                auto &s=escorts[k-1];auto slip=track+f*seen97[k].x+r*seen97[k].y-s.at;
                s.at+=slip;s.headway=metWay97[k];s.velocity=bearing(s.yaw)*s.headway;settle112(k);
            }
        }
        // The same chart, coast and depth as the voyage, at the pace of a fight.
        auto go=(fwd*speed+across(fwd)*leewaySpeed)*(beat*.699f)+current*(dt*.699f);
        auto next=nav.pos+passage::seaEye({go.x,go.y},nav.view);
        // 停着的船也挡路：顶住了就贴着船舷滑开，见 moored.inc
        snag112[0]=false;bool pushed=false;passage::V shoved;
        if(!moored112.empty()){
            passage::Hull me=flag112();me.at=next;me.axis=passage::unit(nav.view-heading);passage::V by;const double square=shove112(me,by);
            if(by.dot(by)>0){next=next+by;shoved=by;pushed=true;if(square>.25){velocity*=expf(-3.f*float(square)*beat);speed=velocity;snag112[0]=true;}}
        }
        if(frame==44){for(auto &g:aground114)g={};if(!met97){lookRound112(true);oldPosition=nav.pos;for(int k=1;k<=count;k++)settle112(k);}}
        // 陆地拦着：停在压上以前，舵令改到最近走得通的方向，见 aground.inc
        if(frame>=45){
            auto was=flag112(),lies=was;was.axis=passage::unit(nav.view-heading+turnRate*beat);lies.at=next;lies.axis=passage::unit(nav.view-heading);
            for(auto &g:aground114)g.hold=max(0.f,g.hold-beat);
            const auto wish=lies.axis;float keep;const int stuck=strand114(was,lies,keep);
            if(pushed&&stuck){auto off=lies;off.at=nav.pos+shoved;if(beach114(off)>beach114(lies))lies=off;}             // 被停船顶着，就听停船的
            const bool mine=byHand112(),steers=fabsf(remainderf(yaw-heading,6.2831853f))>.05f;      // 玩家没在推舵，顶着岸就停在那儿，不替 TA 退、不替 TA 转；走动的小船真挤到身上了才让一点
            if(mine&&!steers&&(!pushed||tight112(lies)>.3)){auto &g=aground114[0];g.still=g.ease=g.pin=0;g.path.clear();}
            else if(wedge114(0,was,lies,stuck||pushed,velocity))velocity=speed=0,snag112[0]=true,turnRate=aground114[0].path.empty()?turnRate:0;
            heading-=float(remainder(lies.axis.angle()-wish.angle(),2*M_PI));
            if(stuck){
                velocity*=keep;speed=velocity;snag112[0]=true;if(stuck&2)turnRate=0;
                if(auto &g=aground114[0];g.hold<=0&&!mine){g.order=open114(lies,heading);g.hold=2.5f;yaw=heading+remainderf(g.order-heading,6.2831853f);}
            }
            nav.pos=lies.at;
        }else if(nav.sea.distance(next,true)>passage::keel+4.)nav.pos=next;
        // 夹在浅滩和停船中间挪不开：再转头会扫到人家，就先不转
        if(pushed&&turnRate){
            auto lies=flag112();lies.axis=passage::unit(nav.view-heading);auto was=lies;was.axis=passage::unit(nav.view-heading+turnRate*beat);
            if(!clear112(lies,Clear112-.2)&&tight112(lies)<tight112(was)){heading-=turnRate*beat;turnRate=0;}
        }
        if(nav.pos.x<0)nav.pos.x+=passage::period;if(nav.pos.x>=passage::period)nav.pos.x-=passage::period;
        nav.time+=dt;nav.miles+=speed*beat*.699;
        nav.course=nav.order=nav.view-heading;nav.speed=speed*.699*(duel?hurry112:1);nav.rudderRate=-turnRate;
        nav.blocked=snag112[0]&&abs(nav.speed)<1;                 // 夹住了走不动：港里的小船照“停着”来让，不当她马上就走开（giveway.hpp 的 foresee）
        nav.lastGap=nav.sea.distance(nav.pos,true);
    }
