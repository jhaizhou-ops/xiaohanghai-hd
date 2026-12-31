// Response x is heave in world units, y/z are pitch and heel slopes,
// w is delayed impact head in hull units.
// The keel at each station displaces a different amount of water. All
// restoring forces are evaluated about the centre of flotation.
// 一条船的缓冲里有三份：0 眼前的，1 旗舰推算用的，2 上回画影子图那一刻的（sea_draw.mm 抄，slack 用）
// 画出来的点头、摇摆是算出来的几成：平常全画，开了“少晃”只画四成（steady.hpp 的 Rock），海战不收。浪花、吃水照算出来的走，只收画面
#ifdef VOYAGE97
#define ROCK p.rock
#else
#define ROCK 1.f
#endif
struct Pose{
 float3 a,b,c,o;
 float4 response,rate;
 float slam,keel,entry,ripple;
 float4 encounter; // smoothed entry load, released spray, old scale, wet fraction
};
float seaSample(constant Params& p,float2 w,texture2d_array<half> d){
 float3 swell=seaVector(float3(d.sample(tile,spectralUV(w,0,p),0,level(0)).xyz),p);
 float2 u=w-swell.xz;
 return float(d.sample(tile,spectralUV(u,0,p),0,level(0)).y)+.62*float(d.sample(tile,spectralUV(u,1,p),1,level(0)).y);
}
// Each lane reads one waterline sample. Both hull states are sampled
// before lane zero updates either pose. Preserve force accumulation order.
// A hull sits in the water that is drawn round her, her own waves included:
// the crest she shoves up at the stem and the trough she drags at the stern.
// That water is first solved on the second tick, so start from the third.
inline bool cold47(constant Params& p){return p.frame<2u;}
float4 localTrail(texture2d<half> wake,float2 pos,constant Params& p);
void levels47(constant Params& p,device const Pose& pose,texture2d_array<half> d,
              float scale,float2 center,texture2d<half> seen,
              uint lane,threadgroup float2* levels){
 if(lane>=29)return;
 float2 ax=float2(cos(p.yaw),sin(p.yaw)),bz=float2(-ax.y,ax.x);
 float2 world,local;
 if(lane<27){
    float4 prior=(cold47(p) || abs(scale-pose.encounter.z)>.01)?float4(0):pose.response;
    float x=mix(sternWater(p),foreWater(p),.5+float(int(lane/3)-4)*.117);
    float arm=.76*sectionWidth(x,-prior.x/scale-prior.y*x,p);
    float side=float(int(lane%3)-1);
    world=center+ax*(x*scale)+side*bz*(arm*scale);
    local=ax*x+side*bz*arm;
 }else{
    float x=foreWater(p)-.38;
    float reach=lane==27?0.:.92+.29*p.speed;
    world=center+ax*(x*scale)+ax*scale*reach;
    local=ax*(x+reach);
 }
 // There is no water inside a hull, so ask right outside her planking.
 float wave=0.;
 if(p.frame&&!p.drydock&&lane<27){
    float x=dot(local,ax),off=1.32*dot(local,bz)*float(lane%3!=1)+(lane%3==0?-1.1:1.1);
    if(lane%3==1){
       off=sectionWidth(x,0.,p)+1.1;
       wave=.5*(localTrail(seen,ax*x+bz*off,p).x+localTrail(seen,ax*x-bz*off,p).x);
    }else wave=localTrail(seen,ax*x+bz*off,p).x;
    // The sheet that climbs her bow is thin and carries less than its height.
    wave-=.35*max(0.,wave);
 }
 levels[lane]=float2(seaSample(p,world,d)/scale+wave,wave);
}
bool fleetSwell67(constant Params& p){
 return p.link45.y>0. && p.battery50.w==0. && (p.hull<10 || p.hull>=18) && p.rough>.45;
}
float4 integratePose(constant Params& p,device Pose& pose,float scale,threadgroup const float2* levels){
 float2 ax=float2(cos(p.yaw),sin(p.yaw)),bz=float2(-ax.y,ax.x);

 float dt=p.dt/.82;
 bool restart=cold47(p) || abs(scale-pose.encounter.z)>.01;
 float4 prior=restart?float4(0):pose.response;
 float4 rate=restart?float4(0):pose.rate;
 // Added immersion due to the actual load. Keep helm/trim response
 // independent of the camera and give the two lateen hulls distinct periods.
 float cargo=saturate(p.stow.x*1.6);
 float heavy=saturate((p.load-.6)/.38+.28*cargo);
 float weightClass=(p.hull>=18?atlasDecks[p.hull-18].water.y:p.hull==17?.72:p.hull==16?.79:p.hull==15?.36:p.hull==14?.079:p.hull==13?.88:p.hull==11?.055:p.hull==12?.55:p.hull==10?.16:p.hull==9?.90:p.hull==7?.43:p.hull==8?.084:p.hull==5?.40:p.hull==6?.82:p.hull==3?.125:p.hull==4?.48:p.hull==2?.04:p.hull==1?.23:.65)+heavy*.35;
 float gale=smoothstep(.68,.98,p.rough);
 float speed=saturate(p.speed/15.);
 float draft=p.hull>=18?atlasDecks[p.hull-18].water.x:p.hull==17?2.31:p.hull==16?1.72:p.hull==15?1.35:p.hull==14?1.04:p.hull==13?1.99:p.hull==11?1.01:p.hull==12?1.37:p.hull==10?1.16:p.hull==9?2.54:p.hull==7?1.82:p.hull==8?1.16:p.hull==5?1.90:p.hull==6?2.56:p.hull==3?1.68:p.hull==4?2.16:p.hull==2?1.58:p.hull?1.82:2.52+.41*heavy;
 float area=0,moment=0,second=0,force=0,torque=0,heelForce=0,heelArm=0;
 // An advancing, steep wake also loads the immersed side of an escort.
 // Heavy hulls and deep loads respond less. Battle has its own impulses.
 float coupling=p.link45.x>0. && p.battery50.w==0. ? 1.-.44*saturate(weightClass) : 0.;
 float wakeArea=0.,swellEnergy=0.,wakeSide=0.,wakeTurn=0.;
 bool fleetSea=fleetSwell67(p);
 float wet=0,foreLoad=0,afterLoad=0,pressureArea=0,pressureMoment=0;
 // Nine sections, three lateral integration points. Beam narrows at both ends.
 for(int i=-4;i<=4;i++){
    float x=mix(sternWater(p),foreWater(p),.5+float(i)*.117);
    float z0=-prior.x/scale-prior.y*x;
    float beam=sectionWidth(x,z0,p),arm=.76*beam;
    int k=3*(i+4);
    float port=levels[k].x,mid=levels[k+1].x,starboard=levels[k+2].x;
    float level=.25*(port+2.*mid+starboard);
    float hull=prior.x/scale+prior.y*x;
    // Local mean waterline from the displacement table. Integrate
    // wave residuals about this equilibrium, once, in body axes.
    float immersion=level-hull-(p.stow.x-p.stow.y*x);
    float carried=smoothstep(-draft,-.28,immersion);
    float residual=clamp(immersion,-draft,3.3f);
    // The flared bow generates extra upward force as it is buried.
    float flare=smoothstep(5.,16.,x)*smoothstep(.18,2.35,immersion);
    float lift=residual*(1.+.36*flare);
    float weight=beam*(abs(i)==4?.62:1.);
    if(fleetSea){
       // RMS of the ambient waterline in world units. Exclude the signed
       // wake, including its trough, before estimating incident energy.
       float ambient=scale*(level-.25*(levels[k].y+2.*levels[k+1].y+levels[k+2].y));
       swellEnergy+=weight*ambient*ambient;
    }
    // Integrate local pressure on the same nine sections as buoyancy.
    // A crest meeting one rail first rolls the hull. Once both rails
    // are lifted the difference cancels, leaving heave and pitch.
    float rail=starboard-port;
    if(coupling>0.){
       // Her own waves stand alike on both sides. What differs from rail to
       // rail was made by somebody else.
       float diff=levels[k+2].y-levels[k].y;
       float contact=coupling*carried;
       rail+=.94*coupling*diff*rsqrt(1.+.56*diff*diff);
       wakeArea+=weight*contact*abs(diff);
       // A lateral gradient at the bow and one astern have opposite
       // steering moments. Keep them separate from ambient roll.
       wakeSide+=weight*contact*diff;
       wakeTurn+=weight*contact*diff*x;
    }
    area+=weight;moment+=weight*x;second+=weight*x*x;
    force+=weight*lift;torque+=weight*x*lift;
    heelForce+=weight*arm*.5*rail*carried;
    heelArm+=weight*arm*arm;
    // The afterbody can remain supported as the forefoot passes a
    // crest. Accumulate from existing waterplane samples, not new taps.
    float immersionLoad=smoothstep(.06,1.75,immersion)*weight;
    pressureArea+=immersionLoad;
    pressureMoment+=immersionLoad*x;
    foreLoad+=immersionLoad*smoothstep(1.,12.,x);
    afterLoad+=immersionLoad*smoothstep(0.,12.,-x);
    wet+=weight*carried;
 }
 float cm=moment/area;
 float pitch=(torque-cm*force)/(second-cm*moment);
 float heave=force/area-cm*pitch;
 // Steady leeway is already accounted for in the aerodynamic moment.
 // Only lateral motion relative to that slip loads the keel in a turn.
 float drift=p.fill.w*(p.hull?.94:.72);
 float sway=p.dt>0.?dot(p.move,bz)*(.82/p.dt)-drift:0.;
 float turn=(-p.rudder*.143-clamp(sway,-1.8f,1.8f)*.065)*saturate(p.speed/10.);
 float lever=(p.hull>=18?atlasDecks[p.hull-18].water.w:p.hull==17?.078:p.hull==16?.070:p.hull==15?.072:p.hull==14?.068:p.hull==13?.075:p.hull==11?.062:p.hull==12?.076:p.hull==10?.068:p.hull==9?.091:p.hull==7?.094:p.hull==8?.087:p.hull==5?.104:p.hull==6?.089:p.hull==3?.11:p.hull==4?.096:p.hull==2?.112:p.hull==1?.104:.093)/(1.+.22*heavy);
 float sail=-lever*p.fill.w;
 float rollTarget=.71*heelForce/max(heelArm,.001f)+sail+turn;
 // Progressive righting moment, without a hard flat spot in a gust.
 if(p.battery50.w>0.){
   float recoil=p.battery50.z*p.gun50.w;
   float shock=sign(p.impact50.z)*p.impact50.w;
#if defined(DUEL_DAMAGE)
   rollTarget+=recoil*.018+shock*.022;
#else
   rollTarget+=recoil*.041+shock*.034;
#endif
 }
 float heel=clamp(1.+.26*(p.stow.w-.45),.81,1.24)*rollTarget*rsqrt(1.+12.*rollTarget*rollTarget);
 float probeX=foreWater(p)-.38;
 float atStem=levels[27].x;
 float before=atStem-prior.x/scale-probeX*prior.y;
 float rel=(!restart && dt>0.)?(before-pose.keel)/dt-rate.x/scale-probeX*rate.y:0.;
 float entry=mix(restart?0.f:pose.entry,clamp(rel,-9.f,9.f),1.-exp(-dt*10.f));
 float displacement=gale*smoothstep(.44,.97,weightClass);
 float dynamicDepth=before-(p.stow.x-probeX*p.stow.y);
 float strike=smoothstep(.04,1.65,dynamicDepth+.15)*smoothstep(.31,3.75,entry);
 // Deep bow sections arrest a descending forefoot. Short ripples and
 // the upward exit cannot launch another pressure pulse.
 float plunge=smoothstep(1.65,6.,entry)*smoothstep(.08,1.72,dynamicDepth);
 strike=max(strike,displacement*plunge);
 // A halted world adds no blow of its own: she rides on exactly as she was.
 float impact=restart?0.f:dt>0.?max(strike,pose.slam*exp(-dt*4.8)):pose.slam;
 float push=mix(restart?0.f:pose.encounter.x,impact,1.-exp(-dt*6.8));
 float plume=mix(restart?0.f:pose.encounter.y,push,1.-exp(-dt*4.1));
 // Added mass lowers the natural frequencies. Smooth damping retains
 // a short overrun past the crest while suppressing chop-induced chatter.
 float carry=wet/area;
 float resistance=.78+.51*weightClass+.105*carry;
 float3 w=float3(4.70,3.94,2.84)/resistance;
 float3 damping=float3(.59+.12*weightClass,.50+.11*weightClass,.56+.11*weightClass);
 // Feed forces into the existing inertial response. Let the hull
 // overrun the crest, then restore full damping as the wake clears.
 damping-=float3(.045,.058,.105)*smoothstep(.008,.16,wakeArea/area);
 float onBow=saturate(4.*foreLoad/area);
 float onStern=saturate(4.*afterLoad/area);
 // Reduce heave and pitch stiffness over a departing crest. On re-entry
 // the compressed, immersed bow decelerates before the delayed rebound.
 float clearing=onStern*smoothstep(.35,2.,-before);
 float compression=onBow*smoothstep(.2,2.,entry);
 w.xy*=1.-float2(.09,.16)*clearing*weightClass;
 damping.xy+=float2(.085,.14)*compression*weightClass;
 float fall=weightClass*clearing*(1.-onBow);
 float reaction=(push*(1.-.42*weightClass)+plume*.42*weightClass)*(.32+.68*speed);
 // Forward reserve buoyancy lifts the bow during entry. A loaded hull
 // settles more slowly when pressure drains away, without changing calm trim.
 float laden=heavy*smoothstep(.21,.62,p.rough)*smoothstep(.22,.78,speed);
 float reserve=laden*push*smoothstep(.14,1.48,before);
 w.xy*=1.-float2(.042,.066)*laden;
 damping.y+=.037*laden;
 // The bow sees the front of a steep crest before the centre of mass.
 // Apply a force and a nose-up moment, then transfer the lift aft as
 // the crest passes under the keel. Suppress pitching into a flat sea.
 float buried=smoothstep(.38,3.4,dynamicDepth);
 float arrest=displacement*buried*(.56*push+.44*plunge);
 float lift=displacement*onBow*buried;
 float unload=displacement*onStern*(1.-onBow)*smoothstep(.5,3.,-before);
 float head=.24*reaction+.12*reserve+.59*arrest+.27*lift;
 float trim=.037*reaction+.018*reserve+.058*arrest+.032*lift;
 // Allow the long, heavy hulls to resist the initial heave. Delay only
 // dynamic lift, leaving static displacement, trim and roll independent.
 float lengthM=(foreWater(p)-sternWater(p))*p.stow.z;
 float inertia=smoothstep(29.,39.,lengthM)*smoothstep(.43,.86,weightClass);
 float delayed=0.;
 if(inertia>0.){
   // A steep following face in the after sections can still lift the
   // counter as the forefoot falls. Add this load to the same pressure
   // reservoir. Its moment travels with the wet centre of pressure.
   float driveAft=fleetSea ? smoothstep(.6,3.1,swellEnergy/area)
        *onStern*(1.-onBow)*smoothstep(.4,2.2,-dynamicDepth)
        *smoothstep(.1,1.6,-probeX*rate.y)*inertia : 0.;
   head+=.54*driveAft;
   trim-=.041*driveAft;
   // Arrest the downward stroke on actual wet contact, even outside
   // full storm weather. Re-emergence releases the damping immediately.
   float landing=fleetSea ? inertia*plunge*smoothstep(.01,.073,-prior.y)
        *smoothstep(.15,1.85,-rate.x/scale)*(1.-gale) : 0.;
   head+=.39*landing;
   trim+=.045*landing;
   damping.xy+=float2(.08,.12)*landing;
   // Time to cover a shoulder section. Approximate a head sea with a
   // wavelength of one waterline and use deep-water phase velocity.
   float crossing=.15*lengthM/(sqrt(1.561*lengthM)+max(0.f,p.speed)*p.stow.z);
   delayed=mix(prior.w,head,1.-exp(-dt/clamp(crossing,.18f,.68f)));
   // Signed centre of supported pressure about flotation. Fade the
   // lever continuously as the last immersed sections break contact.
   float arm=(pressureMoment-cm*pressureArea)/max(pressureArea,.14f*area);
   float leverSlope=clamp(arm*area/max(.001f,second-cm*moment),-.14f,.14f);
   // A sharp stem load acts on pitch first. Its transferred component
   // follows the actual wet sections aft, reversing moment past midships.
   float front=buried*max(plunge,push);
   trim+=inertia*(.044*front-.40*trim+.48*delayed*leverSlope);
   head=mix(head,delayed,.84*inertia);
   w.xy*=1.-float2(.16,.085)*inertia;
   float settling=smoothstep(.05,1.9,-rate.x/scale-probeX*rate.y);
   damping.xy+=inertia*(float2(.064,.052)+float2(.19,.22)*settling*carry);
 }
 if(fleetSea){
   // Signed extra draft from the displacement table also represents
   // unloading. Armour alone cannot distinguish two sister ships.
   float swell=smoothstep(.45,.64,p.rough)*smoothstep(.09,.88,swellEnergy/area);
   float burden=clamp(7.*p.stow.x/draft,-1.f,1.f);
   float mass=2.*saturate(weightClass)-1.;
   // A light bow follows the face sooner. The immersed afterbody
   // brakes a heavy return, and dissipates roll through the bilges.
   // Only the periods and damping vary, never the equilibrium angles.
   w*=1.-swell*(float3(.05,.08,.10)*mass+float3(.115,.145,.13)*burden);
   damping+=swell*carry*(float3(.032,.046,.108)*mass+float3(.055,.075,.105)*burden);
 }
 // Water that has to hurry past a hull presses less on her, so she is drawn
 // down with her way, deepest where the run closes under the stern.
 float span=foreWater(p)-sternWater(p);
 float drawn=smoothstep(.12,.58,p.speed/sqrt(9.8*span));
 float squat=.008*span*drawn,settle=.018*drawn;
 head-=squat;trim+=settle;
 // A sprint also lifts the whole hull a little. Move the equilibrium, not the finished pose.
 if(p.run15.w>.5 && p.hull==30){
    head+=.20*p.run15.y-.085*p.run15.z;
 }
 float3 error=float3(scale*(heave+head),pitch+trim-.018*fall-.024*unload,heel-prior.z);
 // Compression damps downward velocity. Release the stored buoyancy
 // once the bow starts to rise, while heave still lags behind pitch.
 damping.y+=arrest*(.48*smoothstep(.0,.13,-rate.y)-.17);
 damping.x+=.19*arrest*smoothstep(.0,1.6,-rate.x/scale);
 // Soften the spring near the travel limit instead of riding the stop.
 if(gale>0.){
   float high=gale*smoothstep(.054,.182,abs(prior.y));
   error.y-=.142*sign(prior.y)*high;
   // Dissipate outward kinetic energy before reaching the safety stop.
   float falling=saturate(16.*prior.y*rate.y);
   damping.y+=1.48*falling*high;
   damping.y+=.36*high;
 }
 // The narrower bow and finer run carry less restoring area than the
 // former box ends. Ease into the last degrees before reaching the stop.
 float cushion=smoothstep(.115,.193,abs(prior.y));
 error.y-=.116*sign(prior.y)*cushion;
 damping.y+=.91*cushion*saturate(22.*prior.y*rate.y);
 if(fleetSea){
    float limit=smoothstep(.123,.194,abs(prior.y));
    error.y-=sign(prior.y)*.205*limit;
    damping.y+=limit*1.25*saturate(27.*prior.y*rate.y);
 }
 float3 v=(rate.xyz+dt*w*w*error)/(1.+2.*dt*w*damping+dt*dt*w*w);
 // Slow only the outward pitch before the mechanical stop. Keep
 // the return stroke free as the next part of the hull gains support.
 if(fleetSea && !restart && prior.y*v.y>0. && abs(prior.y)>.092){
    float near=smoothstep(.092,.179,abs(prior.y));
    float room=max(.0001f,.199f-abs(prior.y));
    float ratio=v.y/(room*5.2f);
    v.y*=mix(1.f,rsqrt(1.f+ratio*ratio),near);
 }
 float3 value=prior.xyz+dt*v;
 if(restart){value=float3(scale*(heave-squat),pitch+settle,heel);v=0;}
 if(abs(value.y)>.201){value.y=clamp(value.y,-.201f,.201f);v.y=0;}
 if(abs(value.z)>.256){value.z=clamp(value.z,-.256f,.256f);v.z=0;}
 pose.response=float4(value,delayed);
 // A short look ahead in the direction of travel. Smooth the response
 // but let the crew anticipate an approaching crest before impact.
 float ahead=levels[28].x;
 float danger=smoothstep(.52,2.38,ahead-value.x/scale-(probeX+1.4)*value.y);
 float alert=restart?danger:mix(pose.rate.w,danger,1.-exp(-dt*(danger>pose.rate.w?13.:2.55)));
 pose.rate=float4(v,alert);
 pose.slam=impact;
 const bool moved=restart||dt>0.;
 pose.encounter=float4(push,plume,scale,moved?carry:pose.encounter.w);
 float immersion=atStem-value.x/scale-probeX*value.y;
 if(moved){pose.keel=immersion;pose.entry=entry;pose.ripple=saturate(.39+.31*immersion+.13*entry);}
 // 头抬得少了，大浪会从船头漫过去，水穿过船身，看着就假：真要漫的那一下多抬一点，一半抬头、一半整船抬高
 float shown=value.y*ROCK,hoist=0;
 if(ROCK<1.f){const float wet=immersion+probeX*(value.y-shown),over=wet-max(immersion+.6f,1.2f);if(over>0.){hoist=.5f*over*over/(over+.25f);shown+=hoist/probeX;}}
 pose.a=normalize(float3(ax.x,shown,ax.y));
 pose.b=normalize(cross(float3(bz.x,value.z*ROCK,bz.y),pose.a));
 pose.c=cross(pose.a,pose.b);
 pose.o=float3(p.focus.x,value.x+hoist*scale-p.eye,p.distance);
#if defined(DUEL_DAMAGE)
 // Apply flooding after the sea response, which must not mistake the
 // deliberate drop of the keel for another wave impact.
 if(p.battery50.w>0.){
   float roll=p.damage51.y+p.strike53.x, pitch=p.damage51.z+p.strike53.y;
   float cr=cos(roll),sr=sin(roll);
   float cp=cos(pitch),sp=sin(pitch);
   float cy=cos(p.strike53.z),sy=sin(p.strike53.z);
   pose.o.xz+=scale*bz*p.strike53.w;
   float3 side=pose.c*cy-pose.a*sy;
   pose.a=pose.a*cy+pose.c*sy;
   pose.c=side;
   float3 up=pose.b*cp-pose.a*sp;
   pose.a=pose.a*cp+pose.b*sp;
   pose.b=up*cr+pose.c*sr;pose.c=pose.c*cr-up*sr;
   pose.o.y-=scale*(p.damage51.x+p.flex53.w);
 }
#endif
 return float4(wakeArea/area,wakeSide/area,(wakeTurn-cm*wakeSide)/area,levels[27].y);
}

// A formation has one shared world scale at every lens. Solo navigation
// retains a fixed physical waterline across visual zoom and map LOD.
kernel void solvePose(constant Params& p [[buffer(0)]],device Pose* poses [[buffer(1)]],
 device float4& sample [[buffer(6)]],texture2d_array<half> d [[texture(0)]],
 texture2d<half> seen [[texture(6)]],uint lane [[thread_index_in_threadgroup]]){
 float unit=.699f*(p.stow.z/1.25f);
 threadgroup float2 levels[58];
 levels47(p,poses[1],d,unit,p.track*unit+float2(0,42),seen,lane,levels);
 if(p.scale!=unit)levels47(p,poses[0],d,p.scale,p.cam+p.focus,seen,lane,levels+29);
 threadgroup_barrier(mem_flags::mem_threadgroup);
 if(lane)return;
 integratePose(p,poses[1],unit,levels);
 if(p.scale==unit)poses[0]=poses[1];
 else integratePose(p,poses[0],p.scale,levels+29);
 if(p.drydock){
   float2 f=float2(cos(p.yaw),sin(p.yaw));
   poses[0].a=float3(f.x,0,f.y);poses[0].b=float3(0,1,0);poses[0].c=float3(-f.y,0,f.x);
   poses[0].o=float3(p.focus.x,-p.eye,p.distance);
 }
 device const Pose& observed=poses[fleetSwell67(p)?0:1];
 float hit=observed.slam;
 float pressure=observed.encounter.x;
 float depth=smoothstep(.24,1.78,observed.keel);
 float closing=smoothstep(.44,3.4,observed.entry);
 float loss=(.36*hit+.44*pressure+.2*closing*depth);
 sample=float4(smoothstep(.055,.89,loss),depth,closing,observed.rate.z);
}

kernel void escortPose(constant Params& p [[buffer(0)]],device Pose& pose [[buffer(1)]],device float4* load [[buffer(6)]],
 texture2d_array<half> d [[texture(0)]],
 texture2d<half> seen [[texture(6)]],uint lane [[thread_index_in_threadgroup]]){
 threadgroup float2 levels[29];
 levels47(p,pose,d,p.scale,p.cam+p.focus,seen,lane,levels);
 threadgroup_barrier(mem_flags::mem_threadgroup);
 if(lane)return;
 // Sailing hulls never write oar contacts. Use their own spare channel
 // in the completed feedback ring, side by side for the whole company.
 load[1+uint(p.link45.x)]=integratePose(p,pose,p.scale,levels);
 // Share the existing delayed feedback ring with the vessel's own pilot.
 float closing=smoothstep(.44,3.4,pose.entry);
 float depth=smoothstep(.24,1.78,pose.keel);
 load[10+uint(p.link45.x)]=float4(pose.slam,pose.encounter.x,closing*depth,pose.rate.z);
}
