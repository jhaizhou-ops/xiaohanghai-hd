// 里斯本的人：街道、码头、城堡三张固定镜头。每一帧谁在哪、多高、走到第几格，由排班表（towns/host/<景>.pack）给出，人物格子在 ports/crowd/lisbon.pack。
// 取样和鞋底的影子跟别的港是同一份（folk.metal）；这里只有里斯本自己的颜色、雾和影子的位置。2026-12-23 以前是逐帧烘好的 .ls（584 MB）。
#include <metal_stdlib>
using namespace metal;
typedef texture2d<float> Picture;
constexpr sampler ink(coord::pixel,filter::linear,address::clamp_to_edge);
#include "ports/cities/folk.metal"
struct Walker { float x,y,h,phase; uint style; };          // style：低 8 位角色，第 8 位朝右镜像，高 16 位脚下明暗 ×32768
struct Air { float haze,colour; };                         // 远处罩多少雾，留多少饱和度
struct Mark { float4 at [[position]]; float2 foot [[flat]]; float unit [[flat]],phase [[flat]],light [[flat]],flip [[flat]]; uint role [[flat]]; };
constant float LIFT=5.;                                    // 排班表里的 y 是鞋底最低处，比格子里的脚下原点低 5 个骨架单位
vertex Mark lisbonV(uint v [[vertex_id]],uint i [[instance_id]],device const Walker *w [[buffer(0)]],device const uint *who [[buffer(1)]],Picture a [[texture(0)]]){
    Walker k=w[who[i]];Mark m;m.role=k.style&255;m.flip=k.style&256?-1.:1.;m.light=float(k.style>>16)/32768.;m.unit=k.h/118.;m.foot=float2(k.x,k.y);m.phase=k.phase;
    float ppu=folkEntry(a,m.role,4).x*.01;float2 s=folkEntry(a,m.role,6)/ppu,o=folkEntry(a,m.role,5)/16./ppu;if(m.flip<0.)o.x=s.x-o.x;
    float2 lo=floor(m.foot-(o+float2(0.,LIFT))*m.unit)-float2(14.,3.),hi=lo+ceil(s*m.unit)+float2(30.,12.),p=mix(lo,hi,float2(v&1,v>>1));      // 四周多出来的给影子
    m.at=float4(p.x/960.-1.,1.-p.y/540.,0.,1.);return m;
}
fragment float4 lisbonF(Mark m [[stage_in]],constant Air &air [[buffer(0)]],Picture a [[texture(0)]],Picture cover [[texture(1)]]){
    float2 k=cover.read(uint2(m.at.xy)).rg;float line=round(k.x*255.),seen=line>253.5||m.foot.y<line*4.?1.-k.y:1.;
    if(seen<=0.)return 0.;                                                          // 屋角、货堆挡住的地方，边缘是柔的
    float2 d=(m.at.xy-m.foot)/m.unit+float2(0.,LIFT),at=d*float2(m.flip,1.);
    float4 v=folk(a,m.role,at,m.unit,m.phase);
    float grey=dot(v.rgb,float3(.3,.59,.11));float3 c=(grey+(v.rgb-grey)*air.colour)*float3(1.01,1.,.965)*m.light;
    float hz=air.haze*clamp((150.-m.unit*118.)/110.,0.,1.);c=c*(1.-hz)+float3(161.,178.,184.)/255.*v.a*hz;
    if(v.a>.996)return float4(c,1.)*seen;                                                // 身上不用算影子
    float2 shade=(d+float2(17.,-3.))/float2(30.,6.),sole=(d-float2(0.,3.))/float2(15.,4.5);
    float sh=.17*exp(-dot(shade,shade))+.13*exp(-dot(sole,sole))+.5*folkFeet(a,m.role,at,m.unit,m.phase);
    if(sh<.012)sh=0.;
    return float4(c+float3(38.,44.,54.)/255.*sh*(1.-v.a),v.a+sh*(1.-v.a))*seen;
}
// 先铺底图
vertex float4 plateV(uint v [[vertex_id]]){return float4(v==1?3.:-1.,v==2?3.:-1.,0.,1.);}
fragment float4 plateF(float4 p [[position]],Picture a [[texture(0)]]){return a.read(uint2(p.xy));}
