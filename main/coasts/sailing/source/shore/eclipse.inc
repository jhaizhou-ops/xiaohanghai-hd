// Chart-space depth. Project along the solar ray to sea level. Unchanged
// time of day reuses the map independently of ship and camera movement.
struct SunPoint {float4 pos [[position]];float2 uv;};
float2 shoreRay(float3 light){return light.xz/max(.102f,light.y);}
float2 shadeCoord(float3 v,float3 light,float eyeX){
    float anchor=64.*floor((eyeX+32.)/64.);
    return (v.xz-v.y*shoreRay(light)+float2(256.-anchor,-46.))/float2(512.,320.);
}
float shadeDepth(float height){return (197.-height)/216.;}
vertex SunPoint sunMapV(uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const CapePoint *pts [[buffer(1)]]){
    CapePoint v=pts[id];
    float3 a=float3(v.pos);
    if(v.kind==2.||v.kind==38.||(v.kind>=41.&&v.kind<=44.))return {float4(0,0,-1,1),0};
    float2 uv=shadeCoord(a,shoreSun(p),p.chart.x);
    return {float4(uv*float2(2,-2)+float2(-1,1),shadeDepth(a.y),1.),float2(v.normal.xy)};
}
vertex SunPoint portSunV(uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const PortPoint *pts [[buffer(1)]]){
    // Bake excludes moving actors. No color or kind fetch in the depth pass.
    float3 a=float3(pts[id].pos);
    float2 uv=shadeCoord(a,shoreSun(p),p.chart.x);
    return {float4(uv*float2(2,-2)+float2(-1,1),shadeDepth(a.y),1.),float2(pts[id].normal.xy)};
}
fragment void sunMapF(SunPoint a [[stage_in]]){}
fragment void needlesF(SunPoint a [[stage_in]],texture2d<half> leaves [[texture(0)]]){
    if(leaves.sample(tile,a.uv).a<.41h)discard_fragment();
}
// A city that has just taken over the sun map lets its shadows come up.
float shadeSettled(float vis,constant Params& p){return mix(vis,1.f,saturate((p.chart.w-2.f)/.9f));}
float sunVisibility(float3 P,float3 L,depth2d<float> map,float bias,float eyeX){
    float2 uv=shadeCoord(P,L,eyeX);
    float border=min(min(uv.x,1.-uv.x),min(uv.y,1.-uv.y));
    if(border<=.001)return 1.;
    constexpr sampler penumbra(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);
    float z=shadeDepth(P.y+bias);
    float2 t=.69/float2(map.get_width(),map.get_height());
    float see=map.sample_compare(penumbra,uv+t,z,level(0))+map.sample_compare(penumbra,uv-t,z,level(0))
             +map.sample_compare(penumbra,uv+t*float2(1,-1),z,level(0))+map.sample_compare(penumbra,uv+t*float2(-1,1),z,level(0));
    // Fade in projected coordinates relative to the eye. Re-centering by
    // whole texels preserves the overlap as the camera passes a tile.
    float projected=P.x-P.y*shoreRay(L).x;
    float xweight=1.-smoothstep(166.,220.,abs(projected-eyeX));
    return mix(1.,see*.25,xweight*smoothstep(.001,.046,border));
}
// A sloping receiver must clear the entire bilinear footprint, including
// diagonal faces. Use the unperturbed surface for biased depth. Normal map
// noise belongs to the lighting term and must not move shadow coordinates.
float townVisibility(float3 P,float3 N,float3 L,depth2d<float> map,float eyeX){
    float2 ray=shoreRay(L);
    float2 side=abs(N.xz);
    float step=512.f/float(map.get_width());
    float radius=step*(side.x+side.y);
    float c=dot(N.xz,ray)+N.y;
    float3 back=c<0.?-N:N;
    float3 point=P+back*(radius*.98+.014);
    float2 uv=shadeCoord(point,L,eyeX);
    float edge=min(min(uv.x,1.-uv.x),min(uv.y,1.-uv.y));
    if(edge<=.001)return 1.;
    constexpr sampler wallPCF(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);
    float see=map.sample_compare(wallPCF,uv,shadeDepth(point.y+.048),level(0));
    float xweight=1.-smoothstep(166.,220.,abs(point.x-point.y*ray.x-eyeX));
    return mix(1.,see,xweight*smoothstep(.001,.046,edge));
}
