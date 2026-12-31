// 大本营的施工层：房子还没完工时怎么画（home.inc 排，town.py 备料）。
// 木架先立、椽子上梁、瓦从檐口铺到屋脊、墙从下往上封；没盖到的地方直接不画，看得穿过去。
struct Raised {
    float4 position [[position]];float3 eye;float2 uv,skin;half3 n;half4 tint;half2 lee;float height;float3 world;
    float3 at;float2 across;half4 form;        // 房子自己的米数；沿面横向、顺坡；墙高 屋顶高 半宽 半深
    half go [[flat]],left [[flat]];uint kind [[flat]],key [[flat]];
};
struct Stick {packed_float3 a;float w;packed_float3 b;float h,t0,dur,gone,kind;};
#define RAISE_INPUT uint v [[vertex_id]],constant Params& p [[buffer(0)]],device const Parcel* rows [[buffer(1)]],constant Place& q [[buffer(3)]],device const KitPoint* kit [[buffer(4)]],device const float4* when [[buffer(5)]],constant float4& clock [[buffer(6)]]
inline Raised raiseVertex(uint ref,constant Params& p,device const Parcel* rows,device const KitPoint* kit,constant Place& q,device const float4* when,float now){
    const Home h=homeVertex(ref,p,rows,kit,q);const Parcel b=rows[ref>>18];const KitPoint k=kit[ref&0x3ffffu];const float4 w=when[ref>>18];
    const float2 half_=.5*b.size.zw;const float3 o=float3(k.o)/256.;const float4 f=float4(k.f)/100.;
    const float3 at=float3(f.x*half_.x+f.z*half_.y+o.x,float(k.h.x)/200.*b.body.y+float(k.h.y)/200.*b.body.z+o.y,f.y*half_.y+f.w*half_.x+o.z);
    const bool flank=abs(k.n.x)>abs(k.n.z);float4 where=h.position;float3 seen=h.eye;const float go=saturate((now-w.x)/max(.01,w.y));
    if(uint(w.z+.5)==5u){                                            // 立旗杆：从地上扶起来
        const float stand=smoothstep(0.,.42,go),lean=1.5*(1.-stand)*(1.-stand);const float3 r=o.y>.65?float3(at.x*cos(lean)-at.y*sin(lean),at.x*sin(lean)+at.y*cos(lean),at.z):at;
        const float2 local=b.size.xy+r.xz,loc=q.at.xy+q.axes.xy*local.x+q.axes.zw*local.y;seen=float3(loc.x,(b.body.x+r.y-q.at.w)*q.at.z-p.eye,loc.y);where=projectHull(seen,p);
    }
    return {where,seen,h.uv,h.skin,h.n,h.tint,h.lee,h.height,h.world,at,float2(flank?at.z:at.x,flank?at.x:at.z),half4(half(b.body.y),half(b.body.z),half2(half_)),
        half(saturate((now-w.x)/max(.01,w.y))),half(1.-saturate((now-w.w)/.6)),uint(w.z+.5),h.key};
}
inline bool timber(float x,float pitch,float width,float aa){return abs(fract(x/pitch+.5)-.5)*pitch<max(width,aa);}
// 盖到哪了：0 完工的面，1 露着的木料，2 还没有
inline uint raised(Raised a,float grain,thread float2& plank){
    const float b=float(a.go),H=float(a.form.x),R=float(a.form.y);const float3 at=a.at;const uint mat=a.key&3u;
    const float dot4=fract(52.98*fract(dot(floor(a.position.xy),float2(.0671,.00584))));
    if(a.kind==5u)return 0u;
    if(a.kind==9u){                                                  // 船台上的船：龙骨先铺，肋骨从船头往船尾立，船壳从下往上钉，钉到大半停住，这条船一直在造
        const float side=hash(uint3(uint(int(floor(at.z/2.4))+64),uint(at.x>0.),3u))-.5,low=at.y-at.z*.155;
        if(mat==3u)return low<1.0?(b>.04?0u:2u):(9.6-at.z)/20.<smoothstep(.10,.52,b)*1.05?0u:2u;
        return low<.6+3.0*smoothstep(.46,1.,b)+1.1*side*smoothstep(.5,.7,b)?0u:2u;
    }
    if(a.kind==8u)return at.y+.4*grain<9.*b*b+.1&&dot4<a.left?0u:2u;      // 围墙、门、院里的东西：从地面往上长
    if(a.kind==3u||a.kind==4u)return dot4<min(float(a.go),float(a.left))?0u:2u;
    if(b>=1.&&float(a.left)>=1.)return 0u;                            // 完工了：比屋脊还高的正脊、龙头也都在
    const float u=a.across.x,aa=max(.07f,.75*max(fwidth(u),fwidth(at.y)));
    const float ragged=.55*grain+.9*(hash(uint3(uint(int(floor(u/1.35))+64),a.key>>11,7u))-.5);
    if(a.kind==2u||a.kind==6u||a.kind==7u){                                      // 城楼、天守、塔：石垣先砌，再一层层往上长
        const float base=a.kind==6u?4.6:a.kind==7u?1.3:0.,stone=a.kind==6u?.34:.20;
        if(mat==3u&&at.y<base+.02)return at.y+.5*ragged<mix(-6.f,base+.6f,saturate(b/stone))?0u:2u;
        const float top=H+R+1.-base,frame=base+top*smoothstep(stone*.7f,.72,b),full=base+top*smoothstep(stone+.08f,.98,b);
        if(at.y+ragged<full)return 0u;
        if(at.y>frame)return 2u;
        plank=float2(at.y,u);return timber(u,1.7,.13,aa)||timber(at.y,1.25,.10,aa)||timber(u+at.y,5.1,.08,aa)?1u:2u;
    }
    const float slope=saturate((at.y-H+.9)/(R+.9));
    if(mat==1u&&at.y<H-1.){                                          // 腰檐：等木架过了它再搭椽、铺瓦
        const float go=smoothstep(.40,.66,b)*1.3-.15+.1*ragged;if(b<.26)return 2u;if(hash(uint3(uint(int(floor(u/.9))+64),a.key>>11,9u))<go)return 0u;plank=float2(at.y,u);return timber(u,.92,.075,aa)?1u:2u;
    }
    if(mat==1u){                                                     // 屋面：檩、椽，再从檐口往上铺瓦
        const float laid=1.12*smoothstep(.40,.80,b),t=slope+.05*ragged/max(1.f,R*.4);
        if(t<laid)return 0u;
        if(t<laid+.14){plank=float2(u,at.y);return 1u;}              // 望板走在瓦前头
        const float up=smoothstep(.16,.38,b);if(slope>up)return 2u;
        plank=float2(at.y,u);return timber(u,.92,.075,aa)||timber(slope*length(float2(R,float(a.form.w)))+.3,1.9,.09,aa)?1u:2u;
    }
    if(mat==3u){
        if(at.y<.35)return b>.03?0u:2u;                              // 台基
        if(at.y>H-1.)return slope<1.12*smoothstep(.46,.84,b)-.02?0u:2u;
        return at.y+ragged<(H+.4)*smoothstep(.62,.92,b)?0u:2u;
    }
    const float full=(H+R+.8)*smoothstep(.46,.88,b),frame=(H+R)*smoothstep(.04,.30,b);
    if(at.y+ragged*.8<full)return 0u;
    if(at.y>frame)return 2u;
    const float edge=abs(a.n.y)>.5?9.:min(float(a.form.z),float(a.form.w));(void)edge;
    plank=float2(at.y,u);return timber(u,1.95,.12,aa)||timber(at.y+.1,2.75,.13,aa)||timber(at.y-1.2,2.75,.06,aa)?1u:2u;
}
inline Home settled(Raised a){return {a.position,a.eye,a.uv,a.skin,a.n,a.tint,a.lee,a.height,a.world,a.key};}
vertex Raised raiseV(RAISE_INPUT){return raiseVertex(v,p,rows,kit,q,when,clock.x);}
vertex Raised raiseMirrorV(RAISE_INPUT){Raised a=raiseVertex(v,p,rows,kit,q,when,clock.x);float3 m=a.eye;m.y=-m.y-2.*p.eye;a.position=projectHull(m,p);return a;}
// 自己的家：贴手绘图集的面（manse.py 的 PAINT、BLOOM）。立面的层号只到一百出头，200、201 留给它
inline uint painted(uint key){const uint k=key>>2&255u;return (key&3u)==0u&&k>=200u&&k<202u?k:0u;}
constexpr sampler manseTile(filter::linear,mip_filter::linear,max_anisotropy(4),address::clamp_to_edge);
fragment half4 raiseF(Raised a [[stage_in]],constant Params& p [[buffer(0)]],HOME_SKINS,texture2d<half> roofs [[texture(13)]],texture2d<half> manse [[texture(26)]]){
    float2 plank=0.;const float grain=float(noise.sample(tile,a.across*.23+float(a.key>>11&63u)*.13).r)-.5;const uint state=raised(a,grain,plank);
    if(state==2u)discard_fragment();
    Home h=settled(a);half4 ink=0.h;const uint art=state?0u:painted(a.key);
    if(art){                                                         // 借 10 号料（只认底色的那种）走同一套光；它自己会随机亮窗，取一个不亮的号
        ink=manse.sample(manseTile,a.uv,bias(-.5));if(ink.a<.42h)discard_fragment();
        h.tint.rgb=ink.rgb*(art==200u?half(1.34-.42*smoothstep(.25,.5,abs(float(a.n.y)))):1.16h);h.key=3u|10u<<2|1u<<25;h.uv=float2(.0725,0.);
    }
    if(state==1u){                                                   // 新锯的杉木
        const float s=hash(uint3(uint(int(floor(plank.y/1.9))+64),a.key>>11,3u));
        h.tint=half4(half3(.60h,.445h,.275h)*half(.80+.36*s),max(h.tint.w,.72h));h.uv=float2(plank.x+1.,-abs(plank.y)-1.);h.key=3u|(a.key>>11&0x3fffu)<<11|1u<<25;h.lee=half2(9.h);
    }
    half4 col=homeColour<true>(h,townShadow(a.eye,p,roofs),p,noise,sky,fronts,deep,skins,craft);
    if(art==200u){const float lit=smoothstep(.62,.72,float(ink.a))*(1.-smoothstep(.82,.93,float(ink.a)))*smoothstep(.12,.7,1.-p.skyTime.y);col.rgb+=half3(float3(ink.rgb)*float3(1.7,1.0,.45)*lit*1.15*smoothstep(.985f,1.f,float(a.go)));}      // 窗纸后头的灯
    // 夜里施工：底下的篝火、架子上的灯笼把木料映红
    const float dark=smoothstep(.06,.62,1.-p.skyTime.y);if(dark>.01){const float3 N=normalize(float3(a.n));col.rgb+=half3(float3(h.tint.rgb)*float3(1.,.52,.20)*dark*(.10+.42*exp(-.24*max(0.f,a.at.y)))*(.62-.38*N.z)*(.9+.1*sin(7.3*p.t+a.at.x))*(a.kind==9u?.42:1.));}
    return col;
}
fragment half4 raiseMirrorF(Raised a [[stage_in]],constant Params& p [[buffer(0)]]){
    float2 plank;if(a.height<-.1||painted(a.key)==201u||raised(a,0.,plank)==2u)discard_fragment();
    return half4(a.tint.rgb*half(.25+.65*(1.-p.overcast)*saturate(dot(float3(a.n),sunDir(p))))*a.tint.w,1.h);
}
struct RaisedCast {float4 position [[position]];float h,low;};
vertex RaisedCast raiseCastV(RAISE_INPUT){
    const Raised a=raiseVertex(v,p,rows,kit,q,when,clock.x);const float3 m=cityProjection(a.eye,p);const float b=float(a.go),top=(float(a.form.x)+float(a.form.y))*(a.kind==2u||a.kind==6u||a.kind==7u?smoothstep(.34,.98,b):smoothstep(.40,.80,b));
    return {a.kind==5u?float4(2.,2.,0.,1.):float4(m.x*2.-1.,1.-m.y*2.,0.,1.),m.z,painted(a.key)==201u?-1.:a.kind==3u||a.kind==4u?1.:a.kind>=8u?b-.42:top-a.at.y};
}
fragment half raiseCastF(RaisedCast a [[stage_in]]){if(a.low<0.)discard_fragment();return half(saturate(a.h/87.));}
// 杆、板、石、桩：从 a 到 b 的一根方料，各有各的落法
inline Home stickVertex(uint v,uint id,constant Params& p,device const Stick* list,constant Place& q,float now,bool mirror){
    constexpr uint faces[6]={0x130c8u,0x2f9f4u,0xd160u,0x375dau,0x26190u,0x1f3e9u};      // 每面六个角，一个角三位。原来是函数里一张 36 格的表，骁龙 8 Gen 2 的老驱动编不动（2026-12-26 内测 某位玩家）
    const Stick s=list[id];const float go=saturate((now-s.t0)/s.dur),off=saturate((now-s.gone)/max(.25f,s.dur));Home none={};none.position=float4(2.,2.,-1.,1.);
    if(go<=0.||off>=1.)return none;
    const uint kind=uint(s.kind);const float seed=fract(s.kind);float3 a=float3(s.a),b=float3(s.b);const float far=smoothstep(0.,1.,go);
    if(kind==0u&&abs(b.y-a.y)>1.5){const float k=go*6.,hit=(floor(k)+smoothstep(0.,.30,fract(k)))/6.;a.y+=4.2*(1.-hit);b.y+=4.2*(1.-hit);}      // 一锤一锤打桩
    else if(kind==0u){a.y+=1.9*(1.-far);b.y+=1.9*(1.-far);}
    else if(kind==1u||kind==5u){b=a+(b-a)*far;}
    else if(kind==3u){const float d=.75*(1.-go*go);a.y+=d;b.y+=d;}
    else{const float d=.8*(1.-far);a.y+=d;b.y+=.35*d;}
    if(off>0.)b=a+(b-a)*(1.-off);
    const float3 t=normalize(b-a),side=normalize(abs(t.y)>.92?cross(float3(1.,0.,0.),t):cross(float3(0.,1.,0.),t)),up=cross(t,side);
    const uint face=v/6u,c=faces[face]>>(v%6u*3u)&7u;const float3 sgn=float3(c&4u?1.:0.,c&2u?1.:-1.,c&1u?1.:-1.);
    const float thick=max(1.f,.0011*length(q.at.xy)/q.at.z/max(.02f,min(s.w,s.h)));      // 远处不细过半个像素
    const float3 at=mix(a,b,sgn.x)+side*sgn.y*.5*s.w*thick+up*sgn.z*.5*s.h*(kind==1u||kind==5u?thick:1.);
    const float3 n=face==0u?-t:face==1u?t:face==2u?-side:face==3u?side:face==4u?-up:up;const float L=length(b-a);
    const float2 loc=q.at.xy+q.axes.xy*at.x+q.axes.zw*at.z;const float3 eye=float3(loc.x,(at.y-q.at.w)*q.at.z-p.eye,loc.y);const float2 dir=(q.axes.xy*n.x+q.axes.zw*n.z)/q.at.z;
    if(!mirror&&dot(float3(dir.x,n.y,dir.y),eye)>0.)return none;                       // 背对着镜头的面不交上去：方料总有一半看不见
    const half3 tint=kind==5u?half3(.86h,.80h,.66h):kind==1u?mix(half3(.56h,.47h,.24h),half3(.44h,.42h,.20h),half(seed)):kind==3u?mix(s.h<.3?mix(half3(.47h,.44h,.37h),half3(.58h,.54h,.46h),half(seed)):mix(half3(.31h,.30h,.27h),half3(.58h,.53h,.45h),half(seed)),half3(.17h,.19h,.13h),half(.8*(1.-smoothstep(.2,1.5,at.y)))):kind==4u?mix(half3(.50h,.385h,.25h),half3(.63h,.49h,.32h),half(seed)):mix(half3(.40h,.30h,.20h),half3(.52h,.39h,.25h),half(seed));
    const bool rock=kind==3u;const float2 along=face<2u?float2(sgn.y*s.w,sgn.z*s.h)*.5:float2(sgn.x*L,(face<4u?sgn.z*s.h:sgn.y*s.w)*.5);
    const float2 skin=(along*(rock?float2(1.):kind==5u?float2(1.,6.):float2(1.,1.6))+float2(seed*41.,fract(seed*17.)*37.))/6.4;      // 一根一块各取料上不同的一段
    return {projectHull(eye,p),eye,float2(face<2u?0.:face<4u?sgn.z:sgn.y,0.),skin,half3(half(dir.x),half(n.y),half(dir.y)),half4(tint*(rock?abs(n.y)<.5?1.42h:1.06h:1.h),half(n.y<-.5?.5:.95)),half2(9.h),at.y,at,3u|(rock?13u:12u)<<2|uint(seed*16383.)<<11|1u<<26};
}
#define STICK_INPUT uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],device const Stick* list [[buffer(1)]],constant Place& q [[buffer(3)]],constant float4& clock [[buffer(6)]]
vertex Home stickV(STICK_INPUT){return stickVertex(v,id,p,list,q,clock.x,false);}
vertex Home stickMirrorV(STICK_INPUT){Home a=stickVertex(v,id,p,list,q,clock.x,true);if(a.position.x==2.)return a;float3 m=a.eye;m.y=-m.y-2.*p.eye;a.position=projectHull(m,p);return a;}
// 踩实的地面：一整片细格子，边上按泥土的纹路散开，不是一刀切
struct Soil {packed_float3 at;float fade,tread,t0,near,fade0,tread0,near0;};
struct SoilView {float4 position [[position]];float3 eye;float2 at;float height,fade,tread,near,dry;};
vertex SoilView soilV(uint v [[vertex_id]],constant Params& p [[buffer(0)]],device const Soil* data [[buffer(1)]],constant Place& m [[buffer(3)]],constant float4& clock [[buffer(6)]]){
    const Soil s=data[v];const float3 q=float3(s.at);const float2 loc=m.at.xy+m.axes.xy*q.x+m.axes.zw*q.z;const float3 eye=float3(loc.x,(q.y-m.at.w)*m.at.z-p.eye,loc.y);
    const float k=smoothstep(0.,2.6,clock.x-s.t0);return {projectHull(eye,p),eye,q.xz,q.y,mix(s.fade0,s.fade,k),mix(s.tread0,s.tread,k),mix(s.near0,s.near,smoothstep(1.5,5.,clock.x-s.t0)),clock.y};
}
fragment half4 soilF(SoilView a [[stage_in]],constant Params& p [[buffer(0)]],WAY_SKINS,texture2d<half> roofs [[texture(13)]]){
    // 边上不是一刀切：先露草根和石子，再过渡到野地
    const float3 g=float3(noise.sample(tile,a.at/9.7).rgb),w=float3(noise.sample(tile,a.at/2.9+.37).rgb);const float turf=float(skins.sample(homeTile,a.at/4.7+.17,14u).r);
    const float edge=a.fade+.62*(g.x-.5)+.40*(w.y-.5)+.55*(turf-.6)-.5,dot4=fract(52.98*fract(dot(floor(a.position.xy),float2(.0671,.00584))));
    if(edge<max(.012f,.9f*fwidth(edge))*(dot4-.5))discard_fragment();
    const Way way={a.position,a.eye,a.at,a.height,float3(0.,1.,0.),float3(a.at.x,a.height,a.at.y),20u};
    const float cast=townShadow(a.eye,p,roofs),sand=a.near<-.02?smoothstep(.25,.75,-a.near+.5*(w.x-.5)+.3*(turf-.6)):0.f;                   // near 是负的：白沙滩
    const half4 way0=wayColour(way,cast,p,noise,sky,skins,max(sand,saturate(a.tread-.5*(1.-smoothstep(0.,.45,edge)))),max(0.f,a.near),a.dry);if(sand<=0.)return way0;
    const float ripple=.5+.5*sin(a.at.y*5.2+2.4*sin(a.at.x*.42)+5.*g.y+1.3*w.z),lum=dot(float3(way0.rgb),float3(.30,.56,.14));                    // 沙是平的：只留明暗，不要泥地的石子花纹
    const float3 white=mix(lum*float3(1.27,1.20,1.05),float3(way0.rgb)*float3(1.12,1.24,1.42),.35)*(.93+.07*ripple)*(1.-.13*smoothstep(.42,.75,g.z))*mix(.80,1.,smoothstep(.55,1.25,a.height));
    return half4(half3(mix(float3(way0.rgb),white,sand)),way0.a);
}
// 旗布：沿着风一节一节接出去，越往外甩得越开，布长不变；正反面都受光，太阳从背后来时透亮
struct Banner {float4 position [[position]];float3 eye,n;float2 uv;float height,deep;};
inline float3 clothAt(float u,float v,float t,float open){
    const float gust=.55+.45*sin(.37*t+.8*sin(.23*t)),L=5.4*open;const float phase=t-.16*v;float3 a=0.;const int N=20;
    for(int i=0;i<N;i++){
        const float s=(float(i)+.5)/float(N)*u,free=smoothstep(0.,.35,s);
        const float yaw=-.32+free*(.62*sin(7.4*s-5.1*phase+.9*v)+.34*sin(13.1*s-8.3*phase+2.1*v+1.1)+.16*sin(3.1*s-2.2*phase))*(.55+.55*gust);
        const float dip=-(.10+.62*(1.-gust)*s+.9*(1.-open))+.10*free*sin(6.2*s-4.4*phase+2.2*v);
        a+=float3(cos(yaw)*cos(dip),sin(dip),sin(yaw)*cos(dip))*(L*u/float(N));
    }
    a.y-=v*3.35*mix(.55,1.,open)+.05*sin(9.*u-6.*t)*u;return a;
}
vertex Banner bannerV(uint id [[vertex_id]],constant Params& p [[buffer(0)]],constant float4& pole [[buffer(1)]],constant Place& q [[buffer(3)]]){
    const uint cell=id/6u;const float2 c=cardCorner(id%6u);const float u=(float(cell%32u)+c.x)/32.,v=(float(cell/32u)+c.y)/12.;
    const float pull=saturate((pole.w-.50)/.44),hoist=min(1.f,(floor(pull*7.)+smoothstep(0.,.7,fract(pull*7.)))/7.),open=.16+.84*smoothstep(.62,1.,hoist);Banner none={};none.position=float4(2.,2.,-1.,1.);if(pole.w<.5)return none;
    const float3 a=clothAt(u,v,p.t,open),du=clothAt(u+.012,v,p.t,open)-a,dv=clothAt(u,v+.02,p.t,open)-a;const float3 local=float3(pole.x+.16,pole.y+mix(4.6,12.9,hoist),pole.z)+a;float3 n=normalize(cross(du,dv));
    const float2 loc=q.at.xy+q.axes.xy*local.x+q.axes.zw*local.z;const float3 eye=float3(loc.x,(local.y-q.at.w)*q.at.z-p.eye,loc.y);const float2 dir=(q.axes.xy*n.x+q.axes.zw*n.z)/q.at.z;
    return {projectHull(eye,p),eye,float3(dir.x,n.y,dir.y),float2(u,v),local.y,a.z};
}
// 旗布上画什么：玩家画过纹章，就是同一枚（染旗布、压边、印在当中，和船上那面一样，见 crest.inc）；没画过，挂旗舰主旗那一套图案（insignia.inc）。q 从旗杆往外、从上往下 0–1，布 1.62:1
inline float3 bannerDye(float2 q,float aa,float tail,constant Params& p,uint4 mark,texture2d<half> ink,texture2d<half> lion){
    const float wide=1.62,out=(q.x-.5)*wide;
    if(mark.x&1u){
        const float3 cloth=unpack_unorm4x8_srgb_to_float(mark.w).rgb,edge=unpack_unorm4x8_srgb_to_float(mark.z).rgb;const uint hem=mark.x>>1&3u;const float rim=min(min(q.y,1.-q.y),min(q.x*wide,(1.-tail-q.x)*1.25));
        float band=hem?1.-smoothstep(-aa,aa,abs(rim-.055)-.024):0.;if(hem>1u)band=max(band,1.-smoothstep(-aa,aa,abs(rim-.108)-.009));
        constexpr sampler s(coord::normalized,address::clamp_to_zero,filter::linear,mip_filter::linear,max_anisotropy(8));
        const float reach=max(1.f,float(mark.x>>8&255u)/128.f);const float2 t=float2(out+.10,q.y-.5)/.37;const float4 paint=float4(ink.sample(s,t*.5*reach+.5));
        return mix(mix(cloth,edge,.94*band),paint.rgb/max(paint.a,.003f),.95*smoothstep(.18f,.48f,paint.a));
    }
    // 每一型都有自己的图案，旗舰那面没配的（本色帆）城上也照挂，不许是块白布。各型主旗长短不一，图案都靠着旗杆：按它原来的长宽比把图案那一截移到当中，徽记不走样。x 图案中心，y 原来的长宽比
    const uint h=p.hull,who=h>=18u?9u:h>=14u?h-9u:clamp(uint(p.identity),1u,4u);const bool east=h>=7u&&h<=9u;const float2 at=h>=18u?float2(.207,2.62):h==17u?float2(.156,5.545):h==16u?float2(.17,5.545):h==15u?float2(.195,5.545):h==14u?float2(.1925,5.545):who==4u?float2(.214,2.43):float2(.443,2.52);
    const float2 uv=float2((out+.10)/at.y+at.x,q.y);const float3 c=east?eastPennant(q,7u):flagInsignia(uv,who,h>=18u?8u:7u,h,false,lion);return c*c;
}
fragment half4 bannerF(Banner a [[stage_in]],constant Params& p [[buffer(0)]],constant uint4& mark [[buffer(2)]],texture2d<half> noise [[texture(1)]],texture2d<half> sky [[texture(2)]],texture2d<half> ink [[texture(27)]],texture2d<half> lion [[texture(28)]]){
    const float2 q=a.uv;const float tail=.27*(1.-abs(2.*q.y-1.));if(q.x>1.-tail)discard_fragment();
    const float aa=max(fwidth(q.y),.004),rim=min(min(q.y,1.-q.y),min(q.x*1.62,(1.-tail-q.x)*1.25));float3 dye=bannerDye(q,aa,tail,p,mark,ink,lion);
    const float3 wear=float3(noise.sample(tile,q*float2(1.7,1.1)).rgb)-.5;dye*=(1.+.22*wear.x+.10*wear.y)*(1.-.16*smoothstep(.012+aa,.0,abs(rim-.063)))*(.965+.035*sin(q.x*520.)*sin(q.y*330.)*(1.-smoothstep(.002,.006,aa)));
    const float3 L=sunDir(p),V=normalize(-a.eye);float3 N=normalize(a.n);if(dot(N,V)<0.)N=-N;const float d=dot(N,L),lit=.62*saturate(.86*d+.14)+.46*saturate(-d)*(.6+.4*dye.r);
    const float fold=.80+.20*smoothstep(-.2,.9,dot(N,V));float3 col=dye*(float3(.80,.91,1.)*(.40+.15*N.y)*fold+sunlightColor(p)*(.05+lit)*(1.-p.overcast)*1.18);
    const float range=length(a.eye.xz)/p.chart.z;return half4(half3(coastAir(sceneLight(col,p),range,a.height,a.position.xy,p,sky)),1.h);
}
// 灯火：地上一圈光，空中一团晕，篝火另有火苗
struct Lamp {packed_float3 at;float size,t0,gone,seed,kind;};
struct LampView {float4 position [[position]];float2 q;float power,seed;uint part [[flat]];};
vertex LampView lampV(uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],device const Lamp* list [[buffer(1)]],constant Place& m [[buffer(3)]],constant float4& clock [[buffer(6)]]){
    const Lamp a=list[id];const uint part=v/6u;const float2 c=cardCorner(v%6u)*2.-1.;const float dark=smoothstep(.06,.62,1.-p.skyTime.y),live=smoothstep(a.t0,a.t0+.8,clock.x)*(1.-smoothstep(a.gone-.8,a.gone,clock.x));LampView none={};none.position=float4(2.,2.,-1.,1.);
    if(live*dark<=.003||(part==2u&&(a.kind<.5||a.kind>1.5))||(part==0u&&a.kind>1.5))return none;const float flick=.88+.12*sin(9.1*p.t+a.seed*31.)*sin(5.3*p.t+a.seed*17.);
    float3 q=float3(a.at);const float2 loc=m.at.xy+m.axes.xy*q.x+m.axes.zw*q.z;float3 eye=float3(loc.x,(q.y-m.at.w)*m.at.z-p.eye,loc.y);const float z=m.at.z;
    if(part==0u){const float R=(a.kind>.5?11.:5.6)*a.size;eye.y-=(a.kind>.5?.3:2.1)*z;eye.y+=.22*z;eye.xz+=c*R*z;}
    else if(part==1u){const float R=(a.kind>1.5?4.6:a.kind>.5?3.2:1.25)*a.size;eye.xy+=c*R*z;eye.z-=.8*z;}
    else{eye.xy+=float2(c.x*.80,c.y*.95+.78)*a.size*z;eye.z-=.5*z;}
    return {projectHull(eye,p),c,live*dark*flick*(a.kind>.5?1.25:1.),a.seed,part};
}
fragment half4 lampF(LampView a [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> noise [[texture(1)]]){
    const float r=length(a.q);const float3 warm=float3(1.,.50,.17);
    if(a.part==0u)return half4(half3(warm*a.power*.34*pow(saturate(1.-r),1.7)),0.h);
    if(a.part==1u)return half4(half3((warm*.42*pow(saturate(1.-r),2.6)+float3(1.,.80,.46)*1.1*smoothstep(.17,.07,r))*a.power),0.h);
    // 火苗：几条舌头往上舔，越高越碎
    const float up=.5*(a.q.y+1.);const float2 w=float2(a.q.x*.34+a.seed,up*.30-p.t*.55);const float n=float(noise.sample(tile,w).r)-.5,m=float(noise.sample(tile,w*2.3+.4).g)-.5;
    const float x=a.q.x+(.85*n+.45*m)*up*1.5,width=.60*sqrt(saturate(up*5.))*(1.-up)*(1.+.5*m)+.02,body=saturate(1.-abs(x)/width)*smoothstep(1.,.45,up+.9*n);
    return half4(half3(mix(float3(.95,.26,.03),float3(1.,.74,.30),smoothstep(.15,.75,body))*pow(body,.7)*a.power*.95),0.h);
}
