    if(duel){
#include "battle97.inc"
    }
    // Derive transport from the displacement that actually passed collision
    // checks. Propulsion and particle launch still use physical water speed.
    constexpr double unitWater=.699;
    auto shipShift=passage::rel(nav.pos,oldPosition);
    auto projected=passage::seaEye(shipShift,nav.view);
    double turn=nav.view-oldView;viewWas119=nav.view;
    float co=cos(turn),si=sin(turn);
    auto rotate=[&](simd_float2 v){return simd_float2{co*v.x-si*v.y,si*v.x+co*v.y};};
    simd_float2 travel={float(projected.x/unitWater),float(projected.y/unitWater)};
    simd_float2 transport=travel-current*dt;
    float pathSpeed=frame>=45 && dt>0?simd_length(transport)/dt:0;
    float physical=(nav.time>oldClock)?float((duel?1.:passage::Pilot::Tempo)/((nav.time-oldClock)/max(dt,.000001f))):0.f;
    // Land and sea are one ground, and she crosses both at the route's pace.
    // 船边的水和海战一样按战钟演：到底子的快慢为止（show86），路和水是一起走的；再快进，多出来的那截才往船后拉长。
    const float brisk=physical>0?min(1.f/physical,float(nav.pace)):1.f;
    show86+=(brisk-show86)*(1.f-expf(-dt/.3f));if(!duel)churn120=helm120::churn(show86,speed);
    simd_float2 headway=transport*physical;
    p.move=headway*show86;
    p.travelStep={transport.x,transport.y,co,si};
    // High-frequency waves are integrated over a short shutter. A fixed
    // shutter in seconds gives the same result at 30 and 60 Hz.
    surge.sample(p,speed,pathSpeed,dt,renderTier);
    if(getenv("SURGE_LOG") && frame>=45)
        fprintf(stderr,"SURGE %u %.6f %.5f %.5f %.5f %u\n",frame-45,pathSpeed,p.surge.x,p.surge.y,p.surge.z,renderTier);
    if(p.run15.w>0 && getenv("RUN15_LOG") && frame>=45)
        fprintf(stderr,"RUN15 %u %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",frame-45,t,surge.command,dt>0?(nav.time-oldClock)/dt:0,pathSpeed,p.run15.x,p.run15.y,p.run15.z,p.surge.x,nav.lastGap);
    p.shutter=clamp((pathSpeed-16.f)*(.699f/92.f),0.f,3.f);
    p.rudder=clamp(float(-nav.rudderRate/max(1.,nav.haste*nav.beat)),-.465f,.465f);
    simd_float2 through=headway/max(dt,.00001f);
    track+=p.move;
    {   // The air stays with the compass while she sails on under it. Being put back where
        // the voyage left her, at the end of a battle's run-in, is not sailing (battle97.inc).
        const float c=cos(nav.view),s=sin(nav.view);const simd_float2 way=duel&&met97&&frame==44?simd_float2{0,0}:p.move*p.scale,gone={c*way.x+s*way.y,c*way.y-s*way.x};
        p.airOffset-=simd_float4{gone.x,gone.y,gone.x,gone.y};p.roam=frame?p.roam+gone:simd_float2{0,0};
        const float far=duel?0.f:clamp(float(nav.haste/nav.cruise()-1)/1.4f,0.f,1.f);      // 只有快进才算飞快赶路，哪一档的平常速度都不算：它一开，水面、倒影、岸影的省法就都停了
        p.swift=frame>45?p.swift+(far*far*(3-2*far)-p.swift)*(1.f-expf(-dt/1.2f)):0.f;
    }
    distanceRun=nav.miles/unitWater;
    p.track=track;p.distanceRun=float(distanceRun);
    tideOffset+=current*(frame?dt:0);
    groundPosition=track+tideOffset;
    groundVelocity=through+current;
    // Out of a battle: the trail of the run she is on now.
    if(back98){residual74={4000,4000};live86=false;}
    // World-locked FFT origins, independent of pilot mode and of the shot.
    for(int j=0;j<3;j++){
        passage::SeaBand band(nav.pos,sizes[j]);
        p.waveBase[j]={float(band.u),float(band.v),float(band.east),float(band.north)};
    }
    if(getenv("WATER_LOG") && frame>=45)
        fprintf(stderr,"FLOW %u %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",
            frame-45,nav.pos.x,nav.pos.y,nav.view,nav.course,nav.speed,transport.x,transport.y,
            p.move.x,p.move.y,p.waveBase[0].x,p.waveBase[0].y);
