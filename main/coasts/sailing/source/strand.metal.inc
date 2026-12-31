// Statically lit cavities and direct sun use the same shore coordinates as
// the masonry batch. Use physical texture lengths on the bent members.
struct StrandPoint {packed_float3 pos;half2 uv;char4 axis;uchar4 dye;half4 simplify;};
static_assert(sizeof(StrandPoint)==32,"shore vertex stride");
struct StrandView {
    float4 clip [[position]];
    float3 eye;
    half3 normal;
    half4 dye;
    float2 uv;
    uint surface [[flat]];
};
inline float3 strandEye(float3 xyz,constant Params& p,uint i){
    float4 a=p.district[i];
    float2 delta=a.xy+float2(dot(xyz.xz,a.zw),xyz.x*a.w-xyz.z*a.z);
    float2 pos=toEye(delta,p)*p.chart.z+p.focus;
    float sink=12.*smoothstep(530.,848.,length(a.xy))+9.*smoothstep(817.,898.,length(a.xy));
    return float3(pos.x,(xyz.y-sink)*p.chart.z-p.eye,pos.y);
}
inline float3 strandPosition(StrandPoint b,constant Params& p,uint i){
    float dist=length(p.district[i].xy);
    // Collapse a brace onto its centreline before its index range vanishes.
    float blend=b.simplify.w>1.5h?smoothstep(102.,154.,dist):smoothstep(204.,283.,dist);
    return strandEye(float3(b.pos)+float3(b.simplify.xyz)*blend,p,i);
}
vertex BlockMark strandCastV(uint v [[vertex_id]],constant Params& p [[buffer(0)]],
        device const StrandPoint* data [[buffer(1)]],constant uint& i [[buffer(3)]]){
    float3 q=cityProjection(strandPosition(data[v],p,i),p);
    return {float4(q.x*2.-1.,1.-q.y*2.,0.,1.),q.z};
}
inline StrandView strandShape(StrandPoint b,constant Params& p,uint i){
    float3 eye=strandPosition(b,p,i);
    float2 axis=p.district[i].zw;
    float3 n=float3(b.axis.xyz)*(1.f/127.f);
    n.xz=toEye(float2(dot(n.xz,axis),n.x*axis.y-n.z*axis.x),p);
    return {projectHull(eye,p),eye,half3(n),half4(b.dye)*(1.h/255.h),float2(b.uv),uint(b.axis.w)};
}
vertex StrandView strandV(uint v [[vertex_id]],constant Params& p [[buffer(0)]],
        device const StrandPoint* data [[buffer(1)]],constant uint& i [[buffer(3)]]){
    return strandShape(data[v],p,i);
}
vertex StrandView strandMirrorV(uint v [[vertex_id]],constant Params& p [[buffer(0)]],
        device const StrandPoint* data [[buffer(1)]],constant uint& i [[buffer(3)]]){
    StrandView a=strandShape(data[v],p,i);
    float3 x=a.eye;x.y=-x.y-2.*p.eye;a.clip=projectHull(x,p);return a;
}
fragment half4 strandMirrorF(StrandView a [[stage_in]],constant Params& p [[buffer(0)]]){
    if(a.eye.y< -p.eye)discard_fragment();
    float sun=saturate(dot(float3(a.normal),sunDir(p)));
    return half4(a.dye.xyz*a.dye.w*half(.24+.65*sun*(1.-p.overcast)),1.h);
}
fragment half4 strandF(StrandView a [[stage_in]],constant Params& p [[buffer(0)]],constant float& cut [[buffer(6)]],      // 只画到多高：拆房子时从上往下落
       texture2d<half> sky [[texture(2)]],texture2d<half> roofs [[texture(13)]],
       texture2d_array<half> skin [[texture(17)]]){
    constexpr sampler woven(coord::normalized,address::repeat,filter::linear,mip_filter::linear,max_anisotropy(2));
    uint k=a.surface;if((a.eye.y+p.eye)/p.chart.z>cut+(cut<90.?.9*hash(uint3(uint(int(floor(a.uv.x*2.7+a.uv.y*.6))+64),k,5u))-.45:0.))discard_fragment();
    float3 n=float3(a.normal);
    float2 scale=k==0?float2(.227,.204):k==1?float2(.28,.35):k==2?float2(.64,.24):
                 k==3?float2(.24,.34):k==4?float2(.24,.25):float2(1.,.28);
    float4 tex=float4(skin.sample(woven,a.uv*scale,k));
    float3 T=float3(-n.z,0,n.x);
    T*=rsqrt(max(.001f,dot(T,T)));
    n=normalize(n+(.46*(tex.z-.5))*T+(.46*(tex.w-.5))*cross(n,T));
    float relief=mix(1.,tex.x*1.58,k==0?.68:k==5?.55:.89);
    float3 tint=float3(a.dye.rgb)*relief*(1.+float3(.29,.04,-.34)*(tex.y-.5));
    float ambient=float(a.dye.w);
    // The silhouette map is shared with buildings. A hard comparison of
    // filtered heights smears a palm across a roof. Compare depths first,
    // then integrate coverage over the world-space footprint of a frond.
    float3 at=cityProjection(a.eye,p);
    float2 h=float2(.53/1024.,.53/1024.);
    float4 caster=float4(roofs.sample(lin,at.xy-h,level(0)).r,
                         roofs.sample(lin,at.xy+h,level(0)).r,
                         roofs.sample(lin,at.xy+float2(-h.x,h.y),level(0)).r,
                         roofs.sample(lin,at.xy+float2(h.x,-h.y),level(0)).r)*87.;
    float border=castEdge(at.xy,p);
    float shadow=dot(smoothstep(.52,2.78,caster-at.z),float4(.25))*border*(1.-p.overcast);
    float sun=dot(n,sunDir(p));
    float thin=k==5?.29:k==1?.076:.0;
    float diffuse=max(sun,-thin*sun);
    float3 fill=float3(.83,.926,1.)*(.40+.144*n.y+.065*n.x)*(1.-.28*shadow);
    float3 direct=sunlightColor(p)*(.074+.89*diffuse*(1.-(k==0?.76:.89)*shadow))*(1.-p.overcast);
    float3 lit=tint*(fill+direct)*ambient;
    float range=length(a.eye.xz)/p.chart.z;
    float height=(a.eye.y+p.eye)/p.chart.z;
    return half4(half3(coastAir(sceneLight(lit,p),range,height,a.clip.xy,p,sky)),1.h);
}
