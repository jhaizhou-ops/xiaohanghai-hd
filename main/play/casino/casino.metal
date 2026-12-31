// 赌桌：底图和他的片段铺底，骰子、皮盅、金币按同一张桌面的透视摆上去。坐标见 table.inc：一格是皮盅的口径，y 向上，z 往里
#include <metal_stdlib>
using namespace metal;
struct Look{float4 size,cam,roi,wide,mix,hole,gem,near;};           // size 画布宽高、底图左上角；cam 正中 x、地平线 y、焦距、眼睛多高；roi 两段片子各盖底图哪一块；mix 新片子几成、有没有、缩放；hole 他盅子那块遮挡图；gem 押在桌上的宝物盖哪一块；near 宝物在不在、近看那一屏几成、推近多少
struct Body{float4 at,q,more;};
struct Way{float4 p [[position]];float3 w,n,l;float4 more;float2 uv;};
static float3 turn(float4 q,float3 v){return v+2*cross(q.xyz,cross(q.xyz,v)+q.w*v);}
static float3 back(float4 q,float3 v){return turn(float4(-q.xyz,q.w),v);}
static float2 plate(constant Look &k,float3 w){return float2(k.cam.x+k.cam.z*w.x/w.z,k.cam.y+k.cam.z*(k.cam.w-w.y)/w.z);}
static float4 seat(constant Look &k,float3 w){            // 桌面坐标 → 屏幕
    const float2 c=(plate(k,w)-k.size.zw)*k.mix.z/k.size.xy;return float4((c.x*2-1)*w.z,(1-c.y*2)*w.z,(w.z-1)/20*w.z,w.z);
}
// 画里的透视比真镜头平：离正中远的东西照正中的样子画，再整个挪过去，圆的不会歪。返回时 w 换成以它自己为正中的位置
static float4 sit(constant Look &k,float3 at,float3 d,thread float3 &w){w=float3(d.x,at.y+d.y,at.z+d.z);float4 p=seat(k,w);p.x+=k.cam.z*at.x/at.z*k.mix.z/k.size.x*2*w.z;return p;}
static float hash(float2 p){return fract(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
static float grain(float2 p){const float2 i=floor(p),f=fract(p),u=f*f*(3-2*f);return mix(mix(hash(i),hash(i+float2(1,0)),u.x),mix(hash(i+float2(0,1)),hash(i+1),u.x),u.y);}
// ---- 底 ----
vertex Way floorV(uint i [[vertex_id]],constant Look &k [[buffer(0)]]){Way o;const float2 u=float2(i&1,i>>1);o.p=float4(u.x*2-1,1-u.y*2,.9999,1);o.uv=k.size.zw+u*k.size.xy/k.mix.z;return o;}
static float4 clip(texture2d<float> t,texture2d<float> tone,float4 r,float2 p){
    constexpr sampler s(filter::linear,address::clamp_to_edge);const float2 u=(p-r.xy)/(r.zw-r.xy),e=min(p-r.xy,r.zw-p);const float a=smoothstep(0.,26.,min(e.x,r.y<=0?e.y+min(p.y,26.):e.y));const float y=(t.sample(s,u).r*255-16)/219;const float2 q=(tone.sample(s,u).rg*255-128)/224;return float4(saturate(float3(y+1.5748*q.y,y-.1873*q.x-.4681*q.y,y+1.8556*q.x)),a);      // 片段是明暗、颜色分开的两张，按 709 合成
}
fragment float4 floorF(Way i [[stage_in]],constant Look &k [[buffer(0)]],texture2d<float> base [[texture(0)]],texture2d<float> was [[texture(1)]],texture2d<float> now [[texture(2)]],texture2d<float> gem [[texture(4)]],texture2d<float> close [[texture(5)]],texture2d<float> wasTone [[texture(7)]],texture2d<float> nowTone [[texture(8)]]){
    constexpr sampler s(filter::linear,address::clamp_to_edge);float3 c=base.sample(s,(i.uv+float2(0,k.mix.w))/float2(base.get_width(),base.get_height())).rgb;
    if(k.mix.y>0){const float4 b=clip(now,nowTone,k.wide,i.uv);const float3 n=mix(c,b.rgb,b.a);if(k.mix.x<1){const float4 a=clip(was,wasTone,k.roi,i.uv);c=mix(mix(c,a.rgb,a.a),n,k.mix.x);}else c=n;}
    if(k.near.x>0){const float2 u=(i.uv-k.gem.xy)/k.gem.zw;if(all(u>0)&&all(u<1)){const float4 g=gem.sample(s,u);c=mix(c,g.rgb,g.a*k.near.x);}}
    if(k.near.y>0){const float2 u=(i.uv/float2(3120,1440)-float2(.6,.55))/k.near.z+float2(.6,.55);c=mix(c,close.sample(s,u).rgb,k.near.y);}
    return float4(c,1);
}
// ---- 影子：一张贴在桌面上的软斑。more：半宽、是不是方的、多黑 ----
vertex Way shadeV(uint i [[vertex_id]],uint n [[instance_id]],constant Look &k [[buffer(0)]],constant Body *b [[buffer(1)]]){Way o;const float2 u=float2(i&1,i>>1)*2-1;const float r=b[n].more.x*1.9;const float3 w=float3(b[n].at.x+u.x*r,.001,b[n].at.z+u.y*r);o.p=seat(k,w);o.p.z-=.0004*o.p.w;o.uv=u*1.9;o.w=w;o.more=b[n].more;return o;}
fragment float4 shadeF(Way i [[stage_in]],constant Look &k [[buffer(0)]],texture2d<float> hide [[texture(3)]]){
    if(k.hole.w>0){constexpr sampler s(filter::linear,address::clamp_to_edge);const float2 p=(plate(k,i.w)-k.hole.xy)/k.hole.zw;if(all(p>0)&&all(p<1)&&hide.sample(s,p).r>.5)discard_fragment();}      // 影子落不到盖在上头的手上
    const float d=i.more.y>.5?length(max(abs(i.uv)-.55,0.)):length(i.uv)-.62;return float4(float3(.10,.055,.03)*0,1)*i.more.z*(1-smoothstep(0.,1.05,d));}
// ---- 桌上刻的线：一道细槽，靠里那边吃影子，靠外那边亮一点 ----
vertex Way lineV(uint i [[vertex_id]],uint n [[instance_id]],constant Look &k [[buffer(0)]],constant Body *b [[buffer(1)]]){Way o;const float2 u=float2(i&1,i>>1)*2-1;const float2 d=float2(cos(b[n].at.w),sin(b[n].at.w)),e=u*b[n].more.xy;const float3 w=float3(b[n].at.x+e.x*d.x-e.y*d.y,.001,b[n].at.z+e.x*d.y+e.y*d.x);o.p=seat(k,w);o.uv=float2(e.x,u.y);o.w=w;o.more=b[n].more;return o;}      // at.w 转多少；more.w 是 1 的不是刻的，是粉笔画的
static bool covered(constant Look &k,texture2d<float> hide,float3 w,float dx){if(k.hole.w<=0)return false;constexpr sampler s(filter::linear,address::clamp_to_edge);const float2 p=(plate(k,w)+float2(dx,0)-k.hole.xy)/k.hole.zw;return all(p>0)&&all(p<1)&&hide.sample(s,p).r>.5;}
fragment float4 lineF(Way i [[stage_in]],constant Look &k [[buffer(0)]],texture2d<float> hide [[texture(3)]]){
    if(covered(k,hide,i.w,0))discard_fragment();const float end=smoothstep(0.,.05,i.more.x-abs(i.uv.x)),v=i.uv.y;if(i.more.w>.5){const float a=(1-smoothstep(.45,1.,abs(v)))*end*(.55+.45*grain(i.w.xz*38));return float4(float3(.96,.92,.82)*a,a);}
    const float cut=1-smoothstep(.30,.62,abs(v)),lip=(1-smoothstep(.12,.34,abs(v+.72)))*.30;
    const float a=(cut*(.78+.22*grain(float2(i.w.x*40,3)))+lip*.0)*i.more.z*end;return float4(float3(.13,.07,.04)*a+float3(.95,.78,.55)*lip*end*i.more.z,a+lip*end*i.more.z*.5);
}
// ---- 骰子：盒子只是个外壳，圆角方块在里头按光线求出来 ----
struct Out{float4 c [[color(0)]];float z [[depth(any)]];};
static float2 pips(int f,int i){                           // 第 i 点在哪；超出个数给个很远的
    const float d=.5;const int m[7]={0,1,2,3,4,5,6};if(i>=m[f])return 9;
    if(f==1)return 0;if(f==2)return i?float2(d):float2(-d);if(f==3)return float2(i-1)*d;
    if(f==4)return float2(i&1?d:-d,i&2?d:-d);if(f==5)return i==4?float2(0):float2(i&1?d:-d,i&2?d:-d);return float2(i&1?d:-d,(i/2-1)*d);
}
vertex Way dieV(uint i [[vertex_id]],uint n [[instance_id]],constant Look &k [[buffer(0)]],constant Body *b [[buffer(1)]]){
    const int f=i/6,c=i%6;const float2 u=float2(c==1||c==2||c==4,c==2||c==4||c==5)*2-1;const float g=f&1?-1:1;const int x=f/2;float3 l;l[x]=g;l[(x+1)%3]=u.x;l[(x+2)%3]=u.y;
    Way o;const float3 at=b[n].at.xyz;o.p=sit(k,at,turn(b[n].q,l*b[n].at.w),o.w);o.more=b[n].more;o.more.w=k.cam.z*at.x/at.z;o.l=float3(0,at.yz);o.n=b[n].q.xyz;o.uv=float2(b[n].q.w,b[n].at.w);return o;
}
fragment Out dieF(Way i [[stage_in]],constant Look &k [[buffer(0)]],texture2d<float> hide [[texture(3)]]){
    const Out none={float4(0),1};      // 不在骰子上的点：全透明、放到最远，叠上去等于没画。别用丢点：自己写深度的再丢点，天玑 8200 的显卡会卡死（port/gpu/air.py 的 unkind）
    if(i.more.x>.5&&k.hole.w>0){constexpr sampler s(filter::linear,address::clamp_to_edge);const float2 p=plate(k,i.w)+float2(i.more.w,0);if(hide.sample(s,(p-k.hole.xy)/k.hole.zw).r>.5)return none;}
    const float4 q=float4(i.n,i.uv.x);const float3 eye=float3(0,k.cam.w,0),ro=back(q,eye-i.l),rd=normalize(back(q,i.w-eye));const float h=i.uv.y,r=h*.26,in_=h-r;
    float t=length(i.w-eye)-.02;float d=1;float3 p;for(int s=0;s<28&&t<40;s++){p=ro+rd*t;d=length(max(abs(p)-in_,0.))-r;if(d<.0004)break;t+=d;}if(d>.004)return none;
    float3 n=normalize(max(abs(p)-in_,0.)*sign(p)+1e-5*sign(p));const float3 a=abs(p);const int x=a.x>a.y?(a.x>a.z?0:2):(a.y>a.z?1:2);const int f=x==1?(p.y>0?1:6):x==0?(p.x>0?3:4):(p.z>0?2:5);
    const float2 u=x==0?p.yz:x==1?p.zx:p.xy;const float2 v=u/h;float dark=0;for(int s=0;s<6;s++){const float2 c=pips(f,s);const float e=length(v-c),w=f==1?.33:.2;dark=max(dark,1-smoothstep(w-.05,w+.03,e));if(e<w){n=normalize(n+float3(0));}}
    const float3 g=turn(q,n),w=ro*0+turn(q,p)+i.l,view=normalize(eye-w);const float up=g.y*.5+.5,side=saturate(dot(g,normalize(float3(-.35,.55,.75))));
    float3 c=mix(float3(.62,.54,.43),float3(.95,.92,.83),up*.62+side*.42);c*=.96+.06*grain(v*9+f*7);c=mix(c,f==1?float3(.62,.13,.10):float3(.15,.11,.09),dark*.93);
    const float rim=1-saturate(dot(g,view)),mid=a.x+a.y+a.z-max(a.x,max(a.y,a.z))-min(a.x,min(a.y,a.z)),bend=smoothstep(.74,.96,mid/h);c*=1-.55*smoothstep(.62,.95,rim);c*=1-.22*bend;
    c=mix(c,float3(1,.90,.58),i.more.y*.5*(1-dark));Out o;      // 数中的亮骨面，点子不褪色
    o.c=float4(c,1)*i.more.z;o.z=(w.z-1)/20-.0006;return o;
}
// ---- 牌（花牌十张，扑克五十二张）：一片薄板，正面取花样，背面暗红。more：第几张、亮不亮、透明、会不会被手挡（负的见 cardV） ----
constant float3 CARD=float3(.33,.010,.53);
vertex Way cardV(uint i [[vertex_id]],uint n [[instance_id]],constant Look &k [[buffer(0)]],constant Body *b [[buffer(1)]]){
    const int f=i/6,c=i%6;const float2 u=float2(c==1||c==2||c==4,c==2||c==4||c==5)*2-1;const float g=f&1?-1:1;const int x=f/2;float3 l,m=0;l[x]=g;l[(x+1)%3]=u.x;l[(x+2)%3]=u.y;m[x]=g;
    Way o;const float3 at=b[n].at.xyz;o.l=l*CARD;const float3 d=turn(b[n].q,o.l);o.p=sit(k,at,d,o.w);if(b[n].more.w<0){const float3 w=at+d;o.p=mix(o.p,seat(k,w),-b[n].more.w);}o.n=m;      // more.w 负的：平铺在桌上的牌，按真透视画几成
    o.more=b[n].more;o.uv=float2(k.cam.z*at.x/at.z,turn(b[n].q,m).y);
    if(int(k.near.w+.5)==3){const float a=b[n].q.x,r=b[n].more.y;const float2 v=float2(u.x,-u.y*.95)*r,e=float2(v.x*cos(a)-v.y*sin(a),v.x*sin(a)+v.y*cos(a));o.p=seat(k,at);o.p.xy+=float2(e.x,-e.y)*k.mix.z/k.size.xy*2*o.p.w;o.l=float3(u.x,0,u.y);if(f!=2)o.p=float4(2,2,2,1);}      // 罐里的虫：一张朝着人的小图，more.y 是半宽，q.x 是转多少
    return o;
}
fragment float4 cardF(Way i [[stage_in]],constant Look &k [[buffer(0)]],texture2d<float> hide [[texture(3)]],texture2d<float> art [[texture(6)]]){
    if(int(k.near.w+.5)==3){constexpr sampler z(filter::linear,mip_filter::linear,address::clamp_to_edge);const int a=int(i.more.x+.5);const float4 g=art.sample(z,(float2(a%3,a/3)+clamp(float2(i.l.x,-i.l.z)*.5+.5,.004,.996))/float2(3,2));if(g.a<.02)discard_fragment();return float4(g.rgb*g.a,g.a)*i.more.z;}
    constexpr sampler s(filter::linear,mip_filter::linear,address::clamp_to_edge);if(i.more.w>.5&&k.hole.w>0){const float2 p=plate(k,i.w)+float2(i.uv.x,0);if(hide.sample(s,(p-k.hole.xy)/k.hole.zw).r>.5)discard_fragment();}
    const float2 u=float2(i.l.x/CARD.x,-i.l.z/CARD.z)*.5+.5,q=(1-abs(u*2-1))*CARD.xz;float3 c;const float edge=min(q.x,q.y);
    if(i.n.y>.5){const int a=int(i.more.x+.5);const int n=int(k.near.w+.5);const float2 cell=(n==13?float2(a/4,a%4)+clamp(u,.006,.994):float2(a%5,a/5)+clamp(u,.004,.996))/(n==13?float2(13,4):float2(5,2));c=art.sample(s,cell).rgb;c=mix(c,float3(1,.95,.8),i.more.y*.22);}
    else if(i.n.y<-.5){c=float3(.43,.105,.095)*(.88+.18*grain(u*float2(40,64)));c=mix(c,float3(.16,.10,.09),1-smoothstep(.010,.018,edge));c=mix(c,float3(.62,.30,.24),(1-smoothstep(.004,.010,abs(edge-.040)))*.6);}
    else c=float3(.72,.66,.55);
    c*=.80+.22*saturate(abs(i.uv.y));return float4(c,1)*i.more.z;
}
// ---- 皮盅、金币：车削体。more.x 0 皮 1 金；more.w 是描边那一遍 ----
struct Turned{packed_float3 p,n;float part;};
vertex Way bodyV(uint i [[vertex_id]],uint n [[instance_id]],constant Look &k [[buffer(0)]],constant Body *b [[buffer(1)]],constant Turned *v [[buffer(2)]]){
    Way o;const float3 m=float3(v[i].n),l=float3(v[i].p)+m*b[n].more.w;o.l=float3(v[i].p);o.n=turn(b[n].q,m);o.p=sit(k,b[n].at.xyz,turn(b[n].q,l*b[n].at.w),o.w);o.more=b[n].more;o.more.w=k.cam.z*b[n].at.x/b[n].at.z;o.uv=float2(v[i].part,atan2(o.l.x,o.l.z));return o;
}
fragment float4 inkF(Way i [[stage_in]],constant Look &k [[buffer(0)]],texture2d<float> hide [[texture(3)]]){if(i.more.x>1.5&&(i.more.x<3.5||i.more.x>4.5)&&covered(k,hide,i.w,i.more.w))discard_fragment();return float4(.13,.085,.065,1)*i.more.z;}
fragment float4 cupF(Way i [[stage_in]],constant Look &k [[buffer(0)]]){
    const float3 n=normalize(i.n),view=normalize(float3(0,k.cam.w,0)-i.w);const float up=n.y*.5+.5,side=saturate(dot(n,normalize(float3(-.55,.35,.55)))),rim=saturate(dot(n,view));
    const float2 g=float2(i.uv.y*9,i.l.y*16);float3 c=mix(float3(.20,.125,.10),float3(.44,.30,.24),side*.8+up*.25);c*=.80+.26*grain(g)+.14*grain(g*3.7);c+=float3(.11,.10,.10)*pow(saturate(dot(reflect(-view,n),normalize(float3(-.5,.65,.55)))),14.);
    if(i.uv.x>.5)c*=mix(.26,.62,saturate(i.l.y<0?1.:1-i.l.y));                  // 盅里头
    else{const float seam=abs(i.uv.y-.5);c*=1-.45*(1-smoothstep(.0,.022,seam));const float st=abs(seam-.055);c=mix(c,float3(.66,.55,.42),(1-smoothstep(.008,.017,st))*step(.42,fract(i.l.y*13)));
        const float hem=abs(i.l.y-.085);c*=1-.4*(1-smoothstep(.0,.012,hem));c=mix(c,float3(.66,.55,.42),(1-smoothstep(.006,.013,abs(i.l.y-.052)))*step(.45,fract(i.uv.y*11)));}
    return float4(c*(.72+.28*rim),1)*i.more.z;
}
fragment float4 coinF(Way i [[stage_in]],constant Look &k [[buffer(0)]],texture2d<float> hide [[texture(3)]]){if(i.more.x>1.5&&(i.more.x<3.5||i.more.x>4.5)&&covered(k,hide,i.w,i.more.w))discard_fragment();
    const float3 n=normalize(i.n),view=normalize(float3(0,k.cam.w,0)-i.w);const float up=n.y*.5+.5,side=saturate(dot(n,normalize(float3(-.4,.6,.6))));float3 c=mix(float3(.40,.29,.13),float3(.84,.68,.37),side*.75+up*.28);
    if(i.more.x>3.5){c=mix(float3(.23,.07,.055),float3(.60,.20,.15),side*.75+up*.28);if(i.uv.x<.5)c=mix(c,float3(.84,.76,.60),step(.62,fract(i.uv.y*1.2732)));else if(length(i.l.xz)>.62&&length(i.l.xz)<.74)c=mix(c,float3(.84,.76,.60),.8);}      // 漆木筹码
    else if(i.more.x>1.5){c=i.more.x>2.5?mix(float3(.20,.21,.23),float3(.44,.46,.49),side*.75+up*.28):mix(float3(.52,.52,.50),float3(.93,.93,.90),side*.75+up*.28);c=mix(c,float3(1,.93,.70),i.more.y*.45);}   // 银币：他的发黑，我的磨得亮
    if(i.more.x>4.5){const float g=fract(i.more.y*.381);c=i.more.x>5.5?mix(float3(.27,.27,.25),mix(float3(.70,.70,.66),float3(.80,.76,.66),g),side*.8+up*.3)*(.9+.18*grain(i.l.xz*7+i.more.y)):mix(float3(.36,.05,.045),float3(.83,.16,.12),side*.8+up*.3)+float3(.55,.45,.42)*pow(saturate(dot(reflect(-view,n),normalize(float3(-.3,.8,.5)))),26.);return float4(c,1)*i.more.z;}      // 珠子
    const float r=length(i.l.xz);if(i.more.x>3.5)c*=.94+.10*grain(i.l.xz*9+i.more.y);else if(i.uv.x>.5){c*=1-.30*(1-smoothstep(.0,.05,abs(r-.80)));const float cross_=min(abs(i.l.x),abs(i.l.z));c*=1-.28*(1-smoothstep(.03,.09,cross_))*step(r,.70);c*=.92+.12*grain(i.l.xz*9+i.more.y);}else c*=.62+.38*step(.35,fract(i.uv.y*12));
    c+=float3(.22,.19,.12)*pow(saturate(dot(reflect(-view,n),normalize(float3(-.2,.75,.6)))),22.);return float4(c,1)*i.more.z;
}
// ---- 字和纸条 ----
vertex Way leafV(uint i [[vertex_id]],uint n [[instance_id]],constant float4 *b [[buffer(1)]],constant float4 &m [[buffer(2)]]){Way o;const float2 u=float2(i&1,i>>1);float2 p=b[2*n].xy+u*b[2*n].zw;if(m.z!=1||m.w!=0)p=m.xy+(p-m.xy)*m.z+float2(0,m.w);o.p=float4(p.x*2-1,1-p.y*2,0,1);o.uv=b[2*n+1].xy+u*b[2*n+1].zw;return o;}      // 写了字的几块，一块一张
vertex Way shelfV(uint i [[vertex_id]],constant Look &k [[buffer(0)]],constant float4 &r [[buffer(1)]]){Way o;const float2 u=float2(i&1,i>>1),p=(r.xy+u*r.zw-k.size.zw)*k.mix.z/k.size.xy;o.p=float4(p.x*2-1,1-p.y*2,0,1);o.uv=u;return o;}      // 柜子上的东西，按底图上的位置贴
vertex Way paperV(uint i [[vertex_id]]){Way o;const float2 u=float2(i&1,i>>1);o.p=float4(u.x*2-1,1-u.y*2,0,1);o.uv=u;return o;}
fragment float4 paperF(Way i [[stage_in]],texture2d<float> t [[texture(0)]]){constexpr sampler s(filter::linear);return t.sample(s,i.uv);}
fragment float4 veilF(Way i [[stage_in]],texture2d<float> t [[texture(0)]],constant float &a [[buffer(1)]]){constexpr sampler s(filter::linear);return float4(t.sample(s,i.uv).rgb,1)*a;}      // 上一屏化掉
