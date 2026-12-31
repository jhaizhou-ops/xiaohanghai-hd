// Rigid pieces are built from staggered, bevel-ended timbers. The contact
// plane is shared by all vertices of a piece and samples swell plus wake.
struct Timber52 {float4 origin,shape,motion;};
struct Rib52 {
 float4 position [[position]];
 float3 world;
 float2 grain;
 half3 shade;
};
#include "level52.metal.inc"
constant ushort face52[36]={
  0,2,1,1,2,3, 4,5,6,6,5,7, 0,1,4,4,1,5,
  2,6,3,3,6,7, 0,4,2,2,4,6, 1,3,5,5,3,7};
vertex Rib52 ribV52(constant Params& p [[buffer(0)]],constant Timber52 *parts [[buffer(1)]],
 texture2d_array<half> waves [[texture(0)]],texture2d<half> trail [[texture(1)]],
 uint vid [[vertex_id]],uint id [[instance_id]]){
 auto a=parts[id];uint plank=vid/36,corner=face52[vid%36];
 float3 q=float3(corner&1,(corner>>1)&1,(corner>>2)&1)*2.-1.;
 float2 axis=a.shape.zw,side=float2(-axis.y,axis.x);
 float2 center=a.origin.xy;float size=a.shape.x;
 float reach=2.18*size;
 float bow=level52(center+axis*reach,p,waves,trail);
 float aft=level52(center-axis*reach,p,waves,trail);
 float crossfall=(level52(center+side*size,p,waves,trail)-level52(center-side*size,p,waves,trail))/(2.*size);
 float height=.32*(bow+aft)+.36*level52(center,p,waves,trail);
 float wet=a.motion.w;
 float angle=atan((bow-aft)/(2.*reach))*wet+a.motion.x;
 float roll=atan(crossfall)*wet+a.motion.y;
 float3 F=float3(axis.x*cos(angle),sin(angle),axis.y*cos(angle));
 float3 across=float3(side.x,0,side.y);
 float3 vertical=normalize(cross(across,F));
 float3 R=across*cos(roll)+vertical*sin(roll);
 float3 U=vertical*cos(roll)-across*sin(roll);
 float seed=a.motion.z;
 float zig=fract(seed*35.7+plank*.63);
 float3 t;
 half3 shade=half3(.32,.202,.115);
 if(plank<3){
    float extent=1.84+.88*zig;
    t=float3(q.x*extent+(zig-.5)*.47+.15*q.z+.08*q.y,q.y*.094,(float(plank)-1.)*.39+q.z*.186);
    shade+=half3(.118,.085,.044)*half(zig);
 }else if(plank<5){
    t=float3((plank==3?-1.06:.89)+q.x*.136,.194+q.y*.103,q.z*.67);
    shade*=.76h;
 }else{
    t=float3(q.x*1.65,.22+q.y*.112,-.48+q.z*.109);
    shade=half3(.64,.423,.194);
 }
 if(a.shape.y<.5){
   if(plank>1)t=0;
   else if(plank==0)t=float3(q.x*(1.44+1.03*seed)+.22*q.z+.11*q.y,q.y*.16,q.z*(.18+.1*seed));
   else t=float3(q.x*.167-.62,.13+q.y*.13,q.z*(.24+.41*seed)+.12*q.x);
 }
 float3 origin=float3(center.x,mix(a.origin.z,height+(.013+.045*sin(p.t*2.9+seed*31.))*size,wet)-p.eye-a.origin.w,center.y);
 float3 pt=origin+size*(F*t.x+U*t.y+R*t.z);
 return {projectHull(pt,p),pt,t.xz,shade};
}
fragment half4 ribF52(constant Params& p [[buffer(0)]],Rib52 in [[stage_in]],texture2d<half> noise [[texture(0)]]){
 float3 n=cross(dfdx(in.world),dfdy(in.world));
 n*=rsqrt(max(dot(n,n),1.e-9));
 half2 grain=noise.sample(tile,in.grain*float2(.098,.85)+.32,level(1.6)).rg;
 half light=half(.52+.37*abs(n.y)+.13*abs(n.x))+.25h*(grain.x-.5h);
 half3 timber=half3(sceneLight(float3(in.shade*light),p));
 timber=mix(timber,half3(.23,.39,.45),.14h+.075h*grain.y);
 return half4(mix(timber,half3(horizonVeil(p,saturate(dot(normalize(in.world),sunDir(p))))),half(shipHaze45(length(in.world),in.world.y+p.eye,p.overcast,p))),1.h);
}
// The wet part goes into the same map as the hull below, see submergedF83.
fragment half4 ribWetF83(constant Params& p [[buffer(0)]],Rib52 in [[stage_in]],texture2d<half> noise [[texture(0)]],
 texture2d_array<half> waves [[texture(3)]],texture2d<half> trail [[texture(6)]]){
 float y=in.world.y+p.eye;
 float cover=1.-smoothstep(.0,.24,y-level52(in.world.xz,p,waves,trail));
 if(cover<=0.||y< -14.)discard_fragment();
 half2 grain=noise.sample(tile,in.grain*float2(.098,.85)+.32,level(1.6)).rg;
 half2 dye=in.shade.rg*(.62h+.25h*grain.x);
 return half4(saturate(dye),half((y+14.)/20.),1.h)*half(cover);
}
