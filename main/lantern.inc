#ifdef FORGE_SHIP
#define LAMP_FIRE(c) forgeFire(c,p)                         // 捏的船灯是什么颜色，光就是什么颜色
#else
#define LAMP_FIRE(c) c
#endif
// Lantern anchors follow the yard model. An occluded light is depth-tested
// against the ship; no global post effect or screen-fixed glow.
#include "model/lanternD.inc"
// Lit from dusk, and by day as well once the fog is thick.
float lampsOn(constant Params& p){return max(1.-smoothstep(.14,.85,p.skyTime.y),smoothstep(.30,.62,p.climate.z));}
float3 lampAnchor(uint hull,float side){
 if(hull>=18)return atlasDecks[hull-18].lights*float3(1.,1.,side);
 if(hull==0)return float3(-17.63,10.86,2.78*side);
 float x=-17.;
 if(hull==17)return float3(-16.10,8.06,3.12*side);
 if(hull==16)return float3(-14.37,6.09,2.92*side);
 if(hull==15)return float3(-14.38,5.74,2.60*side);
 if(hull==14)return float3(-16.639,3.37,2.015*side);
 if(hull==13)return float3(-16.62,4.71,1.89*side);
 if(hull==12)return float3(-16.57,2.94,1.48*side);
 if(hull==11)return float3(-16.38,2.22,1.04*side);
 if(hull==10)return float3(-15.8,3.12,1.05*side);
 if(hull==9)return float3(-17.24,caravelDeck(x,hull)+1.56,3.86*side);
 if(hull==7)return float3(-16.62,caravelDeck(-16.62,hull)+1.48,3.04*side);
 if(hull==8)return float3(-16.84,caravelDeck(-16.84,hull)+1.60,2.63*side);
 if(hull==5)return float3(-17.40,8.30,1.87*side);
 if(hull==6)return float3(x,caravelDeck(x,hull)+1.40,2.16*side);
 if(hull==4)return float3(x,caravelDeck(x,hull)+1.40,1.93*side);
 if(hull==2||hull==3)return float3(x,caravelDeck(x,hull)+1.40,0.);
 return float3(-17.10,caravelDeck(x,hull)+1.18,1.83*side);
}
// 换了整副船壳、尾楼也改了样的，灯挂在自己的地方
float3 lampAt(constant Params& p,float side){
#ifdef FORGE_SHIP
 return float3(formRow(p,2).w,formRow(p,3).x+.8,formRow(p,2).z*side);
#else
 const float4 own=shellPlans[shellOf(p)].lamp;if(own.x<0.)return own.xyz*float3(1.,1.,side);
 return lampAnchor(p.hull,side);
#endif
}
float flicker(float side,constant Params& p){
 float t=p.t+p.watchTime+side*3.;
 return .93+.032*sin(t*8.2)+.036*sin(t*13.6+sin(t*4.3));
}
// Gallery lamps dim by bay, lower deck first. The two stern lanterns
// and their halos share one cut-off clock even after the counter breaks.
inline float galleryD(float side,constant Params& p){
#if defined(DUEL_DAMAGE)
 if(p.battery50.w>0.){
   float t=p.damage51.w-(first52(p.fracture52)<0.?.31:1.43)-.27*side;
   return (1.-smoothstep(.15,1.05,t))*(1.-.78*smoothstep(.02,.18,t)*(1.-smoothstep(.19,.28,t)));
 }
#endif
 return 1.;
}
float3 cabinLight(float3 rgb,float3 P,float3 pigment,uint m,constant Params& p){
 float on=lampsOn(p);
 if(on<.002)return rgb;
 // Preserve dark timber hue and a readable edge on pale sails against
 // a moonlit wave. Keep the inside of the yards and rigging in shadow.
 float fabric=float(m>=4 && m<=8);
 rgb+=on*(.44+.56*p.skyTime.w)*(rgb*(.34+.12*fabric)+pigment*float3(.047,.048,.040));
 if(P.x> -8. || P.y<1.8)return rgb;
 float s=P.z>0?1.:-1.;
 float3 bulb=lampAt(p,s);
 float3 dp=P-bulb;
 float3 fire=float3(1.,.526,.141);
 float pool=.67*max(0.f,1.-length(dp)*.18)/(1.+.83*dot(dp,dp));
 if(p.hull==30){
   float3 corner=P-cornerLampD*float3(1,1,s);
   pool+=.61*max(.0f,1.-length(corner)*.31)/(1.+1.6*dot(corner,corner));
 }
 float glow=0;
 if(m==13u){
   uint b=uint(round(pigment.r*255.))*65536u+uint(round(pigment.g*255.))*256u+uint(round(pigment.b*255.));
   bool window=b==0x214753u || b==0x193239u || b==0x263236u;
   if(window){
     float section=P.x< -17.?floor(P.z+11.5):floor(-P.x);
     glow=.54+.19*sin(13.9*section+1.1*floor(P.y*.61)+p.watchTime);
     if((p.hull==5||p.hull==0)&&b==0x214753u){
       bool large=!p.hull;float bays=large?7.:5.;
       float u=P.x< -17.7?(P.z/(large?5.88:4.64)+.5)*bays:-P.x;
       float v=(P.y-(large?6.54:5.18))/1.47;
       float j=floor(u),e=fract((j+3.1)*.63+floor(v)*.39);
       glow=(.043+smoothstep(.13,.31,e)*(.16+.47*exp(-8.*dot(fract(float2(u,v))-.48,fract(float2(u,v))-.48))+.19*e))*(.95+.05*sin(j+p.t*3.1));
     }
     if(p.hull==7){
       float u=P.x< -17.?abs(P.z)-.52:abs(P.z)>3.35?(P.x+16.96)/1.342:
          P.x< -13.62||P.x> -9.25?(P.z+2.78)/1.112:(P.x+13.62)/1.0925;
       float bay=floor(u), oil=fract(3.75*bay+.35*abs(P.z>0?1.:2.)+.23);
       float core=exp(-7.*powr(abs(fract(u)-.48),2.));
       glow=(.041+.62*core*smoothstep(.2,.69,oil))*(.94+.046*sin(p.t*2.7+bay));
       fire=mix(float3(.95,.35,.084),float3(1.,.58,.21),oil);
     }
     if(p.hull==8 || p.hull==9){
       float u=p.hull==8?(P.x+12.15)/1.433:P.x< -17.?abs(P.z)*.89:(P.x+17.)*.723;
       float k=floor(u)+floor(P.y*.49)*3.+s;
       float seed=fract(k*.63+.241);
       float core=exp(-5.3*powr(abs(fract(u)-.45),2.));
       glow=(.052+(.42*core+.19)*smoothstep(.04,.68,seed))*(.945+.05*sin(p.t*2.8+k*3.2));
       fire=mix(float3(.95,.326,.08),float3(1.,.62,.24),seed);
     }
     if(p.hull==29){
       bool aft=P.x< -17.89;
       float u=aft?P.z/.66+3.:(P.x+17.43)/.756;
       float v=P.y-3.67+(aft?0.:.109*u);
       float cell=fract(.37+floor(u)*(aft?.647:.381)+.13*s*float(!aft));
       float hot=exp(-9.*powr(abs(fract(u)-.44),2.)-3.7*powr(abs(v-.61),2.));
       glow=(.032+smoothstep(.18,.32,cell)*(.185+.54*hot+.18*cell))*(.95+.047*sin(p.t*3.9+u));
       fire=mix(float3(.98,.402,.112),float3(1.,.614,.24),cell);
     }
     if(p.hull==30){
       // Window centres in the arched transom and in the two quarter bays.
       bool aft=P.x < -18.5+.024*P.z*P.z;
       float u=aft?(P.z/6.91+.5)*9.:saturate((P.x+18.74)/5.11)*5.;
       float sill=aft?4.04+.35*powr(abs(P.z)/3.5,2.):4.39-.71*u/5.;
       float h=(P.y-sill)/1.49;
       float j=floor(u),k=floor(h);
       float cell=fract((j+3.7)*(j+2.41)*.37+.437*k+(aft?0.:.29));
       float lighted=smoothstep(.16,.32,cell);
       float flare=exp(-9.*powr(abs(fract(u)-.41),2.)-4.*powr(abs(fract(h)-.36),2.));
       glow=(.047+lighted*(.235+.48*flare+.155*cell))*(.94+.057*sin(p.t*4.1+j*3.7));
       fire=mix(float3(.98,.421,.099),float3(1.,.67,.264),cell);
     }
   }
   if(b==0xffc875u||b==0xe2ad5du)glow=1.24;
 }
 float light=on*flicker((p.hull==2||p.hull==3)?1.:s,p);
#if defined(DUEL_DAMAGE)
 if(p.battery50.w>0.){
   float time=p.damage51.w;
   float bay=fract(floor(.8*P.z)*.717+floor(.83*P.y)*.443+floor(-.71*P.x)*.391);
   float blackout=.19+.76*bay+.12*max(0.,P.y-3.);
   glow*=glow>1.?galleryD(s,p):1.-smoothstep(blackout,blackout+.28,time);
   pool*=galleryD(s,p);
 }
#endif
 return rgb+light*(glow*LAMP_FIRE(fire)+pool*LAMP_FIRE(float3(1.,.48,.18))*(.5+pigment));
}
struct LanternPoint{float4 position [[position]];float2 uv;float glow;};
vertex LanternPoint lanternV(uint i [[vertex_id]],uint j [[instance_id]],constant Params &p [[buffer(0)]],device const Pose& q [[buffer(2)]]){
 float s=(j&1u)? -1.:1.;
 float3 a=j>1?cornerLampD*float3(1,1,s):lampAt(p,s);
#ifdef VOYAGE97
 if(p.crest.x&64u){                                                      // 俘来拖着的没有人住：船尾正中一盏，船头一盏
   const float bow=foreWater(p)-1.1;a=j&1u?float3(bow,caravelDeck(bow,p.hull)+1.7,0.):float3(a.x,a.y,0.);
 }
#endif
#if defined(DUEL_DAMAGE)
 if(p.battery50.w>0.)a=section52(a,hullBand52(a.x,p.fracture52),p);
#endif
 float3 pos=q.o+p.scale*(q.a*a.x+q.b*a.y+q.c*a.z);
 float2 uv=float2(i&1,i>>1)*2.-1.;
 // A light carries farther than the ship under it: far out it stays a point with a
 // soft ring, a few pixels wide, and her own canvas no longer swallows it.
 float away=length(pos)/p.scale,far=smoothstep(130.,300.,away);
 float r=max((p.hull?1.34:1.77)*p.scale,far*.0125*length(pos));
 pos-=normalize(pos)*(mix(.36,min(36.,.2*away),far)*p.scale);
 pos.xy+=uv*r;
 return {projectHull(pos,p),uv,lampsOn(p)*flicker(s,p)*galleryD(s,p)*(1.+.5*far)};
}
#ifdef FORGE_SHIP
fragment half4 lanternF(LanternPoint v [[stage_in]],constant Params& p [[buffer(0)]]){
#else
fragment half4 lanternF(LanternPoint v [[stage_in]]){
#endif
 float d=length(v.uv);
 float opacity=v.glow*(.58*exp(-42.*d*d)+.254*exp(-5.*d))*(1.-smoothstep(.65,1.,d));
#ifdef FORGE_SHIP
 return half4(half3(LAMP_FIRE(float3(1.,.588,.213))),half(opacity));
#else
 return half4(1.h,.588h,.213h,half(opacity));
#endif
}
// Project the flagship's stern lights onto the mean sea. Wind waves
// scatter the reflected patches into narrow, intermittent warm facets.
float3 lanternShimmer(float3 surface,device const Pose& hull,float2 slope,constant Params& p){
 if(p.skyTime.y>.85 || p.scale<.3)return 0.;
 float3 light=lampAt(p,1.);
 float3 center=hull.o+p.scale*(light.x*hull.a+light.y*hull.b);
 float2 m=center.xz*clamp(p.eye/max(1.f,2.*p.eye+center.y),.4f,1.f);
 float2 gap=(surface.xz-m)/p.scale;
 if(dot(gap,gap)>160.)return 0.;
 float2 toward=normalize(m);
 float2 local=float2(dot(gap,float2(toward.y,-toward.x)),dot(gap,toward));
 local+=float2(1.9*slope.x,2.85*slope.y);
 float span=abs(dot(hull.c.xz,float2(toward.y,-toward.x)))*light.z*.82;
 float2 d=float2((abs(local.x)-span)*.83,local.y*.23);
 float glint=exp(-2.3*dot(d,d))*smoothstep(.01,.31,abs(slope.y+.24*slope.x));
 return LAMP_FIRE(float3(.66,.31,.068))*lampsOn(p)*glint*(1.-.76*p.orbit.w);
}
