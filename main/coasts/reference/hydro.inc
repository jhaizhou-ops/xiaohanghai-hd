// Response x is heave in world units, y/z are pitch and heel slopes.
// The keel at each station displaces a different amount of water. All
// restoring forces are evaluated about the centre of flotation.
struct Pose{
 float3 a,b,c,o;
 float4 response,rate;
 float slam,keel,entry,ripple;
 float4 encounter; // smoothed entry load, released spray, old scale, wet fraction
};
float seaSample(float2 w,texture2d_array<half> d){
 float3 swell=float3(d.sample(tile,w/sizes[0],0,level(0)).xyz);
 float2 u=w-swell.xz;
 return float(d.sample(tile,u/sizes[0],0,level(0)).y)+.62*float(d.sample(tile,u/sizes[1],1,level(0)).y);
}
void integratePose(constant Params& p,device Pose& pose,
 texture2d_array<half> d,float scale,float2 center) {
 float2 ax=float2(cos(p.yaw),sin(p.yaw)),bz=float2(-ax.y,ax.x);

 float dt=p.dt/.82;
 bool restart=!p.frame || abs(scale-pose.encounter.z)>.01;
 float4 prior=restart?float4(0):pose.response;
 float4 rate=restart?float4(0):pose.rate;
 // Added immersion due to the actual load. Keep helm/trim response
 // independent of the camera and give the two lateen hulls distinct periods.
 float cargo=saturate(p.stow.x*1.6);
 float heavy=saturate((p.load-.6)/.38+.28*cargo);
 float weightClass=(p.hull==7?.43:p.hull==8?.084:p.hull==5?.40:p.hull==6?.82:p.hull==3?.125:p.hull==4?.48:p.hull==2?.04:p.hull==1?.23:.65)+heavy*.35;
 float gale=smoothstep(.68,.98,p.rough);
 float speed=saturate(p.speed/15.);
 float draft=p.hull==7?1.82:p.hull==8?1.16:p.hull==5?1.90:p.hull==6?2.56:p.hull==3?1.68:p.hull==4?2.16:p.hull==2?1.58:p.hull?1.82:2.52+.41*heavy;
 float area=0,moment=0,second=0,force=0,torque=0,heelForce=0,heelArm=0;
 float bow=0,wet=0,foreLoad=0,afterLoad=0;
 // Nine sections, three lateral integration points. Beam narrows at both ends.
 for(int i=-4;i<=4;i++){
    float x=mix(postLine[p.hull].x,foreWater(p.hull),.5+float(i)*.117);
    float z0=-prior.x/scale-prior.y*x;
    float beam=sectionWidth(x,z0,p.hull),arm=.76*beam;
    float2 axis=center+ax*(x*scale);
    float2 side=bz*(arm*scale);
    float port=seaSample(axis-side,d)/scale;
    float mid=seaSample(axis,d)/scale;
    float starboard=seaSample(axis+side,d)/scale;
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
    area+=weight;moment+=weight*x;second+=weight*x*x;
    force+=weight*lift;torque+=weight*x*lift;
    heelForce+=weight*arm*.5*(starboard-port)*carried;
    heelArm+=weight*arm*arm;
    // The afterbody can remain supported as the forefoot passes a
    // crest. Accumulate from existing waterplane samples, not new taps.
    float immersionLoad=smoothstep(.06,1.75,immersion)*weight;
    foreLoad+=immersionLoad*smoothstep(1.,12.,x);
    afterLoad+=immersionLoad*smoothstep(0.,12.,-x);
    wet+=weight*carried;
    if(i==4)bow=level;
 }
 float cm=moment/area;
 float pitch=(torque-cm*force)/(second-cm*moment);
 float heave=force/area-cm*pitch;
 // Steady leeway is already accounted for in the aerodynamic moment.
 // Only lateral motion relative to that slip loads the keel in a turn.
 float drift=p.fill.w*(p.hull?.94:.72);
 float sway=p.dt>0.?dot(p.move,bz)*(.82/p.dt)-drift:0.;
 float turn=(-p.rudder*.143-clamp(sway,-1.8f,1.8f)*.065)*saturate(p.speed/10.);
 float lever=(p.hull==7?.094:p.hull==8?.087:p.hull==5?.104:p.hull==6?.089:p.hull==3?.11:p.hull==4?.096:p.hull==2?.112:p.hull==1?.104:.093)/(1.+.22*heavy);
 float sail=-lever*p.fill.w;
 float rollTarget=.71*heelForce/max(heelArm,.001f)+sail+turn;
 // Progressive righting moment, without a hard flat spot in a gust.
 float heel=clamp(1.+.26*(p.stow.w-.45),.81,1.24)*rollTarget*rsqrt(1.+12.*rollTarget*rollTarget);
 float probeX=foreWater(p.hull)-.38;
 float2 stem=center+probeX*scale*ax;
 float atStem=seaSample(stem,d)/scale;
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
 float impact=restart?0.f:max(strike,pose.slam*exp(-dt*4.8));
 float push=mix(restart?0.f:pose.encounter.x,impact,1.-exp(-dt*6.8));
 float plume=mix(restart?0.f:pose.encounter.y,push,1.-exp(-dt*4.1));
 // Added mass lowers the natural frequencies. Smooth damping retains
 // a short overrun past the crest while suppressing chop-induced chatter.
 float carry=wet/area;
 float resistance=.78+.51*weightClass+.105*carry;
 float3 w=float3(4.70,3.94,2.84)/resistance;
 float3 damping=float3(.59+.12*weightClass,.50+.11*weightClass,.56+.11*weightClass);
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
 float3 error=float3(scale*(heave+.24*reaction+.12*reserve+.59*arrest+.27*lift),
                         pitch+.037*reaction+.018*reserve+.058*arrest+.032*lift-.018*fall-.024*unload,
                         heel-prior.z);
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
 float3 v=(rate.xyz+dt*w*w*error)/(1.+2.*dt*w*damping+dt*dt*w*w);
 float3 value=prior.xyz+dt*v;
 if(restart){value=float3(scale*heave,pitch,heel);v=0;}
 if(abs(value.y)>.201){value.y=clamp(value.y,-.201f,.201f);v.y=0;}
 if(abs(value.z)>.256){value.z=clamp(value.z,-.256f,.256f);v.z=0;}
 pose.response=float4(value,bow*scale);
 // A short look ahead in the direction of travel. Smooth the response
 // but let the crew anticipate an approaching crest before impact.
 float ahead=seaSample(stem+ax*scale*(.92+.29*p.speed),d)/scale;
 float danger=smoothstep(.52,2.38,ahead-value.x/scale-(probeX+1.4)*value.y);
 float alert=restart?danger:mix(pose.rate.w,danger,1.-exp(-dt*(danger>pose.rate.w?13.:2.55)));
 pose.rate=float4(v,alert);
 pose.slam=impact;
 pose.encounter=float4(push,plume,scale,carry);
 float immersion=atStem-value.x/scale-probeX*value.y;
 pose.keel=immersion;pose.entry=entry;
 pose.ripple=saturate(.39+.31*immersion+.13*entry);
 pose.a=normalize(float3(ax.x,value.y,ax.y));
 pose.b=normalize(cross(float3(bz.x,value.z,bz.y),pose.a));
 pose.c=cross(pose.a,pose.b);
 pose.o=float3(p.focus.x,value.x-p.eye,p.distance);
}

// Visual zoom changes the sampled footprint in this prototype. Navigation
// always uses the physical waterline at a fixed scale, including at map LOD.
kernel void solvePose(constant Params& p [[buffer(0)]],device Pose* poses [[buffer(1)]],
 device float4& sample [[buffer(6)]],texture2d_array<half> d [[texture(0)]]){
 float unit=.699f*(p.stow.z/1.25f);
 integratePose(p,poses[1],d,unit,p.track*unit+float2(0,42));
 if(p.scale==unit)poses[0]=poses[1];
 else integratePose(p,poses[0],d,p.scale,p.cam+p.focus);
 if(p.drydock){
   float2 f=float2(cos(p.yaw),sin(p.yaw));
   poses[0].a=float3(f.x,0,f.y);poses[0].b=float3(0,1,0);poses[0].c=float3(-f.y,0,f.x);
   poses[0].o=float3(p.focus.x,-p.eye,p.distance);
 }
 float hit=poses[1].slam;
 float pressure=poses[1].encounter.x;
 float depth=smoothstep(.24,1.78,poses[1].keel);
 float closing=smoothstep(.44,3.4,poses[1].entry);
 float loss=(.36*hit+.44*pressure+.2*closing*depth);
 sample=float4(smoothstep(.055,.89,loss),depth,closing,poses[1].rate.z);
}

kernel void escortPose(constant Params& p [[buffer(0)]],device Pose& pose [[buffer(1)]],
 texture2d_array<half> d [[texture(0)]]){
 integratePose(p,pose,d,p.scale,p.cam+p.focus);
}
