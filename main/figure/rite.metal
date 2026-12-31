// 得到（gain.inc）和换上船头（rite.inc）两幕的着色。船身、脚手架、绳子、雕像是同一种顶点（figure/carved.h），工匠是抠好的动作片，背景是一张画。
#include <metal_stdlib>
using namespace metal;
struct Lighting{float ambient;};
#include "../figure/carved.metal.inc"
struct Stage{float4x4 view,sun,move;float4 eye,light,box,warm,cool,low;float2 size;float time,glint;};   // move：雕像挂在哪；box：遮蔽图有没有、镜头、雕像多高、木纹放大几倍；warm cool low：日光、天光、地面反上来的光；glint：日光扫过金叶到哪了
struct Grain{packed_float3 p;uint shade;packed_float2 uv;};
struct Bit{float4 at [[position]];float3 w,p;float3 n [[centroid_perspective]];float3 rgb [[centroid_perspective]];float open [[centroid_perspective]];uint m [[flat]];};      // 轮廓边上像素中心会落在三角外面：颜色、法线要在三角里面取，不然推过头，炸成一个亮块
vertex Bit riteV(uint id [[vertex_id]],device const Grain *g [[buffer(0)]],constant Stage &s [[buffer(1)]],constant int &hung [[buffer(2)]]){
 Bit o;Grain q=g[id];o.p=q.p;o.m=(q.shade>>24)&15;o.rgb=float3((q.shade>>16)&255,(q.shade>>8)&255,q.shade&255)/255.;
 float4 w=float4(o.p,1);o.n=float3(carvedNormal(q.uv,o.m));o.open=o.m==13&&q.uv[1]<carvedMark?saturate((-9000.-q.uv[1])/255.):-1.;
 if(hung){w=s.move*w;o.n=(s.move*float4(o.n,0)).xyz;}
 o.w=w.xyz;o.at=s.view*w;return o;
}
vertex float4 riteCastV(uint id [[vertex_id]],device const Grain *g [[buffer(0)]],constant Stage &s [[buffer(1)]],constant int &hung [[buffer(2)]]){
 float4 w=float4(float3(g[id].p),1);if(hung)w=s.move*w;return s.sun*w;
}
static float lit(depth2d<float> cast,float3 w,float3 n,constant Stage &s){
 constexpr sampler c(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);
 float4 q=s.sun*float4(w+n*.0135*s.box.z,1);float2 u=q.xy*float2(.5,-.5)+.5;if(any(u<0.)||any(u>1.))return 1.;float z=q.z-.0012,sum=0;
 for(int i=0;i<12;i++){float a=i*2.39996,r=sqrt((i+.5)/12.)*2.6/2048.;sum+=cast.sample_compare(c,u+r*float2(cos(a),sin(a)),z);}
 return sum/12.;
}
static float3 plainLight(float3 l,float paint){return mix(l,dot(l,float3(.36,.44,.2))*float3(1.06,1.,.92),.72*paint);}
fragment float4 riteF(Bit b [[stage_in]],bool front [[front_facing]],constant Stage &s [[buffer(1)]],depth2d<float> cast [[texture(0)]],texture3d<float> shade [[texture(1)]]){
 constexpr sampler tri(filter::linear,address::clamp_to_edge);
 float3 V=normalize(s.eye.xyz-b.w),D=cross(dfdx(b.w),dfdy(b.w)),N=D*rsqrt(max(dot(D,D),1e-14));if(dot(N,V)<0)N=-N;const bool carved=b.open>=0;
 if(carved){const float l=dot(b.n,b.n);if(l>1e-4)N=b.n*rsqrt(l);float k=dot(N,V);if(k<0)N=normalize(N-1.02*k*V);}      // 尖角上相邻的法线会正好抵消，那里就用面自己的朝向
 const float3 L=s.light.xyz,H=normalize(V+L),sunlight=s.warm.rgb,skylight=s.cool.rgb,sand=s.low.rgb,g=b.p*s.box.w;const float sun=lit(cast,b.w,N,s),facing=saturate(dot(N,L)),up=.5+.5*N.y;
 float open=1.;if(s.box.x>0.&&!carved)open=clamp(1.10-1.55*shade.sample(tri,(b.p+N*.22+float3(22,4,9))/float3(48,24,18)).x,.16,1.);
 const float3 grain(patch_(g.xy*float2(.7,1.9)+g.z),patch_(g.xy*2.3+g.z*1.7),patch_(g.xy*float2(1.3,9.)+g.z*3.));
 if(carved){
  // 凑近了才看得见的：凿子留下的小面、金叶的裂纹和磨薄的地方
  const float3 q=b.p*3.2/s.box.z;const float3 cut=float3(chip(q.yz*9.),chip(q.zx*9.+3.),chip(q.xy*9.+7.))+.6*float3(chip(q.yz*23.),chip(q.zx*23.),chip(q.xy*23.))-.8;N=normalize(N+cut*.26);
  const float worn=patch_(q.xy*2.6+q.z*2.1),crack=smoothstep(.035,.0,abs(chip(q.xy*13.+q.z*11.)-.5))*smoothstep(.45,.7,patch_(q.zy*1.7+q.x));
  // 上过色漆的地方（白鲸的白、魔鬼的紫）不是金子：磨损少些，屋里的黄光也收淡，看着才是那个颜色
  const float paint=(1.-smoothstep(.19,.28,b.rgb.r-b.rgb.b))*smoothstep(.12,.2,b.rgb.r);
  float3 dye=b.rgb*mix(.70+.42*worn,.94+.14*worn,paint);dye=mix(dye,float3(.42,.20,.11),(.55*smoothstep(.60,.78,worn)*step(.3,b.rgb.r)+.6*crack)*(1.-.75*paint));
  Lighting E{.92};float3 c=oldGold(dye,b.p,N,V,L,plainLight(skylight*1.35,paint),plainLight(sand,paint),plainLight(sunlight*.50,paint),E,sun,b.open*b.open*.55+b.open*.45,grain);
  {                                                                  // 金面上映着亮处（窗、落日），背光的一面映着地上反起来的光。两幕同一套，看着才是同一件
   const float3 ray=reflect(-V,N),window=normalize(L-V*1.15);const float leaf=smoothstep(.16,.36,b.rgb.r-b.rgb.b)*b.open*(.45+.75*worn);const float lum=dot(sunlight,float3(.3,.55,.15));
   c=mix(c,c*c*1.25+.02,.55*leaf);c+=leaf*lum*(.42*smoothstep(.42,.97,dot(ray,window))+.30*powr(saturate(dot(ray,L)),12.f)*sun)*float3(1.,.74,.36)+leaf*lum*.10*smoothstep(.2,.9,-ray.y)*float3(1.,.55,.22);
  }
  // 收工时日光从头到尾扫一遍
  float sweep=exp(-pow((b.p.x*.8+b.p.y*.6-s.glint)*3./s.box.z,2.f));float gold=smoothstep(.16,.36,b.rgb.r-b.rgb.b);
  c+=gold*sweep*b.open*(.10+1.2*powr(saturate(dot(N,H)),9.f))*float3(1.,.72,.34)*(.5+.7*worn);return float4(c,1);
 }
 float3 base=b.rgb*b.rgb;const uint m=b.m;float gloss=.05,rough=18.;
 if(m==0&&s.box.w>2.){                                             // 凑近看的方木：顺着纹理的深浅、裂口、斧子砍过的棱；两头是年轮
  const float3 a=abs(N);const bool end_=a.x>.7;const float2 q=end_?g.zy:float2(g.x,a.y>.7?g.z:g.y);
  if(end_){const float r=length(q-float2(.05,-.9))*(1.+.10*chip(q*4.));base*=.42+.40*(.5+.5*sin(r*62.+4.*chip(q*7.)))+.25*chip(q*30.);}
  else{const float f=q.y+.05*sin(q.x*1.9)+.05*chip(q*float2(1.3,3.));base*=.38+.62*chip(float2(q.x*.8,f*30.))+.34*chip(float2(q.x*2.2,f*85.))-.10;base*=1.-.72*smoothstep(.055,.0,abs(chip(float2(q.x*.55+3.,f*11.))-.5))*smoothstep(.42,.62,chip(q*float2(.9,5.)+11.));}
  base*=.62+.6*patch_(q*1.7+a.zx*3.);
 }else if(m==1||m==0){                                                    // 木头：顺着板子走的纹，板缝，端头接口
  float ring=patch_(float2(g.x*1.1+g.z*.8,g.y*13.+3.*patch_(g.xy*.8))),fleck=chip(float2(g.x*5.,g.y*46.));base*=(.62+.62*ring)*(.86+.24*fleck);
  if(m==1){float y=b.p.y/.305,row=floor(y),seam=abs(fract(y)-.5);float line=smoothstep(.5,.43,seam);float cut=abs(fract(b.p.x/3.1+row*.37)-.5)*3.1;line*=smoothstep(.0,.02,cut);base*=mix(.30,1.,line)*(.86+.28*fract(sin(row*91.7)*437.));}
 }else if(m==2||m==9||m==3){gloss=m==9?.5:.16;rough=m==9?34.:14.;if(m!=9)base*=.72+.5*step(.5,fract((g.x+g.y+g.z)*7.));}
 else if(m==13){gloss=.30;rough=18.;base*=float3(.74,.60,.44)*(.45+.75*patch_(b.p.xy*3.1+b.p.z*2.));}
 float3 c=base*(sunlight*facing*sun+(mix(sand,skylight,up)*.95+.07)*open)+gloss*sunlight*sun*step(.001,facing)*powr(saturate(dot(N,H)),rough)*(m==13?base*2.4:float3(.5));
 c+=.05*skylight*powr(1.-saturate(dot(N,V)),4.f)*open;
 return float4(sqrt(max(c,0.)),1);
}
// 背景：一张画，跟着镜头轻轻挪，焦外
struct Pane{float4 at [[position]];float2 uv;};
vertex Pane ritePaneV(uint i [[vertex_id]]){float2 q=float2((i<<1)&2,i&2);return {float4(q*float2(2,-2)+float2(-1,1),1,1),q};}
struct Back{float2 shift;float zoom,wide;};
fragment float4 riteBackF(Pane p [[stage_in]],texture2d<float> t [[texture(0)]],constant Back &b [[buffer(0)]]){
 constexpr sampler s(filter::linear,mip_filter::linear,address::mirrored_repeat);const float have=float(t.get_width())/t.get_height();float2 u=p.uv-.5;if(b.wide>have)u.y*=have/b.wide;else u.x*=b.wide/have;u=u/b.zoom+.5+b.shift;
 return float4(t.sample(s,u).rgb,1);
}
// 工匠：抠好的一格，立在脚手架上，正对镜头
struct Man{float4 foot,right;float4 frame;float tone;};               // foot：脚底；right：画面往右的方向（已乘每像素多大）；frame：片子宽、高、脚底在第几行、中线在第几列
struct ManV{float4 at [[position]];float2 uv;float3 w;};
vertex ManV riteManV(uint i [[vertex_id]],constant Stage &s [[buffer(1)]],constant Man &m [[buffer(2)]]){
 float2 q=float2(i&1,i>>1);float3 w=m.foot.xyz+m.right.xyz*(q.x*m.frame.x-m.frame.w)+float3(0,1,0)*m.right.w*(m.frame.z-q.y*m.frame.y);return {s.view*float4(w,1),q,w};
}
fragment float4 riteManF(ManV v [[stage_in]],constant Stage &s [[buffer(1)]],constant Man &m [[buffer(2)]],texture2d<float> t [[texture(0)]],depth2d<float> cast [[texture(1)]]){
 constexpr sampler q(filter::linear,address::clamp_to_zero);float4 c=t.sample(q,v.uv);if(c.a<.02)discard_fragment();
 float shine=mix(.62,1.,lit(cast,v.w,s.light.xyz,s));c.rgb*=float3(1.08,.97,.80)*shine*m.tone;return c;
}
// 尘土和木屑：小软点
struct Puff{float4 at;float4 rgb;};                                   // at.w 大小
struct PuffV{float4 at [[position]];float2 uv;float4 rgb [[flat]];};
vertex PuffV ritePuffV(uint i [[vertex_id]],uint k [[instance_id]],constant Stage &s [[buffer(1)]],device const Puff *p [[buffer(2)]]){
 float2 q=float2(i&1,i>>1)*2-1;float4 c=s.view*float4(p[k].at.xyz,1);c.xy+=q*p[k].at.w*float2(s.size.y/s.size.x,1)*s.box.y;return {c,q,p[k].rgb};
}
fragment float4 ritePuffF(PuffV v [[stage_in]]){float a=saturate(1-dot(v.uv,v.uv));return float4(v.rgb.rgb,1)*v.rgb.a*a*a;}
// ---------- 得到那一幕 ----------
struct Dim{float2 shift;float zoom,wide,glow;};
fragment float4 gainBackF(Pane p [[stage_in]],texture2d<float> t [[texture(0)]],constant Dim &b [[buffer(0)]]){
 constexpr sampler s(filter::linear,mip_filter::linear,address::mirrored_repeat);const float have=float(t.get_width())/t.get_height();float2 u=p.uv-.5;if(b.wide>have)u.y*=have/b.wide;else u.x*=b.wide/have;
 const float3 c=t.sample(s,u/b.zoom+.5+b.shift).rgb;const float lum=dot(c,float3(.3,.6,.1));return float4(c*(.50+.5*b.glow)*(1+(b.glow-1.)*smoothstep(.25,.75,lum)),1);       // 光还没来的时候，亮的地方压得更多
}
struct Weave{float4 at [[position]];float3 w;float3 n [[centroid_perspective]];float2 uv;};
vertex Weave gainClothV(uint i [[vertex_id]],device const float3 *p [[buffer(0)]],constant Stage &s [[buffer(1)]],device const float3 *n [[buffer(2)]],constant int &side [[buffer(3)]]){return {s.view*float4(p[i],1),p[i],n[i],float2(i%side,i/side)/float(side-1)};}
vertex float4 gainClothCastV(uint i [[vertex_id]],device const float3 *p [[buffer(0)]],constant Stage &s [[buffer(1)]]){return s.sun*float4(p[i],1);}
fragment float4 gainClothF(Weave v [[stage_in]],constant Stage &s [[buffer(1)]],depth2d<float> cast [[texture(0)]]){   // 旧帆布：经纬、接缝、几块水渍
 float3 V=normalize(s.eye.xyz-v.w),D=cross(dfdx(v.w),dfdy(v.w)),N=dot(v.n,v.n)>1e-4?normalize(v.n):D*rsqrt(max(dot(D,D),1e-14));if(dot(N,V)<0)N=-N;const float2 q=v.uv*float2(310);const float fine=smoothstep(2.4,.6,length(fwidth(q)));
 float yarn=mix(1.,.86+.14*abs(sin(q.x*3.14159))*(.5+.5*abs(sin(q.y*3.14159))),fine);float3 base=float3(.300,.232,.148)*yarn*(.66+.56*patch_(v.uv*7.))*(.80+.36*patch_(v.uv*19.+9.))*(1-.28*smoothstep(.58,.70,patch_(v.uv*3.+4.)));
 const float seam=min(abs(v.uv.y-.335),abs(v.uv.y-.665));base*=1-.42*smoothstep(.0045,.002,seam);base*=1-.25*step(.5,fract(v.uv.x*95.))*smoothstep(.009,.007,abs(seam-.008))*fine;
 const float sun=lit(cast,v.w,N,s),d=dot(N,s.light.xyz),through=.20*saturate(-d+.25);
 float3 c=base*(s.warm.rgb*(saturate(d*.88+.12)*sun+through)+mix(s.low.rgb,s.cool.rgb,.5+.5*N.y)*.95);return float4(sqrt(max(c*float3(.90,1.,1.10),0.)),1);
}
// 宝物：抠好的一张画，立在桌上，正对镜头。跟着场景里的光亮暗，迎光的边上起一道亮
struct Card{float4 foot,right;float2 glint;float lift;};                 // foot.w：底边在图的第几行；glint：亮带走到哪、多亮；lift：受光几成
struct CardV{float4 at [[position]];float2 uv;float3 w;};
vertex CardV gainItemV(uint i [[vertex_id]],constant Stage &s [[buffer(1)]],constant Card &m [[buffer(2)]],constant int &cast [[buffer(3)]]){
 float2 q=float2(i&1,i>>1);float3 w=m.foot.xyz+m.right.xyz*(q.x-.5)*m.right.w+float3(0,1,0)*(m.foot.w-q.y)*m.right.w;return {(cast?s.sun:s.view)*float4(w,1),q,w};
}
fragment void gainItemCastF(CardV v [[stage_in]],texture2d<float> t [[texture(0)]]){constexpr sampler q(filter::linear,address::clamp_to_zero);if(t.sample(q,v.uv).a<.5)discard_fragment();}
fragment float4 gainItemF(CardV v [[stage_in]],constant Stage &s [[buffer(1)]],constant Card &m [[buffer(2)]],texture2d<float> t [[texture(0)]],depth2d<float> cast [[texture(1)]]){
 constexpr sampler q(filter::linear,mip_filter::linear,address::clamp_to_zero);float4 c=t.sample(q,v.uv);if(c.a<.01)discard_fragment();
 const float sun=mix(.45,1.,lit(cast,v.w,s.light.xyz,s)),up=1-v.uv.y;float edge=saturate(c.a-t.sample(q,v.uv+float2(.012,-.016),level(3.)).a)*1.1;
 const float luma=dot(c.rgb,float3(.3,.6,.1));float3 o=c.rgb*mix(float3(.30,.23,.17),float3(1.12,1.01,.84)*(.86+.22*up)*sun,m.lift);
 o+=c.a*float3(1.,.78,.46)*edge*m.lift*.55;const float band=exp(-pow((v.uv.x*.75-v.uv.y*.55-m.glint.x)*7.,2.f));o+=float3(1.,.84,.56)*band*m.glint.y*(luma*luma*.95+.05*c.a);return float4(o,c.a);
}
// 影子落在画里的地上、桌上
struct Floor{float4 at [[position]];float3 w;};
vertex Floor gainFloorV(uint i [[vertex_id]],constant Stage &s [[buffer(1)]],constant float4 &m [[buffer(2)]]){float3 w=m.xyz+float3((i&1)*2.-1,0,(i>>1)*2.-1)*m.w;return {s.view*float4(w,1),w};}
fragment float4 gainFloorF(Floor v [[stage_in]],constant Stage &s [[buffer(1)]],constant float4 &m [[buffer(2)]],constant float4 &foot [[buffer(3)]],depth2d<float> cast [[texture(0)]]){
 const float far=length(v.w-m.xyz)/m.w,dark=(1-lit(cast,v.w,float3(0,1,0),s))*.62;const float2 e=(v.w.xz-foot.xy)/foot.zw;const float under=.62*exp(-dot(e,e)*1.6);return float4(0,0,0,(1-(1-dark)*(1-under))*smoothstep(1.,.55,far));
}
// 收尾：亮处晕开一点，压四角，左边让出写字的地方
kernel void riteOut(texture2d<float> a [[texture(0)]],texture2d<float,access::write> o [[texture(1)]],constant float4 &k [[buffer(0)]],uint2 i [[thread_position_in_grid]]){
 constexpr sampler s(filter::linear,mip_filter::linear,address::clamp_to_edge);const float2 z(o.get_width(),o.get_height()),u=(float2(i)+.5)/z;float3 c=a.sample(s,u,level(0)).rgb,h=0;
 for(int l=3;l<7;l++){float3 q=a.sample(s,u,level(float(l))).rgb;float v=dot(q,float3(.35,.5,.15));h+=q*(max(v-.72,0.)/max(v,.01))*(l==3?.30:.24);}      // 照亮度取，不按单色取：不然暖光先溢出红色，晕成粉的
 c+=h*float3(1.1,.86,.6);float2 d=(u-.5)*float2(1.05,.95);c*=1.-.55*smoothstep(.22,.80,length(d));
 c=mix(c,c*float3(.20,.145,.10),k.y*(1.-smoothstep(.08,.50,u.x))*.88);c=c/(1.+.12*max(c-1.,0.));
 o.write(float4(saturate(c)*k.x,1),i);
}
