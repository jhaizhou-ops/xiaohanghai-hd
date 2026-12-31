// 霸者之证（proof.inc）的着色：手里转着看的那件古物、铺着世界海图的桌子。顶点同船首像（figure/carved.h），另带一份“抹干净了几成”。
// 光只有真东西：提灯、洞口或舷窗的天光、桌面地面反上来的光。金属亮不亮全看映着什么。
#include <metal_stdlib>
using namespace metal;
struct Lighting{float ambient;};
#include "../figure/carved.metal.inc"
struct Stage{float4x4 view,sun;float4 eye,lamp,day,warm,cool,low,patch,spot;float2 size;float time,finish;};   // lamp day：朝着光的方向，w 光面有多大；patch：窗格落在桌上的那片日光（中心 x z、半宽、斜率）；spot：桌上一团近光（位置、多亮），桌上或手上那盏灯、合缝里漏出来的光；eye.w：近光收得多快
struct Thing{float4x4 move;float4 matter,tint;float4 more,mouth;};      // mouth：插进鞘里去的那头（往里的方向 x z、鞘口在哪、有没有）； matter：金属、粗糙、水晶、金子只认颜色；tint：罩一层的颜色、几成；more：土多厚、亮几成、尺寸、大小
static float4 into(float4 w,constant Thing &t){if(t.mouth.w>0.){const float in=dot(w.xz,t.mouth.xy)-t.mouth.z;if(in>0.)w.xz-=t.mouth.xy*in;}return w;}      // 过了鞘口的那截收在鞘口里头，外面看不见
struct Grain{packed_float3 p;uint shade;packed_float2 uv;};
struct Bit{float4 at [[position]];float3 w,p;float3 n [[centroid_perspective]];float3 rgb [[centroid_perspective]];float open [[centroid_perspective]];float clean [[centroid_perspective]];};
vertex Bit proofV(uint id [[vertex_id]],device const Grain *g [[buffer(0)]],constant Stage &s [[buffer(1)]],constant Thing &t [[buffer(2)]],device const uchar *c [[buffer(3)]]){
 Bit o;Grain q=g[id];o.p=q.p;o.rgb=float3((q.shade>>16)&255,(q.shade>>8)&255,q.shade&255)/255.;o.open=saturate((-9000.-q.uv[1])/255.);o.clean=c[id]/255.;
 const float3 n=float3(carvedNormal(q.uv,13));const float thick=t.more.x*(1.-smoothstep(.10,.75,o.clean));const float4 w=into(t.move*float4(o.p+n*thick*(.006+.020*patch_(o.p.xy*11.+o.p.z*9.)),1),t);o.w=w.xyz;o.n=normalize((t.move*float4(float3(carvedNormal(q.uv,13)),0)).xyz);o.at=s.view*w;return o;
}
vertex float4 proofCastV(uint id [[vertex_id]],device const Grain *g [[buffer(0)]],constant Stage &s [[buffer(1)]],constant Thing &t [[buffer(2)]]){return s.sun*into(t.move*float4(float3(g[id].p),1),t);}
// 杂色、龟裂都从一张烤好的小图里取（proof.inc 的 proofNoise）：r 一层 g 三层叠起来 b 离龟裂缝多远。32 格一循环，每格 16 像素；px：一个屏幕像素跨多少格
constexpr sampler nq(filter::linear,mip_filter::linear,address::repeat);
typedef texture2d<float> Noise;
static float CH(Noise z,float2 p,float px){return z.sample(nq,p*.03125,level(log2(max(px*16.,.5)))).x;}
static float PA(Noise z,float2 p,float px){return z.sample(nq,p*.03125,level(log2(max(px*16.,.5)))).y;}
static float CR(Noise z,float2 p,float px){return z.sample(nq,p*.03125,level(log2(max(px*16.,.5)))).z;}
static float shut(depth2d<float> cast,float3 w,float3 n,float push,constant Stage &s){
 constexpr sampler c(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);const float4 q=s.sun*float4(w+n*push,1);const float2 u=q.xy*float2(.5,-.5)+.5;if(any(u<0.)||any(u>1.))return 1.;float sum=0;
 const float2 at[5]={{0.,0.},{.9,.35},{-.35,.9},{-.9,-.35},{.35,-.9}};for(int i=0;i<5;i++)sum+=cast.sample_compare(c,u+at[i]*(2.6/2048.),q.z-.0014);return sum*.2;
}
static float crackleOn(Noise z,float3 q,float3 n,float k,float px){const float3 a=abs(n);return CR(z,(a.z>max(a.x,a.y)?q.xy:a.x>a.y?q.zy+.7:q.xz+1.3)*k,px*k);}
static float soil(Noise z,float3 q,float px){return .62*PA(z,q.xy*26.+q.z*19.,px*32.)+.38*CH(z,q.zy*83.+q.x*61.,px*100.);}
static float lobe(float3 r,float4 l,float rough){const float k=1.-dot(r,l.xyz),w=l.w+rough*rough*.9;return exp(-k/(w*w+.0008))*(l.w*l.w+.0008)/(w*w+.0008);}     // 一盏灯、一扇窗在镜面里的样子：越糙越大越淡，总量不变
static float3 world(float3 r,float rough,constant Stage &s,texture2d<float> room){       // 从这个方向望出去看得见什么
 constexpr sampler q(filter::linear,mip_filter::linear,address::mirrored_repeat);const float3 far=room.sample(q,float2(-r.x*.42+.5,.5-r.y*.42),level(4.5+2.5*rough)).rgb;
 return far*far*(s.cool.w)+s.low.rgb*smoothstep(.25,-.8,r.y)+s.warm.rgb*8.5*lobe(r,s.lamp,rough)+s.cool.rgb*5.*lobe(r,s.day,rough);
}
static float ggx(float3 N,float3 H,float a){const float d=saturate(dot(N,H)),k=d*d*(a*a-1.)+1.;return a*a/(3.1416*k*k+1e-5);}
static float3 near(float3 w,float3 n,float wrap,constant Stage &s){const float3 d=s.spot.xyz-w;const float l=dot(d,d);return s.spot.w*float3(1.,.56,.21)*saturate(dot(n,d)*rsqrt(l+1e-5)*(1.-wrap)+wrap)/(1.+l*s.eye.w);}
fragment float4 proofF(Bit b [[stage_in]],constant Stage &s [[buffer(1)]],constant Thing &t [[buffer(2)]],texture2d<float> room [[texture(0)]],depth2d<float> cast [[texture(1)]],Noise nz [[texture(2)]]){
 const float3 V=normalize(s.eye.xyz-b.w);float3 N=normalize(b.n);float k=dot(N,V);if(k<0)N=normalize(N-1.02*k*V);
 const float open=b.open,z=t.more.z;const float3 q=b.p;const float px=length(fwidth(q))*.7;
 // 土壳：没抹掉的地方厚，抹过的边上碎成渣，最后只剩沟缝里一点
 const float lump=.55*PA(nz,q.xy*9.+q.z*7.,px*11.)+.45*PA(nz,q.zy*21.+q.x*13.,px*25.),crumb=CH(nz,q.xy*70.+q.z*53.,px*88.),keep=t.more.x*(1.10-1.62*b.clean)+.85*(lump-.5)*(1.-.4*b.clean)+.36*(crumb-.5);
 float dirt=smoothstep(.36,.50,keep)*step(.001,t.more.x);const float film=saturate(t.more.x*1.4*(1.-b.clean)+.9*(1.-open)*t.more.x)*(.45+.55*lump);      // 壳底下蒙着的一层灰
 // 材质
 float metal=t.matter.x,rough=t.matter.y;const float keyed=t.matter.w;float3 base=b.rgb;
 if(keyed>0){const float gold=smoothstep(.13,.27,base.r-base.b)*smoothstep(.02,.10,base.g-base.b)*smoothstep(-.02,.05,base.r-base.g);metal*=mix(1.,gold,keyed);}
 const float worn=PA(nz,q.xy*3.1+q.z*2.3,px*4.);rough=clamp(rough+.22*(worn-.5)+.22*(1.-open)*(1.-metal*.4),.08,1.);
 const float fine=1.-smoothstep(.0035,.014,px);const float3 cut=float3(PA(nz,q.yz*34.+q.x*21.,px*40.),PA(nz,q.zx*34.+3.+q.y*21.,px*40.),PA(nz,q.xy*34.+7.+q.z*21.,px*40.))-.5;float3 M=normalize(N+cut*(.42*fine*(.4+rough)));
 float3 dye=base*base;const float grey=dot(dye,float3(.3,.55,.15));
 // 光
 const float hollow=mix(.10+.90*open,1.,.12),beam=shut(cast,b.w,N,.012*t.more.w,s);const float3 L=s.lamp.xyz,D=s.day.xyz;
 float3 c;
 if(t.matter.z>0.&&dirt<.99){                                              // 水晶：看得见背后，弯过去；里头有几道绵；边上映着灯和窗
  constexpr sampler r_(filter::linear,mip_filter::linear,address::mirrored_repeat);const float2 u=b.at.xy/s.size;const float f=pow(1.-saturate(dot(M,V)),4.);const float3 T=refract(-V,M,1./1.5);
  float3 back=0;for(int i=0;i<3;i++){const float e=(i-1)*.012;const float2 o=u+(M.xy-V.xy*.2)*float2(.24+e,-.24-e);const float3 a=room.sample(r_,o,level(3.2)).rgb;back[i]=a[i]*a[i];}
  const float vein=smoothstep(.56,.72,PA(nz,q.xy*4.+T.xy*1.6+q.z*3.,px*6.))*.5+.5*smoothstep(.10,.0,abs(CH(nz,q.zy*5.+T.zy*2.,px*6.)-.5));const float inside=pow(saturate(dot(-T,L)),3.)+.5*pow(saturate(dot(T,L)),6.),core=pow(saturate(dot(M,V)),1.5);
  c=back*s.cool.w*1.7*(.35+.65*open)+(s.warm.rgb*.34*inside+s.cool.rgb*.16*(1.-core))*(.35+.8*open)+vein*(.030*s.cool.rgb+.055*s.warm.rgb)*(.4+open);
  c+=(.05+.95*f)*world(reflect(-V,M),.10,s,room)*(.5+.5*open)+.10*world(reflect(T,-M),.22,s,room);
 }else{
  const float3 F0=mix(float3(.04),dye*mix(1.,1.7,smoothstep(.02,.2,dye.r-dye.b)),metal);const float3 R=reflect(-V,M);const float f=pow(1.-saturate(dot(M,V)),5.);const float3 F=F0+(max(float3(1.-rough),F0)-F0)*f;
  const float occ=saturate(open*open*1.15+.04);const float3 H=normalize(V+L),G=normalize(V+D);const float a=max(rough*rough,.02);
  const float nl=saturate(dot(M,L)),nd=saturate(dot(M,D)),wrap=saturate(dot(M,L)*.75+.25);
  const float3 soft=mix(s.low.rgb,s.cool.rgb*.55+.01,.5+.5*M.y)*(.25+.75*open*open);
  c=dye*(1.-metal*.92)*(s.warm.rgb*wrap*beam*1.25*(.35+.65*open)+s.cool.rgb*nd*.55*open+soft);
  c+=F*world(R,rough,s,room)*occ*mix(1.,.55+.45*beam,.7);
  c+=F*(s.warm.rgb*ggx(M,H,a)*nl*beam*.55+s.cool.rgb*ggx(M,G,a)*nd*.35)*occ;
  c+=(dye*(1.-metal*.6)*.9+F*.8)*near(b.w,M,.25,s)*(.4+.6*open);
  c+=metal*dye*(soft*1.2+s.warm.rgb*wrap*.22*beam)*hollow;                    // 老金老铜不是镜子，自己也有一层哑色
 }
 c=mix(c,c*t.tint.rgb,t.tint.w);
 // 灰和土壳
 if(t.more.x>0.&&(dirt>.002||film>.002)){
  const float e=.0032,g0=soil(nz,q,px);const float3 slope=float3(soil(nz,q+float3(e,0,0),px),soil(nz,q+float3(0,e,0),px),soil(nz,q+float3(0,0,e),px))-g0;const float gap=crackleOn(nz,q+.02*(lump-.5),b.p-float3(0,.5,0)+N*.8,7.5,px),seam=smoothstep(.10,.015,gap)*smoothstep(.55,.85,keep),fine_=smoothstep(.07,.01,crackleOn(nz,q,N,19.,px))*smoothstep(.6,1.,keep)*.5;
  const float lip=smoothstep(.36,.45,keep)*(1.-smoothstep(.48,.70,keep));const float3 m=normalize(N-(slope-N*dot(slope,N))*(2.4+1.4*lip)*(1.-smoothstep(.004,.012,px)*.6));
  const float3 clay=mix(float3(.150,.092,.050),float3(.40,.275,.165),saturate(.25+.55*lump+.65*(g0-.5)));
  const float3 l=s.warm.rgb*saturate(dot(m,L)*.86+.14)*beam*1.05+s.cool.rgb*saturate(dot(m,D))*.55+mix(s.low.rgb,s.cool.rgb*.45,.5+.5*m.y);
  const float3 earth=clay*l*(.30+.70*open)*(1.-.80*max(seam,fine_))*(1.+.30*lip);c=mix(c,earth*.92,film*.82*(1.-dirt));c=mix(c,earth,dirt);}
 // 收尾时灯光顺着它走一遍
 const float sweep=exp(-pow((b.p.x*.62+b.p.y*.78-s.finish)*4.2,2.f));c+=(1.-dirt)*open*sweep*s.warm.rgb*(.05*dye+mix(.02,1.,metal)*max(dye,.05*float3(1))*(.18+1.3*pow(saturate(dot(M,normalize(V+float3(.2,.5,.3)))),14.f)));
 return float4(c*t.more.y,1);
}
// 背景：洞室那张画，焦外，压暗
struct Pane{float4 at [[position]];float2 uv;};
vertex Pane proofPaneV(uint i [[vertex_id]]){float2 q=float2((i<<1)&2,i&2);return {float4(q*float2(2,-2)+float2(-1,1),1,1),q};}
struct Back{float2 shift;float zoom,wide,glow,soft;};
fragment float4 proofBackF(Pane p [[stage_in]],texture2d<float> t [[texture(0)]],constant Back &b [[buffer(0)]],constant Stage &s [[buffer(1)]]){
 constexpr sampler q(filter::linear,mip_filter::linear,address::mirrored_repeat);const float have=float(t.get_width())/t.get_height();float2 u=p.uv-.5;if(b.wide>have)u.y*=have/b.wide;else u.x*=b.wide/have;u=u/b.zoom+.5+b.shift;
 float3 c=0;for(int i=0;i<5;i++){const float a=i*2.39996+1.,r=sqrt(i/5.)*.0045*b.soft;c+=t.sample(q,u+r*float2(cos(a),sin(a)*have),level(b.soft)).rgb;}c/=5.;c=c*c*b.glow;
 const float2 l=(p.uv-float2(.30,.40))*float2(b.wide,1.);return float4(c*(.55+.9*exp(-dot(l,l)*2.2)*float3(1.12,.96,.74)),1);
}
// 尘土：小软点。at.w 大小，rgb.a 浓淡
struct Puff{float4 at,rgb;};
struct PuffV{float4 at [[position]];float2 uv;float4 rgb [[flat]];};
vertex PuffV proofPuffV(uint i [[vertex_id]],uint k [[instance_id]],constant Stage &s [[buffer(1)]],device const Puff *p [[buffer(2)]]){
 const float2 q=float2(i&1,i>>1)*2-1;float4 c=s.view*float4(p[k].at.xyz,1);c.xy+=q*p[k].at.w*float2(s.size.y/s.size.x,1)*2.6;return {c,q,p[k].rgb};
}
fragment float4 proofPuffF(PuffV v [[stage_in]]){const float d=dot(v.uv,v.uv);const float a=v.rgb.a>1.?smoothstep(1.,.6,d):saturate(1.-d);const float k=v.rgb.a>1.?1.:v.rgb.a*a*a;return float4(v.rgb.rgb,1)*(v.rgb.a>1.?a:k);}
// 桌子：整张世界海图摊在上头。map：图在桌上占多大
struct Desk{float4 map,sea,wash,more,mid;};                                // map：图的半宽、半深，桌子的；mid：图的中心；sea：要去的那片海（中心、半宽半深）；wash：颜色、几成；more：灯光照到多远
struct DeskV{float4 at [[position]];float3 w;};
vertex DeskV proofDeskV(uint i [[vertex_id]],constant Stage &s [[buffer(1)]],constant Desk &d [[buffer(2)]]){const float2 q=float2(i&1,i>>1)*2-1;const float3 w=float3(q.x*d.map.z,0,q.y*d.map.w);return {s.view*float4(w,1),w};}
fragment float4 proofDeskF(DeskV v [[stage_in]],constant Stage &s [[buffer(1)]],constant Desk &d [[buffer(2)]],constant float4 *foot [[buffer(3)]],constant int &n [[buffer(4)]],texture2d<float> map [[texture(0)]],depth2d<float> cast [[texture(1)]],texture2d<float> room [[texture(2)]],Noise nz [[texture(3)]]){
 constexpr sampler q(filter::linear,mip_filter::linear,max_anisotropy(4),address::clamp_to_edge);const float2 g=v.w.xz,u=(g-d.mid.xy)/d.map.xy*.5+.5;const float3 V=normalize(s.eye.xyz-v.w);const float px=max(length(dfdx(g)),length(dfdy(g)));
 const float2 e=abs(g-d.mid.xy)-d.map.xy+.012*(PA(nz,g*7.,px*7.)-.5);const float edge=max(e.x,e.y),on=smoothstep(.003,-.003,edge);
 // 纸：微微起伏，边上翘一点；木桌：顺着纹
 const float h0=PA(nz,g*2.3,.07);const float2 h=.090*float2(PA(nz,g*2.3+float2(.03,0),.07)-h0,PA(nz,g*2.3+float2(0,.03),.07)-h0);float3 N=normalize(float3(-h.x,.12,-h.y));
 const float ring=PA(nz,float2(g.x*1.3+2.,g.y*11.+2.5*PA(nz,g*1.1,px)),px*11.),streak=CH(nz,float2(g.x*3.,g.y*70.),px*70.);float3 wood=float3(.135,.062,.028)*(.42+.8*ring)*(.82+.3*streak);const float plank=abs(fract(g.y*1.05+.3)-.5);wood*=smoothstep(.5,.488,plank)*.8+.2;
 float3 ink=map.sample(q,u).rgb;ink=ink*ink;float3 base=mix(wood,ink,on);if(on<.5)N=float3(0,1,0);
 {const float2 a=(g-d.sea.xy)/d.sea.zw;const float k=exp(-dot(a,a)*1.1)*d.wash.w*on;base=mix(base,base*d.wash.rgb*1.5+d.wash.rgb*.05,k*.75);}
 const float beam=shut(cast,v.w,float3(0,1,0),.004,s),lie=1.-smoothstep(-.004,.05,edge)*.0;
 float under=1.;for(int i=0;i<n;i++){const float2 a=(g-foot[i].xy)/max(foot[i].z,.001);under*=1.-foot[i].w*.62*exp(-dot(a,a)*1.7);}
 const float shade=1.-.55*smoothstep(.05,.0,edge)*(1.-on)*smoothstep(-.02,.03,g.y+g.x);
 const float2 far=(g-s.patch.xy);                                                 // 窗格落下来的那片日光
 const float win=s.patch.z>0.?smoothstep(s.patch.z,s.patch.z*.55,abs(far.x+far.y*s.patch.w))*(.72+.28*smoothstep(.06,.10,abs(fract((far.x+far.y*s.patch.w)/s.patch.z*1.6+.5)-.5)))*(.8+.2*smoothstep(.03,.06,abs(fract(g.y*1.1+.2)-.5))):0.;
 const float pool=exp(-dot(g-d.more.xy,g-d.more.xy)*d.more.z);
 float3 c=base*(s.warm.rgb*saturate(dot(N,s.lamp.xyz))*mix(.35,1.,beam)*(.10+.62*pool)+s.cool.rgb*(.10+1.12*win*mix(.25,1.,beam))+s.low.rgb*.8)*under*shade*lie+base*near(v.w,float3(0,1,0),.12,s)*under;
 const float3 R=reflect(-V,normalize(float3(N.x*.6,N.y,N.z*.6)));if(on<.5)c+=(.03+.5*pow(1.-saturate(dot(V,float3(0,1,0))),4.f))*world(R,.38+.3*ring,s,room)*(.25+.5*pool)*under*(1.-on);
 return float4(c,1);
}
// 桌上的灯是一张画，照这张桌子的镜头角度画的（界面/霸者之证/灯泥模.py 摆的位置、画灯.py 画），火苗一跳一跳，天亮以后收着
struct Card{float4 foot,more;};                                               // foot：脚下、整张画多大（方的）；more：脚在画上的横处、天亮了几成、火苗、脚在画上的竖处
struct CardV{float4 at [[position]];float2 uv;};
vertex CardV proofCardV(uint i [[vertex_id]],constant Stage &s [[buffer(1)]],constant Card &m [[buffer(2)]]){const float2 q=float2(i&1,i>>1);float4 c=s.view*float4(m.foot.xyz,1);const float k=m.foot.w*s.low.w;c.xy+=float2((q.x-m.more.x)*k*s.size.y/s.size.x,(m.more.w-q.y)*k);c.z-=.02*c.w;return {c,q};}
fragment float4 proofCardF(CardV v [[stage_in]],constant Card &m [[buffer(2)]],texture2d<float> t [[texture(0)]]){
 constexpr sampler q(filter::linear,mip_filter::linear,address::clamp_to_zero);const float4 a=t.sample(q,v.uv);if(a.a<.004)discard_fragment();float3 c=a.rgb/a.a;const float lum=dot(c,float3(.4,.45,.15)),fire=smoothstep(.55,.95,lum)*smoothstep(.0,.25,c.r-c.b*.8);c*=c;
 c=c*mix(float3(1.15,1.05,.95),float3(2.0,1.8,1.6),m.more.y)+c*fire*float3(3.2,2.3,1.5)*m.more.z*(1.-.6*m.more.y);return float4(c,1)*a.a;
}
// ---------- 合图：一张会显图的底板 ----------
// 底板（纸、布、石、叶、钱、竹、刀）平躺在桌上，厚度是一层层叠出来的。海岸线照离岸远近现刻，和 ui/logbook/plate.h 同一套算式
struct Sheet{float4x4 move;float4 size,state,part,tool,line,land;};            // size：宽、高、多厚、几层；state：哪一张、收尾走到哪、多近了、摊开到哪；part：哪一半（0 整张 1 上半 2 下半）、竹筒多粗、闪一下、几何要不要卷；tool：手上那件在图纸上哪里、多大；line land：颜色，w 深浅
struct SheetV{float4 at [[position]];float3 w;float2 uv;float up [[flat]];};
vertex SheetV proofSheetV(uint i [[vertex_id]],uint k [[instance_id]],constant Stage &s [[buffer(1)]],constant Sheet &q [[buffer(2)]],constant int &cast [[buffer(3)]]){
 const uint col=i>>1;const float2 uv=float2(col/96.,i&1);float up=q.size.w>1.?1.-float(k)/(q.size.w-1.):1.;      // 从上往下画，挡住的不再算
 float3 p=float3((uv.x-.5)*q.size.x,up*q.size.z,(uv.y-.5)*q.size.y);
 if(q.part.w>0.&&uv.x>q.state.w){const float over=(uv.x-q.state.w)*q.size.x;float r=q.part.y,a=over/r;r*=1.-.022*a;p.x=(q.state.w-.5)*q.size.x+r*sin(a);p.y=q.size.z+r*(1.-cos(a));}
 const float4 w=q.move*float4(p,1);SheetV o;o.w=w.xyz;o.uv=uv;o.up=up;o.at=(cast?s.sun:s.view)*w;return o;
}
static float seamAt(Noise z,float x){return .5+.040*(PA(z,float2(x*5.,3.),.03)-.5)*2.+.012*(CH(z,float2(x*31.,7.),.1)-.5)*2.;}
static float halfOf(Noise z,float2 uv,constant Sheet &q){if(q.part.x<.5)return 1.;const float d=uv.y-seamAt(z,uv.x);return q.part.x<1.5?step(d,-.0008):step(.0008,d);}
fragment void proofSheetCastF(SheetV v [[stage_in]],constant Sheet &q [[buffer(2)]],texture2d<float> plain [[texture(0)]],Noise nz [[texture(7)]]){constexpr sampler s(filter::linear,address::clamp_to_zero);if(plain.sample(s,v.uv).a*halfOf(nz,v.uv,q)<.5)discard_fragment();}
struct Cut{float line,land,rip,lit;};
static Cut coast(texture2d<float> shore,float2 uv,float room,constant Sheet &q){
 constexpr sampler s(filter::linear,address::clamp_to_edge);const float2 e=float2(1.6/512.,1.6/640.);
 #define V_(o) ((shore.sample(s,uv+o).x-.5)*200.)
 #define E_(v) (.55*smoothstep(.0,1.,saturate(.5-(v)/7.))-exp(-(v)*(v)/2.89))
 const float v=V_(0.),a=E_(V_(e)),b=E_(V_(-e));Cut c;c.line=exp(-v*v/3.2)*room;c.land=v<0?room*smoothstep(0.,-1.2,v):0.;c.rip=v>0?room*(.34*exp(-(v-8.)*(v-8.)/1.6)+.17*exp(-(v-16.)*(v-16.)/1.6)):0.;c.lit=(b-a)*q.land.w*room;return c;
}
static float crossAt(float2 p){const float2 a=float2(p.x+p.y,p.x-p.y)*.7071;const float w=.0052*(1.+.5*(chip(p*160.)-.5));const float2 d=abs(a);return max(smoothstep(w,w*.55,d.y)*smoothstep(.036,.031,d.x),smoothstep(w,w*.55,d.x)*smoothstep(.036,.031,d.y));}
fragment float4 proofSheetF(SheetV v [[stage_in]],bool front [[front_facing]],constant Stage &s [[buffer(1)]],constant Sheet &q [[buffer(2)]],texture2d<float> plain [[texture(0)]],texture2d<float> was [[texture(1)]],texture2d<float> room [[texture(2)]],texture2d<float> shore [[texture(3)]],texture2d<float> work [[texture(4)]],depth2d<float> cast [[texture(5)]],texture2d<float> sky [[texture(6)]],Noise nz [[texture(7)]]){
 constexpr sampler S(filter::linear,mip_filter::linear,max_anisotropy(4),address::clamp_to_edge);const float4 a=plain.sample(S,v.uv);const float half_=halfOf(nz,v.uv,q);if(a.a*half_<.35)discard_fragment();
 if(v.up<.99){const float3 c=a.rgb*a.rgb*(.30+.35*v.up)*(q.state.x==157.?.45:1.);return float4(c*(s.warm.rgb*.42+s.cool.rgb*.35+s.low.rgb+near(v.w,float3(0,0,1),.4,s)),1);}      // 厚度那几层只上底色
 const int kind=int(q.state.x+.5);const float done=q.state.y,close=q.state.z;const float2 uv=v.uv,g=uv*float2(q.size.x/q.size.y,1.);const float3 before=was.sample(S,uv).rgb;const float p=work.sample(S,uv).x;
 const float px=max(length(dfdx(g)),length(dfdy(g))),n=PA(nz,g*17.,px*17.),m=CH(nz,g*95.,px*95.),t=s.time;float3 V=normalize(s.eye.xyz-v.w),N=normalize(cross(dfdx(v.w),dfdy(v.w)));if(dot(N,V)<0)N=-N;
 const Cut k=coast(shore,uv,room.sample(S,uv).x,q);float3 deep=mix(a.rgb,q.land.rgb,min(.62,q.line.w*1.6)*k.land);deep=mix(deep,q.line.rgb,min(1.,k.line*.95+k.rip));
 float show=1.,gloss=.06,rough=.6;float3 c=a.rgb,glow=0;float dent=k.lit;
 if(kind==155){                                                  // 红粉末留在笔迹里，浮着的吹掉
  const float d=saturate(p*1.5-.25),grain=smoothstep(.60-.60*d,.86-.36*d,.40*n+.60*m);show=max(smoothstep(.10,.55,p),done);
  c=mix(a.rgb,deep,show);c=mix(c,float3(.56,.055,.035),show*min(1.,k.line*1.1+k.rip+.25*k.land)*(1.-.62*done));c=mix(c,float3(.60,.075,.045)*(.75+.5*m),grain*d*(.52+.30*m)*(1.-done));dent*=show;
 }else if(kind==156){                                            // 烤：花纹退掉，图一点点焦出来，焦边上还有火星
  show=smoothstep(.36,.62,p+.20*(n-.5)*(1.-done)+.10*(m-.5)*(1.-done));show=max(show,done);const float ring=exp(-pow((p+.20*(n-.5)-.47)*7.,2.f))*(1.-done);
  c=mix(before,deep,show);c=mix(c,c*float3(.42,.24,.12),ring*.85);const float2 d=(uv-q.tool.xy)*float2(q.size.x/q.size.y,1.);const float hot=exp(-dot(d,d)*60.)*q.tool.w;{const float2 l=(uv-q.tool.xy)*float2(q.size.x/q.size.y,1.)-float2(.17,-.09);c*=1.-.55*exp(-dot(l*float2(1.,1.5),l*float2(1.,1.5))*130.);}      // 灯脚底下
  glow=float3(1.,.30,.05)*ring*hot*(.4+1.3*smoothstep(.62,.8,m))*.9;dent*=show;
 }else if(kind==157){                                            // 对上以后，图从合缝往两头显
  const float d=abs(uv.y-seamAt(nz,uv.x));show=smoothstep(d*1.9,d*1.9+.16,done*1.25+.10*(n-.5)*step(.001,done));c=mix(before,deep,show);dent*=show;const float lip=exp(-d*(46.-16.*close))*(1.-smoothstep(.15,.9,done));
  glow=float3(1.,.62,.24)*(lip*close*close*(.75+.25*sin(t*(4.+6.*close)))*1.3)+float3(1.,.70,.32)*q.part.z*(exp(-d*7.)*1.5+k.line*.8);glow+=float3(1.,.55,.18)*k.line*.35*(1.-smoothstep(.0,.35,abs(show-.5)))*step(.01,done);
  c*=1.-.45*smoothstep(.010,.0,d);
 }else if(kind==158){                                            // 叶子喝水：水走到哪，哪里返青，叶脉鼓起来
  show=smoothstep(.30,.62,p+.16*(n-.5));const float wet=smoothstep(.12,.42,p);c=mix(before,mix(before*.62,deep,show),wet);gloss=.06+.30*wet;rough=mix(.6,.22,wet);dent*=show;
 }else if(kind==159){                                            // 乳液化开锈：边上起白沫，底下是亮的金属
  show=max(smoothstep(.40,.66,p+.22*(n-.5)),done);const float foam=exp(-pow((p-.36)*5.5,2.f))*smoothstep(.02,.12,p)*(1.-done);const float cell=CR(nz,g*46.+float2(0,t*.35),px*46.)*.9;c=mix(before,deep,show);c=mix(c,float3(.93,.90,.84)*(.62+.38*smoothstep(.02,.22,cell)),foam*smoothstep(.0,.35,foam+.6*cell));
  gloss=.10+.55*show;rough=mix(.7,.28,show);dent*=show;
 }else if(kind==160){show=1.;const bool inside=!front;c=inside?deep:before;if(!inside)dent=0;c*=.80+.20*smoothstep(.0,.004,abs(fract(uv.x*10.)-.5)*.1);
 }else{gloss=.60;rough=.24;c=deep;glow=float3(1.,.86,.60)*(q.part.z*1.4+k.line*(1.-done)*1.2);}
 if(kind!=160||!front){const float x=crossAt((uv-.5)*float2(q.size.x/q.size.y,1.))*smoothstep(.55,.95,kind==160?smoothstep(.62,.80,q.state.w):done);c=mix(c,float3(.62,.055,.03),x*.92);}
 N=normalize(N+float3(1,0,1)*dent*-1.5);const float lum=dot(a.rgb,float3(.3,.55,.15));const float beam=shut(cast,v.w,float3(0,1,0),.006,s);float3 base=c*c;
 const float3 L=s.lamp.xyz,H=normalize(V+L);float3 o=base*(s.warm.rgb*saturate(dot(N,L)*.9+.1)*mix(.34,1.,beam)*.95+s.cool.rgb*.35+s.low.rgb*1.1+near(v.w,N,.22,s));
 o+=gloss*mix(float3(1.),base*2.,.5*step(.5,gloss))*(world(reflect(-V,N),rough,s,sky)*(.35+.65*beam)+s.warm.rgb*ggx(N,H,max(rough*rough,.03))*.25*beam);if(kind==156&&show>.2)o+=0.*lum;
 return float4((o+glow)*half_,1);
}
// 盘子里的水：看得见盘底，映着灯；叶子一放下去就有圈
struct Pool{float4 at;float4 hit;};                                           // at：中心、半径；hit：波从哪儿起、起了多久
struct PoolV{float4 at [[position]];float3 w;float2 q;};
vertex PoolV proofPoolV(uint i [[vertex_id]],constant Stage &s [[buffer(1)]],constant Pool &p [[buffer(2)]]){const float2 q=float2(i&1,i>>1)*2-1;const float3 w=p.at.xyz+float3(q.x,0,q.y)*p.at.w;return {s.view*float4(w,1),w,q};}
fragment float4 proofPoolF(PoolV v [[stage_in]],constant Stage &s [[buffer(1)]],constant Pool &p [[buffer(2)]],texture2d<float> sky [[texture(0)]]){
 const float r=length(v.q);if(r>1.)discard_fragment();const float2 d=v.w.xz-p.hit.xy;const float l=length(d)+1e-4,a=p.hit.z;const float wave=a>0.?sin(l*58.-a*15.)*exp(-l*2.4)*exp(-a*.75)*smoothstep(a*.42,a*.42-.12,l):0.;const float2 soft=.012*float2(sin(v.w.x*21.+s.time*1.1)+sin(v.w.z*33.-s.time*.8),cos(v.w.z*24.+s.time*.9)+cos(v.w.x*29.-s.time*1.2));
 const float3 N=normalize(float3(d.x/l*wave*.16+soft.x,1.,d.y/l*wave*.16+soft.y)),V=normalize(s.eye.xyz-v.w);const float f=.03+.97*pow(1.-saturate(dot(N,V)),5.);const float edge=smoothstep(1.,.985,r);
 const float3 c=world(reflect(-V,N),.05,s,sky)*(f+.02)*1.5+float3(.010,.020,.020);return float4(c*edge,(.14+.3*f)*edge);
}
// 收尾：亮处晕一点，压四角，左边让出写字的地方
kernel void proofOut(texture2d<float> a [[texture(0)]],texture2d<float,access::write> o [[texture(1)]],constant float4 &k [[buffer(0)]],uint2 i [[thread_position_in_grid]]){
 constexpr sampler s(filter::linear,mip_filter::linear,address::clamp_to_edge);const float2 z(o.get_width(),o.get_height()),u=(float2(i)+.5)/z;float3 c=a.sample(s,u,level(0)).rgb,h=0;
 for(int l=3;l<7;l++){const float3 q=a.sample(s,u,level(float(l))).rgb;const float v=dot(q,float3(.35,.5,.15));h+=q*(max(v-.55,0.)/max(v,.01))*.16;}
 c+=h*float3(1.08,.9,.7);const float2 d=(u-.5)*float2(1.05,.95);c*=1.-.6*smoothstep(.22,.80,length(d));c=mix(c,c*float3(.16,.12,.085),k.y*(1.-smoothstep(.06,.52,u.x))*.9);c*=1.-.72*k.z*smoothstep(.62,1.,u.y);
 c=mix(c,float3(5.2,4.2,2.9),k.w);c=max(c,0.);{const float m=max(c.r,max(c.g,c.b));c*=(1.+m*.10)/(1.+m*.52);}c=sqrt(c);                                   // 亮的收住，不死白
 const float grain=fract(52.9829*fract(.06711*i.x+.00584*i.y))-.5;o.write(float4(saturate(c+grain/255.)*k.x,1),i);
}
