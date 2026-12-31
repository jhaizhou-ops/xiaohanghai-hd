#include "model/ports.inc"
#include "model/lightOpenPorts.inc"
#include "model/galleonOpenPorts.inc"
#include "model/hinge5.inc"
#include "model/hinge6.inc"
#include "model/lightChase.inc"
#include "model/galleonChase.inc"
#include "model/lightRunner.inc"
#include "model/galleonRunner.inc"
#include "model/hinge15.inc"
#include "model/lineChase.inc"
#include "model/lineRunner.inc"
#include "model/frigateRunner.inc"
#include "model/frigateChase.inc"
#include "model/hinge14.inc"
#include "model/lightPorts.inc"
#include "model/carrackPorts.inc"
#include "model/hinge27.inc"
#include "model/hinge28.inc"
#include "model/hinge29.inc"
#include "model/coasterChase.inc"
#include "model/junkChase.inc"
#include "model/traderChase.inc"
#include "model/coasterRunner.inc"
#include "model/junkRunner.inc"
#include "model/traderRunner.inc"
#include "model/junkPorts.inc"
#include "model/coasterPorts.inc"
#include "model/traderPorts.inc"
#include "model/galleyPorts.inc"
#include "model/galiotPorts.inc"
#include "model/realPorts.inc"
#include "model/galleassPorts.inc"
#include "model/sekiPorts.inc"
#include "model/atakePorts.inc"
#include "model/hinge30.inc"
#include "model/hinge31.inc"
#include "model/hinge32.inc"
#include "model/hinge33.inc"
#include "model/tekkoPorts.inc"
#include "model/suePorts.inc"
#include "model/atlasPorts.inc"
#include "model/hinge24.inc"
#include "model/dhowChase.inc"
#include "model/dhowRunner.inc"
#include "model/hinge25.inc"
#include "model/sambukChase.inc"
#include "model/sambukRunner.inc"
#include "model/hinge26.inc"
#include "model/xebecChase.inc"
#include "model/xebecRunner.inc"

#include "pivot34.inc"
#include "model/naval34/fleet.inc"
// The hard-sail family shares artillery, never the European sail transform.
inline bool eastBattery(uint h){return h>=7u && h<=9u;}
inline bool wasenGun(uint h){return h>=14u && h<=17u;}
inline bool arabHull(uint h){return h>=18u && h<=20u;}
inline bool rebated(uint h){return yard34(h)||arabHull(h)||wasenGun(h)||eastBattery(h)||h==0u||h==5u||h==29u||h==30u;}
inline uint sideSeats(uint h){return !h?56u:h>=18u?uint(atlasDecks[h-18].rooms.w):(h==2u||h==3u||h==8u||h>=10u)?12u:24u;}
inline bool endSeat(uint h,uint i){return i>=sideSeats(h)&&i<sideSeats(h)+endCount34[h];}
float4 gunBed(uint hull,uint i){
 if(hull==18u && i<14u)return dhowRunner[i];
 if(hull==19u && i<26u)return sambukRunner[i];
 if(hull==20u && i<26u)return xebecRunner[i];
 if(hull==7u && i<26u)return junkRunner[i];
 if(hull==8u && i<14u)return coasterRunner[i];
 if(hull==9u && i<26u)return traderRunner[i];
 if(!hull&&i<60u)return galleonRunner[i];
 if(i<28u){
   if(hull==5u)return lightRunner[i];
   if(hull==29u)return frigateRunner[i];
   if(hull==30u)return lineRunner[i];
 }
 if(endSeat(hull,i))return float4(1.,0.,.12,.19);
 return float4(0.);
}
float3 gunOrigin(uint hull,uint i){
 if(!hull)return i<56?galleonOpenMount[i]:galleonChase[i-56];
 if(hull==5)return i<24?lightOpenMount[i]:lightChase[i-24];
 if(i>=24 && (hull==29||hull==30))return hull==29?frigateChase[i-24]:lineChase[i-24];
 if(hull==18u && i>=12u)return dhowChase[i-12];
 if(hull==19u && i>=24u)return sambukChase[i-24];
 if(hull==20u && i>=24u)return xebecChase[i-24];
 if(hull>=18)return atlasPort(hull,i);
 if(hull==11)return galiotMount[i];
 if(hull==17)return sueMount[i];
 if(hull==16)return tekkoMount[i];
 if(hull==15)return atakeMount[i];
 if(hull==14)return sekiMount[i];
 if(hull==13)return galleassMount[i];
 if(hull==12)return realMount[i];
 if(hull==10)return galleyMount[i];

 if(hull==2)return latinaMount[i];
 if(hull==3)return redondaMount[i];
 if(hull==4)return naoMount[i];
 if(hull==6)return carrackMount[i];
 if(hull==7)return i<24?junkMount[i]:junkChase[i-24];
 if(hull==9)return i<24?traderMount[i]:traderChase[i-24];
 if(hull==8)return i<12?coasterMount[i]:coasterChase[i-12];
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
 bool chase=endSeat(p.hull,i);
 if(i>=sideSeats(p.hull)&&(!chase||(p.battery50.w==0.&&(yard34(p.hull)||wasenGun(p.hull)))))return;
 float3 org=p.battery50.w>0.&&chase?chase34(p.hull,i-sideSeats(p.hull)):gunOrigin(p.hull,i);
 float side=sign(org.z);
 float4 water=contactLine(marks,clamp(org.x,-17.f,18.f),side);
 float crest=water.x+clamp(water.y*.29,0.f,1.5f);
 // Include the far end of the longest piece, and the incoming crest ahead.
 for(int j=0;j<3;j++){
    float x=org.x+float(j)*min(2.6f,p.speed*.205);
    float reach=j==1?.42:(chase&&(arabHull(p.hull)||eastBattery(p.hull))?2.07:1.38);
    float3 tip=q.o+p.scale*(q.a*(chase?x+sign(org.x)*reach:x)+q.c*(chase?org.z:org.z+side*reach));
    float2 uv=tip.xz+p.cam;
    float2 u=uv-seaBasis(float2(d.sample(tile,spectralUV(uv,0,p),0,level(0)).xz),p.world.zw);
    float z=float(d.sample(tile,spectralUV(u,0,p),0,level(0)).y)+float(d.sample(tile,spectralUV(u,1,p),1,level(0)).y);
    float local=(z-p.eye-tip.y)/p.scale+localTrail(wake,(tip.xz-p.focus)/p.scale,p).x;
    crest=max(crest,local);
 }
 float sill=org.y-.44;
 bool lower=gunBed(p.hull,i).x>0.?false:p.hull>=18?(p.hull!=30||i<12):p.hull==9?(org.y<2.8):p.hull>=5?(i<12||org.y<2.8):i<28;
 // Secure the whole lower deck in a gale. In swells the decision is
 // local to each port on that side and accounts for heel and pitch.
 // In a fight for their lives the crew keep them open, whatever comes in.
 bool battle=p.battery50.w>0.;
 bool danger=!battle&&((lower && p.rough>.84)||crest>sill-.18||
             (lower && p.rough>.5 && (q.slam>.45||q.c.y*side<-.11)));
 float4 last=p.frame?marks[portBase+i]:float4(danger?1.:0.,0,0,0);
 float dt=p.dt/.82;
 float hold=danger?2.55:battle?0.f:max(0.f,last.y-dt);
 if(!battle && crest>sill-.53 && last.x>.01)hold=max(.48f,hold);
 bool secure15=rebated(p.hull) && p.battery50.w==0. && p.banks.w>14.;
 if(wasenGun(p.hull)||galley34(p.hull))secure15=(p.stowG&(1u<<i))!=0;
 if(battle)secure15=((i<32?p.stowG:p.stowHi)&(1u<<(i&31)))!=0;
 float travel=saturate(last.x+dt*(hold>0.?2.8:battle?(secure15?1.43:-1.26):secure15?.86:rebated(p.hull)&&p.battery50.w==0.?-.86:-1.05));
 if(!p.frame&&secure15)travel=1.;
 // Emergency limit for a steep, unresolved breaker. No protruding
 // muzzle may remain below the gunport sill during an overtopping.
 if(hold>0. && crest>sill && (!p.frame||dt>0.))travel=max(travel,.54f);
 marks[portBase+i]=float4(travel,hold,crest,sill);
}
