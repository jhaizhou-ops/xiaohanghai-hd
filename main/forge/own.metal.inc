// 玩家捏的船：每条有自己的船形，代替按船型号查的表。表是 build.cpp 的 tableOut 写的，240 个数。
// 只在编成捏船那份着色器（FORGE_SHIP）时进来。同一片海上普通船和捏的船混着，所以每样都先问一声是不是捏的。
// 0：水线上船尾、船头，沉、斜　1：龙骨、往一边歪、一格几米、有　2：甲板两头，灯离中线、灯的 x　3：灯的高、船尾的斜、双体离中线、停着不动
// 自己那份压在 Params.aimC 前三十格：每个数 16 位，千分之一格一档；后三十格是海战瞄准，写的那头在 own.h
struct OwnForm{constant Params& p;};                        // 眼下画的这条船自己带着的
struct KinForm{constant float4* f;uint at;};                // 水面着色器认的那几条：同一块缓冲，每条六十格，0 是旗舰，后面照僚舰的次序。传来传去的只有“从第几格起”，不传挑出来的地址：骁龙读那种会错
inline bool forged(constant Params& p){return (p.crest.x>>16&31u)>16u;}      // 哪一格不要紧，形状都在自己带着的表里。21 位往上是打仗的旗号（colours127.inc），别往那儿放
inline float signed16(uint w,uint high){const int v=int(w>>(16u*high)&65535u);return float(v-((v&32768)<<1));}      // 带正负的 16 位。不写成 short(…)：编译器会合成“整格换个看法”，安卓和 Windows 的转换器不认
inline float formAt(OwnForm s,uint i){return signed16(s.p.aimC[i>>3][i>>1&3u],i&1u)*.001f;}
inline float formAt(KinForm s,uint i){return s.f[s.at+(i>>2)][i&3u];}
inline float4 formRow(constant Params& p,uint k){const OwnForm s={p};return float4(formAt(s,4u*k),formAt(s,4u*k+1u),formAt(s,4u*k+2u),formAt(s,4u*k+3u));}
template<class F> inline float forgeAt(F s,uint base,float u){const float f=saturate(u)*35.f;const uint i=min(uint(f),34u);return mix(formAt(s,base+i),formAt(s,base+i+1u),f-float(i));}
template<class F> inline float forgeBow(F s){return formAt(s,1);}
template<class F> inline float2 forgeRange(float y,F s){return float2(formAt(s,0),formAt(s,1))+float2(-.09f,.16f)*clamp(y,-2.f,3.f);}
template<class F> inline float forgeBeam(float x,F s){const float a=formAt(s,0),b=formAt(s,1);return forgeAt(s,16u,(x-a)/(b-a));}
// 水线再低也留一根龙骨的宽：船给大浪抬起五米，九个截面全是零，浮力那步（hydro.inc 的 integratePose）拿它们的和当除数，姿态成了坏数，这条船从此不见，水面剩个白洞
template<class F> inline float forgeSection(float x,float y,F s){const float l=formAt(s,0),r=formAt(s,1),u=(x-l)/(r-l),a=forgeAt(s,16u,u),k=y*formAt(s,6)/1.5f;return k<0.f?a*max(.06f,1.f+.30f*k):mix(a,forgeAt(s,52u,u),min(k,1.6f));}
template<class F> inline float forgeOn(float x,F s){const float a=formAt(s,8),b=formAt(s,9);return (x-a)/(b-a);}
template<class F> inline float3 forgePlank(F s,float x){const float u=forgeOn(x,s),d=forgeAt(s,88u,u);return float3(d,forgeAt(s,124u,u),forgeAt(s,160u,u)-d);}
inline float forgeSheer(float x,constant Params& p){const OwnForm s={p};return forgeAt(s,88u,forgeOn(x,s));}
// 海战里第 i 门炮指着哪儿（船身坐标），开火多久了
inline float4 forgeAim(constant Params& p,uint i){const uint4 r=p.aimC[30u+(i>>1u)];const uint2 v=i&1u?r.zw:r.xy;return float4(float3(signed16(v.x,0u),signed16(v.x,1u),signed16(v.y,0u))/32767.,signed16(v.y,1u)*.001);}
// 浪头高过甲板时往两边让开，别从甲板里冒出来。和 freeboard.inc 的 divertSea 一个算法，甲板多高多宽问这条船。捏的船干舷可以很矮，水面网格又粗，所以要压到甲板下四分之三格：只压到贴着甲板，中段的船舷会断断续续被水盖住（蜗牛那条）
template<class Q> inline float forgeDivert(thread float3& pos,device const Q& q,float size,KinForm s){
 const float3 v=(pos-q.o)/size;if(max(abs(v.x),abs(v.z))>25.)return 0.;const float y=dot(v,q.b),x=dot(v,q.a),z=dot(v,q.c),a=formAt(s,8),b=formAt(s,9);if(abs(z)>11.||x<a-3.5||x>b+3.5)return 0.;
 float3 deck=forgePlank(s,clamp(x,a+.2f,b-.2f));const float tip=formAt(s,5),low=formAt(s,2),ct=cos(tip),st=sin(tip),mid=st*(deck.x-low),half_=ct*deck.y;      // 头重脚轻的船歪着（forgeV 里才歪），甲板跟着斜
 deck.x=low+((deck.x-low)-st*clamp(z,mid-half_,mid+half_))/ct;const float clearance=y-deck.x+.75;if(clearance<=0.)return 0.;
 const float2 edge=float2(max(a-x,x-b),abs(z-mid)-half_);const float outside=length(max(0.f,edge))+min(0.f,max(edge.x,edge.y)),rise=min(2.f,clearance),skirt=2.6+.52*rise;
 const float weight=1.-smoothstep(.95,skirt,outside),wrap=smoothstep(-.10,.35,outside)*smoothstep(.11,.84,clearance),drop=(clearance-wrap*min(.30f,.08+.40*deck.z))*weight,squeeze=smoothstep(0.,.96,clearance)*4.*weight*(1.-weight);
 pos.y+=(.22*squeeze-drop)*(size/q.b.y);return saturate(.72*squeeze+smoothstep(.05,1.02,drop)*(1.-smoothstep(.12,1.56,-outside)));
}
inline float2 hullRange(float y,constant Params& p){return forged(p)?forgeRange(y,OwnForm{p}):hullRange(y,p.hull);}
inline float halfBeam(float x,constant Params& p){return forged(p)?forgeBeam(x,OwnForm{p}):halfBeam(x,p.hull);}
inline float sectionWidth(float x,float y,constant Params& p){return forged(p)?forgeSection(x,y,OwnForm{p}):sectionWidth(x,y,p.hull);}
inline float foreWater(constant Params& p){return forged(p)?formAt(OwnForm{p},1):foreWater(p.hull);}
inline float sternWater(constant Params& p){return forged(p)?formAt(OwnForm{p},0):sternWater(p.hull);}
struct Keel{uint hull;KinForm s;bool own;};
#define KEEL_OF(hull,seat) keelOf(hull,kin,uint(seat)*60u)
#define KIN_INPUT constant float4* kin [[buffer(19)]],
#define KIN_PARAM constant float4* kin,
#define KIN_ARG kin,
inline Keel keelOf(uint hull,constant float4* f,uint at){return {hull,{f,at},f[at+1u].w>.5f};}
inline float2 hullRange(float y,Keel k){return k.own?forgeRange(y,k.s):hullRange(y,k.hull);}
inline float halfBeam(float x,Keel k){return k.own?forgeBeam(x,k.s):halfBeam(x,k.hull);}
inline float sectionWidth(float x,float y,Keel k){return k.own?forgeSection(x,y,k.s):sectionWidth(x,y,k.hull);}
inline float foreWater(Keel k){return k.own?formAt(k.s,1):foreWater(k.hull);}
inline float sternWater(Keel k){return k.own?formAt(k.s,0):sternWater(k.hull);}
// 手绘：画的是透明底的一张图，颜料吃进布里，跟着布的明暗走
inline float3 forgePaint(float3 base,float3 raw,float2 at,constant Params& p,texture2d<half> ink){
 if(any(at<0.)||any(at>1.))return base;constexpr sampler s(coord::normalized,address::clamp_to_edge,filter::linear,mip_filter::linear);float4 c=float4(ink.sample(s,at));if(c.a<.004)return base;
 if(formRow(p,49).x>3.5)c.rgb=pow(c.rgb/c.a,float3(1./2.2))*c.a;      // 没自己画过的帆印船队的纹章，那张图是线性的
 const float weave=clamp(dot(base,float3(.3,.6,.1))/max(.05f,dot(raw,float3(.3,.6,.1))),.6f,1.25f);return base*(1.-.95*c.a)+c.rgb*.95*weave;}
inline float3 forgeFire(float3 fire,constant Params& p){const float3 c=formRow(p,50).xyz;return dot(fire,float3(.45,.45,.10))/max(.12f,dot(c,float3(.45,.45,.10)))*c;}      // 灯是什么颜色，光就是什么颜色
