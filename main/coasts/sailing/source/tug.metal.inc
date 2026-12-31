// 拖船的缆：从前一条的船尾到她的船头。两头钉在各自的船身上，跟着一起颠；中间垂下去，两船靠近时垂得多些。见 tug104.inc
struct TugRope {float2 size;uint2 hull;float rest,wide;float2 spare;};      // size：前船、她的大小；rest：绷直时多长，镜头里的单位
struct TugView {float4 clip [[position]];float3 eye;float along,side;half3 light [[flat]];};
inline float3 tugLine(float3 A,float3 B,float sag,float t){return mix(A,B,t)-float3(0.,4.*sag*t*(1.-t),0.);}
vertex TugView tugV(uint i [[vertex_id]],constant Params& p [[buffer(0)]],device const Pose& a [[buffer(1)]],device const Pose& b [[buffer(2)]],constant TugRope& r [[buffer(3)]],texture2d<half> light [[texture(0)]]){
    const float2 from=float2(sternX(4.3,r.hull.x)+.25,4.3),to=float2(foreWater(r.hull.y)+1.1,4.1);
    const float3 A=a.o+r.size.x*(a.a*from.x+a.b*from.y),B=b.o+r.size.y*(b.a*to.x+b.b*to.y);
    const float d=length(B-A),slack=d*(.006+.02*saturate(3.*(r.rest/d-1.))),sag=sqrt(.375*d*slack);
    const float t=float(i>>1)/40.;const float3 P=tugLine(A,B,sag,t),go=normalize(tugLine(A,B,sag,min(1.f,t+.02))-tugLine(A,B,sag,max(0.f,t-.02))),out=normalize(cross(go,normalize(P)));
    const float wide=max(r.wide,.62*P.z/(focal*p.height));                       // 再远也留得住一个像素上下
    TugView o;o.side=i&1?1.:-1.;o.eye=P+out*(o.side*wide);o.along=t*d/max(.001f,r.wide);o.clip=projectHull(o.eye,p);const Lighting E=incidentAt(light,P,p);o.light=half3(E.sun,E.ambient,E.veil);return o;
}
fragment half4 tugF(TugView a [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> sky [[texture(2)]]){
    const float across=saturate(1.-a.side*a.side),fine=saturate(1.-fwidth(a.along)*.35);                  // 三股麻绳拧着
    const float3 dye=float3(.60,.51,.38)*(.82+.18*fine*sin(1.7*a.along+2.6*a.side));const Lighting E={float(a.light.x),float(a.light.y),float(a.light.z)};
    const float3 air=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient),blue=mix(float3(.102,.367,.451),float3(.095,.182,.252),E.veil),solar=sunlightColor(p)*float3(1.188,1.105,1.047);
    const float3 col=sceneLight(illuminate(dye,air,blue,.55+.35*sqrt(across),1.,1.,1.,solar*E.sun*(.35+.45*sqrt(across))),p);
    return half4(half3(coastAir(col,length(a.eye.xz)/p.chart.z,1.,a.clip.xy,p,sky)),1.h);
}
