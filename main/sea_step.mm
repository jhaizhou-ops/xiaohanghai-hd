// 往前走一拍：船、浪、各船队、战局
#include "sea.h"
void Sea::advance(float t,float dt,unsigned frame){
    crestCheck();
    // The track is integrated in ship space (waterline length 35), not
    // camera pixels. Reframing never generates travel or rotates the wake.
#ifdef VOYAGE97
    // 上次选的视角。自检不读也不写玩家的选择；出片用 VIEW_FREE=几秒，从那一秒起换成自由；VIEW_FAR=推到多远，离线出图没有窗口，不读玩家记下的远近
    static const char *const film=getenv("VIEW_FREE");static const bool test=getenv("WORLD_TEST")!=nullptr;
    if(film)passage::FollowCamera::roam=frame>=45&&t>=atof(film);else if(!frame&&!test)passage::FollowCamera::roam=option_get(OPTION_VIEW_FREE);
    if(!frame)steadyView=steadyWant();
    static const char *const own=getenv("TRIM");if(!frame&&!duel){takeTrim(handTrim());if(!test&&!getenv("GEAR"))nav.gear=max(0,option_gear());if(own&&strchr(own,','))trim120.first=atof(strchr(own,',')+1);}
    static const char *const far=getenv("VIEW_FAR");if(!frame&&(far||(!test&&!film&&NSApp)))passage::FollowCamera::reach=passage::FollowCamera::drawn=far?atof(far):option_far();
#endif
    receive(frame,dt);
    if(duel){follow116(dt,frame);battleSetup(frame,t,dt);}
#ifdef VOYAGE97
    if(!frame){nav.speed=0;nav.lastGap=nav.sea.distance(nav.pos);}
    if(!duel||!frame)lookRound112(!frame);
    if(!duel){
       yaw=heading=float(remainder(nav.view-nav.course,2*M_PI));
       throttle=nav.canvas();
    }
#endif
    float demand=rows(0)&&rowDrill?(t<1||t>=24?0.f:1.f):throttle;
    if(ramp){
      float u=clamp((t-.65f)/3.65f,0.f,1.f);
      demand=u*u*(3-2*u);
    }
    if(runup){
      auto ease=[](float value){float u=clamp(value,0.f,1.f);return u*u*(3.f-2*u);};
      demand=1.25f*ease((t-1.25f)/6.5f)*(1-ease((t-11.75f)/2.65f));
    }
    if(drillSails)demand=t<2.f?0.f:t<5.f?.5f:t<9.f?1.f:t<12.f?.5f:0.f;
    if(drillWind)windGain=t<3.f?.55f:t<7.f?1.f:t<14.f?1.55f:.85f;
    if(pairTrial)demand=t>=.75f&&t<13.5f?1.f:0.f;
    if(spin||inspect)demand=0;
    // As in the original, damage never costs a ship her speed.
    if(duel&&fight->result)demand*=fight->result==1?.55f*Duel::sat(1.f-fight->finish/5.f):0.f;
    int ar=plateFor(caravel,0,rig);
    p.hull=caravel;
    p.clay=clayPreview && Plating::forged(caravel) && !duel;
    staff(p,0,rig,t,dt);
    auto &loadBook=book();
    const float hands=hands100(0);
    if(!loadBook.crew.current)demand=0;
    p.liftStock=(caravel==Chart::slot[11]&&(alternate||!(p.sails34&2)))?1.f:0.f;
    if(caravel>=7&&caravel<=9){
       int k=caravel-7;
       float goal=raised[k]?1.f:0.f;
       if(getenv("LIFT_TEST"))goal=t>1.f && t<5.f?1.f:0.f;
       stock[k]=frame?approach(stock[k],goal,dt,.68f):goal;
       p.liftStock=stock[k];
    }
    auto traits=handling(caravel,ar,caravel?0:cargo[rig]);
    float nominal=(float[]){11.6f,14.5f,10.4f,12.0f,11.05f}[rig];
    // View scale never changes the speed used by the hydrodynamics.
    if(caravel>=7&&caravel<=9)traits.helm*=1.f-.41f*p.liftStock;
    float designSpeed=caravel>=18?Chart::ship(caravel).speed:caravel==17?11.05f:caravel==16?8.90f:caravel==15?10.25f:caravel==14?11.35f:caravel==13?9.36f:caravel==11?11.5f:caravel==12?10.4f:caravel==10?10.65f:caravel==9?10.95f:caravel==7?12.25f:caravel==8?11.7f:caravel==5?13.35f:caravel==6?10.68f:caravel==4?11.9f:caravel==3?13.8f:caravel?14.2f:nominal;
    float burden=loadBook.target.mass/plane[caravel][24].mass;
    traits.inertia*=clamp(.5f+.5f*burden,.83f,1.31f);
    float hullSpeed=designSpeed*(1.f-.055f*ar)*hands*clamp(1.f-.24f*(burden-1.f),.8f,1.06f);
    const bool rule112=duel&&t>=0;const bool moored=duel&&(fight->moor127||fight->hove128);if(moored)demand=0;
    if(rule112){fight->order112=min(1.f,demand);hullSpeed=designSpeed=max(1.f,fight->way112(0,heading));}   // 海战照原版，见 speed112.h
    // World wind (towards, not from) is fixed on a reach. Apparent wind
    // is resolved against the previous velocity, independently of the helm.
    float desired=yaw+(helm?(count?.42f:.765f)*sinf((count?.34f:.389f)*max(t,0.f)-1.46f):0);
    // A reproducible helm order for material review. It uses the real
    // steering, wind, heel and speed integration, not a camera orbit.
    if(ironTrial && Plating::forged(caravel) && !duel && !count && !spin){
       float phase=fmodf(max(t,0.f),28.f);
       desired=yaw-.71f+1.42f*(SailPlan::ease((phase-.65f)/11.6f)-SailPlan::ease((phase-14.65f)/11.6f));
    }
    if(turn46&&count)desired=yaw+side46*1.04f*SailPlan::ease((t-signalTime46-2.f)/8.4f);
    if(pairTrial)desired=yaw+(t<3.75f?0.f:t<9.f?.94f:-.16f);
#ifdef VOYAGE97
    // 程序带着走的，前头要挤上停船就临时偏开，过了再回来；玩家自己掌舵的一概照 TA 给的航向
    if(duel&&t>=0&&!byHand112()){auto go=skirt112(0,track,bearing(desired)*max(1.f,velocity),heading,velocity,true);desired=heading+remainderf(atan2f(go.y,go.x)-heading,6.28318531f);
       if(aground114[0].hold>0)desired=heading+remainderf(aground114[0].order-heading,6.28318531f);}
#endif
    if(!frame){
       if(!customWind) wind=helm||veer?yaw:yaw-.53f;
       heading=desired;
       float initialWind=simd_length(bearing(wind)*windGain*(22.8f+4.1f*p.rough)-current);
       velocity=demand*hullSpeed*min(1.f,initialWind/23.5f)*SailPlan::ease((cosf(wind-heading)+.70f)/.65f);turnRate=0;distanceRun=0;
       if(rows(0)&&(rigMode(t)==1||cosf(wind-heading)<-.70f))velocity=0;
       track={cosf(heading)*t*velocity,sinf(heading)*t*velocity};
       blade=leewaySpeed=0;
    }
#ifdef VOYAGE97
    // Keep spectrum, chop and atmospheric phase in the earth frame.
    auto eyeWind=[&](simd_float2 w){return bearing(nav.view)*w.x+across(bearing(nav.view))*w.y;};
    simd_float2 air=eyeWind(weatherStep(t,dt,frame));
    p.windSea.xy=eyeWind(p.windSea.xy);
    p.windSea.zw=eyeWind(p.windSea.zw);
#else
    simd_float2 air=weatherStep(t,dt,frame);
#endif
    float windRatio=simd_length(air)/23.5f;
    seaRoom47(frame,dt,windRatio);
    auto style=profile47(caravel,p.freight.x,burden);
    fitProfile47(traits,style,weatherRisk47);
    p.hull=caravel;
    p.load=.6f+(fameOf(p)?0:ar)*.19f;
    // Waiting for a slow escort eases the flagship's sails. The crew
    // astern still receives the original order, so it can catch up.
#ifdef VOYAGE97
    const float pace=1;                                      // 僚舰骑着航迹跟，用不着旗舰收帆等
#else
    float pace=count&&!duel?convoyPace(frame,dt):1.f;
#endif
    float sailOrder=min(demand,1.25f*pace);
    // Ease the topsails before the full storm reef. Leave a reserve
    // for a trailing ship without borrowing power from the wind.
#ifdef VOYAGE97
    if(duel||mine97())sailOrder*=1.f-.11f*weatherRisk47;
#else
    if(count)sailOrder*=1.f-.11f*weatherRisk47;
#endif
    #include "flagship46.inc"
    watch67[0].advance(impact,p.rough,velocity,traits.inertia,dt,!frame||priorCount!=count,
#ifdef VOYAGE97
        mine97() && !duel && !spin && !inspect && !showLines && !rows(0));
#else
        count && !duel && !spin && !inspect && !showLines && !rows(0));
#endif
    sailOrder*=1.f-.104f*watch67[0].bow;
    if(rows(0))sailOrder=galleyCanvas(sailOrder,cosf(atan2f(air.y,air.x)-heading),windRatio,t);
    plan.update(p,sailOrder,windRatio,velocity/designSpeed,impact.x,t,dt,!frame,spin||inspect||showLines);
    plan.order=demand;
    float bearingNow=spin?yaw+.27f*t:heading;
    simd_float2 axis=bearing(bearingNow);
    float wa=atan2f(air.y,air.x)-bearingNow;
    float along=simd_dot(air,axis)-velocity;
    float side=simd_dot(air,across(axis))-leewaySpeed;
    float awa=atan2f(side,along);
    rigResponse(dt,.5f*ar,velocity,clamp(side/22.f,-1.f,1.f));
    float error=remainderf(desired-heading,6.28318531f);
    float helmOrder=clamp(3.55f*error-1.27f*turnRate,-1.f,1.f);
    if(inspect||spin)helmOrder=0;
    const float beat=dt*(duel?hurry112:1);                 // 走船、转舵用战钟
    blade+=(helmOrder-blade)*(1-expf(-beat*4.8f/traits.inertia));
    float trim=sheetAngle(along,side,caravel,frame?fore:0.f);
    float squareTrim=caravel>=3?sheetAngle(along,side,false,fore):trim;
    float wantFore=clamp(squareTrim-.38f*helmOrder,-.893f,.893f);
    float wantMain=clamp(.91f*trim+.09f*helmOrder,-.832f,.832f);
    float wantAft=clamp(trim+.44f*helmOrder,-.98f,.98f);
    if(caravel>=18||p.rigFit){
       auto aims=canvasAngles(p,along,side,helmOrder);
       wantFore=aims.x;wantMain=aims.y;wantAft=aims.z;
    }else if(caravel==17){
       wantFore=sekiBrace(squareTrim,helmOrder);
       wantMain=clamp(1.09f*sheetAngle(along,side,true,frame?sheet:0.f)-.19f*helmOrder,-1.12f,1.12f);wantAft=0;
    }else if(caravel>=14){
       wantFore=sekiBrace(squareTrim,helmOrder);wantMain=wantFore;wantAft=0;
    }else if(caravel==13){
       auto trim23=galleassTrim(trim,helmOrder);
       wantFore=trim23.x;wantMain=trim23.y;wantAft=trim23.z;
    }else if(Chart::oared(caravel)){wantFore=clamp(1.08f*trim+.115f*helmOrder,-1.03f,1.03f);wantMain=caravel==12?clamp(.90f*trim-.155f*helmOrder,-1.03f,1.03f):wantFore;wantAft=0;}
    else if(caravel>=7){
       wantFore=clamp(trim*1.13f+.13f*helmOrder,-1.15f,1.15f);
       wantMain=clamp(trim*1.02f-.18f*helmOrder,-1.10f,1.10f);
       wantAft=caravel==9?clamp(trim*.94f+.29f*helmOrder,-1.f,1.f):0.f;
    }else if(caravel>=5){
       // The forward course leads a turn; the main follows on a
       // slightly shorter brace. The mizzen can change tack independently.
       wantFore=clamp(squareTrim-.23f*helmOrder,-.691f,.691f);
       wantAft=clamp(.92f*squareTrim+.11f*helmOrder,-.648f,.648f);
    }
    if(caravel<18&&!p.rigFit)swapTrim34(p,along,side,helmOrder,wantFore,wantMain,wantAft);
    if(duel&&t>=0&&fight->hand112){const float y=-float(fight->yard112)*float(M_PI)/128;wantFore=clamp(y,-.893f,.893f);wantMain=clamp(y,-.832f,.832f);wantAft=clamp(y,-.98f,.98f);}      // 玩家自己调帆
#ifdef VOYAGE97
    bendTrim(wantFore,wantMain,wantAft);
#endif
    auto lag=[&](float& a,float b,float rate,float limit){
        float advance=dt*traits.sheetRate;
        a=!frame?b:a+clamp((b-a)*(1-expf(-rate*advance)),-limit*advance,limit*advance);
    };
    lag(fore,wantFore,3.85f,1.04f); lag(sheet,wantMain,2.65f,.76f);lag(aft,wantAft,2.11f,.82f);
    if(caravel>=5&&caravel<=6)aft=clamp(aft,fore-.235f,fore+.235f);
    // spare channel shared with watchStep, smoothed through the end of a turn
    float trimWork=clamp(4.2f*fabsf(wantMain-sheet)+2.f*fabsf(wantFore-fore)+2.2f*fabsf(turnRate),0.f,1.f);
    if(!frame)workDemand=0;
    workDemand+=(trimWork-workDemand)*(1-expf(-dt*(trimWork>workDemand?4.8f:1.38f)));
    p.spill.w=workDemand;
    p.hull=caravel;
    p.brace={fore,sheet,aft,.53f*blade};
    // Integrate once using the load at the start of this time step.
    watch67[0].spillInto(p,false);
#ifdef VOYAGE97
    slackTrim(p);easeTrim(dt);
#endif
    loadSails(p,p.pressure,p.trianglePressure,along,side,dt,!frame,p.belly);
    auto force=forces(p,along,side);
    float sailMoment=force.moment;
    float rowingForce=rows(0)?strokePower(p,0,demand*pace,velocity,max(0.f,force.ahead)*windRatio,blade,dt,t):0;
    if(record&&rows(0)&&t>=0)fprintf(stderr,"RACK %.6f %.6f %d %.5f %.5f\n",t,p.banks.w,int(banks[0].securing),velocity,p.rowing.y);
    float oarTurn=rows(0)?(caravel==17?.173f:caravel==16?.114f:caravel==15?.196f:caravel==14?.32f:caravel==13?.088f:caravel==11?.288f:caravel==12?.126f:.20f)*(banks[0].port-banks[0].starboard):0;
    float steerage=clamp(velocity/8.5f,0.f,1.f);
#ifdef VOYAGE97
    if(duel&&snag112[0])steerage=max(steerage,.6f);        // 顶在停船上，靠反帆把船头掉开
#endif
    if(rows(0)){
       float pull=clamp(.5f*(banks[0].port+banks[0].starboard),0.f,1.f);
       oarTurn*=1.f+.44f*(1.f-steerage)*sqrtf(pull);
    }
    float rudderRate=traits.helm*blade*steerage;
    float trimRate=.278f*sailMoment*steerage/traits.inertia;
    // A backed forecourse lets the player pay off when caught in irons.
    // The side force supplies yaw only, never extra forward drive.
    if(duel && !fight->result && cosf(wa)<-.44f)
      trimRate+=helmOrder*.118f*min(1.f,windRatio)*(1.f-steerage);
    float yawRate=clamp(rudderRate+trimRate+oarTurn,-.465f,.465f);
    // Added mass delays yaw. Integrate sway in body coordinates: when
    // the bow turns the centre of mass initially follows the old course.
    if(rule112&&!spin&&!inspect)turnRate=fight->turn112(0,error,turnRate,beat);else turnRate+=(yawRate-turnRate)*(1-expf(-beat*3.61f/traits.inertia));
    heading+=turnRate*beat;
    if(ironTrial&&Plating::forged(caravel)&&getenv("IRON_LOG")&&frame>=45&&((frame-45)%30==0))
       fprintf(stderr,"IRON %d %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f\n",ar,t,heading,turnRate,velocity,p.orbit.x,p.orbit.y,p.orbit.z,displayHour);
    const float reach=SailPlan::ease((cosf(wa)+(caravel>=3?.626f:caravel?.743f:.574f))/.59f);
    const float drive=min(force.ahead,0.f)+max(0.f,force.ahead)*reach;
    float windScale=min(1.f,windRatio*1.83f)*(.75f+.25f*min(1.f,windRatio));
    // Canvas already accounts for reefing. Speed orders only limit available
    // power. Diminishing returns give a broad, controllable cruising range.
    float power=max(0.f,drive)*(caravel>=3?1.51f:caravel?1.86f:1.35f)*windRatio;
    float fraction=sqrtf(power/(.39f+.61f*power));
    float limit=min(1.12f,fraction)*windScale;
    float target=hullSpeed*min(demand,limit*(1.f+.19f*max(0.f,demand-1.f)));
    target*=pace*(1.f-weatherRisk47*style.seaLoss);
    float windTarget=target;
    if(rows(0)){
       float rowTarget=(caravel==17?4.19f:caravel==16?3.92f:caravel==15?4.25f:caravel==14?4.82f:caravel==13?4.18f:caravel==11?5.17f:caravel==12?5.18f:4.82f)*sqrtf(rowingForce)*hullSpeed/designSpeed;
       target=min(demand*hullSpeed,hypotf(target,rowTarget*pace*(1.f-.19f*weatherRisk47)));
       if(record&&t>=0)fprintf(stderr,"ROW %.6f %d %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f\n",
           t,rigMode(t),demand,p.reef.x,windTarget,p.banks.x,p.banks.y,p.banks.z,p.rowing.z,p.rowing.w,bladeLoad[0].x,bladeLoad[0].y,rowTarget,target,velocity,oarTurn);
    }
    if(rule112)target=demand>.005f?hullSpeed:0;
    else if(duel)target=max(target,.25f*hullSpeed*min(demand,1.f)); // as in fleet.inc: slow, never dead
    // No thrust: free run-down; reverse pressure produces extra braking.
    float fall=demand<.005f?(caravel==17?1.26f:caravel==16?1.02f:caravel==15?1.40f:caravel==14?1.91f:caravel==13?.58f:caravel==12?.78f:caravel==11?1.82f:1.43f):(drive<=0?.33f:.87f)/traits.inertia;
    fall*=style.braking;
    // Convert the delayed GPU sample to a short impulse on a deep entry.
    // No added resistance from a passing swell as the bow lifts clear.
    float displacement=caravel>=18?Chart::ship(caravel).weight:caravel==17?.75f:caravel==16?.89f:caravel==15?.44f:caravel==13?1.f:caravel==12?.71f:caravel?0.f:clamp(.34f*ar+.09f*cargo[rig],0.f,1.f);
    float impulse=impact.y*impact.z*displacement*SailPlan::ease((p.rough-.63f)/.35f);
    float drag=(noDrag||spin||inspect)?0.f:(impact.x*.071f+impulse*.068f)*velocity/(1.f+.145f*ar);
    drag+=.82f*max(0.f,-drive)+style.turnLoss*fabsf(turnRate);
    resistance=drag*velocity;
    const helm120::Thrust thrust{1.49f/traits.inertia,fall,drag};
    const float rate=thrust.rate(velocity,target);
    velocity+=((rule112?target:target*(rate-drag)/rate)-velocity)*(1-expf(-beat*rate));     // 浪和转舵的阻力只管过渡，不改稳定航速
    if(velocity<.001f && target==0)velocity=0;
    if(logSail && t>=0)fprintf(stderr,"FORCE %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",t,along,side,force.ahead,drive,force.side,force.area,reach);
    if(record && t>=0)fprintf(stderr,"LOAD %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %u\n",
       t,impact.x,resistance,drive,target,velocity,flex.x,flex.y,flex.z,spill.x,spill.y,spill.z,misses);
#ifdef VOYAGE97
    auto oldPosition=nav.pos;
    // 两步之间镜头也会被转：追尾镜头转的（spun116），手指拖的。都算进这一步转了多少，不然水面、浪和泡沫跟不上；一下转过去半圈那种是换镜头，不算
    const double nudged=remainder(nav.view-viewWas119,2*M_PI);double oldView=nav.view-(duel?spun116:frame&&fabs(nudged)<.6?nudged:0),oldClock=nav.time;
    berths112();
    if(!duel){                                              // 打仗时照战场的走法，见 battle97.inc
    if(frame>=45){
       // The route clock advances independently of wave evaluation. Helm and
       // thrust come from the same pilot during both manual and automatic play.
       const float power=opening97>=0?10.42f:passage112(heading);      // 赶路照原程序，见 source/passage112.inc；标题海是布景，船速定在作者点头的那样（稳在 7.25）
       // 同一个钟、同一副舵、同一股劲：海战里旗舰怎么走，这里就怎么走
       nav.pace=opening97>=0?1:pace120();nav.eagle=ledger103&&wears103(0);nav.beat=helm120::natural(Duel::grid102(p.stow.z));nav.thrust=thrust;nav.swiftest=opening97>=0?.6f:helm120::swing(Duel::hulls101[Muster::catalogue[caravel]].size,masters111.size()?masters111[0].steer:0);
       hold104+=clamp((hush104||asking104()?0.f:1.f)-hold104,-dt/1.2f,dt/1.2f);   // see source/watch.inc
       heed97();nav.step(dt*hold104,power*.699*giveWay.ease,caravel==30?surge.request(t,dt,nav.gear>0?3:1,nav.automatic):-1.);if(asking104()&&hold104<=0)nav.camera(dt);
       giveWay.shoulder(nav,dt);omenFend(oldPosition);openingLook97(dt);
    }
    yaw=heading=float(remainder(nav.view-nav.course,2*M_PI));
    velocity=float(nav.speed/.699*hold104);
    if(getenv("NAV_LOG") && frame>=45)fprintf(stderr,"VOY %u %.6f %.4f %.4f %.4f %.5f %.4f %d %d %d %d %.4f %.4f %d %.3f %.1f\n",frame-45,nav.time,nav.pos.x,nav.pos.y,nav.speed,nav.course,nav.lastGap,nav.automatic,nav.active,nav.via,nav.berthed,nav.view,nav.minimum,trim120.live,trim120.share,trim120.off());
    }
#endif
    float speed=velocity;
    simd_float2 fwd={cosf(heading),sinf(heading)};
    float drift=force.side*(caravel?.94f:.72f);
    const float lean=clamp(turnRate,-.465f,.465f);          // 侧倾、横漂、船边的浪只认到原来的上限
    float slip=drift-lean*speed*traits.swayTime;
    // Keep the transverse component small enough to retain steerage.
    float cap=speed*.215f;
    leewaySpeed=approach(leewaySpeed,clamp(slip,-cap,cap),beat,traits.swayTime);
    leewaySpeed=clamp(leewaySpeed,-cap,cap);
#ifdef VOYAGE97
#include "water_frame.inc"
    p.speed=speed*(duel?1.f:show86/max(1.f,show86*float(nav.beat)));p.load=.6f+(fameOf(p)?0:ar)*.19f;p.sheet=sheet;
#else
    simd_float2 through=fwd*speed+across(fwd)*leewaySpeed;
    float passage=passage68.tick(p,t,dt,speed,!frame,caravel==30&&!duel&&!count&&!showLines&&!spin&&!inspect);
    auto transit=through*passage;
    p.move=frame?transit*beat:simd_float2{0,0};
    track+=p.move;distanceRun+=frame?speed*passage*beat:0;
    p.track=track;p.distanceRun=float(distanceRun);
    tideOffset+=current*(frame?dt:t);
    groundPosition=track+tideOffset;
    groundVelocity=transit*(beat/max(dt,1e-6f))+current;
    p.speed=speed;p.rudder=lean;p.load=.6f+(fameOf(p)?0:ar)*.19f;p.sheet=sheet;
#endif
    p.brace={fore,sheet,aft,.53f*blade};
    // Re-evaluate the angular load with this tick's ground velocity.
    auto actualAxis=bearing(spin?yaw+.27f*t:heading);
    auto apparent=air-through;
    along=simd_dot(apparent,actualAxis);
    side=simd_dot(apparent,across(actualAxis));
    awa=atan2f(side,along);
    p.hull=unsigned(caravel);
    p.flow={cosf(awa),sinf(awa),min(1.65f,simd_length(apparent)/22.f),clamp(side/25.f,-1.f,1.f)};
    p.fill.w=clamp(force.side,-1.f,1.f);
    if(logSail && t>=0)fprintf(stderr,"TRIM %.6f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f\n",t,demand,windRatio,speed,p.reef.x,p.reef.y,p.reef.z,p.reef.w,p.patrol,p.pressure.x,p.pressure.y,impact.x);
    if(record && t>=0){
       fprintf(stderr,"ENV %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",
        t,p.windSea.x,p.windSea.y,current.x,current.y,groundVelocity.x,groundVelocity.y,
        groundPosition.x,groundPosition.y,along,side,p.pressure.x,p.pressure.y,p.pressure.z,p.pressure.w,
        p.trianglePressure.x,p.trianglePressure.y,p.trianglePressure.z,p.trianglePressure.w,
        p.airOffset.x,p.airOffset.y,p.airOffset.z,p.airOffset.w,p.breeze.x,p.breeze.y,
        p.windWaves.x,p.windWaves.y,p.windWaves.z,p.windWaves.w,p.waveOffset.x,p.waveOffset.y,
        p.waveOffset.z,p.waveOffset.w);
    }
    if(record&&t>=0)fprintf(stderr,"MOTION %.6f %u %d %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",t,p.hull,ar,speed,leewaySpeed,turnRate,force.side,force.area,p.reef.x,p.reef.y);
    if(record&&t>=0)fprintf(stderr,"RIG %.5f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f\n",t,heading,awa,fore,sheet,aft,p.fill.x,p.fill.y,p.fill.z,p.brace.w,rudderRate,trimRate);
    p.yaw=spin?yaw+.27f*t:heading;
    p.scale=shot==1?.148f:shot==2?.42f:shot==4?1.57f:.699f;
    float broad=fabsf(sinf(p.yaw));
    p.distance=shot==1?64.f:shot==2?49.f:shot==3?34.85f+9.8f*broad*broad+1.9f*p.rough:40.6f+9.95f*broad*broad;
    // A little lead room and a delayed heel on the turn.
    p.focus={shot==1?(-.1475f*p.width/p.height*p.distance/1.015f):(-1.55f-.31f*p.speed*fwd.x)*p.scale,p.distance};
    if(locked)p.focus.x=-1.65f*p.scale;
    if(shot==3)p.focus.x=-2.8f*fwd.x;
    if(shot==4){
       p.distance=44.f-14.5f*p.scale*fwd.y;
       p.focus={-14.5f*p.scale*fwd.x,p.distance};
    }
    // Leave the new masthead staffs in view when a galleon crests.
    if(!caravel && !count && shot==3){
      p.distance+=2.45f;
      p.focus.y=p.distance;
    }
    p.eye=shot==5?8.25f:shot==3?(caravel?23.52f:25.05f):25.f;p.horizon=shot==5?.516f:.13333f;
    if(shot==5){
       p.distance=38.4f+7.8f*broad;
       p.focus={-1.8f*p.scale,p.distance};
    }
    if(shot==15){
       // Keep the full rig and the bow-wave contact in the frame.
       p.eye=14.6f;p.horizon=.389f;
       p.distance=41.5f+8.4f*broad*broad;
       p.focus={-2.65f*fwd.x,p.distance};
    }
    if(shot==6){
      p.scale=1.94f;p.distance=40.8f;p.eye=34.f;p.horizon=.055f;
      p.focus={.5f,p.distance};
    }
    if(shot==7){
      p.scale=.699f;p.distance=22.8f;p.eye=12.8f;p.horizon=.168f;
      p.focus={0,p.distance};
    }
    if(shot>=8&&shot<=10){
       float px=shot==8?3.8f:shot==9?-9.6f:12.8f;
       float pz=shot==8?-3.05f:shot==9?-.2f:-.12f;
       float py=shot==8?5.45f:shot==9?7.46f:7.05f;
       p.scale=shot==9?6.35f:shot==10?6.6f:5.86f;
       p.distance=42.f-p.scale*(px*fwd.y+pz*fwd.x);
       p.focus={-p.scale*(px*fwd.x-pz*fwd.y),p.distance};
       p.eye=py*p.scale+17.5f;p.horizon=.078f;
    }
    if(shot==11){
       p.scale=1.68f;p.distance=26.f;p.eye=14.34f;p.horizon=.074f;
       p.focus={0,p.distance};
    }
    if(shot>=12 && shot<=14){
       // Shoulder-height handoff, working canvas, and the caulked planking.
       float x=shot==12?12.93f:shot==13?9.f:3.55f;
       float z=shot==12?-.35f:shot==13?-.6f:-2.8f;
       float y=shot==12?6.78f:shot==13?13.52f:5.28f;
       p.scale=shot==12?9.56f:shot==13?2.48f:8.3f;
       p.distance=42.f-p.scale*(x*fwd.y+z*fwd.x);
       p.focus={-p.scale*(x*fwd.x-z*fwd.y),p.distance};
       p.horizon=.085f;
       p.eye=y*p.scale+16.9f;
    }
#ifdef VOYAGE97
    if(count&&duel){
#else
    if(count){
#endif
       p.scale=met97?.699f:count==4&&!duel?.469f:.546f;
       p.eye=count==4?33.8f:34.6f;p.horizon=.057f;
       float look=count==4?30.f:14.f;
       float orient=(!frame||priorCount!=count)?p.yaw:course;
       p.distance=(count==4?64.f:66.f)+look*p.scale*sinf(orient);
       p.focus={look*p.scale*cosf(orient),p.distance};
    }
    if(!spin && !inspect && shot!=1){
       p.focus.x+=.21f*sinf(.89f*t)*p.scale+.47f*p.rudder;
       p.focus.y+=.33f*sinf(.68f*t)+.17f*sinf(1.81f*t+.33f);
       p.distance=p.focus.y;
    }
    p.drydock=showLines && !count?(cut?2:1):0;
    if(p.drydock){
       if(cut)p.yaw=0;
       float sideYaw=p.yaw;
       p.distance=(caravel?28.5f:31.2f)+9.f*fabsf(sinf(sideYaw));
       p.eye=.25f;p.horizon=.63f;p.scale=1.f;
       p.focus={-(caravel?1.72f:3.16f)*cosf(sideYaw),p.distance};
    }
    if(Chart::oared(caravel) && !count && !p.drydock){
       if(shot==3){p.eye=caravel==17?24.90f:caravel==16?23.6f:caravel==15?23.4f:caravel==14?21.7f:caravel==13?22.85f:caravel==11?18.5f:caravel==12?19.7f:19.4f;p.distance-=caravel==17?-.21f:caravel==16?1.28f:caravel==15?1.55f:caravel==14?1.7f:caravel==13?1.65f:caravel==11?4.45f:caravel==12?3.45f:4.7f;p.focus={0,p.distance};p.horizon=.103f;}
       if(shot==6){p.scale=1.f;p.eye=caravel==17?18.98f:caravel==16?18.54f:caravel==15?18.35f:caravel==14?17.3f:caravel==13?17.1f:caravel==11?15.8f:14.6f;p.distance=(caravel==17?31.42f:caravel==16?30.75f:caravel==15?30.6f:caravel==14?29.2f:caravel==13?32.1f:caravel==12?30.9f:27.5f)+7.f*abs(sinf(p.yaw));p.focus={-.77f*cosf(p.yaw),p.distance};p.horizon=.054f;}
    }
    if(caravel>=18 && !count && !p.drydock){
       float height=Chart::ship(caravel).top;
       if(shot==3){
          p.eye=height*.714f+4.36f;
          p.distance=height*.895f+12.85f+7.7f*broad*broad+1.6f*p.rough;
          p.focus={-.94f*fwd.x,p.distance};p.horizon=.098f;
       }
       if(shot==6){
          p.eye=19.4f;p.distance=31.5f+7.f*fabsf(sinf(p.yaw));p.scale=1.f;
          p.focus={-.9f*fwd.x,p.distance};p.horizon=.074f;
       }
    }
    // Number 15's full-rig and gallery lenses stay in local scale.
    if(Yard::enabled(caravel) && !count && !p.drydock && shot>=23 && shot<=26){
       float swing=fabsf(sinf(p.yaw));
       p.scale=1.;
       p.distance=52.2f+7.8f*swing+2.1f*p.rough;
       p.eye=19.4f;p.horizon=.462f;
       p.focus={-3.7f*cosf(p.yaw)-3.5f*swing,p.distance};
       if(shot==24){
          p.eye=11.6f;p.horizon=.616f;
          p.distance=52.8f+6.f*swing;
          p.focus={-3.85f*cosf(p.yaw)-4.f*swing,p.distance};
       }
       if(shot>=25){
          float pivot=shot==25?-13.4f:14.28f;
          float range=shot==25?23.f:27.f;
          p.distance=range-pivot*sinf(p.yaw);
          p.focus={-pivot*cosf(p.yaw),p.distance};
          p.eye=12.5f;p.horizon=.275f;
       }
    }
    if(caravel>=7 && caravel<=9 && !count && shot==3 && !p.drydock){
       p.eye=caravel==9?27.83f:caravel==7?25.3f:21.6f;p.distance+=caravel==9?5.43f:caravel==7?1.82f:-1.3f;p.focus.y=p.distance;
    }
    if((caravel==5||caravel==6) && !count && shot==3 && !p.drydock){
       p.eye=caravel==6?27.24f:25.8f;p.distance+=caravel==6?4.8f:3.2f;p.focus.y=p.distance;
    }
    if(caravel>=5 && !count && shot==15){p.distance+=4.f;p.focus.y=p.distance;p.eye+=2.0f;}
    if(caravel==4 && !count && shot==3 && !p.drydock){
       p.eye=24.87f;p.distance+=2.6f;p.focus.y=p.distance;
    }
    if((caravel==2||caravel==3) && !p.drydock){
       // Smaller footprint at shared camera distances. Reframe close views.
       if(!count && shot==3){p.eye=21.83f;p.distance-=1.28f;p.focus.y=p.distance;p.focus.x=-1.3f*fwd.x;}
       else if(!count && shot<=2)p.scale*=.88f;
    }
    if(Yard::enabled(caravel)&&!count&&!p.drydock&&shot>=27&&shot<=29){
       float a=cosf(p.yaw),b=sinf(p.yaw);
       float x=shot==27?5.9f:shot==28?21.26f:-17.92f;
       float y=shot==27?2.67f:shot==28?7.84f:6.84f;
       float z=shot==27?-4.48f:shot==28?-.50f:-2.4f;
       if(Yard::iberian(caravel)){
          x=shot==27?(caravel?7.4f:4.3f):shot==28?18.3f:-17.1f;
          y=shot==27?2.64f:shot==28?(caravel?5.82f:7.24f):(caravel?6.04f:8.17f);
          z=shot==27?-4.5f:shot==28?-.4f:-1.6f;
       }else if(caravel==29){
          x=shot==27?7.2f:shot==28?21.6f:-17.45f;
          y=shot==27?2.48f:shot==28?6.14f:4.55f;
          z=shot==27?-3.85f:shot==28?-.35f:-1.76f;
       }
       p.scale=2.52f;
       float range=shot==27?20.4f:shot==28?31.3f:30.5f;
       p.distance=range-p.scale*(x*b+z*a);
       p.focus={-p.scale*(x*a-z*b),p.distance};
       p.horizon=shot==27?.376f:.307f;p.eye=y*p.scale+range*(.50f-p.horizon);
    }
#include "fuchuanLens.inc"
    // Each ship has a metric scale. Solo near views frame the full
    // rig; fleet and distant views always use the same world lens.
    if(!p.drydock){
       float size=unit(caravel,fameOf(p));
       p.scale*=size;
       if(!count && shot==19){
          p.eye=20.55f;p.distance=34.f;p.horizon=.08f;p.focus={-.45f,p.distance};
       }else if(!count && shot==18){
          p.eye=18.5f;p.distance=28.9f;p.horizon=.08f;p.focus={-.40f,p.distance};
       }else if(!count && shot==17){
          // A common, closer world camera for the two light craft.
          p.eye=13.7f;p.distance=21.2f;p.horizon=.072f;p.focus={-.40f,p.distance};
       }else if(!count && shot==16){
          // Fixed world scale for the paired test. No tracking zoom.
          p.eye=23.9f;p.distance=38.0f;p.horizon=.091f;p.focus={-.87f,p.distance};
       }else if(!count && shot!=1 && shot!=2){
          p.eye*=size;p.distance*=size;p.focus*=size;
       }
    }
    // The non-oared hull can reserve this control for a voluntary run-in.
    // Keep rowing controls on banks.w. Wasen have a separate gun stow mask.
    if(rows(0)&&!duel)
       p.stowG=secure15||(exercise15&&(t<1.35f||(t>4.34f&&t<6.20f)))?4095u:0u;
    if(Plating::forged(caravel)&&!rows(0)&&!duel)p.banks.w=secure15||(exercise15 && (t<1.35f||(t>4.34f&&t<6.20f)))?15.f:0.f;
    // Optional low tracking lens. Change only the view, never yaw,
    // the water origin, physics timing, or the scale of the ship.
    if(sideLens61 && shot==5 && !count && !p.drydock && !duel){
       // Move the eye along the flank without rotating the water or
       // changing the helm. Retreat as the stern passes the camera.
       float press=SailPlan::ease((t-.7f)/4.8f)*(1.f-SailPlan::ease((t-7.6f)/5.1f));
       float size=unit(caravel,fameOf(p));
       p.distance=(36.9f-11.2f*press+5.1f*broad)*size;
       p.eye=(10.6f-3.45f*press)*size;
       p.horizon=.374f+.106f*press;
       p.focus={size*(-1.42f-2.64f*press)*fwd.x,p.distance};
    }else if(waveLens59 && shot==5 && !count && !p.drydock && !duel){
       float approach=SailPlan::ease((t-1.f)/5.4f)*(1.f-SailPlan::ease((t-8.6f)/4.6f));
       p.distance=43.5f-12.6f*approach+6.2f*broad;
       p.eye=11.2f-3.3f*approach;
       p.horizon=.416f+.017f*approach;
       p.focus={-(1.55f+1.7f*approach)*fwd.x,p.distance};
    }
#include "junkFleetLens.inc"
#include "eastBatteryLens.inc"
#include "armorLens.inc"
#ifdef VOYAGE97
    if(shot==3&&!p.drydock){
        float lens=float(nav.cameraRig.width),size=unit(caravel,fameOf(p));
        p.distance=(47.4f+23.6f*lens+1.65f*p.rough)*size;
        p.eye=(25.45f+10.1f*lens)*size;
        p.focus={-.62f*size,p.distance};
        p.horizon=.154f;
        if(p.run15.w>0){
            // Keep a full rig and a level horizon. A small trailing offset and
            // lower eye increase parallax without changing the camera bearing.
            if(!nav.cameraRig.fixed){
                surge.eyeMix+=clamp(surge.lens-surge.eyeMix,-dt*.44f,dt*.44f);
                float lead=fwd.x*(1.75f*(surge.level-surge.lens)-1.08f*surge.eyeMix);
                surge.lead+=clamp(lead-surge.lead,-dt*1.4f,dt*1.4f);
            }
            float k=surge.eyeMix;
            p.distance*=1.f+.039f*k;
            p.eye-=(1.45f+2.75f*k)*size;
            p.horizon+=.029f+.068f*k;
            p.focus={size*(-.62f+surge.lead),p.distance};
        }
#ifdef VOYAGE97
        if(home.on){p.focus-=simd_float2{home.lens.x,home.lens.y};p.distance=p.focus.y;p.eye+=home.lens.z;p.horizon+=home.lens.w;}   // 离船看岸
#endif
        openingLens97();
        if(getenv("CAM_LOG")&&frame>=45)fprintf(stderr,"CAM %u %.8f %.6f %.6f %.6f %d %.5f\n",frame-45,nav.view,nav.cameraRig.velocity,p.distance,p.eye,nav.cameraRig.aiming,nav.cameraRig.width);
    }
    {const float to=steadyView&&!duel?Steady::Rock:1.f;p.rock=frame?p.rock+(to-p.rock)*(1-expf(-dt*1.5f)):to;}      // 开仗、收仗、拨开关都慢慢过去，船不会一下子歪一下
    if(!duel&&shot==3&&!p.drydock){frame97(dt,frame);pullBack97(frame);raise97(dt,frame);}
    if(!duel&&shot==3&&!p.drydock&&!engaged97){gaze+=clamp(gazeTo-gaze,-dt*.16f,dt*.16f);p.horizon+=gaze;}      // 抬眼看山（play/landmark/mark.inc）。放在船队取景后头：那一道会把地平线盖掉
    if(static const char *high=getenv("MARK_HIGH");high){float up=90,look=-.5f,back=84;sscanf(high,"%f,%f,%f",&up,&look,&back);p.eye=up*p.scale;p.horizon=look;p.distance=back*p.scale;}      // 只给离屏拍照：镜头抬高俯看，眼高、地平线、离船多远
#endif
    if(ownLens)ownLens(p);
    p.cam=track*p.scale+simd_float2{0,42}-p.focus;
#ifdef VOYAGE97
    {const auto at=base116(track);p.base116={cosf(lean116),sinf(lean116),at.x,at.y};}
    plotWorld();if(!duel&&shot==3)tickBuoy();
    p.travel=p.speed*p.scale;
#else
    p.travel=speed*passage*p.scale;
#endif
    p.identity=identity;
    // Six bits per escort. Slots 0, 1, 2 are galleon, three and two masts.
    p.escortHulls=(mixed||caravel)?(2u | (1u<<18)):0u;
    // Six-bit runtime slots. Each new flagship sails with its sister,
    // a second lateen ship, and two square-rigged escorts.
    if(caravel>=18)p.escortHulls=Chart::ship(caravel).escort;
    else if(caravel==17)p.escortHulls=15u|(14u<<6)|(17u<<12)|(7u<<18);
    else if(caravel==16)p.escortHulls=15u|(14u<<6)|(16u<<12)|(14u<<18);
    else if(caravel==15)p.escortHulls=14u|(14u<<6)|(15u<<12)|(14u<<18);
    else if(caravel==14)p.escortHulls=14u|(14u<<6)|(7u<<12)|(8u<<18);
    else if(caravel==13)p.escortHulls=12u|(10u<<6)|(11u<<12)|(6u<<18);
    else if(Chart::oared(caravel)){
       unsigned a=caravel==10?11:10,b=caravel==12?11:12;
       p.escortHulls=a|(b<<6)|((caravel==12?13u:5u)<<12)|(3u<<18);
    }
    else if(caravel==9)p.escortHulls=7u|(8u<<6)|(6u<<12)|(5u<<18);
    else if(caravel>=7)p.escortHulls=(caravel==7?8u:7u)|(5u<<6)|(4u<<12)|(3u<<18);
    else if(getenv("EAST_FLEET"))p.escortHulls=7u|(8u<<6)|(6u<<12)|(5u<<18);
    else if(caravel>=5)p.escortHulls=2u|((caravel==6?5u:6u)<<6)|(4u<<18);
    else if(getenv("SHIPYARD28"))p.escortHulls=5u|(6u<<6)|(4u<<12)|(3u<<18);
    else if(caravel>=3)p.escortHulls=2u | ((caravel==3?4u:3u)<<12) | (1u<<18);
    else if(mixed && getenv("IBERIAN_FLEET"))p.escortHulls=3u | (4u<<12) | (2u<<18);
    if(Yard::enabled(caravel)&&sisterRig)p.escortHulls=caravel*0x41041u;
#ifdef VOYAGE97
    if(!duel){style97=p.escortHulls;sail97(dt,frame,float(turn),{co,si},transport,headway,physical);}
#endif
    if(duel){p.escortHulls=0;for(int j=0;j<count;j++)p.escortHulls|=uint64_t(Chart::slot[code97(j+1)])<<(6*j);}
    p.outfit=caravel?1:rig;
    const float many97=float(wets104());p.wing={0,0,1,many97};
    // Reserve a wider physical water patch for formations led by small ships.
#ifdef VOYAGE97
    p.link45={0,many97,count&&duel?max(1.f,1.22f/unit(caravel,fameOf(p))):1.f,float(caravel)};
#else
    p.link45={0,many97,count?max(1.f,1.22f/unit(caravel,fameOf(p))):1.f,float(caravel)};
#endif
    if(!frame || count!=priorCount || !shelter[4+p.hull] || loadedEscorts!=p.escortHulls || loadedTrail97!=trailHulls97() || loadedFame!=fames() || loadedPlain!=plains() || short104 || wanting104() || ownStale())if(!frame||short104||ownStale()||!later97()){
      short104=false;dropOwn();prepareFleet();
      loadedEscorts=p.escortHulls;loadedTrail97=trailHulls97();
    }
    formation(t,dt,frame);
#ifdef VOYAGE97
    stood112=nav.pos;tell112(t);
#endif
    centreSheet104(dt);
    if(logWave67 && t>=0.f)for(int k=0;k<=count;k++){
       const auto& view=k?escorts[k-1].view:p;
       const auto& w=watch67[k];
       auto pos=view.track*view.scale+simd_float2{0,42};
       float gap=k?simd_length(escorts[k-1].at-track-escorts[k-1].station):0;
       fprintf(stderr,"SWELL67 %.6f %d %d %.5f %.5f %.6f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f\n",
          t,k,Muster::catalogue[view.hull],pos.x,pos.y,view.yaw,view.scale,view.speed,
          w.bow,w.after,w.room,view.flex.x,view.spill.x,view.pressure.x,view.reef.x,view.reef.y,
          gap,view.brace.x,view.stow.w);
    }
#ifdef VOYAGE97
    if(duel){battleStep(t,dt,frame);poseBeast();fend107(dt);drift52(dt);glints52();step114(dt);}else wear98(dt),faceOn104(dt,frame);
#else
    if(duel){battleStep(t,dt,frame);poseBeast();fend107(dt);drift52(dt);glints52();step114(dt);}else lens46(t,dt,frame);
#endif
    simd_float2 atlas={floorf(p.cam.x/.1875f)*.1875f,floorf(p.cam.y/.1875f)*.1875f};
    p.shift=frame?atlas-previousFoam:simd_float2{0,0};previousFoam=atlas;

    // 量晃用（qa/海上/晃.py）：这一张镜头在哪、朝哪，上一张船身被浪抬多高、画出来纵摇横摇多少（motion 里的 response 和船身两根轴）
    if(static const bool tell=getenv("LENS_LOG");tell&&frame>=45){const auto *q=(const simd_float4*)motion.contents;const auto r=q?q[4]:simd_float4{};fprintf(stderr,"LENS %u %.4f %.6f %.4f %.4f %.4f %.6f %.6f %.6f %.5f %.6f %.6f %.4f %.4f %d\n",frame-45,p.eye,p.horizon,p.focus.x,p.focus.y,p.distance,p.scale,
#ifdef VOYAGE97
        nav.view,duel?nav.view-heading:nav.course,q?q[3].y+p.eye:0.f,q?q[0].y:0.f,q?q[2].y:0.f,
#else
        0.,0.,r.x,r.y,r.z,
#endif
        p.rough,p.speed,int(steadyView));}
    if(record&&t>=0)fprintf(stderr,"ROUTE %.6f %.4f %.4f %.4f %.6f %.4f %.4f %.4f\n",t,track.x,track.y,speed,heading,distanceRun,p.cam.x,p.cam.y);
 }
