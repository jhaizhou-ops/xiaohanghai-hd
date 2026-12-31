// The same geometry used by rowers.py, indexed by runtime hull slot.
uint rowCount(uint h){return h==16?12u:h==15||h==17?10u:h==11||h==14?8u:h>=12?16u:12u;}
// Move the timber through the yoke before swinging it clear of the
// neighbouring bench. Both operations reverse continuously when cancelled.
float sweepSlide(float travel){return smoothstep(.219,.391,travel);}
// 新船壳照别的桨船的划法（shellPlans 的 kind），桨座在自己的地方，桨手在舱里的看不见
uint rowHull(constant Params& p){return p.hull>=10u&&p.hull<18u?p.hull:max(shellPlans[shellOf(p)].kind.x,10u);}
// 新船的桨座：station 从中间数。没写的照底船
bool shellPin(constant Params& p,float station,float side,thread float3& pin){
 const constant ShellPlan& s=shellPlans[shellOf(p)];if(s.oar.x==0.)return false;
 const float x=station*s.oar.x+s.oar.y;
 pin=float3(x,s.oar.z+s.lift.x*pow(max(0.f,abs(x-s.lift.y)-s.lift.z),2.f),side*(s.oar.w-s.tuck.x*(x-s.tuck.y)*(x-s.tuck.y)));return true;
}
float roLoom(uint h){return h==17?.749f:h==16?.695f:h==15?.795f:1.f;}
#include "oarwater.inc"
// One vertex path for the galley's color, shadow and reflection. An empty
// station retains the bench and hardware only; unused sweeps are stowed.
bool rowingStation(uint i,constant Params& p){
 uint count=rowCount(rowHull(p)),mid=count/2,n=i%count;
 uint priority=n<mid?2*(mid-1-n):2*(n-mid)+1;
 return float(priority)+.5<=p.banks.z;
}
HullV rowObject(HullPoint h,constant Params& p,device const Pose& q,device const Bone* crew){
 float3 P=h.pos;
 uint m=(h.shade>>24)&15u;
 uint k=uint(h.uv.x);
 half3 soft=0;
 float2 v=P.xy;
 if(shellPlans[shellOf(p)].kind.y&&(k>=512||k%16))P=float3(0,-40,0);
 if(k<512 || k>=1200){
    bool mate=k>=1200;
    uint i=mate?(k-1200)/12:k/16;
    uint j=mate?(k-1200)%12:k%16;
    Bone B=crew[min(mate?512+k-1200:k,895u)];      // 桨手那块缓冲 32×28 格
    if(j>0){
       // Radial normals in each bone's own unscaled frame.
       float y=j==1?(P.y>.48?.588:.206):j==11?.124:.50;
       float3 n=normalize(B.x*P.x+B.z*P.z+normalize(B.y)*((P.y-y)*(j==1?.53:.043)+.00001));
       soft=half3(q.a*n.x+q.b*n.y+q.c*n.z);
       m+=32;
    }else m+=16; // The blade uses the same water clip as low-mounted guns.
    if(j==0 && rowHull(p)==13)P.z+=sweepSlide(crew[16*i+14].o.z);
    P=rowingStation(i,p)?worldAt(B,P.x,P.y,P.z):float3(0);
 }
 // Forks turn around the brass thole with the horizontal shaft. A
 // leather keeper settles over the loom as the last few degrees close.
 else if(k>=600 && k<664){
    uint i=(k-600)%32;
    device const Bone* joint=crew+16*i;
    float s=i<rowCount(rowHull(p))?-1.:1.;
    float2 along=normalize(joint[0].z.xz);
    float2 side=float2(s*along.y,-s*along.x);
    if(k>=632){
       float closed=smoothstep(.90,.99,joint[14].o.z);
       float phi=1.79*(1.-closed);
       float2 a=P.xy-float2(-.144,.082);
       P.xy=float2(-.144,.082)+float2(a.x*cos(phi)-a.y*sin(phi),a.x*sin(phi)+a.y*cos(phi));
    }
    P=float3(0,P.y,0)+joint[0].o+float3(side.x,0,side.y)*P.x+float3(along.x,0,along.y)*P.z;
    if(!rowingStation(i,p))P=float3(0);
 }
 else if(k>=664 && k<696){
    uint i=k-664;
    device const Bone* joint=crew+16*i;
    float s=i<rowCount(rowHull(p))?-1.:1.;
    float travel=joint[14].o.z;
    float3 guide=joint[0].o+float3(-.094,-.244*1.07/p.stow.z,-s*(rowHull(p)==11?.80:.69));
    float3 cleat=joint[0].o+float3(.289,-.344*1.07/p.stow.z,-s*(rowHull(p)==11?.884:.774));
    if(rowHull(p)==13){
       guide=joint[0].o+float3(-.092,-.162,-s*.48);
       cleat=joint[0].o+float3(.205,-.204,-s*.543);
    }
    float3 wrist=joint[4].o+joint[4].y;
    float grasp=smoothstep(.18,.27,travel)*(1.-smoothstep(.87,.965,travel));
    float3 line=mix(cleat,wrist,grasp)-guide;
    float3 axis=normalize(cross(line,float3(0,1,0)));
    P=guide+line*P.y+axis*P.x+cross(axis,normalize(line))*P.z;
    if(!rowingStation(i,p))P=float3(0);
 }
 else if(k>=700 && k<748){
    uint n=2*rowCount(rowHull(p));
    uint i=(k-700)%n;
    device const Bone* ro=crew+16*i;
    float s=i<n/2?-1.f:1.f;
    float loom=roLoom(rowHull(p));
    float3 handle=normalize(ro[14].z-ro[0].o);
    float3 along=normalize(float3(-handle.z*s,0,handle.x*s));
    float3 peg=normalize(cross(along,handle)*s);
    if(k<700+n)P=ro[0].o+loom*(P.x*along+P.y*peg+P.z*handle);
    else{
       float3 knot=ro[0].o+loom*(1.410f*handle+.173f*peg);
       float3 staple=ro[0].o+loom*float3(.774,rowHull(p)==17?-1.260:rowHull(p)==16?-1.30:-1.234,-.932*s);
       float3 rope=knot-staple;
       float3 h=normalize(cross(rope,float3(1,0,0)));
       P=staple+P.y*rope+P.x*h+P.z*cross(h,normalize(rope));
    }
    if(!rowingStation(i,p))P=float3(0);
 }
#if defined(DUEL_DAMAGE)
 if(p.fracture52.y>.42){
   // One rigid transform per oarlock, including the loom, yoke and crew.
   uint i=k>=1200?(k-1200)/12:k<512?k/16:k>=700?(k-700)%(2*rowCount(rowHull(p))):k>=664?k-664:k>=600?(k-600)%32:32;
   float at=i<32?crew[i*16].o.x:h.pos.x;
   P=section52(P,hullBand52(at,p.fracture52),p);
 }
#endif
 float3 color=float3((h.shade>>16)&255,(h.shade>>8)&255,h.shade&255)/255.;
 return {float4(0),P,q.a*P.x+q.b*P.y+q.c*P.z,color,v,m,soft};
}
float3 oarPoint(float3 local,device const Pose& q,constant Params& p){
 return q.o+p.scale*(q.a*local.x+q.b*local.y+q.c*local.z);
}
float oarWater(float2 xz,constant Params& p,texture2d_array<half> waves,texture2d<half> prior){
 // Invert the ocean's horizontal displacement, then include the lagged wake.
 float2 at=xz+p.cam,uv=at;
 float3 disp=0;
 for(int n=0;n<3;n++){
   disp=seaVector(float3(waves.sample(tile,spectralUV(uv,0,p),0,level(0)).xyz),p)
       +seaVector(float3(waves.sample(tile,spectralUV(uv,1,p),1,level(0)).xyz),p)
       +seaVector(float3(waves.sample(tile,spectralUV(uv,2,p),2,level(0)).xyz),p);
   uv=at-disp.xz;
 }
 float2 advance=p.link45.x>0.?p.shift/p.wing.z:p.move;
 float extra=p.frame && p.banks.w<1.5?localTrail(prior,(xz-p.focus)/p.scale+advance,p).x:0.;
 return -p.eye+disp.y+extra*p.scale;
}
#include "ro.inc"
kernel void strokeStep(constant Params& p [[buffer(0)]],device const Pose& q [[buffer(1)]],
 device Bone* bones [[buffer(2)]],texture2d_array<half> sea [[texture(0)]],texture2d<half> prior [[texture(1)]],uint i [[thread_position_in_grid]]){
 device Bone* b=bones+16*i;
 if(rowHull(p)>=14){scullRo(p,q,bones,sea,prior,i);return;}
 uint count=rowCount(rowHull(p)),station=i%count;
 bool two=rowHull(p)==13;
 float body=1.07/p.stow.z;
 float s=i<rowCount(rowHull(p))?-1.:1.;
 float x=(float(station)-.5*float(count-1))*(two?1.225:rowHull(p)==11?2.04:rowHull(p)==12?1.34:1.72);
 float deck=(two?1.58:.90)+.225*(x/18.)*(x/18.);
 float3 pivot=float3(x,deck+.78*body,(two?3.84:rowHull(p)==11?2.97:2.86)*s);
 shellPin(p,float(station)-.5*float(count-1),s,pivot);x=pivot.x;
 float t=p.t/.82,dt=p.dt/.82;
 float fatigue=saturate(p.rowing.w);
 bool present=rowingStation(i,p);
 float effort=present?saturate(i<count?p.banks.x:p.banks.y):0.;
 float rack=saturate(p.banks.w-(p.banks.w>=1.5?2.f:0.f));
 float release=smoothstep(.008,.215,rack);
 float stagger=.026*float(station)/float(count-1);
 float stowed=smoothstep((two?.398:.224)+stagger,.943+stagger,rack);
 float deployed=smoothstep(.007,.238,effort);
 float cycle=fract(p.rowing.x+.082+.008*s+(.008+.012*fatigue)*sin(1.27*station+2.04*s));
 float drive=smoothstep(.015,.117,cycle)*(1.-smoothstep(.365,.495,cycle));
 float roll=smoothstep(.01,.077,cycle)*(1.-smoothstep(.46,.54,cycle));
 float u=cycle<.435?cycle/.435:(cycle-.435)/.565;
 float sweep=(two?.39:rowHull(p)==11?.368:rowHull(p)==12?.443:.434)*(1.-.18*fatigue)*cos(3.141593*u)*(cycle<.435?1.:-1.)*deployed*(.58+.42*effort);
 float depthTarget=mix(-.808,-.499, deployed)+deployed*drive*(.851+.14*effort-.092*fatigue);
 float3 horizontal=float3(sin(sweep),0,s*cos(sweep));
 float3 A=oarPoint(pivot,q,p);
 float3 hv=q.a*horizontal.x+q.c*horizontal.z;
 // A single hinge angle solves depth. Even when the target is out
 // of reach in breaking waves, no blade length or pin position changes.
 float slide=two?sweepSlide(rack):0.;
 float L=two?6.75+slide:rowHull(p)==11?4.86:rowHull(p)==12?5.52:5.38;
 float fall=.17;
 if(present && release<1.)for(int n=0;n<5;n++){
    float3 blade=A+L*p.scale*(hv*sqrt(max(.01,1.-fall*fall))-q.b*fall);
    float h=oarWater(blade.xz,p,sea,prior);
    fall=clamp(fall+((blade.y-h)/p.scale+depthTarget)/(L*max(q.b.y,.86)),-.127f,two?.552f:.612f);
 }
 // Hold each loom in its pivot. Lift above the quarter wave, rotate
 // forward, then lower into the oblique rack. The timber is rigid throughout.
 fall=mix(fall,.105f,smoothstep(0.f,.20f,rack));
 float3 handleAxis=horizontal*sqrt(1.-fall*fall)-float3(0,fall,0);
 // Only the parked angle changes when there is a forward battery.
 // The forward fold of the sweep must pass OUTSIDE the lifted lid,
 // its two straps and the longest deployed tube at either helm order.
 float rackAngle=two?1.18:rowHull(p)==12?1.224:1.285;
 if(p.batteries&1u)rackAngle=two?1.053f:rowHull(p)==12?.919f:rowHull(p)==10?.947f:1.147f;
 float angle=sweep+rackAngle*stowed;
 float raise=smoothstep(.14,.52,rack);
 float tilt=mix(fall,two?-.178f:-.142f,raise)+.043*smoothstep(.78,.955,rack);
 float3 shaft=float3(sin(angle),0,s*cos(angle))*sqrt(1.-tilt*tilt)-float3(0,tilt,0);
 float3 flat=normalize(cross(shaft,float3(0,1,0)));
 float3 upBlade=normalize(cross(flat,shaft));
 float feather=mix((1.-roll*deployed)*1.39,1.5707963,stowed);
 float3 face=flat*cos(feather)+s*upBlade*sin(feather);
 b[0]={face,cross(face,shaft),shaft,pivot};
 float3 tip=oarPoint(pivot+L*shaft,q,p);
 float water=oarWater(tip.xz,p,sea,prior);
 float wet=(water-tip.y)/p.scale;
 float3 actualPin=pivot;
 pivot=float3(x,deck+.78,2.86*s);
 float3 grip=0,hip=0;
 float reach=0;
 for(uint person=0;person<(two?2u:1u);person++){
    device Bone* man=person?bones+512+i*12:b;
    #include "rowpose.inc"
    if(rowHull(p)!=10){
       // Scale the whole actor about the pivot, not about world origin.
       for(uint limb=1;limb<=11;limb++){
          if(limb==10)continue;
          Bone a=man[limb];
          man[limb]={a.x*body,a.y*body,a.z*body,actualPin+(a.o-pivot)*body};
       }
    }
    if(person==0){
       grip=actualPin+(handhold-pivot)*body;
       hip=actualPin+(seat-pivot)*body;
    }else{
       // Diagnostic grip and upper body for the second rower.
       man[0]={actualPin+(handhold-pivot)*body,actualPin+(seat-pivot)*body,float3(slide,reach,0),float3(0)};
    }
 }
 pivot=actualPin;
 float2 rel=(tip.xz-p.focus)/p.scale;
 // A blade moving forward in the water frame cannot produce drive.
 // Work in local units, so camera and world-origin shifts cancel.
 float aftSpeed=p.frame && dt>0?dot(b[12].x.xy-rel-p.move,q.a.xz)/dt:0.;
 b[12].x=float3(rel,aftSpeed);
 float dtip=p.frame && dt>0?(wet-b[15].x.z)/dt:0.;
 float force=effort*drive*smoothstep(.0,2.30,aftSpeed)*smoothstep(.02,.28,wet)*(.53+.47*sin(3.141593*u));
 float2 world=base116(rel,p);
 float energy=(.65*force+effort*.86*min(1.f,abs(dtip)*.24))*smoothstep(-.14,.15,wet);
 oarRelease(b,p,world,water,wet,energy,effort*(1.-release),hv,s);
 b[14]={pivot+L*shaft,float3(float(present),effort,hip.y),float3(grip),float3(release,stowed,rack)};
 b[15]={float3(cycle,depthTarget,wet),float3(rel.x,rel.y,force),float3(energy,sweep,reach),float3(L*length(shaft),p.rowing.z,effort)};
}
