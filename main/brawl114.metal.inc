// 甲板上拼刀的人和手里的弯刀，骨头在 brawl114.inc 里摆好
struct Man114 {float4 position [[position]];float3 world;half3 colour;half3 normal;half gloss;};
vertex Man114 manV114(device const HullPoint *h [[buffer(0)]],device const Bone *bones [[buffer(1)]],constant Params &p [[buffer(2)]],device const float4 *ink [[buffer(3)]],uint id [[vertex_id]],uint who [[instance_id]]){
 const uint limb=uint(round(fract(h[id].uv.x)*32.));Man114 o;
 if(limb>13u){o={};o.position=float4(0,0,-1,1);return o;}                    // 望远镜、舵杆这些不带
 const Bone B=bones[who*14u+limb];const float3 w=worldAt(B,h[id].pos.x,h[id].pos.y,h[id].pos.z),n=boneNormal(h[id].uv.y);
 const uint s=h[id].shade,m=(s>>24)&15u;half3 c=half3((s>>16)&255,(s>>8)&255,s&255)/255.h;
 if(m==0u&&(limb<6u||limb==1u))c=mix(c,half3(ink[who].rgb)*(.55h+.9h*dot(c,half3(.3h,.6h,.1h))),half(ink[who].w)*(limb==0u?1.h:.55h));      // 两边的人身上布色不同
 return {projectHull(w,p),w,c*c,half3(normalize(n.x*normalize(B.x)+n.y*normalize(B.y)+n.z*normalize(B.z))),0.h};
}
inline half4 lit114(Man114 in,constant Params &p){
 const float3 N=normalize(float3(in.normal)),L=sunDir(p),V=normalize(in.world);const float day=1.-.75*p.overcast;
 float light=.40+.16*N.y+.72*day*saturate(dot(N,L));float3 c=float3(in.colour)*light;
 if(in.gloss>0.h)c+=float(in.gloss)*(.18+1.6*day*pow(saturate(dot(reflect(V,N),L)),18.));
 return half4(half3(shoulder(mix(sceneLight(c,p),shipVeil45(V,L,p),shipHaze45(length(in.world),in.world.y+p.eye,p.overcast,p)))),1.h);
}
fragment half4 manF114(Man114 in [[stage_in]],constant Params &p [[buffer(0)]]){return lit114(in,p);}
constant uchar edge114[12]={0,1,2,2,1,3,4,6,5,5,6,7};
// 弯刀：四节刀身加护手，握在右手骨头上，刀沿 y
vertex Man114 bladeV114(device const Bone *bones [[buffer(1)]],constant Params &p [[buffer(2)]],uint id [[vertex_id]],uint who [[instance_id]]){
 const Bone B=bones[who*14u+7u];const uint piece=id/12u,v=id%12u;const uint c=edge114[v];const float end=float((c>>1)&1u),edge=float(c&1u)*2.-1.,face=c>3u?1.:-1.;float3 l;
 if(piece<4u){const float t=(float(piece)+end)/4.,w=.030*(1.-.75*smoothstep(.72,1.,t));l=float3(-.10*t*t+edge*w+.02,.09+.70*t,face*.007);}
 else l=float3(edge*.075+.02,.055+.05*end,face*.028);
 const float3 w=worldAt(B,l.x,l.y,l.z);return {projectHull(w,p),w,piece<4u?half3(.52h,.55h,.58h):half3(.42h,.27h,.08h),half3(normalize(B.z*face+B.x*edge*.35)),piece<4u?.9h:.3h};
}
fragment half4 bladeF114(Man114 in [[stage_in]],constant Params &p [[buffer(0)]]){return lit114(in,p);}
// 荡过去抓的缆绳：微微下坠的一条，远了也至少一个像素粗
vertex Man114 ropeV114(constant float4 *ends [[buffer(1)]],constant Params &p [[buffer(2)]],uint id [[vertex_id]],uint who [[instance_id]]){
 const float4 a=ends[2*who],b=ends[2*who+1];const float t=float(id/2)/8.;float3 w=mix(a.xyz,b.xyz,t);const float3 along=b.xyz-a.xyz;w.y-=.05*length(along)*4.*t*(1.-t);
 const float3 across=normalize(cross(along,w));const float half_=max(a.w,.62*w.z/(focal*p.height));w+=across*(id&1u?half_:-half_);
 return {projectHull(w,p),w,half3(.36h,.27h,.16h),half3(-normalize(w)),0.h};
}
