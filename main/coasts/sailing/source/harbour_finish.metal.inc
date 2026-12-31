// 港里近处的船和炮台：逐像素算光，和玩家那艘船用同一套木纹、帆布、锻铁贴图（craft 四层）、
// 同一条受光公式（illuminate）、同一张云影图。远处的船走 roadstead.metal.inc 里便宜的那条路，
// 公式一样，只是按点算，所以换档时颜色不跳。
struct NearCraft {
    float4 clip [[position]];
    float3 eye;                 // 镜头坐标
    float3 hull;                // 船自己的坐标，米
    float3 shade;               // 在自己那张影子图里的位置
    half3 normal;
    half3 tint;
    half ao;
    float2 uv;                  // 米
    half3 light;                // 日光、天光、云遮
    half3 plain;                // 远处那条路算出来的颜色
    half close [[flat]];        // 0 远 1 近
    half open [[flat]];         // 帆张开多少
    half fate [[flat]];         // 每条船自己的随机数
    half3 wall [[flat]];        // 炮台：这座城的石头、灰泥偏什么色
    uint mat [[flat]];
    int layer [[flat]];         // 影子图第几张，-1 没有
};
struct ShadeFrame {float4 right,up,sun;float4 more;};
// 朝太阳那边看，挡没挡住。四次比较，每次硬件自己再混四格
inline float ownShade(depth2d_array<float> shade,float3 at,int layer){
    constexpr sampler pcf(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);
    const float2 uv=at.xy*float2(.5,-.5)+.5,o=float2(.55,.95)/float(shade.get_width());const float z=at.z-.0016;
    return (shade.sample_compare(pcf,uv+o,uint(layer),z)+shade.sample_compare(pcf,uv-o,uint(layer),z)+shade.sample_compare(pcf,uv+float2(o.y,-o.x),uint(layer),z)+shade.sample_compare(pcf,uv-float2(o.y,-o.x),uint(layer),z))*.25;
}
vertex NearCraft nearCraftV(CRAFT_NEAR){
    CraftVertex v=hull[vid];CraftPose boat=boats[id];
    CraftSite s=craftSite(v,boat,d,p);
    NearCraft o;
    if(s.gone){o={};o.clip=float4(0,0,0,1);return o;}
    o.close=max(half(smoothstep(128.,184.,boat.anim.w)),half(boat.close.z));
    const Lighting E=vertexLight(light,s.eye,p);
    float3 q=s.rest+s.flat*.035;
    o.clip=projectHull(s.eye,p);o.eye=s.eye;o.hull=s.rest;
    o.layer=int(boat.close.x);
    if(o.layer>=0){constant ShadeFrame &f=frames[o.layer];o.shade=float3(dot(q,f.right.xyz)+f.right.w,dot(q,f.up.xyz)+f.up.w,dot(q,f.sun.xyz)+f.sun.w);}else o.shade=0.;
    o.wall=half3(boat.shape.xyz);o.normal=half3(s.normal);o.tint=half3(s.tint);o.ao=half(float(v.col.a)/255.);
    o.uv=float2(v.uv);
    o.light=half3(E.sun,E.ambient,E.veil);
    o.plain=o.close<1.h?craftTone(v,s,p,E,false):0.h;o.open=half(1.-saturate(boat.shape.w));
    o.fate=half(fract(boat.anim.x*37.73));o.mat=uint(v.n.w);
    return o;
}
// 影子图：只把船自己画一遍，从太阳那边看
struct ShadeCast {float4 clip [[position]];uint layer [[render_target_array_index]];};
vertex ShadeCast craftShadeV(uint vid [[vertex_id]],device const CraftVertex* hull [[buffer(1)]],constant CraftPose& boat [[buffer(4)]],
    constant ShadeFrame& f [[buffer(5)]],constant uint& layer [[buffer(6)]]){
    CraftVertex v=hull[vid];uint mat=uint(v.n.w);float3 q=float3(v.pos);
    if(v.simplify.w==0.h)q+=float3(v.simplify.xyz)*boat.shape.w;
    // 会摆的桨和划船的人不投影：图是停着用的
    if(mat==11||mat==12||(boat.track.x<0.&&mat==13))return {float4(0,0,0,1),layer};
    return {float4(dot(q,f.right.xyz)+f.right.w,dot(q,f.up.xyz)+f.up.w,dot(q,f.sun.xyz)+f.sun.w,1.),layer};
}
fragment half4 nearCraftF(NearCraft a [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> sky [[texture(2)]],
    texture2d_array<half> craft [[texture(22)]],texture2d<half> noise [[texture(23)]],depth2d_array<float> shade [[texture(24)]]){
    const uint m=a.mat;
    const float3 V=normalize(-a.eye),L=sunDir(p);
    const float3 dx=dfdx(a.eye),dy=dfdy(a.eye);const float2 ux=dfdx(a.uv),uy=dfdy(a.uv);
    const float ink=a.eye.z/(p.chart.z*focal*min(1260.f,p.height));      // 一个像素在这儿是几米
    float3 N=normalize(float3(a.normal));
    const bool cloth=m==1||m==7||m==10;
    if(cloth){float3 f=normalize(cross(dx,dy));if(dot(f,V)<0.)f=-f;if(dot(N,V)<0.)N=-N;N=normalize(mix(f,N,.6*float(a.open)));}
    // 贴图方向：u、v 在这个面上各朝哪儿
    const float3 r1=cross(dy,N),r2=cross(N,dx);const float hand=sign(dot(dx,r1)+1e-20);
    float3 T=(r1*ux.x+r2*uy.x)*hand,B=(r1*ux.y+r2*uy.y)*hand;T*=rsqrt(max(1e-24f,dot(T,T)));B*=rsqrt(max(1e-24f,dot(B,B)));
    float3 base=float3(a.tint);float ao=a.ao;float2 slope=0.;float gloss=.02,hard=26.,wet=0.,polish=0.,through=0.;
    const float3 P=a.hull;const float2 at=float2(P.x+.43*P.z,P.y+.61*P.z);
    const float3 salt=m==96||(m>=20&&P.y>3.2)?float3(.45):float3(noise.sample(tile,at*.071+float(a.fate)).rgb),grit=m>=6?float3(.45):float3(noise.sample(tile,(P.xy+float2(P.z*.31,.21*P.z))/1.37).rgb);
    const float patch=smoothstep(.30,.71,.73*salt.r+.27*grit.r);
    const float side=1.-abs(float(a.normal.y));
    if(m==0||m==4){
        // 船壳板宽、长；甲板板窄、短，踩得发白，接缝处黑
        const bool deck=m==4;
        Boarded w=boarded(craft,a.uv,deck?.172:.215,deck?2.3:3.4,deck?17.:(P.z<0.?11.:23.)+float(a.fate)*40.,patch);
        const float lum=dot(base,float3(.3,.55,.15));
        const float above=smoothstep(.10,1.5,P.y);
        base*=mix(float3(.70,.66,.62),float3(1.24,1.19,1.12),w.age);
        // 换过的新板、打的补丁，颜色浅一截
        if(w.key>.945)base=mix(base,float3(.47,.40,.31),.42);
        const float bleach=(deck?.34:.20)*(.30+.70*patch)*(.35+.65*ao)*above;
        base=mix(base,deck?float3(.62,.565,.485):float3(.53,.475,.395),bleach);
        if(!deck){
            // 漆面起皮，露出底下的木头；竖着往下淌的水痕
            const float drips=smoothstep(.36,.74,float(noise.sample(tile,float2(P.x*.83+P.z*.4+float(a.fate),P.y*.055+.3)).g)+.26*(grit.r-.5));
            const float painted=smoothstep(.02,.10,max(base.b-base.r*.92f,base.g-base.r*1.03f))+smoothstep(.55,.8,(base.r-base.g)/max(.05f,lum));
            const float chip=smoothstep(.58,.84,w.worn+.30*(grit.r-.5)+.18*(patch-.5));
            base=mix(base,float3(.335,.262,.19),saturate(painted)*chip*.62);
            base*=1.-side*(.36*drips*smoothstep(3.2,.4,P.y)+.09*(1.-ao));
            // 吃水线：水草、湿痕、盐渍
            const float line=P.y+.17*(salt.g-.5)+.10*(grit.g-.5);
            const float weed=(1.-smoothstep(.10,.44,line))*(.55+.45*smoothstep(.35,.65,grit.r));
            base=mix(base,float3(.095,.115,.062),.72*weed);
            const float bloom=exp(-7.*abs(line-.62-.16*(salt.b-.5)))*smoothstep(.35,.75,grit.b+.2*patch);
            base=mix(base,float3(.60,.585,.53),.55*bloom*side);
            wet=1.-smoothstep(.24,.56,line);
        }else{
            // 走出来的浅道、泼过水的深印子
            const float spill=smoothstep(.60,.72,float(noise.sample(tile,P.xz*.21+float(a.fate)*3.).b)+.12*(grit.g-.5));
            base*=1.-.26*spill;wet=.35*spill;
        }
        base*=w.tone;slope=w.slope;gloss=.022+.03*w.worn*float(deck);hard=30.;
    }else if(m==2||m==3||m==15){
        // 桅、桁、栏、桶板：纹理顺着长，桶板一条条拼
        const float2 q=a.uv.yx;const float4 oak=woodGrain(craft,q*float2(.8,1.9),float(a.fate),finishSeed(floor(P.x*.7),3.));
        float value=1.+1.25*(oak.r-.505)+.30*(salt.r-.5);slope=(oak.ab-.5)*float2(.6,.5);
        if(m==15){const float t=a.uv.x/.105,g=abs(fract(t+.5)-.5)*.105,aa=max(.0012f,.6*fwidth(a.uv.x));const float shown=1.-smoothstep(.012,.05,aa);value*=(1.-.55*shown*(1.-smoothstep(.003-aa,.006+aa,g)))*(1.+.22*(finishSeed(floor(t),float(a.fate))-.5)*shown);}
        base=mix(base,float3(.52,.475,.40),.24*patch*ao)*max(.2f,value);gloss=.03;
    }else if(cloth&&m!=7){
        // 帆布：幅与幅的缝、织纹、雨渍；收起来的时候满是顺着桁的褶
        const float4 weave=float4(craft.sample(aniso,a.uv*float2(1.39,2.03)*.72,3));
        const float bolt=a.uv.x/.62,g=abs(fract(bolt+.5)-.5)*.62,aa=max(.002f,.6*fwidth(a.uv.x)),shown=1.-smoothstep(.02,.10,aa);
        const float seam=(1.-smoothstep(.012-aa,.022+aa,g))*shown;
        const float shut=1.-float(a.open);
        const float2 f=a.uv*float2(1.35,7.5)+.6*(salt.xy-.5);const float3 fold=float3(noise.sample(tile,f*.115).rgb),fine=float3(noise.sample(tile,f*.31).rgb);
        base*=.90+.40*(weave.r-.53)+.16*(salt.r-.5)-.10*seam*(1.-shut);
        base*=1.-shut*(.34*smoothstep(.42,.70,fold.r)+.16*(fine.g-.35));
        slope=.05*(weave.ba-.5)+shut*float2(.18*(fold.g-.5),1.15*(fold.r-.5)+.6*(fine.r-.5));
        base*=1.-.13*smoothstep(.45,.75,salt.g+.2*(grit.r-.5));
        if(m==10){const float rib=abs(fract(a.uv.y/.55+.5)-.5)*.55;base*=1.-.30*(1.-smoothstep(.01,.05+aa,rib))*shown;}
        through=.30*float(a.open);gloss=.008;
    }else if(m==7){through=.4;base*=.92+.12*sin(a.uv.x*21.+a.uv.y*3.);
    }else if(m==5){
        // 草席、竹篾：一上一下编着，每根深浅不同
        const float2 c=a.uv/.052,g=fract(c);const float2 id=floor(c);const bool over=fmod(id.x+id.y,2.)>.5;
        const float aa=max(fwidth(c.x),fwidth(c.y)),shown=1.-smoothstep(.35,1.1,aa);
        const float t=over?g.y:g.x,crown=4.*t*(1.-t);
        base*=1.+shown*(.34*(crown-.72)+.26*(finishSeed(over?id.y:id.x,over?1.:2.)-.5));
        slope=shown*(over?float2(0,1.5*(t-.5)):float2(1.5*(t-.5),0));
        base*=.90+.34*(salt.r-.4)-.14*patch;gloss=.018;
    }else if(m==14){
        // 麻布：粗织纹、软褶、脏印
        const float4 weave=float4(craft.sample(aniso,a.uv*float2(2.6,3.1),3));const float3 f=float3(noise.sample(tile,a.uv*float2(.42,.23)+P.xz*.13).rgb);
        base*=.86+.72*(weave.r-.53)+.34*(f.r-.42);slope=.16*(weave.ba-.5)+.85*(f.gb-.5);base=mix(base,base*float3(.62,.58,.52),.6*smoothstep(.5,.75,salt.g));gloss=.006;
    }else if(m==6){
        // 绳：斜着拧的股
        const float t=a.uv.y*26.+a.uv.x*34.,aa=fwidth(t);base*=1.-.30*(1.-smoothstep(.2,.9,aa))*(.5+.5*sin(6.283*t));gloss=.01;
    }else if(m==8){
        const float4 forge=float4(craft.sample(aniso,at*float2(.44,.62),2));const float rust=smoothstep(.42,.85,forge.g+.3*(salt.g-.5));
        base=mix(base*(.75+.5*forge.r),float3(.27,.135,.075),.62*rust);slope=.3*(forge.ba-.5);gloss=.30*(1.-.8*rust);hard=38.;polish=.35*(1.-rust);
    }else if(m==9){base*=.90+.25*(salt.r-.45);gloss=.16;hard=46.;polish=.10;
    }else if(m==16){gloss=.9;hard=120.;polish=.75;base*=.8+.4*salt.r;
    }else if(m>=11&&m<=13){
        // 人：衣褶竖着走，脸和手平滑
        const float skin=smoothstep(.10,.17,base.r-base.b)*smoothstep(.34,.46,base.r);
        const float3 f=float3(noise.sample(tile,float2((P.x+P.z*1.7)*.95,P.y*.21)).rgb);
        const float cut=(1.-skin)*(1.-smoothstep(.012,.05,ink));
        base*=1.+cut*(.62*(f.r-.45))-.10*cut*smoothstep(.5,.7,salt.g);N=normalize(N+cut*.55*(f.gbr-.5));gloss=.012+.03*skin;
    }
    #include "harbour_stone.metal.inc"
    const float rough=smoothstep(.005,.05,ink);                             // 远了，细起伏收掉，不闪
    slope*=1.-.75*rough;
    const float3 G=normalize(N+T*slope.x+B*slope.y);
    Lighting E={float(a.light.x),float(a.light.y),float(a.light.z)};
    float lit=1.;
    if(a.layer>=0&&dot(N,L)>-.12&&E.sun>.01)lit=mix(1.f,ownShade(shade,a.shade,a.layer),float(a.close));
    const float beam=E.sun*lit,up=saturate(.5+.5*G.y);
    const float3 air=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient);
    const float3 blue=mix(float3(.102,.367,.451),float3(.095,.182,.252),E.veil),solar=sunlightColor(p)*float3(1.188,1.105,1.047);
    const float face=saturate(dot(G,L))+through*(.35+.65*saturate(-dot(G,L)));
    base*=1.-wet*float3(.42,.35,.30);
    float3 c=illuminate(max(base,float3(.006)),air,blue,up,ao,1.,1.,solar*(beam*face));
    const float3 H=normalize(L+V);const float graze=pow(1.-saturate(dot(G,V)),4.);
    const float shine=powr(saturate(dot(G,H)),mix(hard,70.f,wet))*(gloss+.20*wet);
    const float3 ray=reflect(-V,G),pool=mix(blue,air,smoothstep(-.3,.3,ray.y));
    c+=solar*beam*shine*(1.-.6*rough)+pool*ao*((.035+.30*wet)*graze+.10*wet);
    c=mix(c,pool*ao,polish*(.30+.45*graze));
    if(m==0||m==3||m==4)c+=float3(.075,.044,.014)*ao*beam*(.35+.65*up);          // 木头之间互相映的暖光，和玩家的甲板一样
    // 贴着水的一段，浪面把光往上抛
    c+=float3(.05,.10,.095)*E.sun*side*exp(-1.6*max(0.f,P.y))*ao;
    c=sceneLight(c,p);
    if(a.close<1.h)c=mix(float3(a.plain),c,float(a.close));
    return half4(half3(coastAir(c,length(a.eye.xz)/p.chart.z,a.eye.y/p.chart.z+p.eye/p.chart.z,a.clip.xy,p,sky)),1.h);
}
