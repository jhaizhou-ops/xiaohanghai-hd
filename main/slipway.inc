// 船厂船台：墩木、撑木、地上的影子，和最后那道出图。船本身走 vessel.inc。见 sea_slip.mm
struct SlipBeam {float4 a,b,wide;};                                     // 一根方木：两头，两个方向各多宽，深浅
struct SlipV {float4 pos [[position]];float3 at,n,tone;};
vertex SlipV slipBeamV(uint v [[vertex_id]],uint j [[instance_id]],constant Params& p [[buffer(0)]],constant SlipBeam* beams [[buffer(1)]],device const Pose& q [[buffer(2)]]){
 const SlipBeam b=beams[j];const float3 u=normalize(b.b.xyz-b.a.xyz),s=abs(u.x)>.9?float3(0,1,0):float3(1,0,0),w=cross(u,s);
 const uint face=v/6,axis=face/2;const float2 k=(float2[]){{-1,-1},{1,-1},{1,1},{1,1},{-1,1},{-1,-1}}[v%6];const float side=face&1?1.:-1.;
 const float3 c=axis==0?float3(side,k):axis==1?float3(k.x,side,k.y):float3(k,side),long3=b.b.xyz-b.a.xyz;
 const float3 P=.5*(b.a.xyz+b.b.xyz)+.5*(long3*c.x+s*b.wide.x*c.y+w*b.wide.y*c.z),n=axis==0?u*side:axis==1?s*side:w*side;
 return {projectHull(q.o+p.scale*(q.a*P.x+q.b*P.y+q.c*P.z),p),float3((c.x*.5+.5)*length(long3),c.y*b.wide.x,c.z*b.wide.y),q.a*n.x+q.b*n.y+q.c*n.z,float3(b.wide.z,axis==0?1.:0.,float(j))};
}
fragment half4 slipBeamF(SlipV v [[stage_in]],constant Params& p [[buffer(0)]],constant float3& sun [[buffer(1)]]){
 const float across=v.tone.y>.5?v.at.y:abs(v.at.y)+abs(v.at.z)*.7,grain=.5+.5*sin(across*34.+sin(v.at.x*1.7+v.tone.z*2.4)*1.6+v.tone.z*5.1),lit=.44+.50*max(0.,dot(normalize(v.n),sun));
 return half4(half3(float3(.58,.475,.345)*v.tone.x*lit*(.86+.18*grain)*(v.tone.y>.5?.82:1.)),1);
}
struct SlipFloor {float4 pos [[position]];float2 at;};
vertex SlipFloor slipFloorV(uint v [[vertex_id]],constant Params& p [[buffer(0)]],constant float4* hull [[buffer(1)]],device const Pose& q [[buffer(2)]]){
 const float2 k=(float2[]){{-1,-1},{1,-1},{1,1},{1,1},{-1,1},{-1,-1}}[v];const float4 h=hull[0];const float2 at=float2(h.x+k.x*h.y*1.5,k.y*(h.z*2.+4.));
 return {projectHull(q.o+p.scale*(q.a*at.x+q.b*h.w+q.c*at.y),p),at};
}
fragment half4 slipFloorF(SlipFloor v [[stage_in]],constant float4* hull [[buffer(1)]]){
 const float4 h=hull[0];const float2 d=float2((v.at.x-h.x)/h.y,v.at.y/(h.z*1.12)),e=float2(d.x*1.04,v.at.y/(h.z*.42));
 const float a=clamp(.42*exp(-1.9*dot(d*d,float2(d.x*d.x*2.2,1.)))+.36*exp(-1.6*dot(e*e,float2(e.x*e.x*2.6,1.))),0.,.66)*smoothstep(1.5,1.02,abs(d.x))*smoothstep(1.8,1.2,abs(d.y));
 return half4(half3(.115,.079,.048)*a,a);
}
// 船台在棚口的日头底下：提亮、收暖、锐一点，写成日志画布的样子（预乘，RGBA）
kernel void slipOut(texture2d<half,access::read> src [[texture(0)]],device uchar4* out [[buffer(0)]],constant uint4& size [[buffer(1)]],uint2 q [[thread_position_in_grid]]){
 const uint2 top=size.xy-1;const float4 c=float4(src.read(q));float4 blur=0;for(int i=0;i<4;i++){const int2 d=(int2[]){{1,0},{-1,0},{0,1},{0,-1}}[i];blur+=.25*float4(src.read(uint2(clamp(int2(q)+d,int2(0),int2(top)))));}
 float3 rgb=c.a>.002?c.rgb/c.a:float3(0);const float3 soft=blur.a>.002?blur.rgb/blur.a:rgb;const float hull=smoothstep(.9,1.,min(c.a,blur.a));
 rgb=rgb*float3(1.27,1.20,1.09)+hull*.34*(rgb-soft);rgb=select(rgb,.58+.36*(1.-exp(-(rgb-.58)/.36)),rgb>.58);
 out[q.y*size.z+q.x]=uchar4(round(255.*clamp(float4(rgb*c.a,c.a),0.,1.)));
}
