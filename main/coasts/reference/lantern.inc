// Lantern anchors follow the yard model. An occluded light is depth-tested
// against the ship; no global post effect or screen-fixed glow.
float lampsOn(constant Params& p){return 1.-smoothstep(.14,.85,p.skyTime.y);}
float3 lampAnchor(uint hull,float side){
 if(hull==0)return float3(-17.63,10.86,2.78*side);
 float x=-17.;
 if(hull==7)return float3(-16.62,caravelDeck(-16.62,hull)+1.48,3.04*side);
 if(hull==8)return float3(-16.84,caravelDeck(-16.84,hull)+1.60,2.63*side);
 if(hull==5)return float3(-17.40,caravelDeck(x,hull)+1.33,1.87*side);
 if(hull==6)return float3(x,caravelDeck(x,hull)+1.40,2.16*side);
 if(hull==4)return float3(x,caravelDeck(x,hull)+1.40,1.93*side);
 if(hull==2||hull==3)return float3(x,caravelDeck(x,hull)+1.40,0.);
 return float3(-17.10,caravelDeck(x,hull)+1.18,1.83*side);
}
float flicker(float side,constant Params& p){
 float t=p.t+p.watchTime+side*3.;
 return .93+.032*sin(t*8.2)+.036*sin(t*13.6+sin(t*4.3));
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
 float3 bulb=lampAnchor(p.hull,s);
 float3 dp=P-bulb;
 float3 fire=float3(1.,.526,.141);
 float pool=.67*max(0.f,1.-length(dp)*.18)/(1.+.83*dot(dp,dp));
 float glow=0;
 if(m==13u){
   uint b=uint(round(pigment.r*255.))*65536u+uint(round(pigment.g*255.))*256u+uint(round(pigment.b*255.));
   bool window=b==0x214753u || b==0x193239u || b==0x263236u;
   if(window){
     float section=P.x< -17.?floor(P.z+11.5):floor(-P.x);
     glow=.54+.19*sin(13.9*section+1.1*floor(P.y*.61)+p.watchTime);
   }
   if(b==0xffc875u||b==0xe2ad5du)glow=1.24;
 }
 float light=on*flicker((p.hull==2||p.hull==3)?1.:s,p);
 return rgb+light*(glow*fire+pool*float3(1.,.48,.18)*(.5+pigment));
}
struct LanternPoint{float4 position [[position]];float2 uv;float glow;};
vertex LanternPoint lanternV(uint i [[vertex_id]],uint j [[instance_id]],constant Params &p [[buffer(0)]],device const Pose& q [[buffer(2)]]){
 float s=j? -1.:1.;
 float3 a=lampAnchor(p.hull,s);
 float3 pos=q.o+p.scale*(q.a*a.x+q.b*a.y+q.c*a.z);
 float2 uv=float2(i&1,i>>1)*2.-1.;
 float r=(p.hull?1.34:1.77)*p.scale;
 pos-=normalize(pos)*(.36*p.scale);
 pos.xy+=uv*r;
 return {projectHull(pos,p),uv,lampsOn(p)*flicker(s,p)};
}
fragment half4 lanternF(LanternPoint v [[stage_in]]){
 float d=length(v.uv);
 float opacity=v.glow*(.58*exp(-42.*d*d)+.254*exp(-5.*d))*(1.-smoothstep(.65,1.,d));
 return half4(1.h,.588h,.213h,half(opacity));
}
// Project the flagship's stern lights onto the mean sea. Wind waves
// scatter the reflected patches into narrow, intermittent warm facets.
float3 lanternShimmer(float3 surface,device const Pose& hull,float2 slope,constant Params& p){
 if(p.skyTime.y>.85 || p.scale<.3)return 0.;
 float3 light=lampAnchor(p.hull,1.);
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
 return float3(.66,.31,.068)*lampsOn(p)*glint*(1.-.76*p.orbit.w);
}
