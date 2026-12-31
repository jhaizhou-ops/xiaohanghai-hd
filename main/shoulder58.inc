// A paired pressure front on the wet line, in the pilot's moving water grid.
// Each ship owns a pair of 256-station banks per side. X is the rail in
// plan, Y is the outboard crest, Z is the load and W is entrained air.
constant int sideBase58=dropBase+2*dropN*dropStride;
#include "wakeForm75.inc"
// How much water a hull of this form shoves aside.
inline float hullWake45(uint h){return .54+.83*wakeForm75[h].x;}
inline float4 atSide58(device const float4 *row,float x){
   float u=clamp((x+17.)*(255.f/35.f),0.f,254.999f);
   int j=int(u);
   return mix(row[j],row[j+1],fract(u));
}
inline void carry58(constant Params& p,device const Pose& q,device float4 *marks,
                   uint i,float x,float side,float level,float vertical,float wash){
   uint bank=p.frame&1;
   device float4 *dst=marks+sideBase58+bank*512;
   float advance=max(0.f,p.speed);
   float dt=min(.067f,p.dt/.82);
   float speed=clamp(advance/12.8,0.f,1.22f);
   float steer=clamp(p.rudder*side,-.35f,.35f);
   float heel=clamp(-side*q.c.y,-.4f,.4f);
   float wet=clamp(level,-2.9f,4.3f);
   float tip=hullRange(wet,p).y;
   float dist=max(0.f,tip-x);
   float beam=sectionWidth(min(x,tip),wet,p);
   float2 across=float2(-sin(p.yaw),cos(p.yaw));
   float2 root=q.a.xz*x+q.b.xz*wet+q.c.xz*(side*beam)+(q.o.xz-p.focus)/p.scale;
   float rail=max(.02f,side*dot(root,across));
   float flare=clamp((sectionWidth(min(x,tip)-.86,wet,p)-beam)*1.16f,0.f,1.f);
   float full=smoothstep(1.36,4.32,halfBeam(3.,p));
   float strength=mix(.66,1.13,full)*(.88+.12*hullWake45(p.hull));
   float sub=smoothstep(-2.65,-.35,level);
   float head=smoothstep(.08,2.6,advance);
   float thrust=(.73*speed+.27*speed*speed+.165*displacementBand(advance))*head;
   float entry=saturate(.29*vertical+.43*wash+.37*q.slam);
   float contact=saturate(sub+.16*wash);
   float drive=thrust*strength*contact*clamp(1.+.64*heel-.61*steer,.56,1.44);
   float source=drive*(.84+.38*flare+.36*entry+.22*q.encounter.x);
   float slope=mix(.17,.285,full)*(.66+.43*speed);
   // Stay on the flared shoulder before leaving the hull tangent. From
   // there the crest advances independently as the stern tapers away.
   float start=.205+.90*smoothstep(.25,5.,dist);
   float breadth=mix(rail,max(rail,halfBeam(3.,p)),smoothstep(9.,19.,dist));
   float target=breadth+(start+slope*max(0.f,dist-4.))*(1.-.87*steer+.12*heel);
   float4 prev=float4(rail,target,source,.46*source);
   // Outside parcels travel farther around a turn. Advance the pressure
   // and air banks at the speed of this waterline, not the centreline.
   float transit=max(0.f,p.travel/p.scale);
   float travel=(.87*transit+.34)*dt*clamp(1.-steer*rail/max(transit,3.f),.78,1.22);
   if(p.frame && x+travel<17.99){
      auto prior=marks+sideBase58+(1-bank)*512+(side>0.?256:0);
      prev=atSide58(prior,x+travel);
   }
   // The old front keeps its lateral momentum as the ship rotates.
   float2 current=p.move;
   float bend=side*(dot(current,across)+dt*x*p.rudder);
   float release=smoothstep(4.,12.,dist);
   float predict=prev.y+slope*travel-clamp(bend,-.35,.35);
   // Relax in seconds. A per-frame blend pins the front to the hull
   // on high-refresh displays and drops its momentum through the waist.
   float crest=mix(predict,target,1.-exp(-dt*mix(19.,1.31,release)));
   crest=clamp(crest,max(rail+.22,target-1.65),target+1.65);
   float replenish=1.-smoothstep(3.7,9.5,dist);
   float quarter=smoothstep(12.,24.,dist);
   float transport=prev.z*exp(-dt*(.15+.16*quarter+.39*(1.-head)));
   float load=mix(transport,source,1.-exp(-dt*(.27*(1.-.78*quarter)+replenish*14.)));
   load=max(load,drive*(.28*(1.-quarter)+.61*replenish));
   float air=max(.0f,prev.w*exp(-dt*(.28+.31*quarter)));
   air=mix(air,load*(.58+.68*entry+.27*flare),1.-exp(-dt*(.35+6.85*replenish)));
   // A wet shoulder squeezes an incoming swell before the flare tapers.
   // A separate air time constant leaves a brief, aerated return on
   // release. Neither response feeds back into the wave-height solver.
   float amid=smoothstep(3.5,10.,dist)*(1.-smoothstep(20.,31.,dist));
   float wetSide=amid*sub*smoothstep(3.2,9.,advance)*(1.-.88*p.orbit.w);
   float hit=smoothstep(-.37,2.55,vertical+.74*wash);
   float heelLoad=clamp(.96-.69*steer+.59*heel,.61,1.29);
   float demand=mix(load,drive*heelLoad*(.78+.63*hit+.13*wash),.31);
   load+=wetSide*(demand-load)*(1.-exp(-dt*1.62));
   float releaseAir=mix(air,load*(.39+.45*hit+.39*wash),.66);
   air+=wetSide*(releaseAir-air)*(1.-exp(-dt*1.17));
   if(advance<.04){load=0;air=0;}
   dst[i]=float4(rail,crest,min(load,1.72f),min(air,1.45f));
}
