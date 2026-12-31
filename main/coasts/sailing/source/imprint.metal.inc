// Two-channel plan view. R encodes rock proximity, G canopy shadow.
// Align texels to the map so a camera pan cannot shift the foam contacts.
struct Stamp{float4 pos [[position]];float2 uv;half2 weight;};
float4 stampClip(float2 world,constant Params& p){
    float2 clip=(world-worldOrigin(p))/256.f;
    return float4(clip.x,-clip.y,0.,1.);
}
vertex Stamp rockStamp(uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],
    device const Shingle* stones [[buffer(1)]]){
    Shingle s=rockPart(stones[id],v/6);
    float2 xy=cardCorner(v)*2.-1.;
    float size=s.form.x;
    float2 ext=mix(float2(1.29,.79),float2(1.47,.68),float(s.bed.x))*size;
    float h=s.at.z+s.form.y;
    float footprint=clamp(1.+s.at.z*.22,.62,1.18);
    float2 at=s.at.xy+orientStone((xy*1.83*ext*footprint+size*float2(.085,-.044)),s.form.z);
    return {stampClip(at,p),xy,half2(s.at.w*smoothstep(-.38,.23,h),0.)};
}
vertex Stamp shadeStamp(uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],
    device const GroveTree* trees [[buffer(1)]]){
    GroveTree t=trees[id];
    float2 xy=cardCorner(v)*2.-1.;
    float3 L=sunDir(p);
    float2 worldLight=float2(dot(L.xz,p.world.zw),L.x*p.world.w-L.z*p.world.z);
    float H=t.base.w;
    float2 offset=v<6?float2(0.):-.53*H*worldLight/max(.43,L.y);
    float radius=H*(v<6?.55:.68)*float(t.habit.x);
    float2 at=t.base.xy+offset+xy*radius;
    float power=v<6?.68:(1.-p.overcast)*smoothstep(.06,.47,L.y);
    return {stampClip(at,p),xy,half2(0.,power)};
}
fragment half2 stampF(Stamp a [[stage_in]]){
    float r=length(a.uv);
    return a.weight*half2(1.-smoothstep(.26,.99,r),1.-smoothstep(.09,1.,r));
}
#include "farmdraw.metal.inc"
