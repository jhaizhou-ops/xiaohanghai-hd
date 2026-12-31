// 整屏场景的合成，由 glass.metal 引入。算法照 CoreGraphics 的来，和原来处理器画的对过（qa/登岸/比.py）
#include "ground.h"
static float3 groundGlow(float3 c,float4 g,float2 p){       // 一团暖光，三段渐变，加亮
    const float t=distance(p,g.xy)/g.z;if(g.w<=.004||t>=1)return c;const float a=min(1.f,g.w);
    const float4 A(1,.90,.62,a),B(1,.72,.34,a*.32),C(1,.6,.2,0),v=t<.38?mix(A,B,t/.38):mix(B,C,(t-.38)/.62);return min(1.f,c+v.rgb*v.a);
}
static float groundHole(float4 h,float2 p){return 1-saturate((distance(p,h.xy)-h.z)/(h.w-h.z));}
kernel void ground(texture2d<float> a[[texture(0)]],texture2d<float,access::read> under[[texture(1)]],texture2d<float,access::read> add[[texture(2)]],texture2d<float,access::read> page[[texture(3)]],texture2d<float,access::write> o[[texture(4)]],constant LBGround& f[[buffer(0)]],uint2 i[[thread_position_in_grid]]){
    constexpr sampler s(filter::linear,address::clamp_to_edge);const float2 p=float2(i)+.5,u=(p-f.base.xy)/(f.base.z*float2(a.get_width(),a.get_height()));
    float3 c=a.sample(s,u).rgb;
    float k=f.shade.a;if(f.has.z)k*=(1-.8*groundHole(f.hole[0],p))*(1-groundHole(f.hole[1],p));c=mix(c,f.shade.rgb,k);
    c=groundGlow(groundGlow(c,f.glow[0],p),f.glow[1],p);
    const float2 m=float2(i)-f.under.xy,n=float2(i)-f.add.xy;if(all(m>=0&&m<f.under.zw)){const float4 v=under.read(uint2(m));c=c*(1-v.a)+v.rgb;}
    c=min(1.f,groundGlow(groundGlow(c,f.glow[2],p),f.glow[3],p)+f.plus.rgb);if(all(n>=0&&n<f.add.zw))c=min(1.f,c+add.read(uint2(n)).rgb);
    if(f.edge.z>0)c=mix(c,float3(12,5,2)/255,f.edge.z*saturate((p.x-f.edge.x)/(f.edge.y-f.edge.x)));
    const float4 v=page.read(i)*f.top.x;o.write(float4((c*(1-v.a)+v.rgb)*(1-f.top.y),1),i);
}
