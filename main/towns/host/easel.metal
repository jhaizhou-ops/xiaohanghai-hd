// 原程序画面的全部着色器（easel.m）：它只有一种画法，带颜色的贴图铺方块。
#include <metal_stdlib>
using namespace metal;
struct Corner{packed_float3 at;uchar4 ink;packed_float2 uv;};      // 原程序的顶点，24 字节
struct Spot{float4 at [[position]];float4 ink;float2 uv;};
vertex Spot tileV(uint i [[vertex_id]],const device Corner *v [[buffer(0)]],constant float4 &fit [[buffer(1)]]){
    return {float4(v[i].at[0]*fit.x+fit.z,v[i].at[1]*fit.y+fit.w,v[i].at[2]*.5+.5,1),float4(v[i].ink)/255,float2(v[i].uv)};
}
fragment float4 tileF(Spot s [[stage_in]],texture2d<float> t [[texture(0)]],sampler z [[sampler(0)]]){return t.sample(z,s.uv)*s.ink;}
fragment float4 inkF(Spot s [[stage_in]]){return s.ink;}         // 只涂颜色
// 剧情画布：0 是画布，1 是旁边只留字和对话的那张纸（easel.m 的 Under）
struct Two{float4 a [[color(0)]],b [[color(1)]];};
fragment Two tile2F(Spot s [[stage_in]],texture2d<float> t [[texture(0)]],sampler z [[sampler(0)]]){const float4 c=t.sample(z,s.uv)*s.ink;return {c,c};}
fragment Two ink2F(Spot s [[stage_in]]){return {s.ink,s.ink};}
fragment Two tileOnlyF(Spot s [[stage_in]],texture2d<float> t [[texture(0)]],sampler z [[sampler(0)]]){return {t.sample(z,s.uv)*s.ink,float4(0)};}
fragment Two tileCopyF(Spot s [[stage_in]],texture2d<float> t [[texture(0)]],texture2d<float> o [[texture(1)]],sampler z [[sampler(0)]]){constexpr sampler p(filter::nearest);return {t.sample(z,s.uv)*s.ink,o.sample(p,s.uv)*float4(s.ink.rgb*s.ink.a,1)};}
fragment Two wipe2F(constant float4 &c [[buffer(0)]]){return {c,c};}
// 上屏：整张铺满。part 是取原画的哪一块（左上角、宽高，都是 0–1）
vertex Spot showV(uint i [[vertex_id]],constant float4 &part [[buffer(0)]]){
    const float2 p=float2(i&1,i>>1);return {float4(p.x*2-1,1-p.y*2,0,1),float4(1),part.xy+p*part.zw};
}
fragment float4 showF(Spot s [[stage_in]],texture2d<float> t [[texture(0)]]){constexpr sampler z(filter::linear);return float4(t.sample(z,s.uv).rgb,1);}
// 只清画面的一块
vertex float4 wipeV(uint i [[vertex_id]]){return float4(float(i&1)*2-1,1-float(i>>1)*2,0,1);}
fragment float4 wipeF(constant float4 &c [[buffer(0)]]){return c;}
