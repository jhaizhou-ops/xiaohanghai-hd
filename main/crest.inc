// 玩家的纹章上帆上旗。放哪、多大查 crestFit（model/crest_fit.py 从船模网格算的），这里只管染和印。
// p.crest：x 位 0 有没有、1–2 几道边、3 满帆小花、8–15 颜料伸到圆外多远（×128）；y z w 帆、边、旗的颜色。没画过、别人的船是 0，一步都不走
#include "model/crest_fit.inc"
// 顶点上定：第几张帆，看过去要不要左右翻，免得背面是反的。记在 kind 的 20–26 位
uint crestMark(HullPoint h,constant Params& p,device const Pose& q){
#if defined(PLAIN_SEA)&&!defined(FORGE_SHIP)
 return 0u;                                                // 垫底版不认帆上的纹章：骁龙 8 至尊上，顶点多算这一步（或者拆了小数组），整条船连帆多转一个桁角，还在分块的竖线上切断（2026-12-29 内测 某位玩家，4918、4920）。根子没查清以前，老船、新船的垫底顶点要和 0.1.4914 一字节不差；捏的船另一份，照认
#endif
 if(!(p.crest.x&1u))return 0u;
 const uint mat=(h.shade>>24)&15u,joint=h.shade>>28;uint id;float2 along;
 if(joint==8u&&(mat==7u||mat==8u)){
   id=35u+mat;                                               // 42 主旗，43 别的旗
   along=mat==8u&&p.hull>=14u&&p.hull<=17u?float2(-1,0):p.flow.xy;        // 日本船尾那面竖旗插死在杆上，别的顺着风飘
 }else if(mat==5u&&joint>0u&&(joint<4u||joint==9u||joint==10u)){
   const bool added=p.hull<18u&&h.uv.y>50.,atlas=p.hull>=18u||p.hull==5u||!p.hull;
   const uint row=joint<4u?joint-1u:joint-6u,k=added||atlas?uint(liftOf(h.uv.y-(added?64.:0.))):0u;
   id=min(row*7u+k+(added?21u:0u),43u);if(id>41u)return 0u;
   const float turn=clamp(p.brace[p.hull==4u&&row==2u?0u:min(row,2u)],-1.f,1.f);
   along=crestAt[p.hull][id]>50.?swing(float2(0,1),turn):swing(float2(1,0),-turn);
 }else return 0u;
 const float x=crestAt[p.hull][id];const float3 w=along.x*q.a+along.y*q.c,at=q.o+p.scale*(x>50.?x-100.:x)*q.a;
 return (id+1u)<<20|uint(w.x*at.z<w.z*at.x)<<26;
}
struct CrestPlace {float2 at,du,dv;float rim;};               // 离圆心多远，两个方向一格多长，离布边多远；半径是 1
CrestPlace crestPlace(constant CrestFit& f,float2 uv){
 const float4 b=float4(1,uv.x,uv.y,uv.x*uv.y);const float2 c=float2(uv.y*uv.y,uv.x*uv.y*uv.y);CrestPlace r;
 r.at=float2(dot(f.x,b)+dot(f.bow.xy,c),dot(f.y,b)+dot(f.bow.zw,c));
 r.du=float2(f.x.y+f.x.w*uv.y+f.bow.y*c.x,f.y.y+f.y.w*uv.y+f.bow.w*c.x);
 r.dv=float2(f.x.z+f.x.w*uv.x+2.*uv.y*(f.bow.x+f.bow.y*uv.x),f.y.z+f.y.w*uv.x+2.*uv.y*(f.bow.z+f.bow.w*uv.x));
 const float area=abs(r.du.x*r.dv.y-r.du.y*r.dv.x);const float2 e=min(uv,1.-uv);
 r.rim=min(e.x*area/max(1e-3f,length(r.dv)),e.y*area/max(1e-3f,length(r.du)));return r;
}
bool crested(uint kind){return (kind>>20&63u)!=0u;}
// 满帆小花：布边以内横竖都排下整数个，隔行错半格。at 离大圆圆心多远；还回离自己那一朵多远、一朵多大、第几列第几行
struct CrestSpot {float2 at;float size;float2 cell;};
CrestSpot crestSpot(constant CrestFit& f,float2 at,uint hem){
 const CrestPlace mid=crestPlace(f,float2(.5));const float margin=hem>1u?.27f:hem?.20f:.08f;const float2 room=max(float2(length(mid.du),length(mid.dv))-2.*margin,.4f),n=max(round(room/float2(.60f,.54f)),float2(2,1)),cell=room/n;
 const float2 t=at-mid.at;const float row=floor(t.y/cell.y+.5f*n.y),odd=.5f*float(int(row+64.f)&1),col=floor(t.x/cell.x+.5f*n.x-odd);
 return {t-(float2(col+odd,row)+.5f-.5f*n)*cell,.44f*min(cell.x,cell.y),float2(col,row)};
}
// base 是带着补丁、污渍的布色，raw 是这块布原来的颜色：两个一比就是纹路，染过以后照样在
float3 crestPaint(float3 base,float3 raw,float2 uv,uint kind,constant Params& p,texture2d<half> ink){
 const uint id=(kind>>20&63u)-1u;constant CrestFit& f=crestFit[p.hull][id];const bool flag=id>=42u;uv=saturate(uv);
 const CrestPlace a=crestPlace(f,uv);const float aa=max(.002f,.6f*length(fwidth(a.at)));
 const float3 luma=float3(.25,.62,.13);const float worn=clamp(dot(base*base,luma)/max(dot(raw*raw,luma),.02f),.25f,1.7f);
 const float3 grain=flag?float3(1):mix(float3(worn),clamp(base*base/max(raw*raw,.02f),.25f,1.7f),.2f);      // 留明暗，颜色只带一点点，不然旧布的黄绿会透出来
 float3 cloth=unpack_unorm4x8_srgb_to_float(flag?p.crest.w:p.crest.y).rgb*grain;
 const uint hem=p.crest.x>>1&3u;float band=0.;
 if(hem)band=(1.-smoothstep(-aa,aa,abs(a.rim-.115f)-.05f));
 if(hem>1u)band=max(band,1.-smoothstep(-aa,aa,abs(a.rim-.225f)-.018f));
 cloth=mix(cloth,unpack_unorm4x8_srgb_to_float(p.crest.z).rgb*grain,.94f*band);
 constexpr sampler s(coord::normalized,address::clamp_to_zero,filter::linear,mip_filter::linear,max_anisotropy(8));
 const float reach=max(1.f,float(p.crest.x>>8&255u)/128.f);float2 t=a.at;float size=1.,show=1.;
 if(p.crest.x&8u&&!flag){                                     // 满帆小花：三角帆斜边上放不下的不印
   const CrestSpot spot=crestSpot(f,t,hem);const float margin=hem>1u?.27f:hem?.20f:.08f;t=spot.at;size=spot.size;
   const float det=a.du.x*a.dv.y-a.du.y*a.dv.x;const float2 d=-t,back=uv+float2(d.x*a.dv.y-d.y*a.dv.x,a.du.x*d.y-a.du.y*d.x)/(abs(det)<1e-4f?1e-4f:det);
   show=float(all(back>0.f)&&all(back<1.f)&&crestPlace(f,back).rim>size+margin-.05f);
 }
 const float k=.5f*reach/size;float2 way=float2((kind>>26&1u)?-k:k,k);
 float4 paint=float4(ink.sample(s,t*way+.5f,gradient2d(dfdx(a.at)*way,dfdy(a.at)*way)))*show;
 // 颜料落在布上：布纹高处先沾，薄的地方飞白，厚的地方盖实。和画布页同一个算法（交接/试玩/纹章/cloth.js 的 lay）
 const float yarn=flag?.45f:clamp(.45f+.6f*(worn-1.f),.2f,.8f),cover=.95f*smoothstep(yarn*.62f-.10f,yarn*.62f+.20f,paint.a)*smoothstep(0.f,.10f,paint.a);
 cloth=mix(cloth,paint.rgb/max(paint.a,.003f)*mix(float3(1),grain,.7f),cover);
 return sqrt(max(cloth,float3(0)));
}
// 船台问“纹章在画上哪儿”：红绿是离圆心的坐标，蓝是第几张帆；别的东西画黑，照样挡在前面。sea_slip.mm 的 slipAim 读回来反算
half4 slipAim(HullV in,constant Params& p){
 const uint id=in.kind>>20&63u;if(!id||id>42u)return half4(0,0,0,1);
 constant CrestFit& f=crestFit[p.hull][id-1u];float2 at=crestPlace(f,in.uv).at;
 if(p.crest.x&8u){const uint hem=p.crest.x>>1&3u;const CrestSpot a=crestSpot(f,at,hem),b=crestSpot(f,float2(0),hem);at=all(a.cell==b.cell)?a.at/a.size:float2(9);}      // 满帆小花：问的是最靠中间的那一朵
 return dot(at,at)>1.f?half4(0,0,0,1):half4(half2(at*.5f+.5f),half(id)/255.h,1);
}
fragment half4 slipAimF(HullV in [[stage_in]],constant Params& p [[buffer(0)]]){return slipAim(in,p);}
