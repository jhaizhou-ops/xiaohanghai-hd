// 白刃战实时画面。每段算式都从离线的 stage.mm、light.py、brush.py、spark.py 照搬，出处写在各段开头。
// 目标是普通 8 位（不带 sRGB 换算），离线也是直接在这个数值上混的，所以两边的浓淡一致。
#include <metal_stdlib>
using namespace metal;
constexpr sampler lin(filter::linear,mip_filter::linear,address::clamp_to_edge,max_anisotropy(4));
constexpr sampler wrap(filter::linear,mip_filter::linear,address::repeat);
constexpr sampler zero(filter::linear,address::clamp_to_zero);
constexpr constant float K=2,LW=3520,LH=1800;
// 世界（像素，y 向上，画布 1280×720）到屏幕：行向量两条；inv 从画布回到世界
struct View{float3 mx,my,ix,iy;float2 size;float2 fit;float at,cam,time,pad;};
static float2 mul2(float3 x,float3 y,float2 p){return float2(x.x*p.x+x.y*p.y+x.z,y.x*p.x+y.y*p.y+y.z);}
static float4 clip(constant View&v,float2 world){float2 c=mul2(v.mx,v.my,world);c=(c-float2(640,360))*v.fit;return float4(c.x/640,c.y/360,0,1);}
static float2 toWorld(constant View&v,float2 px){float2 c=float2(px.x/v.size.x*2-1,1-px.y/v.size.y*2)*float2(640,360)/v.fit+float2(640,360);return mul2(v.ix,v.iy,c);}
static float ramp(float a,float b,float x){x=saturate((x-a)/(b-a));return x*x*(3-2*x);}
static float grain(int x,int y){uint h=uint(x)*374761393u+uint(y)*668265263u;h=(h^(h>>13))*1274126177u;return float((h^(h>>16))&65535u)/65535.;}
static float cloud(float x,float y){float i=floor(x),j=floor(y),u=x-i,v=y-j;u=u*u*(3-2*u);v=v*v*(3-2*v);int a=int(i),b=int(j);
 return mix(mix(grain(a,b),grain(a+1,b),u),mix(grain(a,b+1),grain(a+1,b+1),u),v);}
static float misty(float u,float v,float s,float c,float d,float z){return .5*(cloud((u*c+v*d)/s+z,(v*c-u*d)/s-z)+cloud((u*d-v*c)/s*1.13-z,(v*d+u*c)/s*1.13+z))-.5;}
static float mist(float u,float v,float big,float mid,float fine){float wu=cloud(u*.0071+v*.0043+31,v*.0071-u*.0043+7)-.5,wv=cloud(u*.0067-v*.0051+3,v*.0067+u*.0051+53)-.5;u+=70*wu;v+=70*wv;
 return big*1.35*misty(u,v,150,.891,.454,11)+mid*1.35*misty(u,v,43,.669,.743,23)+fine*1.35*misty(u,v,17,.940,-.342,41)+fine*.6*misty(u,v,7,.454,.891,5);}
struct Full{float4 pos[[position]];float2 uv;};
vertex Full fullV(uint i[[vertex_id]]){float2 p=float2((i<<1)&2,i&2);return {float4(p.x*2-1,1-p.y*2,0,1),p};}
fragment float4 plainF(Full in[[stage_in]],texture2d<float> t[[texture(0)]]){return float4(t.read(uint2(in.pos.xy)).rgb,1);}
fragment float4 veilF(Full in[[stage_in]],constant float&k[[buffer(0)]]){return float4(0,0,0,1-k);}      // 切进切出时压暗：盖在画好的那一格上
// ———— 贴图：甲板各层、大件、字卡 ————
struct Quad{float3 mx,my,mw;float4 rect;float4 tint;float4 misc;};      // 局部坐标到世界，先乘 mx、my 再除以 mw；rect 是局部的 x,y,w,h（y 向上）；misc.x 种类
struct QV{float4 pos[[position]];float2 uv;float2 local;};
vertex QV quadV(uint i[[vertex_id]],constant View&v[[buffer(0)]],constant Quad&q[[buffer(1)]]){float2 u=float2(i&1,i>>1);float2 l=q.rect.xy+q.rect.zw*u;float w=dot(q.mw,float3(l,1));return {clip(v,mul2(q.mx,q.my,l)/w)*w,float2(u.x,1-u.y*(1+q.misc.z)),l};}      // misc.z：往上多铺几成，用图的最上一行接着画
fragment float4 quadF(QV in[[stage_in]],constant Quad&q[[buffer(1)]],texture2d<float> t[[texture(0)]]){
 float4 c=t.sample(lin,in.uv);
 if(q.misc.x==2){float a=in.uv.y>q.misc.y?0:t.sample(lin,in.uv).a*q.tint.a;return float4(q.tint.rgb*a,a);}              // 字卡：遮罩，从上往下写
 if(q.misc.x==3)return float4(q.tint.rgb,1)*q.tint.a;
 return c*q.tint;}

// ———— 背景（vista.h）————
// 都铺在以地平线正中为原点的平面上。box：画多宽、多高、上沿多高、横挪多少；now：第几秒、天色、定住几成、火亮几成
struct Drop{float4 box,now;};
constexpr sampler fold(filter::linear,address::mirrored_repeat);      // 屏幕比画宽，就照镜子接上
static float2 spread(constant Drop&d,float2 l){return float2((l.x-d.box.w)/d.box.x+.5,(d.box.z-l.y)/d.box.y);}
struct Umbra{float4 box,cell,more;};struct UV_{float4 pos[[position]];float2 a;float2 how[[flat]];};
vertex UV_ umbraV(uint i[[vertex_id]],uint n[[instance_id]],constant float4&f[[buffer(0)]],device const Umbra*s[[buffer(1)]]){device const Umbra&u=s[n];float2 q=float2(i&1,i>>1),l=float2(u.box.x+(q.x-.5)*u.box.z,u.box.y+q.y*u.box.w),t=u.cell.xy+float2(q.x,1-q.y)*u.cell.zw;
 return {float4(l.x/f.x*2,1-(f.z-l.y)/f.y*2,0,1),t,u.more.xy};}
fragment float4 umbraF(UV_ in[[stage_in]],texture2d<float> t[[texture(0)]]){const float a=t.sample(lin,in.a/float2(t.get_width(),t.get_height())).r*in.how.x;return in.how.y>1?float4(0,0,a,0):in.how.y>0?float4(0,a,0,0):float4(a,0,0,0);}
// 帆后有火：光从背面透过来，忽明忽暗，影子跟着轻轻晃；洞里是夜和烟
fragment float4 sailF(QV in[[stage_in]],constant Drop&d[[buffer(2)]],texture2d<float> S[[texture(1)]],texture2d<float> M[[texture(2)]]){
 const float t=d.now.x;const float2 uv=spread(d,in.local),w=uv+float2(.0018*sin(uv.y*9+t*.9)+.0010*sin(uv.x*23-t*1.3),.0032*sin(uv.x*7+t*.7));      // 帆兜着风
 const float4 c=S.sample(fold,w);const float lick=cloud(uv.x*3.1+7,uv.y*1.6+t*1.1)*.6+cloud(uv.x*7.3-t*.2,uv.y*3.2+t*2.)*.4,beat=cloud(t*2.1,3.)*.6+cloud(t*5.7,9.)*.4,fire=.78+.44*(lick-.5)+.24*(beat-.5)+.5*d.now.w;
 const float2 at=uv+float2(d.box.w,0)/d.box.xy+(uv-float2(.5,.45))*(beat-.5)*.022+float2((lick-.5)*.007,0),px=1/d.box.xy;float near=0,far=0,huge=0;
 for(int i=0;i<8;i++){const float a=i*2.39996,r=sqrt((i+.5)/8);near+=M.sample(zero,at+float2(cos(a),sin(a))*r*4.5*px).r;huge+=M.sample(zero,at+float2(cos(a),sin(a))*r*6*px).b;}near=smoothstep(.12,.80,near/8);for(int i=0;i<4;i++)far+=M.sample(zero,at+(float2(i&1,i>>1)*2-1)*2.2*px).g;far=smoothstep(.04,.52,far*.25)*.60;
 const float s=1-(1-.88*near)*(1-far)*(1-.90*smoothstep(.08,.85,huge/8));float3 cloth=c.rgb*fire;cloth*=mix(float3(1),float3(.20,.135,.12),s);
 const float smoke=cloud(uv.x*13+t*.10,uv.y*6+t*.30);const float3 night=mix(float3(.030,.036,.055),float3(.21,.085,.032),smoke*smoke*(.45+beat*.6+d.now.w));
 float3 o=mix(night,cloth,c.a);const float g=dot(o,float3(.3,.59,.11));o=(g+(o-g)*.88)*.95;return float4(saturate(o),1);}
// 雾海上的一轮日（或月）：三张画对得严丝合缝。云从天边压过来，红从日头漫开去，边界让云的乱纹带着走
fragment float4 skyF(QV in[[stage_in]],constant Drop&d[[buffer(2)]],texture2d<float> A[[texture(1)]],texture2d<float> B[[texture(2)]],texture2d<float> C[[texture(3)]]){
 const float t=d.now.x,o=d.now.y;const float2 l=in.local-float2(d.box.w,0);const float2 uv=float2(l.x/1300+.5,(202-l.y)/434.6);      // 画宽 1300，水平线在 .58，比真的地平线低五十，日头让开上面的名牌
 const float2 r=(uv-float2(.5,.5))*float2(1,.33431);const float R=length(r),disc=1-smoothstep(.058,.066,R),n=cloud(uv.x*7+t*.030,uv.y*9)*.6+cloud(uv.x*19-t*.045,uv.y*17+4)*.4;
 const float2 q=uv+(1-disc)*smoothstep(.066,.16,R)*float2(cloud(uv.x*4+t*.05,uv.y*7+2)-.5,(cloud(uv.x*5+9,uv.y*8+t*.04)-.5)*.5)*.016;      // 云、雾慢慢地走，日头不动
 const float away=smoothstep(.06,.52,R),wild=mix(n,.5,disc),in1=smoothstep(0.,1.,saturate((o-((1-away)*.42+wild*.30))/.28)),in2=smoothstep(0.,1.,saturate((o-1-(away*.40+wild*.32))/.28));
 float3 c=A.sample(fold,q).rgb;if(in1>0)c=mix(c,B.sample(fold,q).rgb,in1);if(in2>0)c=mix(c,C.sample(fold,q).rgb,in2);
 const float bank=smoothstep(.50,.60,uv.y)*(1-smoothstep(.62,.86,uv.y)),drift=cloud(uv.x*6-t*.055,uv.y*26)*.6+cloud(uv.x*15-t*.09,uv.y*44)*.4;c*=1+bank*(drift-.5)*.34;
 c*=1-d.now.z*.45*smoothstep(.05,.30,R);return float4(saturate(c),1);}

// ———— 影子（light.shadow）————
struct Cast{float4 a,b;float2 sole[4];int soles,flip;float alpha,up;float4 leg[4];int legs,used;float bodyX,pad;};      // a: x,scale,root,foot；b: lean,盒子x,y,格号；sole: (横,垫高)
static float2 unbend(constant float4*leg,int n,float2 p,float HIP=322,float SOLE=456){      // pin.bend：腰以上不动，脚面全量；两脚之间按横坐标过渡。leg＝脚在哪、挪多少、抬多高
 if(p.y<=HIP||n<1)return p;float k=min(1.,(p.y-HIP)/(SOLE-HIP));k=k*k*(3-2*k);float up=0,d=leg[0].y;for(int i=0;i<n;i++){float q=(p.x-leg[i].x-leg[i].y)/46;up=max(up,leg[i].z*exp(-q*q*q*q));}
 float x0=leg[0].x+k*leg[0].y;if(p.x>x0)for(int i=1;i<n;i++){float x1=leg[i].x+k*leg[i].y;if(p.x<=x1&&x1>x0+.01){d=mix(leg[i-1].y,leg[i].y,(p.x-x0)/(x1-x0));break;}d=leg[i].y;x0=x1;}
 return float2(p.x-k*d,p.y+k*up);}
struct Fig{float4 m0,m1;float4 box;float4 leg[4];float4 tone[4];float4 geo;int legs,flip,tones,mirror;float alpha,foot,pad0,pad1;float4 sun,sky,key,back;};      // m：素材像素到世界（各一行）；box：这一格在 1024×576 里的框；tone：依次罩上的颜色
struct FV{float4 pos[[position]];float2 src;float2 world;};
vertex FV figV(uint i[[vertex_id]],constant View&v[[buffer(0)]],constant Fig&f[[buffer(1)]]){float2 u=float2(i&1,i>>1);float2 s=f.box.xy-float2(40,14)+(f.box.zw+float2(80,28))*u;float2 w=mul2(f.m0.xyz,f.m1.xyz,s);return {clip(v,w),s,w};}
// 几对人的影子拼在一张图上，一行一对，一趟画完。row：第几行、一行占整张图的几成（人形和影子各一套）
vertex FV maskV(uint i[[vertex_id]],constant Fig&f[[buffer(1)]]){float2 u=float2(i&1,i>>1);float2 s=f.box.xy-float2(40,14)+(f.box.zw+float2(80,28))*u;return {float4(s.x/512-1,1-s.y/288,0,1),s,s};}
fragment float2 maskF(FV in[[stage_in]],constant Fig&f[[buffer(1)]],constant float2&side[[buffer(2)]],texture2d<float> edge[[texture(0)]]){return side*edge.sample(zero,(unbend(f.leg,f.legs,in.src)-f.box.xy)/f.box.zw).r;}
// 脚底挨着甲板的那一圈暗：每个落脚点只画自己周围一小块，再远的加起来也看不见。紧的、松的各一层，两个人分开记
struct TouchV{float4 pos[[position]];float2 e;float z[[flat]];uint side[[flat]];};
vertex TouchV touchV(uint i[[vertex_id]],uint n[[instance_id]],constant float4*dots[[buffer(1)]],constant int4&nd[[buffer(2)]]){float2 e=(float2(i&1,i>>1)*2-1)*float2(52,26),p=(dots[n].xy+e+.5)/float2(1760,184);return {float4(p.x*2-1,1-p.y*2,0,1),e,dots[n].z,uint(int(n)>=nd.x)};}
fragment float4 touchF(TouchV in[[stage_in]]){float2 g=in.e/float2(3.5,3.2),z=in.e/float2(12,6);float2 v=in.z*float2(exp(-.5*dot(g,g))/(2*M_PI_F*3.5*3.2),exp(-.5*dot(z,z))/(2*M_PI_F*72));return in.side?float4(0,0,v):float4(v,0,0);}
struct Shade{Cast c[2];};
fragment float castF(Full in[[stage_in]],constant Shade&s[[buffer(0)]],constant float4&row[[buffer(1)]],texture2d<float> s0[[texture(0)]],texture2d<float> s1[[texture(1)]],texture2d<float> s2[[texture(2)]],texture2d<float> touches[[texture(3)]]){
 float2 p=float2(in.uv.x*1760,in.uv.y*184)-.5;const float UP=24,PX=177,E=2.05*PX,D=9;float total=0;constexpr sampler near_(filter::linear,address::clamp_to_edge);const float4 dabs=touches.sample(near_,float2(in.uv.x,row.z+in.uv.y*row.w));
 for(int i=0;i<2;i++){constant Cast&c=s.c[i];if(!c.used)continue;float f=c.flip?-1:1,k=c.a.y,yo=p.y-UP,near=D-D*E/(E+max(yo,0.)),h=near*PX,X=(p.x-880)*(D-near)/D-h*.72;
  float sx=c.a.z+f*(X-c.a.x-c.b.x*h)/k,base=0;
  if(c.soles>0){base=c.sole[0].y;for(int j=1;j<c.soles;j++)if(sx>c.sole[j-1].x)base=mix(c.sole[j-1].y,c.sole[j].y,saturate((sx-c.sole[j-1].x)/max(1.,c.sole[j].x-c.sole[j-1].x)));}
  yo+=base*k;near=D-D*E/(E+max(yo,0.));h=near*PX;X=(p.x-880)*(D-near)/D-h*.72;sx=c.a.z+f*(X-c.a.x-c.b.x*h)/k;float sy=c.a.w-base-h/k-4;float v=0;
  float2 q=float2(sx+.5,sy+.5)/float2(1024,576);
  if(yo>=0&&p.x>880+c.a.x-420&&p.x<880+c.a.x+720&&all(q>0)&&all(q<1)){float a=saturate((70-h+18)/36),b=saturate((h-70+18)/36)*saturate((170-h+18)/36),d=saturate((h-170+18)/36)*saturate((400-h+18)/36);
   q.y=row.x+q.y*row.y;v=a*s0.sample(zero,q)[i]+b*s1.sample(zero,q)[i]+d*s2.sample(zero,q)[i];v*=clamp(1-h/PX/2.4,.35,1.)*.62;}
  float n=i?dabs.z:dabs.x,w=i?dabs.w:dabs.y;
  float touch=(saturate(n*11)*.7+saturate(w*13)*.3)*.80;total=max(total,(max(v,touch)+.25*min(v,touch))*c.alpha*max(0.,1-c.up/140));}
 return min(total,.8);}
fragment float4 shadeF(QV in[[stage_in]],constant float2&row[[buffer(2)]],texture2d<float> t[[texture(0)]]){float a=t.sample(lin,float2(in.uv.x,row.x+saturate(in.uv.y)*row.y)).r;return float4(float3(20,17,24)/255*a,a);}

// ———— 人（light.relight 的后半段：按光照方向算光）————
// 五张图各有各的分辨率，都铺满取景框：颜色的亮度、色度，轮廓，皮肤和身形，法线（上半张是 x，下半张是 y）
fragment float4 figF(FV in[[stage_in]],constant Fig&f[[buffer(1)]],texture2d<float> luma[[texture(0)]],texture2d<float> hue[[texture(1)]],texture2d<float> edge[[texture(2)]],texture2d<float> flesh[[texture(3)]],texture2d<float> face[[texture(4)]]){
 float2 p=unbend(f.leg,f.legs,in.src),dx=dfdx(p),dy=dfdy(p),z=1/f.box.zw;float4 c=0;
 for(int i=0;i<4;i++){float2 o=float2(i&1,i>>1)-.5,q=(p+dx*o.x*.5+dy*o.y*.5-f.box.xy)*z;c+=float4(luma.sample(lin,q).r,hue.sample(lin,q).rg,edge.sample(zero,q).r);}c*=.25;if(c.a<.004)discard_fragment();
 float3 rgb=float3(c.x+1.5748*(c.z-.5),0,c.x+1.8556*(c.y-.5));rgb.g=(c.x-.2126*rgb.r-.0722*rgb.b)/.7152;rgb=saturate(rgb);      // BT.709 全范围
 float2 at=(p-f.box.xy)*z;const float line=.5/face.get_height();at.y=saturate(at.y);float3 n=float3(face.sample(lin,float2(at.x,clamp(at.y*.5,line,.5-line))).r*2-1,face.sample(lin,float2(at.x,clamp(at.y*.5+.5,.5+line,1-line))).r*2-1,0);n.z=sqrt(max(0.,1-dot(n.xy,n.xy)));if(f.flip)n.x=-n.x;
 const float skin=flesh.sample(lin,(p-f.box.xy)*z).r,body=flesh.sample(zero,(p-f.box.xy+float2(f.flip?16:-16,-10))*z).g;
 float key=saturate((dot(n,f.key.xyz)+.12)/1.12),fres=saturate(1-n.z);fres*=fres;float rim=saturate(dot(n,f.back.xyz)+.25)*fres,shade=clamp(body-.55,0.,.45)/.45,low=saturate((p.y-(f.foot-150))/150);
 float3 lin3=pow(rgb,2.2),L=(.44+.18*n.y)*(1-.30*low)*f.sky.rgb+saturate(-n.y)*.16*float3(1.06,.95,.84)+(1.18*key*(1-.38*shade)+1.6*rim)*f.sun.rgb;
 L=max(L,mix(L,max(L,.86*float3(1.08,1,.90)*f.key.w),skin));float3 o=lin3*L+.048*rim*f.sun.rgb;float g=dot(o,float3(.2126,.7152,.0722));o=g+(o-g)*.92;o=.006+o*.985;o=select(o,.7+(1-exp(-(o-.7)/.3))*.3,o>.7);o=pow(saturate(o),1/2.2);
 float al=c.a*f.alpha,A=al;float3 P=o*al;for(int i=0;i<f.tones;i++){float a=f.tone[i].a*al;P=P*(1-a)+f.tone[i].rgb*a;A=1-(1-A)*(1-a);}
 if(f.mirror){float q=saturate((160-in.world.y)/230.);P*=1-q;A*=1-q;}      // 倒影越深越淡
 return float4(P,A);}

// 只要颜色和轮廓，不打光（奥义里的人影、镜中人）。want 是要素材里的哪一块，have 是这张图铺在哪一块
struct Bare{float4 want,have;};
fragment float4 bareF(Full in[[stage_in]],constant Bare&b[[buffer(0)]],texture2d<float> luma[[texture(0)]],texture2d<float> hue[[texture(1)]],texture2d<float> edge[[texture(2)]]){
 float2 q=(b.want.xy+b.want.zw*in.uv-b.have.xy)/b.have.zw;float a=edge.sample(zero,q).r,y=luma.sample(lin,q).r;float2 c=hue.sample(lin,q).rg;float3 o=float3(y+1.5748*(c.y-.5),0,y+1.8556*(c.x-.5));o.g=(y-.2126*o.r-.0722*o.b)/.7152;return float4(saturate(o)*a,a);}

// ———— 奥义的每一笔（tools/record.py 录的，spell.mm 换算好）————
struct Op{uint kind,layer,tex,tex2;float2 c,a,b;packed_float4 uv,tint;float p[12];uint first,count;};
struct OV{float4 pos[[position]];float2 uv;float2 px;uint id[[flat]];};
static float4 layerClip(constant View&v,float2 q){return clip(v,float2(640-880+v.at+q.x/K,-7+(LH-q.y)/K));}
vertex OV opV(uint i[[vertex_id]],constant View&v[[buffer(0)]],constant Op&o[[buffer(1)]]){float2 u=float2(i&1,i>>1),s=u*2-1,q=o.c+o.a*s.x+o.b*s.y;return {layerClip(v,q),mix(o.uv.xy,o.uv.zw,u),q,0};}
vertex OV opU(uint i[[vertex_id]],constant View&v[[buffer(0)]],constant Op&o[[buffer(1)]]){float2 u=float2(i&1,i>>1),s=u*2-1,q=o.c+o.a*s.x+o.b*s.y;return {layerClip(v,q),u,q,0};}
fragment float4 spriteF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]]){float4 c=t.sample(lin,in.uv)*o.tint;return o.p[3]>0?c*saturate(o.p[0]+o.p[1]*in.uv.x+o.p[2]*in.uv.y):c;}      // p：斜着的化开
fragment float4 shardF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]],texture2d<float> m[[texture(1)]]){      // 碎镜的一片：整面镜子的画，按这一片的形状剪，断口发亮
 float4 c=t.sample(lin,in.uv);float2 k=m.sample(zero,(in.uv-o.uv.xy)/(o.uv.zw-o.uv.xy)).rg;c.rgb=min(c.rgb*1.15*k.r+k.g*float3(.74,.86,1.),c.a*k.r);c.a*=k.r;return float4(min(c.rgb*o.tint.rgb,c.a*o.tint.a),c.a*o.tint.a);}
fragment float4 glassF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]],texture2d<float> m[[texture(1)]]){      // 镜中人：只在镜面上看得见。p：镜子左上角、宽、高（倒影是负的）、是不是倒影
 float2 q=(in.px-float2(o.p[0],o.p[1]))/float2(o.p[2],o.p[3]);return t.sample(zero,in.uv)*o.tint*m.sample(zero,q).r*(o.p[4]>0?saturate(q.y*3-2):1);}
fragment float4 wetF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]]){      // 半截身子泡在水里（art_fulio 的 water）。p：两道波走到哪、水面多高、入水几成
 float x=in.px.x/K-880,d=733-in.px.y/K-(o.p[2]+9*sin(x*.026+o.p[0])+5*sin(x*.061-o.p[1]));return t.sample(zero,in.uv)*o.tint*(1-o.p[3]*saturate(.45-d/34));}
fragment float4 meltF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]],texture2d<float> noise[[texture(1)]]){      // 凝成、化掉（art_huamei 的玉玺和横扫的那一笔）：先后由位置和乱流定，边上一线亮
 float4 z=noise.sample(wrap,in.uv*o.uv.xy/1500),a=t.sample(lin,in.uv);float F=o.p[0]*abs(in.uv.x-o.p[1])+o.p[2]*(1-in.uv.y)+o.p[3]*z.r+o.p[4]*z.g,s=o.uv.z,m=saturate(s*(o.p[5]-F)/o.p[6]);
 if(o.p[7]<0){float e=4*m*(1-m)*a.a;return float4(a.rgb*m*o.tint.a+e*o.tint.rgb,max(a.a*m*o.tint.a,e));}
 float e=o.p[7]>0?saturate((o.p[5]+o.p[7]-F)/o.p[6])-m:0;return float4(a.rgb*m+o.tint.rgb*e*a.a,a.a*(m+e))*o.tint.a;}
fragment float4 riseF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]],texture2d<float> r[[texture(1)]]){float x=o.a.x<0?1-in.uv.x:in.uv.x;float n=r.sample(wrap,float2((x*o.p[0]+.5)/1500,.5)).r;
 return t.sample(lin,in.uv)*o.tint*saturate(((1-in.uv.y/o.uv.w)*o.p[1]-n*9*K)/(5*K));}
fragment float4 shadowF(OV in[[stage_in]],constant Op&o[[buffer(1)]]){float2 s=(in.uv*2-1)*2.2;return float4(0,0,0,exp(-dot(s,s)*1.4)*o.tint.a);}
static float4 cubic(texture2d<float> t,float2 uv){      // 双三次放大（Catmull-Rom），神兽素材是放大着用的
 float2 n=float2(t.get_width(),t.get_height()),p=uv*n-.5,f=fract(p);p=floor(p);float2 w0=f*(-.5+f*(1-.5*f)),w1=1+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2-1.5*f)),w3=f*f*(-.5+.5*f),w=w1+w2,q=w2/w;constexpr sampler s(filter::linear,address::clamp_to_zero);
 float2 a=(p-.5)/n,b=(p+.5+q)/n,c=(p+2.5)/n;float4 r=t.sample(s,float2(b.x,b.y))*w.x*w.y+t.sample(s,float2(b.x,a.y))*w.x*w0.y+t.sample(s,float2(b.x,c.y))*w.x*w3.y+t.sample(s,float2(a.x,b.y))*w0.x*w.y+t.sample(s,float2(c.x,b.y))*w3.x*w.y;return saturate(r/(w.x*w.y+w.x*w0.y+w.x*w3.y+w0.x*w.y+w3.x*w.y));}
static float kept(float m0,float u,float show,float gone){      // 洇开、散去的这一刻，这一点还剩几成
 float A=1;if(show<1){float F=m0*.45+u*.55,m=saturate((show*1.22-F)/.10),e=saturate((show*1.22+.09-F)/.09)*(1-m);A*=max(m,e*.75);}if(gone>0){float F=m0*.7+(1-u)*.3,m=saturate((F-gone*1.2+.10)/.09),e=saturate(4*m*(1-m));A*=max(m,e*.6);}return A;}
fragment float4 creatureF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]],texture2d<float> noise[[texture(1)]]){      // brush.creature：洇出来、散掉、水墨
 float s=o.p[8],mir=o.uv.w;float2 n=float2(o.p[9],o.p[10]);float4 a=cubic(t,in.uv);float3 soft=0;float ws=0;for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){float w=exp(-.5*(i*i+j*j)*2.25/4.84);soft+=t.sample(zero,in.uv+float2(i,j)*1.5/s/n).rgb*w;ws+=w;}a.rgb=clamp(a.rgb+.55*(a.rgb-soft/ws),0.,a.a);      // 磨利
 float2 r=in.px-o.c;if(mir>0)r.y=-r.y;if(o.uv.z<0)r.x=-r.x;float2 q=r+o.uv.xy/2;float4 z=noise.sample(wrap,q/1500);float m0=z.r*.45+z.g*.55,u=1-q.x/o.uv.x;float show=o.p[0],gone=o.p[1],A=a.a;float3 c=a.rgb;
 if(show<1){float F=m0*.45+u*.55,m=saturate((show*1.22-F)/.10),e=saturate((show*1.22+.09-F)/.09)*(1-m);c=c*m+float3(o.p[3],o.p[4],o.p[5])*e*A*.75;A*=max(m,e*.75);}
 if(gone>0){float F=m0*.7+(1-u)*.3,m=saturate((F-gone*1.2+.10)/.09),e=saturate(4*m*(1-m));c=c*m*(1-e*.6)+o.tint.rgb*e*A*.95;A*=max(m,e*.6);}
 float4 x=float4(min(c,A*1.4),A)*o.p[2];float ink=o.tint.a;
 if(ink>0){float3 e=x.rgb/max(x.a,1e-4);float l=pow(saturate((dot(e,float3(.34,.50,.16))-.07)/.62),.85);float3 d=float3(.085,.09,.105)*(1-l)+float3(.85,.825,.75)*l;float fat;
  if(show<1||gone>0){fat=0;float w0=0;float2 ux=dfdx(in.uv),uy=dfdy(in.uv),px=dfdx(in.px),py=dfdy(in.px);for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++){float2 d=float2(i,j)*5;float w=exp(-dot(d,d)/162);float2 g=float2(d.x/px.x,d.y/py.y),qq=q+float2(o.uv.z<0?-d.x:d.x,mir>0?-d.y:d.y);float4 zz=noise.sample(wrap,qq/1500);
    fat+=w*t.sample(zero,in.uv+ux*g.x+uy*g.y,level(max(0.,log2(3/s)))).a*kept(zz.r*.45+zz.g*.55,1-qq.x/o.uv.x,show,gone);w0+=w;}fat*=o.p[2]/w0;}      // 散开以后再晕：晕的是剩下的墨，不是原来的整条轮廓
  else fat=t.sample(lin,in.uv,level(log2(max(1.,14/s)))).a*o.p[2];float wet=saturate(fat-x.a)*.42*ink,B=x.a*(1-.06*ink);x=float4((e*(1-ink)+d*ink)*B+float3(.30,.30,.31)*wet,B+wet);}
 if(o.p[6]!=0)x*=saturate(o.p[7]+o.p[6]*r.y/(K*K));
 if(mir>0){float g=(LH/K-167)*K;if(in.px.y<g+4)discard_fragment();x*=mir*mix(1.,.25,saturate((in.px.y-g-4)/(LH-g)));}
 return x;}
static float soft5(texture2d<float> t,float2 uv,float2 n,float r,float lod){float a=t.sample(zero,uv).a*2,w=2;for(int i=0;i<8;i++){float g=i*M_PI_F/4;float2 d=float2(cos(g),sin(g))*r/n;a+=t.sample(lin,uv+d,level(lod)).a+t.sample(lin,uv+d*2,level(lod)).a*.35;w+=1.35;}return a/w;}
fragment float4 ghostF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]],texture2d<float> noise[[texture(1)]]){      // brush.ghost：人影
 float2 n=o.uv.xy,q=in.uv*n;q.x-=o.uv.z*sin(q.y/13);float2 uv=q/n;float4 a=t.sample(lin,uv);float al=a.a;if(al<.004)discard_fragment();float l=dot(a.rgb,1./3)/al*al,r=saturate(al-soft5(t,uv,n,4.5,1.5))*2.4*al,gone=o.p[3],keep=1,e=0;
 l=dot(a.rgb,1./3);if(gone>0){float4 z=noise.sample(wrap,q/1500);keep=saturate((z.b*.55+z.a*.45+mix(-.18,.18,uv.x)-gone*1.35+.30)/.16);e=saturate(4*keep*(1-keep))*al;}
 float A=al*o.tint.a*keep;return float4(saturate(o.tint.rgb+(l*o.p[4]+r*o.uv.w+e*.5)*float3(o.p[0],o.p[1],o.p[2]))*A,A);}
fragment float4 wispF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]],texture2d<float> noise[[texture(1)]]){      // art_yukihisa.ghost：褪成墨蓝，再往来路抽成丝
 float2 n=o.uv.xy,q=((in.uv-.5)*o.uv.z+.5)*n;float age=o.p[3],k=saturate((age-.25)/.75),own=.42*(1-age);float3 MIST=float3(o.p[0],o.p[1],o.p[2]);float4 sum=0;float ws=0;int NX=k>0?9:1,NY=k>0?3:1;
 for(int j=0;j<NY;j++)for(int i=0;i<NX;i++){float2 d=k>0?float2((i-4)*.5*(1+9*k),(j-1)*(1+3*k)):float2(0);float w=k>0?exp(-.125*(i-4)*(i-4)-.5*(j-1)*(j-1)):1;float2 p=q+d;float3 z=noise.sample(wrap,p/1500).rgb;float trail=1-p.x/n.x;
  if(k>0)p+=float2(pow(k,1.3)*(20+170*z.g)*(.35+.65*trail),k*(26+110*(z.b-.5)));float2 uv=p/n;ws+=w;if(any(uv<0)||any(uv>1))continue;float4 a=t.sample(lin,uv);float al=a.a;if(al<.004)continue;float3 y=noise.sample(wrap,p/1500).rgb;float tr=1-uv.x;
  float3 rgb=a.rgb/al;float lum=pow(saturate(dot(rgb,1./3)*1.5),.8),rim=NX>1?0:saturate(al-soft5(t,uv,n,5.5,1.5))*2.2*al,keep=k>0?saturate((y.r*.35+y.g*.65+.5*(1-tr)-k*1.95+.45)/.45):1;float3 c=saturate(mix(mix(o.tint.rgb,MIST,lum),rgb,own)+rim*MIST*.5);
  float A=al*o.tint.a*(.80-.30*age)*keep;sum+=float4(c*A,A)*w;}
 sum/=ws;if(o.p[4]>0){float v=.42+.38*age;sum.rgb=sum.a*float3(v,v,v*1.02);}return sum;}
static float puff(texture2d<float> t,float2 a,float2 b,float2 c,float2 d){return t.sample(wrap,a+d,level(1.5)).r*.55+t.sample(wrap,b+d,level(1.5)).g*.30+t.sample(wrap,c+d,level(1.5)).b*.15;}
fragment float4 cloudF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> M[[texture(0)]],texture2d<float> noise[[texture(1)]]){      // spark.cloud：翻滚的尘云
 float m=M.sample(lin,in.uv-float2(o.p[6]/1760,0)).r*2;float X=in.px.x/K-880+o.p[5],Y=in.px.y/K,k=o.tint.a,w=o.p[3],lift=o.p[4];float2 s0=float2(X-w*k,Y+2*lift*k)/1500,s1=float2(X-w*1.25*k,Y+3.4*lift*k)/1500,s2=float2(X-w*1.6*k,Y+5*lift*k)/1500;float2 ex=float2(6,0)/1500,ey=float2(0,6)/1500;
 float n=noise.sample(wrap,s0).r*.55+noise.sample(wrap,s1).g*.30+noise.sample(wrap,s2).b*.15;
 float a=saturate((m*1.15+(n-.5)*1.5*saturate(m*3)-.18)/.85);a=a*a*(3-2*a);if(a<=0)discard_fragment();float g=puff(noise,s0,s1,s2,0),q=saturate(.55+(puff(noise,s0,s1,s2,-ey)-g+puff(noise,s0,s1,s2,-ex)-g)*3.2+(g-.5)*.9);return float4(mix(float3(o.p[0],o.p[1],o.p[2]),o.tint.rgb,q)*a,a);}
static float billow(texture2d<float> t,float2 d,float l){float3 v=t.sample(wrap,(d+700)/1500,level(l)).rgb;return v.r*.52+v.g*.31+v.b*.17;}
fragment float4 steamF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> noise[[texture(0)]]){      // spark.steam：往外翻的一大团汽
 float r=o.p[3],z=o.p[4],thin=o.p[5];float2 d=(in.px-o.c)/K;d.y=-d.y;float n=billow(noise,d*z,0),q=d.x*d.x/(r*r*1.8225)+d.y*d.y/(r*r),m=o.tint.a*exp(-q*1.1);
 float a=saturate((m*1.1+(n-.5)*1.9*saturate(m*2)-.30-thin*1.35)/.8);a=a*a*(3-2*a)*.86;if(a<=0)discard_fragment();float b=billow(noise,d*z,2.5),h=saturate(.60+(billow(noise,d*z+float2(0,24*z),2.5)-b)*1.5+(billow(noise,d*z+float2(-18*z,0),2.5)-b)*.8+clamp(d.y/r,-1.,1.)*.22);return float4(mix(float3(o.p[0],o.p[1],o.p[2]),o.tint.rgb,h)*a,a);}
struct TV{float4 pos[[position]];float4 c;};
struct TriRaw{packed_float2 p;packed_uchar4 c;};
vertex TV triFlat(uint i[[vertex_id]],device const TriRaw*t[[buffer(1)]]){float4 k=float4(uchar4(t[i].c))/255;float2 p=t[i].p;return {float4(p.x/LW*2-1,1-p.y/LH*2,0,1),float4(k.rgb*k.a,k.a)};}
fragment float4 triF(TV in[[stage_in]]){return in.c;}
fragment float4 sheenF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]]){float4 c=t.sample(lin,in.px/float2(LW,LH));return o.p[1]>0?c*o.tint:c.a*o.tint;}
// 成群的小图：同一张图照表画上千张。a、b 是世界里朝前、朝上一个像素；uv 是图的半宽半高；p：越高越淡多少、左右晃的幅度、快慢、初相
struct Mote{packed_short2 p;short a;ushort s;uchar l,e;ushort pad;};
struct MV{float4 pos[[position]];float2 uv;half4 c[[flat]];};
vertex MV swarmV(uint i[[vertex_id]],uint n[[instance_id]],constant View&v[[buffer(0)]],constant Op&o[[buffer(1)]],device const Mote*m[[buffer(2)]]){
 device const Mote&q=m[n];float2 u=float2(i&1,i>>1),p=float2(short2(q.p))/16,d=(u*2-1)*o.uv.xy*(q.s/16384.);float t=q.a/64.*M_PI_F/180,c=cos(t),s=sin(t),e=q.e/255.*max(0.,1-o.p[0]*p.y)*o.tint.a;p.x+=o.p[1]*sin(p.y*o.p[2]+o.p[3]);p+=float2(d.x*c+d.y*s,d.x*s-d.y*c);
 return {e>.004?layerClip(v,o.c+o.a*p.x+o.b*p.y):float4(0,0,0,0),u,half4(half3(o.tint.rgb*(q.l/64.)),e)};}
fragment half4 swarmF(MV in[[stage_in]],texture2d<half> t[[texture(0)]]){half4 c=t.sample(lin,in.uv);return half4(min(c.rgb*in.c.rgb,c.a),c.a)*in.c.a;}
vertex OV wholeV(uint i[[vertex_id]],constant View&v[[buffer(0)]]){float2 u=float2(i&1,i>>1),q=u*float2(LW,LH);return {layerClip(v,q),u,q,0};}

// ———— 光点（spark.Glow / Sand）：逐点累加，点本身就带上那一点点模糊 ————
struct DV{float4 pos[[position]];float size[[point_size]];half4 c[[flat]];ushort2 at[[flat]];};      // 一格两百多万个点，多带一个数就多占十来兆
struct DotRaw{packed_ushort2 p;uint c;};
static float4 lightOf(uint c){return float4(float3(c&127,c>>7&127,c>>14&127)/127,1)*exp2((c>>21)*(20./2047)-14);}      // 颜色乘亮度，第四个数是亮度本身；打包在 spell.mm 的 Paper
vertex DV dotV(uint i[[vertex_id]],device const DotRaw*d[[buffer(0)]]){float2 p=float2(ushort2(d[i].p))/16+.5;return {float4(p.x/LW*2-1,1-p.y/LH*2,0,1),5,half4(lightOf(d[i].c)),d[i].p};}
fragment float4 dotF(DV in[[stage_in]],constant float2&s[[buffer(0)]]){float2 d=in.pos.xy-(float2(in.at)/16+.5)*s.y;return float4(in.c)*(s.y*s.y)*exp(-.5*dot(d,d)/s.x)/(2*M_PI_F*s.x);}      // s：光点多软、这张画布的边长是整张的几成
static float rayrow(texture2d<float> t,float q,int i){constexpr sampler s(filter::nearest,address::repeat);return t.sample(s,float2((floor(q)+.5)/1500,(i+.5)/3)).r;}
fragment float4 lightF(Full in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]],texture2d<float> u[[texture(1)]]){
 float2 w=floor(in.uv*float2(880,450))*2;float x=w.x-880,y=1800./K-167-w.y;
 if(o.kind==11&&o.tint.a>0){float w=26+.19*clamp(y,0.,800.)+o.p[1]*3;return y<-8?0:float4(o.tint.rgb*exp(-pow(abs(x-o.p[0])/w,2.6))*(.35+.65*saturate(y/600)),0);}      // art_emir.shaft
 if(o.kind==11){float e=(x-o.p[0])/(o.p[1]*(.30+.70*saturate((760-y)/760))),c=(x-o.p[0])/(o.p[1]*1.08),d=(y+8)/44,n=t.sample(wrap,float2(x+o.p[3]+o.p[2]*1.3,(w.y*.5+o.p[2]*.7))/1500).r;return float4(o.tint.rgb*((y>-6?exp(-pow(abs(e),3.2))*(.35+.65*saturate(y/760+.15))*(.55+.8*n)*.22:0)+exp(-1.6*(c*c+d*d))*.55),0);}      // art_christina.cone
 float dx=x-o.p[0],dy=y-o.p[1];
 if(o.kind==9){float d=(dx*dx+dy*dy)/(o.p[2]*o.p[2]);return float4(o.tint.rgb*(exp(-d*3)+.22*pow(1+d*4,-1.5)),0);}
 float r=length(float2(dx,dy)),a=atan2(dy,dx)/(2*M_PI_F);a=(a-floor(a))*1500;float k=o.p[3];constexpr sampler s(filter::nearest,address::repeat);
 float g=rayrow(t,a+k*1.3,0)*.55+rayrow(t,a-k*.9,1)*.45;g=pow(saturate((g-.42)/.5),o.p[4]/2.5);float m=u.sample(s,float2(floor(a)+.5,floor(r*.8-k*17)+.5)/1500).r;g*=(.35+1.3*pow(m,1.5))*(.7+.6*rayrow(t,a+k*.4,2));
 return float4(o.tint.rgb*g*exp(-r/o.p[2])*clamp(r/60,.25,1.),0);}
fragment float4 addF(Full in[[stage_in]],constant float&g[[buffer(0)]],texture2d<float> t[[texture(0)]]){return t.sample(lin,in.uv)*g;}
fragment float4 glowF(OV in[[stage_in]],texture2d<float> fine[[texture(0)]],texture2d<float> soft[[texture(1)]]){      // Glow.picture 的收尾：按最亮的一色压亮度
 float3 a=fine.sample(lin,in.uv,level(0)).rgb*15+soft.sample(lin,in.uv).rgb;a*=saturate(min(in.px.x,LW-1-in.px.x)/(90*K));float m=max3(a.r,a.g,a.b),u=1-exp(-m*1.25),w=clamp((m-2.6)/9,0.,.92);a=u*(a/max(m,1e-6)*(1-w)+w);return float4(a,1);}
fragment float4 sandF(OV in[[stage_in]],constant Op&o[[buffer(1)]],texture2d<float> t[[texture(0)]]){float4 a=t.sample(lin,in.uv);float k=1-exp(-a.a*o.p[0]);return float4(a.rgb/max(a.a,1e-6)*k,k);}

// ———— 手绘的世界（stage.mm scene / curtain / shatter）：要读底下已经画好的颜色 ————
struct World{float4 img;float4 in_;float4 out_;float4 how;float4 tint;float4 ink;float4 flags;float4 more;};      // img x w h hor；in_ in ox oy t；out_ out px py leaving；how kind dim flow dir；tint rgb ring；ink ink inkr inkx inky；flags flat polar near cool；more soft rag sq flash
static float mirrorU(float a,float n){a=abs(a);if(a>n-2)a=2*(n-2)-a;return clamp(a,0.,n-1.001);}
static float mirrorV(float b,float n){if(b>n-2)b=2*(n-2)-b;if(b<0)b=-b;return clamp(b,0.,n-1.001);}
static float3 colour(texture2d<float> P,texture2d<float> C,float2 q){      // 背景图上的一点。C 只有一个像素就是手绘的，P 里是整张彩图；不然 P 是亮度、C 是色度（全范围 BT.709，横竖各少一半）
 constexpr sampler s(filter::linear,address::clamp_to_edge,coord::pixel);float3 p=P.sample(s,q).rgb;if(C.get_width()<2)return p;float2 c=C.sample(s,q*.5).rg-128./255;float3 o=float3(p.r+1.5748*c.y,0,p.r+1.8556*c.x);o.g=(p.r-.2126*o.r-.0722*o.b)/.7152;return saturate(o);}
static float3 painted(constant World&g,texture2d<float> P,texture2d<float> C,float cam,float u,float v){
 const float H0=363;float kind=g.how.x,t=g.in_.w,flow=g.how.z,X=g.img.x,near=g.flags.z;float par=.86*(1-near)*(v>H0||kind==1||g.flags.x>0?1:v/H0),U=u-X-(cam-X)*par,V=v;
 if(v>H0-6&&flow>0){if(kind==4){float b=exp(-pow((v-H0-20)/70,2.f));U+=flow*b*(sin(v/5.+t*.55)+.6*sin(v/2.3-t*.8));}else U+=flow*(kind==5?ramp(150,330,v-H0):ramp(0,60,v-H0+6))*sin(v/95.+t/11.);}
 else if(flow>0&&kind==1){float z=H0-v;U+=flow*.16*sin(z*z/2600+z/9+t*.35);}      // 映着星图的海面微微地晃
 float W=P.get_width(),H=P.get_height();float a=mirrorU((U/g.img.y+.5)*W-.5,W),b=mirrorV((g.img.w-(V-H0)/g.img.z)*H-.5,H);
 float2 q=float2(a,b)+.5;float3 o=colour(P,C,q);float2 du=dfdx(float2(u,v));float step=length(du)*W/abs(g.img.y);if(step>1.2){float2 d=float2(step,step)*.25;o=(colour(P,C,q+d)+colour(P,C,q-d)+colour(P,C,q+float2(d.x,-d.y))+colour(P,C,q+float2(-d.x,d.y)))*.25;}
 if(kind==1&&v>H0)o*=1+ramp(.55,.95,(o.r+o.g+o.b)/3)*.8*sin(t*.7+grain(int(a)/9,int(b)/9)*40);      // 星子眨眼
 if(g.flags.y>0&&v>H0)o*=.80+.45*cloud(u/150+t/40,t/16.);
 if(g.ink.x>0){float l=dot(o,float3(.30,.55,.15)),z=ramp(.10,.62,l),d=length(float2(u-g.ink.z,(V-g.ink.w)*1.15))+230*(cloud(u/120,V/90)-.5)+70*(cloud(u/26,V/22)-.5),m=g.ink.x*(g.ink.y>0?ramp(-26,26,d-g.ink.y):1),rim=g.ink.y>0?exp(-pow((d-g.ink.y)/34,2.f)):0;
  o=mix(o,mix(float3(.10,.105,.12),float3(.875,.85,.775),z),m)+rim*float3(.34,.22,.06);}
 float flash=g.more.w;if(flash>0)o=o*(1+3.2*flash*(v>H0?1:.55))+flash*(v>H0?.26*cloud(u/260+t,V/150):.03)*float3(.62,.74,1);
 return o*(1-g.how.y*(g.flags.w>0?float3(1.18,.98,.70):float3(1)));}
// 要照着画布上已有的颜色再画的两样。苹果的显卡能当场读回来；Intel、AMD 读不了，先抄一份放在 5 号（melee.mm 的 under）
#if defined(PLAIN_GPU)
#define BENEATH texture2d<float> under[[texture(5)]]
#define DST const float4 dst=under.read(uint2(in.pos.xy));
#else
#define BENEATH float4 dst[[color(0)]]
#define DST
#endif
fragment float4 sceneF(Full in[[stage_in]],BENEATH,constant View&view[[buffer(0)]],constant World&g[[buffer(1)]],texture2d<float> P[[texture(0)]],texture2d<float> C[[texture(1)]]){DST
 float2 w=toWorld(view,in.pos.xy);float u=w.x-640,v=w.y-160,cam=view.cam;float3 o=dst.rgb;float kind=g.how.x,t=g.in_.w,I=g.in_.x,ox=g.in_.y,oy=g.in_.z,Q=g.out_.x,qx=g.out_.y,qy=g.out_.z,dir=g.how.w;bool leaving=g.out_.w>0;
 if(kind==0){const float rod=30,edge=46;float s=I-abs(u-ox);if(leaving)s=min(s,abs(u-qx)-Q);float side=s>0?0:-s;
  if(s>=0){float3 n=painted(g,P,C,cam,u,v);if(s<edge){float z=s/edge;bool line=abs(z-.12)<.035||abs(z-.88)<.035;float br=.5+.5*sin((u*.9+v)*.34)*sin((u*.9-v)*.34);n=line?float3(.80,.64,.34):float3(.115,.165,.245)*(.85+.35*br)+(br>.93?.18:0)*float3(.9,.7,.35);}o=n*(1-.45*(1-ramp(0,34,s)));}
  else if(side<rod&&I>4){float z=side/rod,c=sqrt(max(0.,1-pow(2*z-1,2.f)));o=float3(.34,.135,.085)*(.18+.95*c)*(.82+.36*cloud(u/3.,v/70))+exp(-pow((z-.30)/.10,2.f))*.35*float3(1,.82,.66);}
  else if(side<rod+54&&I>4)o*=1-.55*(1-ramp(rod,rod+54,side));
  return float4(saturate(o),1);}
 float a,glow;
 if(kind==1){                                              // 星：夜从剑尖漫开；走的时候曙光从一头扫过来，扫过的地方天就亮了（stage.mm 的 star）
  float s=I-length(float2(u-ox,v-oy))+170*(cloud(u/130,v/130)-.5)+50*(cloud(u/21,v/21)-.5);a=ramp(0,120,s);glow=s<0&&s>-190&&grain(int(floor(u/3)),int(floor(v/3)))>.9965?(1+s/190)*.95:0;
  if(leaving){if(a<=0)discard_fragment();float e=(u-qx)*dir-Q+60*(cloud(u/160,v/120)-.5)+v*.35,gone=ramp(-60,60,e),l=ramp(-520,60,e)*(1-gone);
   float3 n=painted(g,P,C,cam,u,v);n=n*(1-l*.35)+float3(.95,.52,.28)*l*(.30+.35*ramp(120,480,v));a*=1-gone;o=o*(1-a)+n*a+exp(-pow((e-20)/210,2.f))*float3(.62,.42,.20)+gone*(1-ramp(60,900,e))*float3(.16,.09,.02);return float4(saturate(o),1);}
  if(a<=0&&glow<.002)discard_fragment();float3 n=a>0?painted(g,P,C,cam,u,v):float3(0);return float4(saturate(o*(1-a)+n*a+float3(1.,.82,.45)*glow),1);}
 if(kind==5){float soft=g.more.x,m=g.more.y*mist(u,v,1.5,.7,.3),sq=g.more.z,ring=g.tint.w,s=I-length(float2(u-ox,(v-oy)*sq))+m;a=ramp(0,soft,s);glow=ring*exp(-pow((s-soft*.35)/(soft*.55),2.f));
  if(leaving){float e=Q-length(float2(u-qx,(v-qy)*sq))+m;a*=1-ramp(0,soft,e);glow=glow*(1-ramp(0,soft,e))+ring*exp(-pow((e-soft*.35)/(soft*.55),2.f));}
 }else{float z=(u-ox)*dir,st=cloud(u/90-t*1.6*dir,v/6.)*.75+cloud(u/24-t*2.4*dir,v/2.5)*.25;float2 c=in.pos.xy/view.size*float2(1280,720);float gr=grain(int(c.x)+int(t)*13,int(c.y)+int(t)*7),p=(I-z)/420+.95*(st-.5);a=ramp(.28,.72,p+.55*(gr-.5));glow=.75*exp(-pow((p-.5)/.34,2.f))*(.35+.65*st);
  if(leaving){float y=(u-qx)*dir,p2=(Q-y)/420+.95*(st-.5);a*=1-ramp(.28,.72,p2+.55*(gr-.5));glow=glow*(1-ramp(.3,.9,p2))+.75*exp(-pow((p2-.5)/.34,2.f))*(.35+.65*st);}}
 if(a<=0&&glow<.002)discard_fragment();float3 n=a>0?painted(g,P,C,cam,u,v):float3(0);
 if(kind==4){float m=min(1.,glow)*.82;o=(o*(1-a)+n*a)*(1-m)+g.tint.rgb*m;}else o=o*(1-a)+n*a+g.tint.rgb*glow;
 return float4(saturate(o),1);}
fragment float4 curtainF(Full in[[stage_in]],constant View&view[[buffer(0)]],constant World&g[[buffer(1)]],texture2d<float> P[[texture(0)]],texture2d<float> C[[texture(1)]],texture2d<float> A[[texture(2)]]){      // 手绘的前景自己带透明；逐格的颜色就是底图那一格，A 是它的轮廓
 float2 w=toWorld(view,in.pos.xy);float u=w.x-640,v=w.y-160,X=g.img.x,U=u-X-(view.cam-X)*.86*(1-g.flags.z)*(v>363?1:v/363),W=P.get_width(),H=P.get_height();constexpr sampler s(filter::linear,address::clamp_to_edge,coord::pixel);
 float2 q=float2(mirrorU((U/g.img.y+.5)*W-.5,W),mirrorV((g.img.w-(v-363)/g.img.z)*H-.5,H))+.5;if(C.get_width()<2)return P.sample(s,q);float a=A.sample(s,q).r;return float4(colour(P,C,q)*a,a);}
struct Bit{float4 at;float4 rot;float4 spin;float4 more;};      // at 现在的位置、大小、半径；rot 转角 cos sin、翻轴 cos sin；spin 翻到几成、受光、碎开第几格、几时碎；more 原来的位置、号
struct BV{float4 pos[[position]];float2 w;uint id[[flat]];};
vertex BV bitV(uint i[[vertex_id]],uint n[[instance_id]],constant View&v[[buffer(0)]],constant Bit*b[[buffer(2)]]){float2 u=float2(i&1,i>>1)*2-1,w=b[n].at.xy+u*b[n].at.w;return {clip(v,w+float2(640,160)),w,n};}
fragment float4 bitF(BV in[[stage_in]],constant View&view[[buffer(0)]],constant World&g[[buffer(1)]],constant Bit*B[[buffer(2)]],constant float4&core[[buffer(3)]],texture2d<float> P[[texture(0)]],texture2d<uint> lab[[texture(1)]],texture2d<float> rim[[texture(2)]]){      // core.w 裂纹爬到哪；tint.xy 是裂口的横坐标
 constant Bit&o=B[in.id];float2 d=(in.w-o.at.xy)/o.at.z;float qx=g.out_.y,a=d.x*o.rot.x+d.y*o.rot.y,b=-d.x*o.rot.y+d.y*o.rot.x,p=(a*o.rot.z+b*o.rot.w)/o.spin.x,q=-a*o.rot.w+b*o.rot.z;a=p*o.rot.z-q*o.rot.w+o.more.x;b=p*o.rot.w+q*o.rot.z+o.more.y;
 int2 l=int2(round(float2((a-qx+1600)/2,(b+260)/2)));if(any(l<0)||l.x>=1600||l.y>=640||lab.read(uint2(l)).r!=uint(o.more.z))discard_fragment();constexpr sampler s(filter::linear,address::clamp_to_edge,coord::pixel);float e=rim.sample(s,float2((a-qx+1600)/2,(b+260)/2)+.5).r;
 float W=P.get_width(),H=P.get_height(),X=g.img.x,U=a-X-(view.cam-X)*.86*(b>363?1:b/363);float2 t=float2(clamp((U/g.img.y+.5)*W-.5,0.,W-1.001),mirrorV((g.img.w-(b-363)/g.img.z)*H-.5,H));float3 n=P.sample(s,t+.5).rgb;
 float seam=o.spin.z>0?ramp(.4,1.9,e):1-.75*(1-ramp(.4,2.2,e))*ramp(0,3,core.w-o.spin.w*.35+1);if(o.spin.x<0)n=n*.34+core.rgb*.13;if(o.spin.z>0)n=(n*seam+core.rgb*1.12*(1-seam))*o.spin.y;else n*=seam;return float4(saturate(n),1);}
fragment float4 hushF(Full in[[stage_in]],BENEATH,constant View&v[[buffer(0)]],constant float4&q[[buffer(1)]]){DST      // 行久出招时世界褪成墨色：hush＋vignette
 float3 c=dst.rgb;float l=dot(c,float3(.30,.59,.11)),a=q.x;c=mix(c,float3(l),.88*a);c*=mix(float3(1),float3(.30,.335,.43),a);float2 w=toWorld(v,in.pos.xy);float r=length(w-float2(640+q.y,340)),z=saturate((r-300)/520)*.62*a;return float4(mix(c,float3(0,0,.03),z),1);}

// ———— 刀光、火星、血、扬尘：矢量小图形，边缘按像素化开 ————
struct Shape{float4 m;float2 o;float2 half_;float4 col;float4 p;};      // m 局部到世界的 2×2；o 中心（世界）；half_ 盒子半宽高；p.x 种类：0 椭圆 1 四芒 2 刀口 3 光晕 4 弯刀光
struct HV{float4 pos[[position]];float2 l;uint id[[flat]];};
vertex HV shapeV(uint i[[vertex_id]],uint n[[instance_id]],constant View&v[[buffer(0)]],device const Shape*s[[buffer(1)]]){float2 l=(float2(i&1,i>>1)*2-1)*s[n].half_;float2 w=s[n].o+float2(s[n].m.x*l.x+s[n].m.z*l.y,s[n].m.y*l.x+s[n].m.w*l.y);return {clip(v,w),l,n};}
static float bezier(float2 p,float2 A,float2 B,float2 C){      // 到二次曲线的最近距离
 float2 a=B-A,b=A-2*B+C,c=a*2,d=A-p;if(dot(b,b)<1e-4){float2 e=C-A;float h=saturate(dot(p-A,e)/max(dot(e,e),1e-6));return length(p-A-e*h);}float kk=1/dot(b,b),kx=kk*dot(a,b),ky=kk*(2*dot(a,a)+dot(d,b))/3,kz=kk*dot(d,a),P=ky-kx*kx,P3=P*P*P,q=kx*(2*kx*kx-3*ky)+kz,h=q*q+4*P3;
 if(h>=0){h=sqrt(h);float2 x=(float2(h,-h)-q)/2,u=sign(x)*pow(abs(x),1./3);float t=saturate(u.x+u.y-kx);float2 e=d+(c+b*t)*t;return length(e);}
 float z=sqrt(-P),v=acos(q/(P*z*2))/3,m=cos(v),n=sin(v)*1.732050808;float2 t=saturate(float2(m+m,-n-m)*z-kx);float2 e=d+(c+b*t.x)*t.x,f=d+(c+b*t.y)*t.y;return sqrt(min(dot(e,e),dot(f,f)));}
fragment float4 shapeF(HV in[[stage_in]],device const Shape*S[[buffer(1)]]){device const Shape&s=S[in.id];float2 l=in.l;float a=0,w=max(fwidth(l.x),1e-4),wy=max(fwidth(l.y),1e-4);int k=int(s.p.x);
 if(k==0){float2 r=max(s.p.yz,.01);float d=length(l/r),g=max(length(float2(dfdx(d),dfdy(d))),1e-4);a=saturate((1-d)/g+.5);}
 else if(k==1){float h=s.p.z*(1-l.x/s.p.y);a=l.x<0?0:saturate((h-abs(l.y))/wy+.5)*saturate((s.p.y-l.x)/w);}
 else if(k==2){float h=s.p.z*.5*(1-pow(2*l.x/s.p.y,2.f));a=saturate((h-abs(l.y))/wy+.5);}
 else if(k==3){float d=length(l)/s.p.y;if(d>1)discard_fragment();float4 c0=float4(1,1,.88,s.col.a),c1=float4(1,s.col.g,.11,.64*s.col.a),c2=float4(.98,.36,.08,0),c=d<.25?mix(c0,c1,d*4):mix(c1,c2,(d-.25)/.75);return float4(c.rgb*c.a,c.a);}
 return float4(s.col.rgb,1)*s.col.a*a;}
struct Arc{float2 A,B,C;float w;float pad;float4 col;float4 m;float2 o;float2 lo,hi;};
vertex HV arcV(uint i[[vertex_id]],uint n[[instance_id]],constant View&v[[buffer(0)]],device const Arc*s[[buffer(1)]]){float2 u=float2(i&1,i>>1),l=mix(s[n].lo,s[n].hi,u);float2 w=s[n].o+float2(s[n].m.x*l.x+s[n].m.z*l.y,s[n].m.y*l.x+s[n].m.w*l.y);return {clip(v,w),l,n};}
fragment float4 arcF(HV in[[stage_in]],device const Arc*S[[buffer(1)]]){device const Arc&s=S[in.id];float d=bezier(in.l,s.A,s.B,s.C),w=max(fwidth(in.l.x)+fwidth(in.l.y),1e-3)*.5;return float4(s.col.rgb,1)*s.col.a*saturate((s.w*.5-d)/w+.5);}
// 刀抡过去的一片薄光：紧跟着刀最亮，往来路化没；外沿亮，往手这边化没
struct Fan{float4 m;float2 o,c;float turn[8],far[8];float n,alpha;float2 pad;};
vertex HV fanV(uint i[[vertex_id]],uint n[[instance_id]],constant View&v[[buffer(0)]],device const Fan*s[[buffer(1)]]){float r=0;for(int k=0;k<int(s[n].n);k++)r=max(r,s[n].far[k]);float2 l=(float2(i&1,i>>1)*2-1)*(r*1.02),p=s[n].c+l,w=s[n].o+float2(s[n].m.x*p.x+s[n].m.z*p.y,s[n].m.y*p.x+s[n].m.w*p.y);return {clip(v,w),l,n};}
fragment float4 fanF(HV in[[stage_in]],device const Fan*S[[buffer(1)]]){
 device const Fan&s=S[in.id];const int e=int(s.n)-1;const float full=2*M_PI_F,back=fmod(fmod(s.turn[e]-atan2(in.l.y,in.l.x),full)+full,full),q=s.turn[e]-back,r=length(in.l),soft=max(length(float2(dfdx(r),dfdy(r))),1e-3);if(q<s.turn[0])discard_fragment();
 int k=1;while(k<e&&q>s.turn[k])k++;const float R=mix(s.far[k-1],s.far[k],saturate((q-s.turn[k-1])/(s.turn[k]-s.turn[k-1]))),v=r/R,tail=pow(saturate(1-back/min(2.3,s.turn[e]-s.turn[0])),1.6),body=pow(saturate((v-.35)/.65),2.2);
 const float3 c=float3(.86,.92,1)*(body*tail*.78*s.alpha*saturate((1.006-v)/max(.012,soft/R)));return float4(c,c.b);}
fragment float4 copyO(OV in[[stage_in]],texture2d<float> t[[texture(0)]]){return t.sample(lin,in.uv);}

// ———— 单挑的界面（board.mm）————
struct Item{float4 rect,uv,color,misc;};
struct IV{float4 pos[[position]];float2 uv,at;};             // at：离中心多少像素，没转过的
vertex IV itemV(uint i[[vertex_id]],constant float2&size[[buffer(0)]],constant Item&q[[buffer(1)]]){float2 u=float2(i&1,i>>1),l=(u*2-1)*q.rect.zw;float c=cos(q.misc.x),s=sin(q.misc.x);float2 p=q.rect.xy+float2(l.x*c-l.y*s,l.x*s+l.y*c);return {float4(p.x/size.x*2-1,1-p.y/size.y*2,0,1),mix(q.uv.xy,q.uv.zw,u),l};}
fragment float4 itemF(IV in[[stage_in]],constant Item&q[[buffer(1)]],texture2d<float> t[[texture(0)]]){
 constexpr sampler s(filter::linear,mip_filter::linear,address::clamp_to_edge);const int kind=int(q.misc.y);const float2 h=q.rect.zw,d=in.at;const float r=length(d);float4 c=float4(q.color.rgb,1);float a=q.color.a;
 if(kind==8){const float x=in.uv.x+(abs(fract(in.uv.y*2.6+.15)-.5)*2-.5)*.030+(abs(fract(in.uv.y*7.3)-.5)-.25)*.012,w=fwidth(in.uv.x);float4 p=t.sample(s,in.uv);return float4(p.rgb*q.color.rgb,p.a)*a*saturate((q.misc.z-x)/w+.5)*saturate((x-q.misc.w)/w+.5);}      // 8：剑身，只留 misc.w 到 misc.z 这一截，断口是崩出来的齿
 if(kind==0||kind==7){float4 p=t.sample(s,in.uv);if(kind==7){float x=(q.misc.z-(d.x/h.x*.5+.5))/q.misc.w;p.rgb*=mix(.12,1.,saturate(x));}return float4(p.rgb*q.color.rgb,p.a)*a;}      // 7：火绳，烧到的那一头焦黑
 if(kind==2){float x=r/h.x;a*=q.misc.z>0?exp(-pow((x-q.misc.z*.92)/.16,2.f)):pow(saturate(1-x),2.2);}      // 2：一团光；给了半径就是一圈光
 if(kind==9){float y=saturate(d.y/h.y*.5+.5);a*=y*y*(3-2*y);}      // 9：上头透明，往下渐浓
 if(kind==10){                                                // 10：怒气。圆牌里的火，烧到 misc.z 那么高，火头随 misc.w（秒）窜动
  const float2 u=d/h;const float tm=q.misc.w,y=.5-u.y*.5,x=u.x;float2 g=in.uv+float2(.018*sin(u.y*5+tm*3.1)+.010*sin(u.y*11-tm*4.3),.016*sin(x*6+tm*2.6));g.y=g.y*.80+.10+.10*sin(tm*.7);
  const float l1=abs(sin(x*3.3+.8*sin(tm*1.7)+tm*.5)),l2=abs(sin(x*7.1-tm*1.9+1.3)),lick=(.42-l1*sqrt(l1))*.22+(.42-l2)*.10+.03*sin(x*15+tm*6),edge=q.misc.z*1.12-.06+lick*saturate(q.misc.z*6)*saturate((1.02-q.misc.z)*8);
  float3 f=t.sample(s,g).rgb;f=mix(f,f*float3(1.35,1.15,.9),saturate(1-(edge-y)/.35)*.6)+float3(.55,.26,.05)*exp(-pow(max(edge-y,0.)/.05,2.));a*=saturate((edge-y)*h.y*.35)*saturate((1-r/h.x)*h.x*.5+.5)*(.80+.20*smoothstep(1.,.6,r/h.x));
  return float4(min(f,1.)*q.color.rgb*a,a);}
 if(kind==3){float2 u=d/h;a*=smoothstep(.25,1.35,length(u*float2(1.05,1)));}
 if(kind==4)a*=saturate(q.misc.w*.5+.5-abs(r-q.misc.z));      // 4：一个圈，misc 是半径、线宽
 if(kind==5){if(q.misc.z>0)a*=step(fract((d.x+h.x)/q.misc.z/1.8),.55);else{float2 e=h-abs(d);a*=saturate(q.misc.w-min(e.x,e.y)+.5);}}      // 5：虚线；misc.z<0 是方框线
 if(kind==6){if(q.misc.z>0){float2 e=max(abs(d)-(h-q.misc.w*2),0.);a*=exp(-dot(e,e)/(q.misc.w*q.misc.w));}else a*=saturate(h.x-r)*mix(.82,1.,saturate(.5-d.y/h.y*.5-d.x/h.x*.3));}      // 6：圆牌；misc.z>0 是方影子
 if(kind==2||kind==3||kind==9)a=saturate(a+(fract(sin(dot(floor(in.pos.xy),float2(12.9898,78.233)))*43758.5453)-.5)*.012*step(.002,a));      // 大片暗处一点抖动，不出一圈圈色阶
 return float4(c.rgb*a,a);}
