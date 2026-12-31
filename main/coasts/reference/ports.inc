#include "model/ports.inc"
#include "model/lightPorts.inc"
#include "model/carrackPorts.inc"
#include "model/junkPorts.inc"
#include "model/coasterPorts.inc"
float3 gunOrigin(uint hull,uint i){
 if(hull==5)return lightMount[i];
 if(hull==6)return carrackMount[i];
 if(hull==7)return junkMount[i];
 if(hull==8)return coasterMount[i];
 return mountOrigin[i];
}
constant int portBase=512+2*deckCount;
// Travel 0..0.53 runs the carriage in. Travel 0.55..1 lowers the
// shutter. Reversing that single coordinate always clears the hinge.
float3 stow(float3 v,float3 mount,float travel,uint joint){
 float side=sign(mount.z);
 if(joint==10)v.z-=side*1.79*smoothstep(.0,.53,travel);
 else if(joint==11||v.y<mount.y+.78){
    float3 pivot=mount+float3(0,.5,side*.223);
    float angle=smoothstep(.55,1.,travel)*1.5707963;
    float2 yz=v.yz-pivot.yz;
    v.yz=pivot.yz+float2(yz.x*cos(angle)-side*yz.y*sin(angle),
                          yz.y*cos(angle)+side*yz.x*sin(angle));
 }
 return v;
}
kernel void portWatch(constant Params& p [[buffer(0)]],device const Pose& q [[buffer(1)]],
 device float4* marks [[buffer(2)]],texture2d_array<half> d [[texture(0)]],
 texture2d<half> wake [[texture(1)]],uint i [[thread_position_in_grid]]){
 if(p.hull>=5 && i>=(p.hull==8?12u:24u))return;
 float3 org=gunOrigin(p.hull,i);
 float side=sign(org.z);
 float4 water=contactLine(marks,org.x,side);
 float crest=water.x+clamp(water.y*.29,0.f,1.5f);
 // Include the far end of the longest piece, and the incoming crest ahead.
 for(int j=0;j<3;j++){
    float x=org.x+float(j)*min(2.6f,p.speed*.205);
    float3 tip=q.o+p.scale*(q.a*x+q.c*(org.z+side*(j==1?.42:1.38)));
    float2 uv=tip.xz+p.cam;
    float2 u=uv-float2(d.sample(tile,uv/sizes[0],0,level(0)).xz);
    float z=float(d.sample(tile,u/sizes[0],0,level(0)).y)+float(d.sample(tile,u/sizes[1],1,level(0)).y);
    float local=(z-p.eye-tip.y)/p.scale+localTrail(wake,(tip.xz-p.focus)/p.scale,p).x;
    crest=max(crest,local);
 }
 float sill=org.y-.44;
 bool lower=p.hull>=5?(i<12||org.y<2.8):i<28;
 // Secure the whole lower deck in a gale. In swells the decision is
 // local to each port on that side and accounts for heel and pitch.
 bool danger=(lower && p.rough>.84)||crest>sill-.18||
             (lower && p.rough>.5 && (q.slam>.45||q.c.y*side<-.11));
 float4 last=p.frame?marks[portBase+i]:float4(danger?1.:0.,0,0,0);
 float dt=p.dt/.82;
 float hold=danger?2.55:max(0.f,last.y-dt);
 if(crest>sill-.53 && last.x>.01)hold=max(.48f,hold);
 float travel=saturate(last.x+dt*(hold>0.?2.8:-1.05));
 // Emergency limit for a steep, unresolved breaker. No protruding
 // muzzle may remain below the gunport sill during an overtopping.
 if(hold>0. && crest>sill && (!p.frame||dt>0.))travel=max(travel,.54f);
 marks[portBase+i]=float4(travel,hold,crest,sill);
}
