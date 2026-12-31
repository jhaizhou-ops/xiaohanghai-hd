// Signed, damped wave equation in a ship-centred moving window. R = elevation,
// G = vertical velocity, B = aerated surface, A = entrained bubbles. A texel
// spans 0.25 hull units. Old waves remain in world coordinates through turns.
#include "loft.inc"
float caravelDeck(float x,uint hull){
 if(hull==7){float t=(x+2.8)/18.;return 1.93*t*t+.365*max(0.f,-12.-x)+(x< -8.8?5.74:3.55);}
 if(hull==8){float t=(x-.15)/18.;return .895*t*t+.155*max(0.f,-13.-x)+2.84;}
 if(hull==5){float t=(x-1.5)/18.;return .62*t*t+.15*max(0.f,-13.-x)+(x< -8.?5.65:x>10.7?4.52:3.64);}
 if(hull==6){float t=(x-.55)/18.;return 1.08*t*t+.188*max(0.f,-13.-x)+(x< -12.6?8.93:x< -7.6?6.93:x>9.2?7.45:4.70);}
 if(hull==4){float t=(x-1.)/18.;return .91*t*t+.16*max(0.f,-13.-x)+(x< -8.4?6.35:x>12.85?5.15:3.85);}
 if(hull==3){float t=(x-1.5)/18.;return .68*t*t+.142*max(0.f,-13.-x)+(x< -9.?4.66:2.92);}
 if(hull==2){float t=(x-1.5)/18.;return 2.86+.68*t*t+.142*max(0.f,-13.-x)+(x< -9.?1.8:0.);}
 float u=(x-2.)/18.;return 3.15+.82*u*u+.22*max(0.f,-12.f-x)+(x< -8.?2.4:0.);}
#include "hydro.inc"
float4 sampleTrail(texture2d<half> wake,float2 pos){
 return float4(wake.sample(lin,pos/192.+.5,level(0)));
}
float4 localTrail(texture2d<half> wake,float2 pos,constant Params& p){
 return sampleTrail(wake,pos*p.wing.z+p.wing.xy)/float4(p.wing.zz,1,1);
}
// Displacement at slow headway precedes planing-speed spray. Blend the
// two regimes in water-relative units, including the coast down to rest.
float displacementBand(float speed){
 return smoothstep(.07,3.6,speed)*(1.-smoothstep(4.2,10.2,speed));
}
#include "roller.inc"
kernel void wakeStep(constant Params& p [[buffer(0)]],device const Pose& pose [[buffer(1)]],
 texture2d<half> prior [[texture(0)]],texture2d<half,access::write> out [[texture(1)]],
 device const float4* states [[buffer(4)]],texture2d<half> grain [[texture(2)]],uint2 k [[thread_position_in_grid]]){
 float2 st=(float2(k)+.5)/768, at=(st-.5)*192.;
 if(!p.frame){out.write(half4(0),k);return;}
 float time=p.t/.82,dt=min(.031f,p.dt/.82);
 float2 prev=st+p.move/192.;
 if(any(prev<.003)||any(prev>.997)){out.write(half4(0),k);return;}
 float2 f=float2(cos(p.yaw),sin(p.yaw)),r=float2(-f.y,f.x);
 float x=dot(at,f), y=dot(at,r), s=abs(y);
 float4 state=float4(prior.sample(lin,prev,level(0)));
 float l=prior.sample(lin,prev,level(0),int2(-1,0)).x;
 float h=prior.sample(lin,prev,level(0),int2(1,0)).x;
 float d=prior.sample(lin,prev,level(0),int2(0,-1)).x;
 float u=prior.sample(lin,prev,level(0),int2(0,1)).x;
 // Outside the forcing footprint, dry tiles beyond the propagating
 // disturbance need no turbulence or foam reads. The padded stencil keeps
 // the wave front and the historic wake alive even under a course change.
 float forcing=0,entrain=0,eddy=0;
 float2 drift=0;
 // Deposit all bow and stern impulses in the same world-space stencil.
 // Overlapping wakes superpose before the next propagation step.
 for(int j=0;j<int(p.wing.w);j++){
   float4 a=p.escorts[j];
   float2 off=(at-a.xy)/p.vesselSize[j];
   float X=dot(off,a.zw),Z=abs(dot(off,float2(-a.w,a.z)));
   if(abs(X)>23. || Z>11.)continue;
   uint outfit=(p.escortHulls>>(6*j))&63u;
   float gap=Z-halfBeam(X,outfit)-.67;
   float entry=foreWater(outfit)-1.15;
   float speed=saturate(p.vesselSpeed[j]/16.);
   float fore=exp(-.099*(X-entry)*(X-entry)-.91*gap*gap);
   float aft=exp(-.19*(X+16.6)*(X+16.6)-.19*(Z-2.3)*(Z-2.3));
   float cut=sign(dot(off,float2(-a.w,a.z)));
   float ribbon=exp(-1.06*(Z-2.71)*(Z-2.71)-.16*(X+15.5)*(X+15.5));
   float crossing=saturate(state.w+.32*state.z);
   drift+=speed*float2(-a.w,a.z)*cut*(3.9*fore+4.2*ribbon);
   // An escort breaking an older wake entrains its residual bubbles.
   eddy+=speed*ribbon*(.44+.35*crossing);
   entrain+=speed*speed*(.43*ribbon+crossing*(.54*fore+.31*aft));
   float side=exp(-1.6*gap*gap)*(1.-smoothstep(13.,18.,abs(X)));
   float k=speed*speed*p.vesselSize[j];
   forcing+=k*(23.*fore+10.*aft-5.1*side);
   entrain=max(entrain,speed*(.83*fore+.68*aft+.24*side));
   eddy=max(eddy,speed*(.34*fore+.87*aft+.19*side));
 }
 if(entrain<.00001 && (s>21. || abs(x)>32.) && (abs(l)+abs(h)+abs(d)+abs(u)+dot(abs(state),float4(1.)))<.000001){
    out.write(half4(0),k);return;
 }
 float lap=(l+h+d+u-4.*state.x)*16.;
 float2 grad=float2(h-l,u-d)*2.;
 float edge=smoothstep(.405,.49,max(abs(prev.x-.5),abs(prev.y-.5)));
 // Model-space speed, independent of camera LOD and throttle setting.
 float speed=clamp(p.speed/15.f,0.f,1.26f);
 float kinetic=speed*speed;
 // Shorter forcing time at high speed requires a further factor of speed.
 float slow=displacementBand(p.speed);
 // Stronger displacement at the shoulders of a laden galleon. Keep
 // gravity-wave energy independent of the amount of visible foam.
 float loading=saturate((p.load-.60)*2.63);
 float pressure=(.058*speed+1.13*kinetic*speed+.049*slow)*(p.hull==8?.69:p.hull==7?.92:p.hull==5?.90:p.hull==6?1.11:p.hull==3?.79:p.hull==4?.96:p.hull==2?.75:p.hull==1?.83:1.+.21*loading);
 float aeration=.169*speed+.709*kinetic+.151*slow;
 float tip=foreWater(p.hull);
 float trailX=postLine[p.hull].x;
 float hull=s-halfBeam(x,p.hull);
 // Compute the contact sample once per wet cell. Reuse it for the
 // source, return flow and impact rather than fetching two sets of ribs.
 float separation=0,splash=0,jet=0;
 if(x>7.86 && x<18.3 && s<12.){
   float atBow=bowStation(x,pose.keel,p.hull);
   float4 foot=ribAt(states+(12+2*(1-(p.frame&1)))*ribs,atBow,y);
   float weight=smoothstep(7.95,9.4,x)*(1.-smoothstep(17.8,18.3,atBow));
   float outside=s-abs(dot(foot.xy,r));
   hull=mix(hull,outside,weight);
   separation=foot.w*weight;
   if(x<18.26 && s<11.){
     float4 a=ribAt(states+(1-(p.frame&1))*2*ribs,atBow,y);
     float dr=outside-1.08*reachOf(a)*(.70+.29*saturate(foot.w)+.08*a.w);
     splash=a.w*exp(-3.85*dr*dr);
     jet=splash-.62*a.w*exp(-3.14*(dr+.73)*(dr+.73));
   }
 }
 // Pulse from the forefoot enters the real surface solver. A heeled
 // hull pushes down on the immersed shoulder and opens a hollow behind.
 float sideLift=0.;
 if(s<12. && x>trailX-1. && x<tip && hull> -2.){
    float arm=saturate(-pose.c.y*sign(y)*3.5+.53);
    float aft=tip-x;
    float streak=hull-.47-.145*aft;
    float shelf=exp(-.42*streak*streak);
    float trough=streak-2.23;
    float transfer=smoothstep(.3,4.9,aft)*(1.-smoothstep(8.,20.,aft));
    float kick=clamp(-pose.rate.y*.86+pose.encounter.x*.92,-.38,1.13);
    float foreBand=transfer*(.66+.58*arm)*(.29*speed+.71*kinetic);
    sideLift=foreBand*(shelf*(.72+.31*kick)-.53*exp(-.54*trough*trough));
    drift+=foreBand*r*sign(y)*(2.76*shelf-.7);
 }
 float inside=(1-smoothstep(-1.,.48,hull))*smoothstep(trailX,trailX+1.,x)*(1.-smoothstep(tip-.87,tip,x));
 float2 noise=float2(grain.sample(tile,(at+p.track)/21.+float2(.013,.007)*time,level(1)).xy)-.5;
 float shoulder=exp(-.15*(x-tip+1.54)*(x-tip+1.54));
 float stern=exp(-.33*(x-trailX+.36)*(x-trailX+.36));
 float normal=exp(-.79*(hull-.74)*(hull-.74));
 float turn=clamp(-p.rudder*sign(y)*.76,-.31,.31);
 float beat=.84+.39*pose.ripple+.64*pose.slam+.058*sin(time*4.+noise.x*7.);
 float buriedBow=smoothstep(-1.75,-.13,pose.keel);
 beat*=mix(.43,1.,buriedBow)+.62*pose.encounter.x;
 // When the ship is creeping along, displaced water dominates the
 // speed-driven breaking crest. Keep the old unbroken pressure response.
 float gentle=1.-smoothstep(3.6,5.9,p.speed);
 beat=mix(beat,.93+.26*pose.ripple+.65*pose.slam+.105*sin(time*4.+noise.x*7.),gentle);
 float drive=pressure*(1.+turn)*mix(1.,beat,max(gentle,smoothstep(4.,14.,x)));
 // A pressure ridge moves water out of the way; its outer trough and
 // turbulent return carry older air aft, separate from fresh breaking foam.
 float wedge=exp(-1.94*(hull-.31)*(hull-.31));
 float push=normal*(shoulder*.83+stern*.58)*drive+
             separation*wedge*shoulder*(.22+.87*speed);
 drift+=r*sign(y)*separation*(4.12*wedge+1.23*normal)*smoothstep(8.,13.,x);
 // Material that turned around the stern converges toward the
 // centreline. Alternating, opposite-sense vortices follow the rudder.
 float boil=0;
 if(x<trailX+5. && x>trailX-21. && s<9.){
    float run=trailX-x;
    float quarter=smoothstep(-5.,.8,run)*(1.-smoothstep(7.,21.,run));
    float yy=y+clamp(p.rudder,-.3f,.3f)*(.91+.51*run);
    float sweep=p.distanceRun*.77-.73*run;
    float spiral=sin(sweep+.46*noise.x);
    float core=yy-1.05*spiral;
    float lane=abs(core)-2.45+.41*sin(sweep*1.9);
    float swirl=exp(-.43*lane*lane)*quarter;
    float influx=exp(-.127*yy*yy)*quarter;
    float thrust=speed*(.72+.54*speed);
    drift+=thrust*(r*(-1.42*yy*influx+2.75*swirl*cos(sweep))+
                   f*(1.87*lane*swirl-.71*influx));
    boil=swirl*thrust*(.56+.62*noise.x);
    jet+=thrust*quarter*(.24*influx-.21*swirl+.062*spiral);
    eddy=max(eddy,boil*.62);
 }
 float suck=pressure*exp(-.24*(hull-.66)*(hull-.66))*
    (.29*exp(-.054*(x-9.)*(x-9.))+.4*exp(-.21*(x+12.6)*(x+12.6)));
 float osc=sin(time*4.6+1.2*sin(time*2.13));
 float lift=pressure*(.76+.46*osc)*exp(-.089*y*y)*(exp(-.43*(x+19.)*(x+19.))-.99*exp(-.43*(x+16.)*(x+16.)));
 // Alternate bow and shoulder wave trains with enough separation to read
 // the dark trough before the next ridge, even in a following view.
 float quarter=exp(-.27*(s-4.)*(s-4.))*pressure*
    (.63*exp(-.45*(x+9.)*(x+9.))-.61*exp(-.46*(x+5.4)*(x+5.4)));
 // Courant number <= 0.51. Force a moving crest/trough pair and let it
 // propagate freely. In the old version a wake mask was added to colour.
 // Impact of the previous lip returns a pressure pulse and bubbles to the
 // time-dependent wake, independent of the camera and the visible mesh.
 // The pressure bank travels with the hull. Deposit a breaking ridge
 // and an inboard trough into the world-space, persistent wake.
 if(x> -14. && x<16. && abs(hull-1.7)<4.){
    float4 front=rushAt(states+(8+2*(1-(p.frame&1)))*ribs,x,y);
    float lane=hull-(.78+.082*(16.-x)+noise.x*.84);
    float band=exp(-1.07*lane*lane)*smoothstep(-14.,-8.,x)*(1.-smoothstep(12.,16.,x));
    jet+=front.x*(1.25*band-.51*exp(-1.61*(lane+.96)*(lane+.96))*smoothstep(-14.,-8.,x)*(1.-smoothstep(12.,16.,x)));
    splash=max(splash,front.y*band*(1.01+.94*noise.y));
    eddy=max(eddy,front.y*band);
    drift+=r*sign(y)*front.x*band*3.73;
    if(front.z+front.w>.005){
       // The falling jet hits farther out than the attached ridge.
       // Spread the impulse over a trough / crest pair so it displaces
       // water rather than leaving a permanent mound behind the bow.
       float apron=smoothstep(-10.,-.5,x)*(1.-smoothstep(14.,16.,x));
       float outfall=lane-1.62-.67*front.w+.46*noise.y;
       float ring=exp(-1.18*outfall*outfall)*apron;
       float down=front.w*(1.-.57*front.z);
       jet+=.81*front.z*band+1.52*down*(ring-.9*apron*exp(-1.47*(outfall+1.04)*(outfall+1.04)));
       float foam=down*ring;
       splash=max(splash,foam*(.92+.84*noise.x+.76*noise.y));
       eddy=max(eddy,foam);
       drift+=sign(y)*r*(2.85*front.z*band+4.16*foam);
    }
 }
 float rate=state.y+dt*(16.4*lap+21.8*(push-suck+(.403+.39*noise.y)*sideLift)+10.8*lift-2.75*state.x+10.6*quarter+17.*jet+forcing);
 rate*=exp(-dt*(.50+edge*19.+inside*6.8));
 float elev=(state.x+rate*dt)*exp(-dt*(edge*10.+inside*1.8));
 if(abs(elev)>1.33){elev=clamp(elev,-1.33f,1.33f);rate*=.45;}
 float2 shear=drift+noise*3.9+sign(y)*r*normal*(shoulder+stern)*3.3;
 shear+=sign(y)*r*(.83+.65*osc)*pressure*exp(-.054*(x+19.)*(x+19.));
 float2 back=prev-dt*(shear-1.4*grad)/192.;
 float fresh=prior.sample(lin,back,level(0)).z;
 float buried=prior.sample(lin,prev-(noise*2.6+.48*drift-grad)*dt/192.,level(0)).w;
 float fracture=smoothstep(.14,.47,length(grad)+.092*max(0.f,rate))*smoothstep(-.07,.31,elev);
 float jets=abs(y)-2.56+.48*osc+noise.y;
 float wash=exp(-.174*(x+17.1)*(x+17.1))*aeration*(.21*exp(-.09*y*y)+.71*exp(-.86*jets*jets));
 float slip=normal*(1.-smoothstep(15.,18.,abs(x)))*aeration*(.43+.48*smoothstep(2.,13.,x));
 float peel=exp(-2.4*(hull-1.67)*(hull-1.67))*separation;
 eddy=max(eddy,peel*.76);
 eddy+=.11*slip*max(0.f,1.+noise.x);
 float birth=saturate(.56*push+.26*slip+.45*wash+.58*fracture+.33*boil+.44*noise.x*aeration);
 birth*=saturate(2.5*(push+slip+wash+fracture+.35*boil));
 // The stem rolls up a narrow sheet even before the crest breaks.
 float lip=exp(-1.34*(hull-1.01)*(hull-1.01))*shoulder;
 float rippleSource=smoothstep(.1,3.55,p.speed)*(1.-smoothstep(6.7,11.3,p.speed));
 float lipCharge=(.77+.031*p.speed+.026*gentle)*rippleSource;
 birth=max(birth,lip*lipCharge*(1.+.58*noise.y)*beat);
 birth=max(birth,slow*(.47*slip+1.52*wash));
 // A broken curl of foam peels away from the forefoot and advects aft.
 if(x>2. && x<18.6 && s<12. && rippleSource>0.){
    float aft=max(0.f,tip+.5-x);
    float lateral=s-(.42+1.3*sqrt(aft)+.18*aft+.47*noise.y);
    float pulse=rippleSource*smoothstep(.04,1.9,aft)*(1.-smoothstep(3.,14.,aft));
    float crest=exp(-3.75*lateral*lateral);
    birth=max(birth,pulse*crest*(.29+.027*p.speed+.48*noise.x+.11*osc));
 }
 birth=max(birth,entrain*(.86+.66*noise.y));
 fresh=max(saturate(max(birth,splash*(.84+.75*noise.x))),fresh*exp(-dt*(.624+.62*noise.y+edge*8.)));
 buried=max(buried,saturate(eddy));
 buried=max(max(wash,slip*.48),min(1.f,buried*exp(-dt*(.285+edge*7.))+fresh*dt*.83));
 out.write(half4(float4(elev,rate,fresh,buried)),k);
}
// Add the shorter dispersive ridges shed by the two quarters to the
// long-wave solution, never feeding this shading detail back into the PDE.
kernel void resolveWake(constant Params& p [[buffer(0)]],constant float4 *path [[buffer(1)]],
 texture2d<half,access::read> layer [[texture(0)]],texture2d<half,access::write> output [[texture(1)]],
 texture2d<half> noise [[texture(2)]],uint2 k [[thread_position_in_grid]]){
 float2 point=(float2(k)+.5)*.25-96.;
 float4 w=float4(layer.read(k));
 float d2=1e5,age=0,speed=0;
 if(length_squared(point)<91.*91. && all(point>p.wakeBounds.xy) && all(point<p.wakeBounds.zw)){
   // Clamped projection onto a piecewise linear measured path.
   for(int i=0;i<30;i++){
     float4 a=path[i],b=path[i+1];
     float2 seg=b.xy-a.xy,q=point-a.xy;
     float l2=dot(seg,seg);
     float u=saturate(dot(q,seg)/max(.00001,l2));
     float2 offset=q-u*seg;
     float rr=dot(offset,offset);
     if(rr<d2&&l2>.00001){
       age=mix(a.z,b.z,u);speed=mix(a.w,b.w,u);d2=rr;
     }
   }
   if(d2<1024 && age>.002){
     float ratio=clamp(speed/14.4,0.f,1.25f);
     float slow=displacementBand(speed);
     float pressure=.177*slow+powr(ratio,1.67f)+.19*smoothstep(.23,.58,ratio)*(1.-smoothstep(.68,1.04,ratio));
     float2 n=float2(noise.sample(tile,(point+p.track)/16.+p.t*.013,level(.73)).xy)-.493;
     float d=sqrt(d2);
     float spread=mix(.28+.275*speed,2.24+.103*speed,smoothstep(4.,10.,speed));
     float arc=d-(3.45+age*spread);
     float2 shear=float2(noise.sample(tile,(point+p.track)/33.+p.t*float2(.024,.011),level(.7)).rg)-.5;
     float phase=arc+n.x*1.79+2.5*shear.x+.28*sin(age*4.2);
     float spreadBand=.81+.48*sin(1.89*age+3.*n.y)+.78*shear.y;
     float steep=smoothstep(.0,.33,age)*(1.-smoothstep(2.3+.09*speed+slow,4.+.107*speed+slow,age))*pressure;
     float atten=steep*exp(-age*.265);
     float front=exp(-phase*phase*.37);
     float back=exp(-powr(abs(phase+2.07+.35*shear.x),2.f)*.46);
     float after=exp(-powr(abs(phase+4.26+.84*n.y),2.f)*.72);
     float sea=atten*(front-.62*back+.32*after)*(.83+.34*n.y);
     w.x+=.58*sea;
     w.y+=atten*phase*front*.47;
     float breaks=saturate(front*(.39+n.x*1.57+n.y*.85)*spreadBand+.099*after);
     w.z=max(w.z,breaks*atten*(.91+.17*pressure));
     w.w=max(w.w,atten*(.55*back+.51*front));
     // Two narrow eddies shed at the quarters. Preserve release speed when
     // braking. Stretch fine foam into filaments along each receding tip.
     float seam=smoothstep(.1,3.64,speed)*(1.-smoothstep(7.,12.,speed));
     float lace=seam*smoothstep(.0,.39,age)*(1.-smoothstep(1.25,5.3,age));
     float strand=exp(-.96*phase*phase);
     float trail=lace*(.505+.025*speed)*(.94+1.46*n.x+1.32*shear.y);
     w.z=max(w.z,saturate(trail*(strand+.29*after)));
     w.w=max(w.w,lace*(.27*front+.16*back+.105*after));
     float crossWave=cos(6.07*age+.092*d*d+.42*n.x);
     w.x+=.132*atten*crossWave*exp(-.036*d*d);
   }
 }
 // Advect broken quarter waves along each measured escort path. The
 // source stencil already holds displaced water and surviving bubbles.
 for(int j=0;j<int(p.wing.w);j++){
   constant float4* history=path+31+16*j;
   float4 clip=history[0];
   if(any(point<clip.xy)||any(point>clip.zw))continue;
   float nearest=290.,lag=0.,release=0.;
   for(int i=1;i<15;i++){
      float4 a=history[i],b=history[i+1];
      float2 segment=b.xy-a.xy,r=point-a.xy;
      float u=saturate(dot(r,segment)/max(.00001f,dot(segment,segment)));
      float error=length_squared(r-u*segment);
      if(error<nearest){
         nearest=error;
         lag=mix(a.z,b.z,u);
         release=mix(a.w,b.w,u);
      }
   }
   float factor=p.vesselSize[j];
   float amp=smoothstep(0.,.23,lag)*(1.-smoothstep(1.5,2.96,lag))*smoothstep(.4,11.,release);
   if(amp<.002)continue;
   float2 speck=float2(noise.sample(tile,(point+p.track)*.121+float2(.028,-.012)*p.t,level(.77)).rg)-.5;
   float lane=sqrt(nearest)-factor*(2.66+lag*(1.9+.135*release))+.99*speck.x;
   float ridged=exp(-.71*lane*lane);
   float trough=exp(-.58*(lane+1.61)*(lane+1.61));
   float crest=amp*exp(-.39*lag);
   float crossing=saturate(w.w+.42*w.z);
   w.x+=.38*factor*crest*(ridged-.62*trough);
   w.z=max(w.z,crest*ridged*saturate(.61+.97*speck.x+.88*speck.y+.28*crossing));
   w.w=max(w.w,crest*(.37*ridged+.29*trough));
 }
 output.write(half4(w),k);
}

#include "canvas.inc"
#include "wash.inc"
#include "ports.inc"
#include "crew.inc"
#include "surface.inc"
#include "repairs.inc"
#include "livery.inc"

struct HullPoint {packed_float3 pos;uint shade;float2 uv;};
struct HullV {float4 screen [[position]];float3 local,rel,rgb;float2 uv;uint kind [[flat]];half3 soft;};
#include "pennant.inc"
#include "caravel.inc"
#include "insignia.inc"
// Use the ocean's actual sun for the shadow atlas and all materials.
float3 lightSpace(float3 pos,float3 L){
 float3 X=normalize(cross(L,float3(0,1,0)));
 float3 Y=cross(X,L);
 float3 P=pos-float3(0,14,0);
 return float3(dot(P,X)/30,dot(P,Y)/31,.5-dot(P,L)/170);
}
HullV object(HullPoint h,constant Params& p,device const Pose& q,device const ClothNode *cloth,device const float4* marks,device const Bone* crew){
 if(p.hull && (h.shade>>28)<13)return caravelObject(h,p,q,marks);
 float3 P=h.pos;
 uint m=(h.shade>>24)&15,joint=h.shade>>28;
 float2 v=h.uv;half3 pleat=0;
 if(joint>=13){
    uint index=uint(floor(v.x))*joints+uint(round(fract(v.x)*32.));
    Bone B=crew[index];
    if(p.scale>1.6 || m==10)P=tailor(P,index/joints,index%joints,m,p);
    float3 n=boneNormal(v.y);
    float3 N=normalize(n.x*B.x+n.y*normalize(B.y)+n.z*B.z);
    float3 point=worldAt(B,P.x,P.y,P.z);
    float3 R=q.a*point.x+q.b*point.y+q.c*point.z;
    float3 color=float3((h.shade>>16)&255,(h.shade>>8)&255,h.shade&255)/255.;
    return {float4(0),point,R,color,P.xy,32+m,half3(q.a*N.x+q.b*N.y+q.c*N.z)};
 }
 if(joint>=10&&joint<=12){
   int number=int(v.x);
   if(v.y<.5)P=stow(P,mountOrigin[number],marks[portBase+number].x,joint);
   m+=16;
 }
 if(m==15){
   P+=cloth[lineStart+int(v.y)*13+int(v.x)].pos.xyz;
   m=3;
 }
 if(m==4||m==6||m==11||m==12){
   int piece=joint==1?(P.y>20.?1:0):joint==2?(P.y>32.6?4:P.y>22.?3:2):joint==3?5:6;
   if(m==12){
     float loose=v.y-1.;
     P.x+=loose*(.085*p.flow.x+.054*sin(7.1*p.t+v.x*43.));
     P.z+=loose*(.096*p.flow.y+.063*cos(5.3*p.t+v.x*53.));
     P.y+=loose*.035*sin(10.*p.t+70.*v.x);
     v.y=1.;m=11;
   }
   float set=exposed(piece,p);
   float2 size=sizesOfCloth[piece];
   bool roll=v.y<0.;
   float run=roll?0.:v.y;
   float u=v.x;
   TakeUp wrap=takeUp(u,1.-set,size.y,roll?-1.-v.y:0.,float3(0,-1,0),float3(1,0,0));
   pleat=half3(float3(u,roll?-1.-v.y:-run-.01,wrap.radial));
   if(roll)P.y-=.024*v.y;
   else{
     P+=squareShift(piece,v,set)+clothOffset(cloth,piece,v)*set;
     P.x+=.096*(1.-set)*sin(3.141593*run)*sin(run*21.+.7*sin(u*21.));
     P.y-=(1.-set)*run*(1.-run)*(.18-.18*cos(37.69911*u));
   }
   P+=wrap.offset*(1.-smoothstep(0.,.32,run));
   v.y=roll?wrap.feed:1.-set+run*set;
   if(m==11)m=0;
   else if(piece==0 || piece==2)m+=64;
 }
 if(joint>0&&joint<=4){
   float x=joint==1?9.25:joint==2?-.58:joint==3?-10.92:23.42;
   float angle=joint==1?p.brace.x:joint==2?p.brace.y:joint==3?p.brace.z:.74*p.brace.x;
   P.xz=float2(x,0)+swing(P.xz-float2(x,0),angle);
 }
 if(m==5||m==14){
   int piece=joint==5?7:joint+1;
   int i=(piece-7)*3;
   float set=exposed(piece,p);
   float3 a=triAnchors[i],b=triAnchors[i+1],c=triAnchors[i+2];
   SailPoint sheet=triangularFurl(P,v,a,b,c,set);
   pleat=sheet.layer;
   P=sheet.pos;
   if(v.y>=0.){
      float3 pattern=float3(.64*sin(v.x*3.141593),0,.97*(1.-.76*v.x))*sin(v.y*3.141593);
      P+=pattern*(triangleDrop(set)-1.)+clothOffset(cloth,piece,v)*triangleDrop(set);
   }
   v=sheet.tex;
   if(m==14)m=0;
   else if(piece==7)m=69;
 }
 if(joint==5||joint==7){
   float pivot=joint==5?-10.92:-16.05;
   P.xz=float2(pivot,0)+swing(P.xz-float2(pivot,0),-.62*p.brace.z);
 }
 if(joint==6)P=turnRudder(P,-p.brace.w,p.hull);
 if(m==7||m==8){
   int panel=P.y<18.?(P.z<0?14:15):P.x>3.?11:P.x< -6.?13:12;
   float span=panel==12?5.25:panel==11?4.05:panel==13?2.71:1.96;
   float height=panel==12?1.39:panel==11?1.08:panel==13?.95:.97;
   float reach=span*v.x*(1.-.13*(1.-abs(2.*v.y-1.))*powr(v.x,3.f));
   float3 top=P+float3(reach,height*v.y+.27*v.x-.16*sin(v.x*6.3),-.35*sin(v.x*7.3));
   float3 off=clothOffset(cloth,panel,v);
   float2 ripple=float2(1.62*off.z,2.8*off.y+sin(p.t*9.-6.*v.x));
   P=flyClear(top,v,span,height,panel>=14?.83:.58,.13,ripple,p);
 }
 float3 color=float3((h.shade>>16)&255,(h.shade>>8)&255,h.shade&255)/255.;
 uint pigment=h.shade&0xffffff;
 if(P.y>4.4 && P.y<12. && !joint && (pigment==0xc99e5f || pigment==0xa7824a || pigment==0x194654) && m==0)m=13;
 color=paint(m,pigment,color,p.outfit);
 if(joint==11 && m==29){m=16;color=mix(float3(.36,.173,.109),color,.52);}
 if(P.y>9. && joint<10 && m!=7 && m!=8)P=loadedRig(P,p);
 float3 R=q.a*P.x+q.b*P.y+q.c*P.z;
 return {float4(0),P,R,color,v,m,pleat};
}
// The quay observer can pass less than ten units from a skiff.
// Hull, waterfront, water and spray must have the same depth transform.
float nearDepth(constant Params& p){return p.chart.w>2.5f ? 2.5f*p.chart.z : 10.f;}
float4 projectHull(float3 P,constant Params& p){
 return float4(2*focal*P.x*p.height/p.width,(1-2*p.horizon)*P.z+2*focal*P.y,P.z-nearDepth(p),P.z);
}
#include "lantern.inc"
#define INPUT uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const HullPoint* h [[buffer(1)]],device const Pose& q [[buffer(2)]],device const ClothNode* cloth [[buffer(4)]],device const float4* marks [[buffer(7)]],device const Bone* crew [[buffer(8)]]
vertex HullV shipV(INPUT){
 HullV o=object(h[id],p,q,cloth,marks,crew);o.screen=projectHull(q.o+o.rel*p.scale,p);return o;
}
vertex HullV mirrorV(INPUT){
 HullV o=object(h[id],p,q,cloth,marks,crew);
 float3 pt=q.o+o.rel*p.scale;
 pt.y=-2*p.eye-pt.y;o.screen=projectHull(pt,p);return o;
}
vertex float4 castV(INPUT){return float4(lightSpace(object(h[id],p,q,cloth,marks,crew).rel,sunDir(p)),1.);}
fragment void castF(){}
float visibility(depth2d<float> sh,float3 P,float3 sun,float width){
 float3 clip=lightSpace(P,sun);
 float2 st=.5+clip.xy*float2(.5,-.5);
 if(any(st<0.)||any(st>1.)||clip.z>.998||clip.z<=0.)return 1.;
 constexpr sampler samp(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);
 float2 dx=width*float2(.83,.41)/2048.,dy=float2(-dx.y,dx.x);
 float z=clip.z-.0007;
 return .25*(sh.sample_compare(samp,st+dx,z)+sh.sample_compare(samp,st-dx,z)+sh.sample_compare(samp,st+dy,z)+sh.sample_compare(samp,st-dy,z));
}
float lineAt(float x,float halfWidth){
 float aa=max(.0002f,fwidth(x)*.61);
 return 1.-smoothstep(halfWidth-aa,halfWidth+aa,abs(x));
}
float3 illuminate(float3 albedo,float3 sky,float3 ocean,float up,float ao,float beam,float diffuse,float3 solar){
 float3 ambient=mix(ocean,sky,.16+.84*up);
 float3 energy=(.70*ambient+.101)*ao+solar*diffuse*beam;
 return sqrt(max(float3(0),albedo*albedo*energy));
}
// Slope-distorted at 720p. Preserve real light, sail markings and shadow,
 // omit subpixel threads, wet specular and wood relief in the reflection.
fragment half4 mirrorF(HullV in [[stage_in]],constant Params &p [[buffer(0)]],
 depth2d<float> sh [[texture(0)]],texture2d<half> lights [[texture(1)]],device const Pose& q [[buffer(1)]]){
 float3 world=q.o+p.scale*in.rel;
 float3 L=sunDir(p);
 Lighting E=incident(lights,p.cam+world.xz-L.xz*(world.y+p.eye)/L.y,p);
 float3 base=in.rgb;
 uint m=in.kind&15;
 if((in.kind&127u)>=68 && (in.kind&127u)<=70)base=sailInsignia(base,in.uv,p.identity,m,p.hull,in.kind>>7);
 if(m==7||m==8)base=p.hull>=7?eastPennant(in.uv,m):flagInsignia(in.uv,p.identity,m);
 float shade=visibility(sh,in.rel,L,2.);
 float cloth=float(m>=4&&m<=8);
 float energy=.22+.37*E.ambient+.18*cloth+E.sun*(.24+.46*shade);
 return half4(half3(shoulder(cabinLight(base*sqrt(energy)*(.79+.12*cloth),in.local,in.rgb,m,p))),1.h);
}
#include "europe.inc"
fragment half4 shipF(HullV in [[stage_in]],constant Params &p [[buffer(0)]],depth2d<float> sh [[texture(0)]],texture2d<half> lightMap [[texture(1)]],texture2d<half> noise [[texture(2)]],texture2d_array<half> d [[texture(3)]],texture3d<half> shelter [[texture(4)]],texture2d<half> skyView [[texture(5)]],texture2d<half> wake [[texture(6)]],texture2d_array<half> craft [[texture(7)]],device const Bone* crew [[buffer(8)]],device const float4* marks [[buffer(2)]],device const Pose& q [[buffer(1)]]){
 float3 D=cross(dfdx(in.rel),dfdy(in.rel));
 float3 N=D*rsqrt(max(dot(D,D),1.e-15f));
 float3 world=q.o+p.scale*in.rel;
 float3 V=normalize(-world);
 if(dot(N,V)<0)N=-N;
 float3 base=in.rgb;float2 v=in.uv;uint m=in.kind&127u;float3 P=in.local;
 if(p.drydock==2 && P.z<.79){
    float lower=p.hull==7?-.74:p.hull==8?.20:p.hull==5?-.48:p.hull==6?-1.72:p.hull==0?-1.52:p.hull==4?-.56:p.hull==3?.36:p.hull==2?.26:.82;
    float upper=p.hull==7?3.55:p.hull==8?2.84:p.hull==5?3.64:p.hull==6?4.70:p.hull==0?4.52:p.hull==4?3.85:p.hull==3?2.92:p.hull==2?2.86:3.15;
    float step=p.hull==7?5.74:p.hull==8?4.87:p.hull==5?5.65:p.hull==6?6.93:p.hull==0?6.12:p.hull==4?6.35:p.hull==1?5.55:4.66;
    float stop=p.hull==7?-8.8:p.hull==8?-7.85:p.hull==5?-8.:p.hull==6?-7.6:p.hull==0?-7.:p.hull==4?-8.4:p.hull==1?-8.:-9.;
    float end=p.hull==8?-12.15:p.hull==0||p.hull==6?-16.:-15.;
    float extent=(p.hull==7&&P.y<1.41)||(p.hull==6&&P.y<.46)||(p.hull==5&&P.y<1.58)||(p.hull==0&&P.y<.62)||(p.hull==4&&P.y<1.64)?12.:13.;
    if((abs(P.x)<extent && P.y>lower && P.y<upper) ||
       (P.x>end && P.x<stop && P.y>=upper && P.y<step)) discard_fragment();
 }
 bool course=m>=64;
 if(course)m-=64;
 bool actor=m>=32;
 if(actor)N=normalize(float3(in.soft));
 bool fitting=m>=16&&!actor;
 if(fitting)m-=16;
 float3 L=sunDir(p);
 float3 local=world+float3(0,p.eye,0);
 float2 xz=world.xz+p.cam;
 // Reproject the elevated sample down the sun ray onto the sea light map.
 Lighting E=incident(lightMap,xz-L.xz*local.y/L.y,p);
 float direct=E.sun;
 float light=visibility(sh,in.rel,L,(m>=4 && m<=6)?3.65:2.03);
 float beam=direct*light;
 float diffuse=saturate(dot(N,L));
 float3 col;
 float up=saturate(.5+.5*N.y);
 float3 sky=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient);
 float3 blue=mix(float3(.102,.367,.451),float3(.095,.182,.252),E.veil);
 float3 solar=sunlightColor(p)*float3(1.188,1.105,1.047);
 if(m==13){
    float2 fixedUV=P.xy+float2(.64,-.38)*P.z;
    float3 patina=float3(noise.sample(tile,fixedUV*.29).rgb);
    float3 axis=float3(dot(N,q.a),dot(N,q.b),dot(N,q.c));
    float cover=float(shelter.sample(lin,(P+axis*.22+float3(22,4,9))/float3(48,24,18),level(0)).x);
    float3 carved=gilded(base,P,N,V,L,sky,solar,E,beam,patina,cover);
    if(p.hull<7 && p.hull!=1)carved=yardCarving(carved,base,patina,p);
    carved=cabinLight(sceneLight(carved,p),P,base,m,p);
    carved=mix(carved,mist(p),1.-exp(-length(world)*(.001+.0016*E.veil+.005*p.climate.z)));
    return half4(half3(shoulder(carved)),1.h);
 }
 if(actor){
    uint part=m-32;
    float wrap=saturate((dot(N,L)+.38)/1.38);
    float3 ambient=mix(float3(.194,.156,.134),sky,up)*(.72+.23*E.ambient);
    float fill=saturate(.5+.5*dot(N,normalize(float3(-.48,.78,-.54))));
    ambient*=.69+.43*fill;
    float3 key=solar*beam*mix(diffuse,wrap,part==1?.72:.26);
    float3 tone=base*sqrt(max(.045f,ambient+key));
    if(p.scale<1.){
       tone+=sky*.045*(1.-saturate(abs(dot(N,V))));
       return half4(half3(shoulder(cabinLight(sceneLight(tone,p),P,base,m,p))),1.h);
    }
    float4 fabricSample=float4(craft.sample(aniso,v*float2(.81,1.45),3));
    if(part==0)tone*=.94+.32*(fabricSample.r-.5)+.14*(fabricSample.g-.32);
    if(part==2)tone*=.85+.28*float(craft.sample(aniso,v,0).r);
    float underHat=part==1?smoothstep(.135,.18,v.y)*(1.-smoothstep(.22,.31,v.y)):0.;
    tone*=1.-.34*underHat;
    if(part==1)tone*=mix(float3(.82,.74,.73),float3(1.09,1.03,.96),fill);
    if(part==0){
       float fold=sin(v.y*36.+v.x*19.+fabricSample.g*3.9);
       tone*=(.936+.125*fill)*(.99+.026*fold);
    }
    if(part==1){
       float blush=exp(-abs(v.y-.098)*39.)*smoothstep(.071,.105,v.x);
       tone=mix(tone,tone*float3(1.12,.87,.82),.57*blush);
    }
    tone+=float3(.032,.014,.006)*(part==1?1.:0.)*up;
    float rim=powr(1.-saturate(abs(dot(N,V))),3.f);
    float spec=powr(saturate(dot(N,normalize(V+L))),part==3?32.f:16.f);
    tone+=beam*solar*spec*(part==3?.52:part==2?.123:part==1?.058:.018);
    tone+=rim*sky*(part==4?.055:.09);
    if(part==1)tone+=float3(.083,.034,.016)*direct*(1.-wrap);

    return half4(half3(shoulder(cabinLight(sceneLight(tone,p),P,base,m,p))),1.h);
 }
 float3 waterN=float3(d.sample(tile,xz/sizes[1],1,level(.65)).xyz);
 float3 swell=float3(d.sample(tile,xz/sizes[0],0,level(.28)).xyz);
 float h=local.y-swell.y-waterN.y;
 float4 tide=contactLine(marks,P.x,P.z);
 if(fitting && !p.drydock){
   float2 base=xz-swell.xz;
   float waterHeight=float(d.sample(tile,base/sizes[0],0,level(0)).y)+float(d.sample(tile,base/sizes[1],1,level(0)).y)+float(d.sample(tile,base/sizes[2],2,level(0)).y);
   h=local.y-waterHeight-p.scale*localTrail(wake,(world.xz-p.focus)/p.scale,p).x;
   if(h<-.012*p.scale)discard_fragment();
 }
 if(p.drydock){h=25.;waterN=0;swell=0;tide=float4(-24,0,-24,0);}
 float wet=1.-smoothstep(-.12,1.22*p.scale,h);
 float caustic=saturate(.49+.72*waterN.y+1.45*waterN.x+.31*swell.z);
 float3 bounce=blue*(.41+.58*E.ambient+.51*caustic*direct);
 float3 salt=float3(noise.sample(tile,(P.xy+float2(.67*P.z,.28*P.z))/6.7).rgb);
 float3 grit=float3(noise.sample(tile,(P.xy+float2(P.z*.31,.21*P.z))/1.37).rgb);
 float dist=length(world);
 float3 localN=float3(dot(N,q.a),dot(N,q.b),dot(N,q.c));
 float obstruction=float(shelter.sample(lin,(P+localN*.31+float3(22,4,9))/float3(48,24,18),level(0)).x);
 float ao=clamp(1.07-1.26*obstruction,.36,1.)-.06*exp(-abs(P.y-4.55)*1.9);
 
 if(m>=4 && m<=8){
    // The bolts are cut in the plane of the cloth. A converging
    // triangle UV would make stitches and yarn swim toward the clew.
    bool canvas=m<=6;
    float3 bundle=float3(in.soft);
    bool wound=canvas && bundle.y>=-.0005;
    float2 material=v;
    if(m==5){
      uint j=in.kind>>7;
      float3 a=p.hull?cvCorner(j,p.hull,0):triAnchors[0];
      float3 b=p.hull?cvCorner(j,p.hull,1):triAnchors[1];
      float3 c=p.hull?cvCorner(j,p.hull,2):triAnchors[2];
      float k=clamp(dot(c-a,b-a)/dot(b-a,b-a),.24f,.75f);
      material.x=mix(v.x,k,v.y);
    }
    float4 clothTex=float4(craft.sample(aniso,material*float2(1.39,2.03),3));
    float yarnLuma=clothTex.r-.53;
    float sailWear=smoothstep(.24,.80,clothTex.g+.08*yarnLuma);
    float weave=sin(21.*material.x+4.*v.y)+.25*sin(132.*material.x+v.y*5.);
    float fullness=sin(v.x*3.14159)*sin(v.y*3.14159);
    float stripes=material.x*(m==5?13.:12.)+.034*sin(8.*v.y+material.x*19.)+.027*yarnLuma;
    float seamAA=max(.004f,.57*fwidth(stripes));
    float seen=1.-smoothstep(.11,.68,seamAA);
    float s=fract(stripes+.5)-.5;
    float stitch=(1.-smoothstep(.005,.023+seamAA,abs(s)))*seen;
    float bolt=floor(stripes);
    float panel=fract(sin(bolt*44.26+1.28)*941.18)-.5;
    float reef=0.;
    if(canvas){
      float bar=abs(v.y-.621-.017*sin(6.283*material.x));
      float line=(1.-smoothstep(.002,.007+fwidth(bar),bar))*(1.-smoothstep(.007,.02,fwidth(bar)));
      float ties=(1.-smoothstep(.004,.024,bar))*lineAt(s,.015)*seen;
      reef=.083*line+.18*ties;
      base*=1.+panel*.073-reef;
    }
    if(canvas && p.hull>=7){
       // Reinforced bolt edges, flecks of bleaching, no European reef band.
       float edge=1.-smoothstep(.009,.026,min(v.x,1.-v.x));
       base*=1.+reef-.19*edge+.075*yarnLuma;
       base+=float3(.026,.029,.022)*sailWear;
    }
    float doubling=canvas && p.hull<7 && p.hull!=1?yardCanvas(base,p,v,material,m,in.kind>>7,course,sailWear,seen,panel,yarnLuma,clothTex.g):0.;
    if(course)base=selvedge(base,v);
    if(course)base=sailInsignia(base,v,p.identity,m,p.hull,in.kind>>7);
    if(m==7||m==8)base=p.hull>=7?eastPennant(v,m):flagInsignia(v,p.identity,m);
    float seam=(1.-smoothstep(.0,.034,min(min(v.x,1.-v.x),min(v.y,1.-v.y))));
    float folds=.034*sin(59.*material.x+4.2*v.y)+.018*sin(89.*material.x+v.y*11.);
    float atFoot=1.-smoothstep(.015,.29,min(v.x,1.-v.x));
    float diagonal=material.x*37.+v.y*12.+2.1*sin(9.*material.x-3.*v.y);
    folds+=.045*atFoot*sin(diagonal)*(1.-smoothstep(.75,2.1,fwidth(diagonal)));
    float pucker=(1.-smoothstep(.0,.29,v.y))+.66*smoothstep(.8,1.,v.y);
    float turned=smoothstep(.54,1.,v.y);
    float val=.762+.173*fullness+.106*abs(dot(N,L))+.029*weave-.105*stitch-.112*seam+folds*(.31+pucker*1.83)-.104*turned;
    if(m>=7)val+=.092;
    base=mix(base,base*float3(.857,.913,1.),turned*.78);
    float hem=1.-smoothstep(.018,.139,min(v.x,1.-v.x));
    float shade=.04*hem+.06*(1.-smoothstep(.0,.16,v.y));
    float tooth=yarnLuma*5.;
    base*=1.+yarnLuma*.30;
    base=mix(base,base*float3(.91,.845,.76),sailWear*(.11+.33*turned+.18*hem));
    float sewn=1.-smoothstep(.012,.048+fwidth(stripes),abs(fract(stripes+.469)-.5));
    val+=.042*sewn-.047*sailWear*turned;
    diffuse=saturate(diffuse+.075*(clothTex.b+clothTex.a-1.));
    if(m<7){
       float stitchBand=(lineAt(v.y-.035,.004)+lineAt(v.y-.963,.005)+lineAt(v.x-.027,.004)+lineAt(v.x-.973,.004));
       val-=.119*stitchBand*(1.-smoothstep(.009,.018,fwidth(v.x)));
       val+=.056*(sin(41.*v.x+5.*v.y+2.*sin(v.x*23.))-.37)*pucker;
       val+=.035*sin(6.*v.x-4.5*v.y+1.2)*sin(12.*v.y);
       float wear=sin(28.*v.x+7.*sin(v.y*9.55))+sin(v.y*77.+v.x*16.);
       base=mix(base,base*float3(.82,.77,.73),.36*smoothstep(.45,.99,v.y)*(.6+.28*wear));
    }
    val+=tooth*.017*(1-smoothstep(.001,.005,fwidth(v.y)))-shade;
    float weaveShade=.036*(clothTex.g-.38)+.034*yarnLuma;
    float fres=powr(1.-saturate(dot(N,V)),3.);
    float transmission=powr(saturate(dot(-N,L)),.82);
    // Directional cloth shading follows each bolt from head to clew.
    // Use the surface tangent so the bright shoulder changes sides when tacking.
    float2 dx=dfdx(material),dy=dfdy(material);
    float3 du=dfdx(in.rel)*dy.y-dfdy(in.rel)*dx.y;
    float sunAcross=dot(L,du)*sign(dx.x*dy.y-dx.y*dy.x)*rsqrt(max(1.e-16f,dot(du,du)));
    float crown=saturate(1.-3.65*(v.x-.5)*(v.x-.5))*sin(3.14159*v.y);
    float broadFold=sin(17.*v.x+1.7*v.y+.63*sin(7.*v.y));
    float batten=sin(6.283185*stripes+.27*broadFold);
    if(m<=6){
       float rake=(v.x-.5)*sunAcross;
       float volume=.135*crown-.076+.18*rake+.035*broadFold*pucker;
       float shadeSeam=sin(6.283185*stripes+.16*broadFold);
       val+=volume+(.058*batten*(.28+pucker)+.030*shadeSeam)*sunAcross*seen*(.54+.46*beam);
       val-=.021*seen*batten+.037*atFoot;
       // Asymmetric seam lips and radial creases. Use material space so
       // the glints and worn threads follow the paint around the drum.
       float stitchLip=exp2(-380.*(s-.038)*(s-.038))*seen;
       float drapeShade=sin(diagonal*1.64+.8*sin(14.*material.x))*.042;
       val+=stitchLip*(.079+.043*sunAcross)+drapeShade*(.39+atFoot)*seen;
       base*=1.+.092*(clothTex.g-.4)+.036*(clothTex.b-.5);
       val+=.016*cos(6.283*stripes+3.*v.y)*seen;
       base*=mix(float3(.93,.964,1.02),float3(1.052,1.021,.958),saturate(.26+.68*crown+.28*transmission*beam));
    }
    // The outer wrap keeps the same dye as the free canvas. Its
    // stitched joints and light ridges revolve with material feed.
    float occluded=0.;
    if(canvas){
       float x=bundle.x;
       float wave=bundle.z*2.+.7*(x*6.+.08*sin(13.*x));
       float nip=wound?1.:1.-smoothstep(.01,.115,-bundle.y);
       float packed=smoothstep(.032,.56,abs(bundle.z));
       float tie=powr(max(0.f,.5+.5*cos(6.283185*(x*6.+.08*sin(13.*x)))),6.f);
       if(wound){
          float grain=.088*cos(wave)+.043*sin(bundle.z*5.+7.*x);
          float yarn=abs(fract(2.22*bundle.z+.29*sin(17.*x))-.5);
          grain-=.083*(1.-smoothstep(.0,.074+fwidth(yarn),yarn))*seen;
          val+=grain+.051-.165*tie;
          base*=float3(.95,.91,.855);
          occluded=.87;
       }else{
          float distance=max(0.f,-bundle.y-.01);
          float puck=sin(49.*distance+1.65*cos(x*37.7)+.17*wave);
          val+=packed*(.068*puck-.047*tie)*exp(-distance*6.);
          occluded=packed*nip*.61;
       }
    }
    float thickness=.74+.20*fullness+.06*light;
    float doubleLayer=(!p.hull && course && p.scale>.52)?stitchRepairs(base,v,m,yarnLuma,clothTex.g):0.;
    thickness*=1.-.17*max(doubleLayer,doubling);
    float3 cloth=base*(val*.918+weaveShade+.018);
    float ambient=.59+.19*up;
    float backlit=forwardScatter(-V,L)*beam;
    float thin=saturate(.94-.44*stitch-.36*hem-.27*seam+.13*(salt.y-.5));
    float sunThrough=(.67*transmission*(1.-.86*occluded-.32*stitch-.26*reef)+.71*diffuse)*thickness;
    thin*=1.-occluded;
    float3 indirect=sky*ambient+.33*bounce*(1.-up);
    float3 lit=indirect+solar*(.121*direct+.81*beam*sunThrough);
    lit+=float3(.115,.087,.058)*transmission*beam*crown;
    lit*=1.-.15*turned-.084*seam-.18*occluded;
    lit+=.041*sky*(.3+.7*fullness);
    if(m<7)lit+=.037*waterN.y*blue;
    col=cloth*sqrt(max(lit,float3(.035)));
    col+=float3(.055,.039,.021)*transmission*light*direct*(.44+fullness);
    col+=sky*fres*.069;
    col+=base*sunlightColor(p)*backlit*transmission*(.035+.26*thin);
    if(wound)col+=base*(.077+.043*light)*(.63+.37*E.ambient);
    col*=1.-.11*E.veil*(1.-.44*up);
    if(m<7){
       float rolloff=smoothstep(.73,1.21,max(col.r,max(col.g,col.b)));
       col*=1.-.115*rolloff;
    }
    if(m>=7)col=mix(col,col*float3(.96,.94,.93),.44);
 }else{
    bool trim=m==0 && base.r>.64 && base.b<.53 && base.g>.41;
    bool metal=m==2||m==9;
    float3 R=reflect(-V,N);
    float facing=saturate(dot(N,V));
    float grazing=powr(1.-facing,4.);
    float3 reflected=mix(bounce*.84,sky,smoothstep(-.38,.56,R.y));
    float3 halfVec=normalize(L+V);
    float spec=powr(saturate(dot(N,halfVec)),metal?21.f:47.f);
    float draw=0,wear=0;
    if(m==1){
      // Varied plank lengths, scarf joints, end darkening and streaks of
      // wet grain. Filter the fine lines before they recede below a pixel.
      float sheer=.94*(P.x-1.)*(P.x-1.)/324.+.27*max(0.f,-P.x-13.);
      if(p.hull>=2 && p.hull<=6)sheer=deckSheer(P.x,p.hull);
      bool deck=abs(localN.y)>.73;
      float across=deck?P.z:P.y-sheer;
      float along=abs(localN.x)>.88?P.z:P.x;
      float plank=deck?across*3.47:(across-.14)/.305;
      float row=floor(plank);
      float stagger=boardSeed(row,17.);
      float span=3.72+stagger*3.08;
      float zone=along/span+stagger;
      float board=boardSeed(row+3.,floor(zone)+24.);
      float offset=boardSeed(floor(zone)+31.,row+20.);
      float2 metres=float2(along,across);
      float4 oak=woodGrain(craft,metres,board,offset);
      float4 pitch=float4(craft.sample(aniso,metres*float2(.146,.296),1));
      float2 seamDist=abs(fract(float2(zone,plank)+.5)-.5)*float2(span,.305);
      float cut=min(seamDist.x,seamDist.y);
      float aa=max(.001f,.49*max(fwidth(across),fwidth(along)));
      float caulk=1.-smoothstep(.004-aa,.009+aa,cut+.006*(pitch.r-.49));
      float resolution=1.-smoothstep(.021,.145,aa);
      float treenail=length(float2(seamDist.x-.065,seamDist.y-.064));
      float dowel=1.-smoothstep(.013-aa,.020+aa,treenail);
      float joint=exp(-seamDist.x*8.);
      float bright=sin(6.283*plank)*exp(-21.*seamDist.y);
      float3 axis=abs(localN.x)>.88?q.c:q.a;
      float3 tangent=normalize(axis-N*dot(axis,N));
      float3 acrossAxis=cross(N,tangent);
      float2 relief=(oak.ba-.5)*float2(.49,.64);
      relief.y+=.38*bright*resolution;
      float3 normal=normalize(N+tangent*relief.x+acrossAxis*relief.y);
      float2 lobe=float2(dot(halfVec,tangent),dot(halfVec,acrossAxis))-relief;
      draw=exp(-dot(lobe*lobe,float2(87.,21.)))*saturate(dot(halfVec,normal))*(1.23-.66*oak.g);
      diffuse=saturate(dot(normal,L));
      float3 Rw=reflect(-V,normal);
      reflected=mix(sky*.72,bounce*(1.+.59*caustic),smoothstep(.02,.45,-Rw.y+.22*waterN.y+.095*swell.y));
      wear=saturate(.19+.64*pitch.g+.5*(oak.g-.5));
      float age=board*.7+.3*salt.y;
      float value=.97+.97*(oak.r-.49)+.18*(pitch.r-.5)-.075*joint;
      value*=1.-resolution*(.55*caulk+.32*dowel);
      value+=resolution*.39*bright;
      base*=mix(float3(.77,.76,.78),float3(1.21,1.13,.99),age);
      base*=mix(value,.96,.68*(1.-resolution));
      base=mix(base,float3(.39,.32,.236),.21*wear);
      if(deck&&p.scale>.58 && p.wing.w!=1.){
          float foot=footAO(crew,P,p.duty);
          float props=0;
          if(!p.hull && abs(P.x)<8.){
            float dz=abs(P.z)-2.24;
            float dx=min(min(abs(P.x-3.45),abs(P.x+4.3)),abs(P.x-6.99));
            if(p.holds==3)props+=.37*exp(-3.85*(dx*dx+dz*dz));
            props+=.33*exp(-2.4*length_squared(P.xz-float2(2.56,0)));
          }
          base*=1.-min(.72f,.71*foot+props);
          ao*=1.-.38*foot;
      }
      if(p.scale>.56 && (deck||abs(P.z)>2.1))plankInlay(base,wear,craft,metres,zone,span,board,offset,aa,deck);
      // Local occlusion below deck furniture and along the bulwarks.
      if(!p.hull && abs(N.y)>.71&&P.y>3.85){
        ao*=.94-.25*smoothstep(2.94,4.6,abs(P.z));
        float nearMast=min(min(abs(P.x+.58),abs(P.x-9.25)),abs(P.x+10.92));
        ao*=.95-.34*exp(-1.03*length(float2(nearMast,P.z)));
      }
    }
    if(m==9){
       float2 edge=min(v,1.-v);
       float bevel=min(edge.x,edge.y);
       float groove=1.-smoothstep(.009,.032+fwidth(bevel),bevel);
       float rim=1.-smoothstep(.013,.036+fwidth(bevel),abs(bevel-.047));
       float patina=clamp(.27+.52*salt.r+.26*grit.y,0.f,1.f);
       base=mix(float3(.139,.169,.187),float3(.359,.378,.368),patina)*(.73+.7*base.b);
       base=mix(base,float3(.331,.181,.117),.28*smoothstep(.60,.85,salt.y+.14*grit.r));
       base*=1.-.36*groove;
       float2 coords=float2(abs(localN.x)>.8?P.z:P.x,P.y);
       float4 forge=float4(craft.sample(aniso,coords*float2(.218,.44),2));
       float2 pits=forge.rg;
       float3 brushed=normalize(N+.25*(q.b*(forge.a-.5)+q.a*(forge.b-.5)));
       diffuse=saturate(dot(brushed,L));
       R=reflect(-V,brushed);
       base*=.78+.43*forge.r;
       spec=powr(saturate(dot(brushed,halfVec)),mix(34.f,10.f,forge.g))*(1.-.73*forge.g);
       float corrosion=smoothstep(.23,.75,pits.y+.19*groove+.15*(salt.y-.5));
       float scar=smoothstep(.37,.67,pits.y+.21*(grit.x-.5));
       base=mix(base,float3(.281,.154,.093),corrosion*(.24+.44*groove));
       base+=rim*(.041+.18*scar);
       base*=.93+.14*pits.y;
       wear=scar*rim;
       draw=saturate(.48*rim+spec*(.33+.68*pits.y))*(1.-corrosion*.68);
       reflected=mix(bounce*(.82+.45*caustic),sky*.85,smoothstep(-.48,.58,R.y+.28*(pits.y-.5)+.075*waterN.y));
    }
    // Hull-space exposure: old oak bleaches along fibres; fasteners,
    // gun ports and chain plates leave long irregular streaks below them.
    float stain=0;
    if(m==1 || m==9 || fitting || (m==0 && base.r>.21 && base.b<.51)){
       float2 uv=float2(P.x+.38*P.z,P.y);
       float4 coat=float4(craft.sample(aniso,uv*float2(.149,.261),1));
       float2 bands=mix(float2(salt.xy),coat.rg,.71);
       float2 scrapes=float2(1.-coat.g,coat.r);
       float splashLine=exp(-abs(P.y-.78-.46*(salt.x-.5))*1.29);
       float above=smoothstep(1.,4.75,P.y);
       float patch=smoothstep(.32,.74,.59*salt.r+.41*bands.x+.26*(grit.r-.48));
       float etched=smoothstep(.55,.79,scrapes.y+.36*(grit.g-.45));
       float trails=smoothstep(.37,.77,bands.y+.28*(bands.x-.46)+.15*(grit.g-.5));
       if(m==0){
          float4 enamel=float4(craft.sample(aniso,float2(uv.x*.19+.098*P.z,P.y*.33+.28*P.z+.045*P.x),1));
          base*=.81+.36*enamel.r;
          base=mix(base,float3(.35,.25,.148),smoothstep(.64,.94,enamel.g)*(trim?.25:.45));
       }
       float timber=m==1?1.:.42;
       float deck=abs(localN.y)>.73?1.:0.;
       float fade=(.12+.46*patch+.20*etched)*above*timber;
       float3 ash=float3(.62,.552,.435);
       if(m==1){
          float walked=deck*(1.-smoothstep(.34,1.3,abs(abs(P.z)-1.63)));
          base=mix(base,ash,fade*(.41-.26*deck)+.095*walked);
          base*=1.-.132*trails*(1.-deck)-.107*patch;
          base=mix(base,float3(.244,.162,.094),.14*etched*(1.-walked));
          // Sun and handling polish broad sections, leaving the stern darker.
          float exposure=above*(1.-deck)*smoothstep(-15.,-5.,P.x);
          float rub=smoothstep(7.,16.,P.x)*(1.-deck)*(.39+.61*patch);
          base=mix(base,float3(.71,.563,.385),.22*exposure+.135*rub);
          base*=mix(float3(.77,.817,.872),float3(1.),max(above,deck));
          base+=float3(.08,.063,.033)*walked*(.58+.42*patch);
          draw*=1.+.72*walked;
          base+=float3(.065,.061,.057)*patch*scrapes.x;
          base+=float3(.11,.073,.038)*etched*(.33+.67*salt.g);
          if(p.hull<7 && p.hull!=1)yardPlanks(base,P,deck>.5,wear,bands.x,patch,walked,above,p);
       }
       if(m==9){
          float2 edges=min(v,1.-v);
          float fromSeam=1.-smoothstep(.018,.25,min(edges.x,edges.y));
          float rust=saturate((.23+.59*fromSeam+.33*splashLine)*trails+.29*patch*fromSeam);
          float rx=abs(v.x-(v.y<.5?.13:.87));
          float rivet=exp(-140.*rx*rx)*(.33+.67*trails);
          float2 pin=v-(v.y<.5?float2(.13,.15):float2(.87,.85));
          float bloom=exp(-55.*dot(pin,pin));
          float drip=exp(-min(20.f,610.*powr(abs(pin.x+.022*(salt.y-.5)),2.f)+4.9*max(0.f,-pin.y)))*(1.-smoothstep(.0,.08,pin.y));
          rust+=.27*bloom+.42*drip*bands.y;
          rust=saturate(.87*rust+.28*rivet+.16*patch);
          base=mix(base,float3(.465,.213,.105),rust);
          draw*=1.-.75*rust;
          stain=rust;
       }else if(m==0){
          float chips=smoothstep(.53,.72,.54*grit.x+.46*scrapes.x+.19*(bands.x-.4));
          base=mix(base,float3(.37,.279,.184),chips*(fitting?.72:.39));
          base*=.94+.18*bands.x-.16*trails;
       }
       float tideBand=exp(-abs(P.y-1.07-.43*(salt.x-.5)-.15*grit.r)*3.35);
       base=mix(base,float3(.185,.256,.174),splashLine*(.19+.48*patch)*(1.-deck));
       base+=float3(.24,.233,.177)*tideBand*etched;
       if(fitting)base*=.79+.24*scrapes.y;
       // Iron oxide tracks start at installed sills only. Keep removed
       // gun bays clear, including manual battery overrides.
       if(!p.hull && (m==1||m==9) && deck<.5 && P.x> -11.6 && P.x<11.25){
          uint bank=P.x<-.19?0:1;
          float dx=(P.x-(bank==0?-10.91:.64))/1.647;
          float edge=abs(abs(dx-round(dx))*1.647-.356);
          float below=P.y-.94*(P.x-1.)*(P.x-1.)/324.;
          float bands=0;
          if(p.batteries&(1u<<bank))bands+=exp(-2.4*abs(below-.87));
          if(p.batteries&(4u<<bank))bands+=exp(-2.6*abs(below-2.61));
          float bleed=saturate(bands*(.21+.79*exp(-36.*edge*edge))*(.34+.91*trails));
          base=mix(base,float3(.225,.104,.051),bleed);
          float smoke=exp(-2.45*abs(dx-round(dx)))*bands;
          base*=1.-.20*smoke*(.56+.44*patch);
          stain=max(stain,bleed);
       }
    }
    if(m==2){
       float4 forge=float4(craft.sample(aniso,float2(P.x+.25*P.z,P.y+.61*P.z)*float2(.27,.56),2));
       base*=.74+.51*forge.r;
       base=mix(base,float3(.323,.176,.096),.29*forge.g);
       stain=forge.g*.5;
    }
    if(m==3)base=mix(base,float3(.153,.15,.139),.47);
    if(m==3 && p.hull<7 && p.hull!=1){
      constant YardFinish &yard=yardFinishes[yardIndex(p)];
      base*=mix(float3(1.26,1.13,.96),float3(.48,.52,.57),yard.navy);
    }
    if(trim){
      base*=.92+.19*grit.y;
      base=mix(base,float3(.18,.315,.266),.23*smoothstep(.55,.75,salt.y));
      metal=true;
    }
    col=illuminate(base,sky,bounce,up,ao,beam,diffuse,solar);
    float sunlitCanvas=direct*(1.-.42*light)*saturate(localN.y*.63+.37);
    float deckLit=smoothstep(2.55,5.,P.y)*(1.-smoothstep(7.,11.,P.y));
    col+=float3(.141,.094,.049)*deckLit*sunlitCanvas*ao;
    col+=float3(.043,.052,.057)*(1.-beam*.71)*ao*(.51+.49*E.ambient);
    if(metal)col=mix(col,reflected*(.57+.22*grit.r),(.26+.34*grazing)*(1.-.78*stain));
    col+=solar*beam*spec*(metal?.37:.049);
    col*=.9+.10*light;
    if(trim) col+=.136*float3(1.,.817,.53)*(.54*E.ambient+.46*beam);
    if(m==9)col+=.088*sky*draw;
    float w=saturate(wet+.22*(salt.r-.44)*(1.-smoothstep(0.,2.,h)));
    float waterMark=tide.z+.56*(salt.x-.44)+.21*(grit.y-.56);
    float dampness=(1.-smoothstep(waterMark-.26,waterMark+.45,P.y))*smoothstep(.48,1.,abs(P.z)+max(.0,P.x-16.));
    float runoff=0,glaze=0;
    float soak=0;
    if(!p.drydock && (m==1||m==9) && abs(localN.y)<.77 && P.y<7.45){
       soak=absorbed(marks,P.x,P.z,P.y+.31*(salt.x-.5)+.12*(grit.y-.5));
       soak*=1.-smoothstep(6.3,7.45,P.y);
    }
    if(!p.drydock && abs(localN.y)>.8 && m==1 && abs(P.y-(p.hull?caravelDeck(P.x,p.hull):deckLevel(P.x)))<.16){
       float4 film=deckSample(marks,P.xz,p.frame);
       float wetPlank=film.y*saturate(.88+.54*(grit.x-.5));
       w=max(w,.73*wetPlank);
       glaze=film.x*(.26+.68*spec*beam)+wetPlank*.09;
    }else if(dampness>.002 && P.y>tide.x-.17){
       // Gravity moves beads down a hull-fixed grain channel after a strike.
       float2 down=float2(P.x*.72+.04*grit.y,(P.y+p.t*1.78)*.27);
       float drip=float(noise.sample(tile,down,level(1.)).x);
       runoff=smoothstep(.48,.75,grit.x+.28*(salt.y-.5))*dampness;
       glaze=runoff*smoothstep(.43,.67,drip)*(.35+.65*tide.w);
    }
    w=saturate(max(w,.74*dampness)+.19*runoff);
    float after=max(0.f,soak-w);
    // Water runs off plate quickly. Absorbed water darkens oak long
    // after a crest leaves, without a persistent painted specular stripe.
    if(m==1)col*=1.-after*float3(.44,.366,.30);
    if(m==9)w=max(w,.57*soak*soak);
    col=mix(col,col*float3(.42,.525,.586)+.129*reflected,w);
    col+=glaze*(.21*sky+.17*solar*beam);
    if(m==1||m==9){
       // Dried salt stays on the high-water margin. Wet wood and iron
       // instead catch the changing band of light reflected from waves.
       // Reflect the actual cloud bank when the camera-facing sky is
       // available. Below the horizon use moving wave slopes and hull shade.
       float3 Nr=normalize(N+.098*w*(waterN.x*q.a+waterN.z*q.b));
       float3 ray=reflect(-V,Nr);
       float2 at=float2(.5+ray.x*focal*p.height/p.width/max(.17,ray.z),
                        1.-abs(ray.y)*focal/(p.horizon*max(.17,ray.z)));
       float match=smoothstep(.12,.48,ray.z)*(1.-smoothstep(.39,.5,max(abs(at.x-.5),abs(at.y-.5))));
       float3 viewSky=float3(skyView.sample(lin,at,level(0)).rgb);
       float3 bank=mix(sky,viewSky,match);
       float upRay=smoothstep(-.21,.27,ray.y);
       float flash=powr(saturate(dot(ray,L)),m==9?39.f:64.f);
       float3 pool=mix(bounce*(.8+.55*caustic),bank,upRay);
       float fres=.035+.31*grazing;
       float3 coating=pool*fres+sunlightColor(p)*beam*flash*.46;
       col+=(w+.17*after)*coating*(.69+.46*runoff);
       float rise=exp(-.46*max(0.f,P.y-tide.x))*(1.-abs(localN.y));
       col+=blue*(.048+.13*caustic)*rise*(.32+.68*E.ambient);
       col+=sky*(.031+.089*beam)*rise*soak*(.18+.82*caustic);
       float whisker=smoothstep(.53,.76,grit.g+.28*(salt.x-.5));
       float crust=exp(-abs(P.y-.67-.45*(salt.r-.46))*1.51)*whisker;
       col+=crust*float3(.19,.17,.125)*(.61+.39*light);
       float deposit=exp(-1.39*abs(P.y-tide.z-.22-.23*grit.x))*wear*(1.-w);
       col+=float3(.15,.17,.16)*deposit*E.ambient;
       col+=solar*beam*draw*(.062+.36*w);
       col+=w*reflected*(.047+.19*grazing+.087*runoff);
       col+=blue*exp(-.83*max(0.f,P.y-tide.x))*(.048+.105*caustic)*E.ambient;
    }
    if(fitting){
       float brine=(1.-smoothstep(.025,.152,abs(h)/p.scale))*(.24+.41*tide.w);
       col=mix(col,whiteWater(E,.55,.42),brine);
    }
    float skin=exp(-abs(P.y-tide.x-.1-.18*grit.y)*4.);
    col=mix(col,whiteWater(E,.48,.62),skin*tide.w*(.12+.35*salt.y));
    float waterLight=exp(-max(0.f,h)*.46)*(.48+1.2*caustic);
    col+=.167*bounce*waterLight*(.52+.43*direct);
    col+=float3(.020,.044,.059)*smoothstep(.62,.92,salt.r)*wet;
    col+=.054*sky*grazing;
    col+=wet*spec*sky*.17*light;
    col+=blue*.082*abs(swell.y)*exp(-max(0.f,h)*.58);
    col*=.81+.19*ao;
    if(p.drydock){
       float key=.66+.46*saturate(dot(N,normalize(float3(-.52,.51,-.73))));
       float edge=smoothstep(.58,.98,1.-abs(dot(V,N)));
       col=mix(col,base*key,.64)+edge*float3(.114,.124,.138);
       col=mix(col,float3(.74,.9,.814),.78*(1.-smoothstep(.016,.034,abs(P.y))));
       float actual=p.stow.x-P.x*p.stow.y;
       float boundary=1.-smoothstep(.017,.041,abs(P.y-actual));
       col=mix(col,float3(1.,.61,.12),.93*boundary);
       col=mix(col,float3(.021,.168,.212),.29*(1.-smoothstep(-.05,.01,P.y-actual)));
    }
 }
 col=cabinLight(sceneLight(col,p),P,base,m,p);
 float haze=1.-exp(-dist*(.001+.0016*E.veil+.005*p.climate.z));
 col=mix(col,mist(p),haze);
 if(m<4||m==9)col+=.011*float3(.69,.82,.94);
 return half4(float4(shoulder(col),1));
}
float3 hullWater(float3 col,constant Params& p,device const Pose& q,float3 point,texture2d<half> noise,texture2d<half> mir,depth2d<float> cast,float2 slope,Lighting E,float4 state,float2 grad,float agitation,float shadow){
 float3 rel=(point-q.o)/p.scale;
 float2 fwd=float2(cos(p.yaw),sin(p.yaw)),crosswise=float2(-fwd.y,fwd.x);
 float x=dot(rel.xz,fwd),s=abs(dot(rel.xz,crosswise)),t=p.t/.82;
 if(!p.wing.w && s>=37.04 && agitation==0.)return col*(1.-.116*shadow);
 float2 screen=float2(.5+point.x*focal*p.height/(point.z*p.width),p.horizon-point.y*focal/point.z);
 // Use distance from the nearest hull, including all four escorts.
 float nearestHull=max(s-3.8,abs(x)-14.);
 float occlusion=0;
 for(int j=0;j<int(p.wing.w);j++){
   float4 a=p.escorts[j];
   float2 q=(rel.xz-a.xy)/p.vesselSize[j];
   float X=dot(q,a.zw),Z=abs(dot(q,float2(-a.w,a.z)));
   nearestHull=min(nearestHull,max(Z-3.8,abs(X)-14.));
   occlusion=max(occlusion,(1.-smoothstep(14.,19.,abs(X)))*(1.-smoothstep(2.8,6.4,Z)));
 }
 col*=1.-occlusion*.42;
 // The reflected footprint widens with distance, wind chop and disturbed
 // water. Cloud cover changes contrast, not the wave slope distribution.
 if(nearestHull<36.){
   float reach=saturate(nearestHull*.064);
   float rough=saturate(.64*p.rough+.19*min(1.f,p.breeze.z)+.49*agitation);
   float cone=.55+1.88*rough+(1.52+rough)*reach;
   float2 uv=screen+(slope+grad*.28)*float2(.052,.093)*(.68+.57*rough+.53*reach)*min(1.f,p.scale*2.8f);
   constexpr sampler filterMirror(coord::normalized,address::clamp_to_zero,filter::linear,mip_filter::linear);
   float4 reflected=float4(mir.sample(filterMirror,uv,level(cone)));
   float grazing=1.-saturate(-point.y/length(point));
   float refl=(.119+.272*grazing*grazing)*(1.-.38*E.veil)*(1.-.58*rough)
              *(1.-.69*agitation)*(1.-smoothstep(3.,36.,nearestHull));
   col+=refl*(reflected.rgb-reflected.a*col);
 }
 float gap;
 if(abs(x)<18.5 && s<8.){
    float bodyX=dot(rel,q.a),bodyY=dot(rel,q.b);
    gap=abs(abs(dot(rel,q.c))-sectionWidth(bodyX,bodyY,p.hull));
 }else gap=abs(s-halfBeam(x,p.hull));
 float bank=smoothstep(postLine[p.hull].x-1.,postLine[p.hull].x+.5,x)*(1.-smoothstep(foreWater(p.hull)-.4,foreWater(p.hull)+.7,x));
 float contact=bank*exp(-gap*1.28);
 float motion=clamp(p.speed/15.,0.f,1.28f);
 col*=1.-.41*contact;
 col*=1.-.116*shadow;
 if(agitation+.2*contact<.009)return col;
 float2 a=p.track+rel.xz;
 float lod=1.-smoothstep(.145,.43,p.scale);
 float4 v=float4(noise.sample(tile,a*.061+float2(.011,-.021)*t,level(lod+.6)));
 float4 b=float4(noise.sample(tile,(a+1.73*v.xy+.69*grad)/4.8+.02*t,level(lod*1.8+.63)));
 float4 c=float4(noise.sample(tile,(a+.35*b.xy+.84*v.xy+.52*grad)/1.66-.04*t,level(lod*2.+1.)));
 float trough=saturate(-state.x*2.5);
 float rising=smoothstep(-.07,.33,state.x)*smoothstep(.01,.39,length(grad)+max(.0,state.y)*.17);
 float aft=smoothstep(14.,24.,-x);
 float ridge=saturate(.62*state.z+.32*rising+aft*.22*sqrt(saturate(state.z))*smoothstep(.017,.12,state.z));
 float foamNoise=.91*(v.x-.5)+.93*(b.y-.5)+.59*(c.y-.5);
 float bubbly=saturate(state.w*(.65+.74*foamNoise));
 // Below the surface, reflected images blur and bubbles scatter blue-green.
 float3 deepAir=mix(float3(.126,.471,.527),float3(.141,.301,.343),E.veil);
 col=mix(col,deepAir*(.71+.29*E.ambient+.11*E.sun),.63*bubbly);
 col*=1.-.24*trough;
 col+=float3(.019,.092,.091)*saturate(1.26*state.x)*(.33+.63*E.ambient);
 float lacy=(1.-smoothstep(.03,.21,b.z))*.41+(1.-smoothstep(.012,.19,c.z))*.34;
 float transverse=smoothstep(.028,.26,length(grad)+.085*abs(state.y));
 float crest=saturate(1.27*max(0.,state.x))*(.18+transverse);
 float spray=smoothstep(.07,.85,ridge+foamNoise*1.04+crest*.23)*saturate(3.4*ridge+.34*crest);
 float fissure=smoothstep(.28,.79,b.y+.53*(c.x-.5));
 float foam=spray*(.39+.55*lacy+.29*fissure)+.31*bubbly*lacy;
 foam+=aft*(1.-foam)*smoothstep(.18,.56,bubbly)*(.09+.23*lacy);
 // The narrow moving crest curls over the displaced surface. No painted
 // stripe at anchor: even the contact response vanishes with headway.
 float nearHull=bank*exp(-1.21*gap);
 float waterCut=smoothstep(4.6,14.,x);
 float edgeFoam=nearHull*motion*(.036+.084*waterCut+(.08+.23*fissure)*motion*waterCut)
               *smoothstep(.06,.49,state.z+state.w+.16*motion);
 // Break the meniscus into small glints and filaments, advected with
 // the surface. Weight by the *local* entrainment, including old trails.
 float threads=smoothstep(.50,.79,b.y+.43*(c.x-.5)+.52*(v.x-.5));
 float film=smoothstep(.012,.23,state.z)*(1.-smoothstep(.24,.66,state.z));
 foam+=film*(.083+.4*threads+.19*lacy)*(.43+.57*transverse);
 // A thin crest is translucent underneath and catches light on top.
 // Only brighten fragmented peaks, leaving the trough and bare hull dark.
 float curling=smoothstep(.21,.64,state.z)*smoothstep(7.,15.,x);
 float rim=displacementBand(p.speed)*curling*(.095+.29*threads+.12*fissure);
 float crown=smoothstep(9.5,14.5,x)*(1.-smoothstep(16.5,18.7,x))*smoothstep(4.,12.,p.speed);
 foam*=1.-.49*crown*exp(-.24*gap*gap);
 // The water rushes against the timbers first; white streaks open
 // on the descending face, leaving the pressure crest translucent.
 float clearFace=saturate(state.x*1.24)*(1.-fissure*.85)*(1.-aft);
 float vent=state.w*state.z*threads*smoothstep(14.,20.,-x);
 float mass=clamp(foam*(1.-.42*clearFace)*(.79+.21*fissure)+rim+edgeFoam+.21*vent,0.f,.89f);
 float lit=saturate(.47+dot(-grad,sunDir(p).xz)*.74+.3*rising);
 return mix(col,whiteWater(E,lit,rising),mass);
}
