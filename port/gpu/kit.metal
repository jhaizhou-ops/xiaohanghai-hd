// 叠图层：一张图、一块颜色带圆角和边、一圈影子、一团圆形渐变，各画一个四边形。颜色一律预乘
#include <metal_stdlib>
using namespace metal;
struct Quad{float4 at[2];float4 uv;float4 fill,rim,glow;float4 box;float4 kind;};      // at 四个角（裁剪坐标，两两一组）；uv 起点和大小；box 宽 高 圆角 边宽（像素）；kind 种类、透明度、影子多糊、不透明图
struct Out{float4 pos [[position]];float2 uv,at;};
vertex Out quadV(uint i [[vertex_id]],constant Quad &q [[buffer(0)]]){
 const float2 c=float2(i&1,i>>1);const float4 p=q.at[i>>1];return {float4(i&1?p.zw:p.xy,0,1),q.uv.xy+c*q.uv.zw,(c-.5)*(q.box.xy+2.*q.kind.z*3.)};
}
inline float round_(float2 p,float2 half_,float r){const float2 d=abs(p)-half_+r;return length(max(d,0.))+min(max(d.x,d.y),0.)-r;}
fragment float4 quadF(Out in [[stage_in]],constant Quad &q [[buffer(0)]],texture2d<float> pic [[texture(0)]],texture2d<float> old [[texture(1)]]){
 constexpr sampler s(coord::normalized,address::clamp_to_edge,filter::linear);const int k=int(q.kind.x);float4 c;
 if(k==0){c=pic.sample(s,in.uv);if(q.kind.w>0.)c.a=1.;}
 else if(k==4)c=mix(old.sample(s,in.uv),pic.sample(s,in.uv),q.fill.x);      // 换图时淡过去
 else if(k==3){const float t=saturate(length(in.at/(.5*q.box.xy)));c=mix(q.fill,q.rim,t);}
 else{
  const float d=round_(in.at,.5*q.box.xy,q.box.z);
  if(k==2){const float w=max(q.kind.z,.5);c=q.glow*(1.-smoothstep(-w,w,d));c*=saturate(d+.5);}      // 影子只在外头
  else{const float in_=saturate(.5-d),core=q.box.w>0.?saturate(.5-(d+q.box.w)):in_;c=mix(q.rim*in_,q.fill*in_,q.box.w>0.?core:1.);}
 }
 return c*q.kind.y;
}
// 高斯模糊的一趟：横着或竖着，按权表加
struct Wide{float4 pos [[position]];};
vertex Wide wideV(uint i [[vertex_id]]){return {float4(float2((i<<1)&2,i&2)*2.-1.,0,1)};}
fragment float4 blurF(Wide in [[stage_in]],constant int4 &w [[buffer(0)]],device const float *k [[buffer(1)]],texture2d<float> t [[texture(0)]]){
 const int2 p=int2(in.pos.xy),z=int2(t.get_width(),t.get_height());float4 o=0;
 for(int i=-w.z;i<=w.z;i++){int2 q=p+w.xy*i;if(w.w)q=clamp(q,int2(0),z-1);else if(any(q<0)||any(q>=z))continue;o+=k[abs(i)]*t.read(uint2(q));}
 return o;
}
