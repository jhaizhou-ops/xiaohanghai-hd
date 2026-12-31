struct BayV {float4 clip [[position]];float3 rgb,point,normal;};
struct Timber {float4 o,extent;};
vertex BayV timberV(uint v [[vertex_id]],uint j [[instance_id]],constant Params& p [[buffer(0)]],
 device const Pose& pose [[buffer(2)]],device const Timber* pieces [[buffer(7)]],device const float4* marks [[buffer(2+1)]]){
 Timber part=pieces[j];uint face=v/6,axis=face/2;
 float3 n=0; n[axis]=face&1?1.:-1.;
 float3 s=n;
 int k=(int[]){0,1,2,2,3,0}[v%6];
 s[(axis+1)%3]=k==1||k==2?1.:-1.;s[(axis+2)%3]=k>=2?1.:-1.;
 float3 offset=.5*s*part.extent.xyz;
 float a=part.extent.w;
 if(a>9.){
   float4 wet=contactLine(marks,part.o.x,part.o.z);
   bool shut=p.rough>.81 || wet.x>part.o.y-.72 || wet.z>part.o.y-.52;
   if((a>10.5)!=shut)offset=0;
   a=0;
 }
 float2x2 turn=float2x2(float2(cos(a),sin(a)),float2(-sin(a),cos(a)));
 offset.xy=turn*offset.xy;n.xy=turn*n.xy;
 float3 P=part.o.xyz+offset;
 uint c=uint(part.o.w);
 float3 base=float3((c>>16)&255,(c>>8)&255,c&255)/255.;
 if(const uint fame=p.crest.x>>4&3u)base=fame==2u?legendDye(fame,0u,base,P)*1.6:base*.5;      // 甲板上的货箱跟着终极船的木色
 float3 at=pose.o+p.scale*(pose.a*P.x+pose.b*P.y+pose.c*P.z);
 return {projectHull(at,p),base,P,n};
}
fragment half4 timberF(BayV v [[stage_in]],constant Params& p [[buffer(0)]]){
 float3 pt=v.point;
 float3 N=v.normal;
 float grain=.038*sin(pt.y*67.+pt.x*5.+sin(pt.z*9.))+.019*sin(21.*pt.x+pt.y*33.);
 float shade=.73+.27*dot(N,normalize(float3(-.22,.41,-.95)));
 float3 c=v.rgb*shade*(1.+grain);
 if(p.drydock){
  c*=1.03-.37*pt.z;
  float y=pt.y-p.stow.x+pt.x*p.stow.y;
  c=mix(c,float3(.018,.19,.245),.39*(1.-smoothstep(-.02,.0,y)));
  c=mix(c,float3(.51,.86,.91),.9*(1.-smoothstep(.012,.031,abs(pt.y))));
  c=mix(c,float3(1.,.63,.12),1.-smoothstep(.016,.04,abs(y)));
 }else c=sceneLight(c*(1.-.39*p.overcast),p);
 return half4(half3(c),1.);
}
