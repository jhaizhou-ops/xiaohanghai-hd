// 船上跳的数字：枯笔字从单挑那套图里取形，另染一色；底下垫一层化开的淡影，压在白沫和白帆上也认得出。不描边、不立体。
struct Tally115 {float4 at,cell,ink;};     // at：中心、半宽半高，都按画面的几分之几；cell：取图的左右边、样子（0 字，1 戴帽的水手，2 减号）、浓淡
struct TallyV115 {float4 pos [[position]];float2 uv,in;float kind [[flat]];float shown [[flat]];float3 ink [[flat]];};
vertex TallyV115 tallyV115(uint v [[vertex_id]],uint id [[instance_id]],constant Tally115* all [[buffer(0)]]){
 constant Tally115 &m=all[id];const float2 c=float2(v&1,v>>1);TallyV115 o;const float2 at=m.at.xy+(c*2-1)*m.at.zw;
 o.pos=float4(at.x*2-1,1-at.y*2,0,1);o.uv=float2(mix(m.cell.x,m.cell.y,c.x),c.y);o.in=c*2-1;o.kind=m.cell.z;o.shown=m.cell.w;o.ink=m.ink.rgb;return o;
}
fragment half4 tallyF115(TallyV115 in [[stage_in]],texture2d<half> digits [[texture(0)]]){
 constexpr sampler fine(coord::normalized,address::clamp_to_edge,filter::linear,mip_filter::linear);
 float a,soft;
 if(in.kind<.5){a=digits.sample(fine,in.uv).a;soft=digits.sample(fine,in.uv-float2(0,.02),bias(2.4)).a;}
 else{
   const float2 q=in.in;float d;
   if(in.kind<1.5){
     const float head=max(length(q-float2(0,-.16))-.27,-.23-q.y),body=max((length((q-float2(0,.86))/float2(.62,.66))-1.)*.6,q.y-.80);
     const float2 h=float2(q.x,q.y+.36+.16*q.x*q.x);const float brim=(length(h/float2(.56,.085))-1.)*.085,crown=max((length((q-float2(0,-.40))/float2(.31,.42))-1.)*.31,q.y+.38);
     d=min(min(head,body),min(brim,crown));                                                                  // 宽檐帽、脸、肩
   }else d=(length(float2(max(abs(q.x)-.62,0.),(q.y+.10*q.x)/(.80-.16*q.x)))-.34)*.5;                       // 横着一笔，收笔细一点
   const float w=fwidth(d);a=1.-smoothstep(-w,w,d);soft=1.-smoothstep(-.10,.30,d);
 }
 const float under=.74*soft*(1.-a);
 return half4(half3(in.ink*a+float3(.05,.025,.015)*under),half(a+under))*half(in.shown);
}
