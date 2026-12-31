// 名胜和奇观的着色：颜色在顶点上，这里只添料子的细纹、光、雾。mark.inc 排
struct MarkPoint {packed_short3 p;uchar when,gone;packed_char3 n;uchar mat;packed_uchar3 c;uchar ao;};
static_assert(sizeof(MarkPoint)==16,"mark stride");
struct MarkView {float4 position [[position]];float3 eye,at;half3 n,own,tint;half ao,when,gone;float height;uint mat [[flat]];};
inline MarkView markPoint(const MarkPoint k,constant Params& p,constant Place& q,float scale){
    const float3 a=float3(k.p)*scale,n=float3(k.n)/127.;const float2 loc=q.at.xy+q.axes.xy*a.x+q.axes.zw*a.z,dir=(q.axes.xy*n.x+q.axes.zw*n.z)/q.at.z;const float3 eye=float3(loc.x,(a.y-q.at.w)*q.at.z-p.eye,loc.y);
    return {projectHull(eye,p),eye,a,half3(half(dir.x),half(n.y),half(dir.y)),half3(n),half3(float3(k.c)/255.),half(float(k.ao)/255.),half(float(k.when)/254.),k.gone==255?half(9.):half(float(k.gone)/254.),(a.y-q.at.w)*q.at.z/p.chart.z,uint(k.mat)};
}
#define MARK_INPUT uint v [[vertex_id]],constant Params& p [[buffer(0)]],device const MarkPoint* k [[buffer(1)]],constant Place& q [[buffer(3)]],constant float& scale [[buffer(4)]]
vertex MarkView markV(MARK_INPUT){return markPoint(k[v],p,q,scale);}
vertex MarkView markMirrorV(MARK_INPUT){MarkView a=markPoint(k[v],p,q,scale);float3 m=a.eye;m.y=-m.y-2.*p.eye;a.position=projectHull(m,p);return a;}
// 三面投影取噪声：没有贴图坐标也不拉花
inline float3 markThree(float3 q,float3 w,texture2d<half> noise){return float3(noise.sample(tile,q.zy).rgb)*w.x+float3(noise.sample(tile,q.xz).rgb)*w.y+float3(noise.sample(tile,q.xy).rgb)*w.z-.46;}
// two：叠第二层。远处看不出重复，只查一层，省一半
inline float3 markGrain(float3 a,float3 n,float pitch,texture2d<half> noise,bool two){
    const float3 w=pow(abs(n),4.);const float s=w.x+w.y+w.z+1e-4;a/=pitch;if(!two)return markThree(a,w/s,noise)*1.02;const float3x3 r=float3x3(float3(.36,.48,-.8),float3(-.8,.6,0.),float3(.48,.64,.6));const float3 b=r*a*.618+.37;      // 两层错开角度叠着用，看不出一格一格的重复
    return (markThree(a,w/s,noise)+markThree(b,w/s,noise))*.72;
}
// 砌缝：一层层错开的石块。返回 缝有多深、这一块的深浅、往哪边倒角
inline float2 markCourse(float2 u,float w,float h,float aa,thread float& seed){
    const float row=floor(u.y/h);const float x=u.x/w+.5*fmod(abs(row),2.)+.37*fract(row*.618);const float2 f=abs(fract(float2(x,u.y/h))-.5)*float2(w,h);const float edge=min(.5*w-f.x,.5*h-f.y);seed=hash(uint3(uint(int(floor(x))+4096),uint(int(row)+4096),17u));
    return float2(1.-smoothstep(0.,.045*h+aa,edge),seed);
}
// 名山的高处探出雾气：山脚照常化掉，山顶看得比谁都远
inline float markFar(float range,float height){return range*mix(1.,.56,smoothstep(16.,84.,height)*smoothstep(260.,700.,range));}
fragment half4 markF(MarkView a [[stage_in]],constant Params& p [[buffer(0)]],constant Place& q [[buffer(3)]],texture2d<half> noise [[texture(1)]],texture2d<half> sky [[texture(2)]],texture2d<half> roofs [[texture(13)]]){
    const float go=q.more.z;if(a.height<-.35||float(a.when)>go+(go>=1.?1.:0.)||float(a.gone)<=go)discard_fragment();
    float3 N=normalize(float3(a.n)),own=normalize(float3(a.own));const float3 L=sunDir(p),V=normalize(-a.eye);const bool inside=go<1.&&dot(N,V)<-.05;if(inside){N=-N;}
    const uint m=a.mat;const float3 at=a.at;const float px=max(length(fwidth(at)),1e-3);const bool two=px<.14;float3 col=float3(a.tint),n=N;float gloss=0.,glow=0.;const float dark=1.-p.skyTime.y;
    const bool wild=m==3u||m==4u||m==9u||m==14u||m==15u;const float3 T=abs(own.y)>.98?float3(1.,0.,0.):normalize(float3(-own.z,0.,own.x));const float2 wall=abs(own.y)>.7?at.xz:float2(dot(at,T),at.y);
    if(wild){                                                        // 山：三种粗细的起伏，远了只留粗的
        const float k1=1.-smoothstep(9.,24.,px),k2=1.-smoothstep(2.4,7.,px);const float3 g0=markGrain(at,own,310.,noise,two),g1=k1>0.?markGrain(at+17.,own,83.,noise,two):0.,g2=k2>0.?markGrain(at+5.,own,21.,noise,two):0.;
        if(m==9u){const float tuft=g1.x*k1+.8*g2.y*k2;col*=1.+.55*g0.x+1.05*tuft;col=mix(col,col*float3(1.18,1.05,.72),saturate(.5+2.*g0.z));n=normalize(N+.55*(k1*g1+k2*g2));}
        else if(m==4u){col*=1.+.10*g1.x*k1;n=normalize(N+.16*(k1*g1+k2*g2));gloss=.10;}
        else if(m==14u){col*=1.+.5*g1.x*k1+.4*g2.x*k2;n=normalize(N+.5*(k1*g1+k2*g2));glow=(dark*1.5+.10)*(.55+.45*sin(p.t*.7+at.y*.35))*(.6+1.2*saturate(g2.x+.5));}
        else if(m==15u){col*=1.+.14*g1.x*k1+.10*g2.y*k2;}
        else{const float strata=sin(at.y*.42+3.*g0.x+1.4*g1.y);col*=1.+.42*g0.y+.70*g1.x*k1+.62*g2.y*k2+.07*strata*k1*(1.-abs(own.y));n=normalize(N+.95*(k1*g1+.8*k2*g2));}
    }else{
        const float k=1.-smoothstep(.12,.5,px);const float3 g=px<6.?markGrain(at,own,9.,noise,two):0.,f=k>0.?markGrain(at+3.,own,2.3,noise,two):0.;const float k0=1.-smoothstep(.6,2.2,px);float seed=.5;
        if(m==0u||m==10u){const float2 c=markCourse(wall,m==0u?1.9:.62,m==0u?.78:.21,px,seed);const float kk=m==0u?k0*(1.-smoothstep(.20,.55,px)):1.-smoothstep(.05,.14,px);col*=1.+(.20*(seed-.5)-.42*c.x)*kk;col*=1.+.26*g.x+.22*f.y*k;const float run=g.z*.5+.5*markGrain(float3(at.x,at.y*.12,at.z),own,3.1,noise,two).x;col=mix(col,col*float3(.74,.72,.68),saturate(2.2*run)*(1.-abs(own.y))*.55);n=normalize(N+.30*k*f);}
        else if(m==16u){                                             // 乱缝旧石：块有大有小，缝弯，水线上一道青苔，往上一条条水渍
            const float2 q=wall+1.1*float2(g.z,g.y)+.22*f.xy*k,big=floor(q/float2(5.2,2.6));const float h=hash(uint3(uint(int(big.x)+4096),uint(int(big.y)+4096),29u));const float2 c=markCourse(q+h*3.7,h<.34?2.6:h<.7?1.7:1.15,h<.34?1.3:h<.7?.87:.65,px,seed);
            const float kk=1.-smoothstep(.22,.75,px);col*=1.+(.46*(seed-.5)-.38*c.x)*kk;col*=1.+.46*g.x+.30*f.y*k;const float run=markGrain(float3(at.x,at.y*.10,at.z),own,3.4,noise,two).x;col=mix(col,col*float3(.60,.57,.50),saturate(.25+2.4*run)*(1.-abs(own.y))*.62);
            const float wet=(1.-smoothstep(1.2,3.6,at.y+3.*g.y))*(1.-.6*saturate(own.y));col=mix(col,float3(.105,.125,.075),.80*wet);n=normalize(N+.55*k*f+.25*k0*g);}
        else if(m==1u){col*=1.+.20*g.x+.10*f.x*k;const float run=markGrain(float3(at.x,at.y*.10,at.z),own,2.7,noise,two).x;col=mix(col,col*float3(.78,.75,.69),saturate(2.4*run)*(1.-abs(own.y))*.6);}
        else if(m==2u||m==12u){                                      // 瓦、草：顺坡一垄垄
            const float2 u=float2(dot(at,T),at.y);const float w=m==2u?.34:.22,aa=saturate(1.-px/(w*.55)),r=cos(2.*M_PI_F*u.x/w);n=normalize(N+T.x*0.+aa*.42*sin(2.*M_PI_F*u.x/w)*float3(T.x,0.,T.z));const float row=fract(u.y/.42);col*=1.+aa*(.12*r-.24*(1.-smoothstep(0.,.18,row)));col*=1.+.42*g.x+.26*f.y*k;}
        else if(m==5u){const float seam=abs(fract(dot(at,T)/.9)-.5)*.9;col*=1.-.20*(1.-smoothstep(0.,.05+px,seam))*saturate(1.-px/.3);col=mix(col,col*float3(.72,1.02,.90),saturate(.4+1.8*g.x)*.5);col*=1.+.24*g.y;gloss=.22;}
        else if(m==6u){col*=1.+.16*g.x;gloss=1.;}
        else if(m==7u){const float2 u=wall;col*=1.+.34*g.x+.25*markGrain(float3(at.x*.3,at.y,at.z*.3),own,.9,noise,two).y*k;(void)u;}
        else if(m==8u){const float2 id=floor(wall/float2(1.6,2.4));const float h=hash(uint3(uint(int(id.x)+4096),uint(int(id.y)+4096),uint(abs(own.x)*7.+abs(own.z)*3.)));glow=dark*step(.34,h)*(.6+.7*h);gloss=.6;col*=.8+.4*h;}
        else if(m==11u){glow=.35+2.6*dark;}
        else if(m==13u){col*=1.+.14*g.x+.12*f.y*k;}
    }
    float ao=float(a.ao);if(inside){col*=.42;ao*=.6;}
    const float cast=m==9u||wild?0.:townShadow(a.eye,p,roofs)*step(q.more.x,520.);const float up=.5+.5*n.y,sun=saturate(dot(n,L))*(1.-.93*cast)*smoothstep(.10,.62,ao);
    const float3 light=mix(float3(1.02,.90,.74),float3(.74,.92,1.09),up)*(.36+.24*up)*ao+sunlightColor(p)*(.05+.96*sun*mix(.55,1.,ao))*(1.-p.overcast)+thrownBack(n,L,p)*.6*ao;
    float3 lit=col*light;
    if(gloss>0.){const float3 H=normalize(L+V);const float s=pow(saturate(dot(n,H)),m==6u?38.:m==8u?90.:26.);lit+=gloss*(m==6u?col*1.6:float3(.8))*s*sunlightColor(p)*(1.-p.overcast)*(1.-cast);if(m==6u)lit+=col*.30*pow(1.-saturate(dot(n,V)),2.);}
    lit=sceneLight(lit,p);if(glow>0.)lit+=(m==14u?float3(1.,.22,.04):m==11u?float3(1.,.66,.28):float3(1.,.62,.26))*glow*(m==8u?1.5:1.);
    return half4(half3(coastAir(lit,markFar(length(a.eye.xz)/p.chart.z,a.height),a.height,a.position.xy,p,sky)),1.h);
}
fragment half4 markMirrorF(MarkView a [[stage_in]],constant Params& p [[buffer(0)]],constant Place& q [[buffer(3)]]){
    if(a.height<-.1||float(a.when)>q.more.z+(q.more.z>=1.?1.:0.)||float(a.gone)<=q.more.z)discard_fragment();return half4(a.tint*half(.25+.65*(1.-p.overcast)*saturate(dot(float3(a.n),sunDir(p))))*a.ao,1.h);
}
// 立在海里的礁石：一圈碎浪，一阵阵往上涌
struct SurfView {float4 position [[position]];float3 eye;float2 at;float edge;};
vertex SurfView surfV(uint v [[vertex_id]],constant Params& p [[buffer(0)]],constant float& ring [[buffer(1)]],constant Place& q [[buffer(3)]]){
    const uint cell=v/6u;const float2 c=cardCorner(v%6u);const float a=(float(cell%72u)+c.x)*2.*M_PI_F/72.,e=(float(cell/72u)+c.y)/4.,r=ring-7.+e*21.;const float2 at=float2(cos(a),sin(a))*r;const float2 loc=q.at.xy+(q.axes.xy*at.x+q.axes.zw*at.y);
    const float3 eye=float3(loc.x,.35*q.at.z-p.eye,loc.y);return {projectHull(eye,p),eye,at,e};
}
fragment half4 surfF(SurfView a [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> noise [[texture(1)]],texture2d<half> sky [[texture(2)]]){
    const float3 g=float3(noise.sample(tile,a.at/31.+.010*p.t).rgb)-.46,f=float3(noise.sample(tile,a.at/8.3-.016*p.t).rgb)-.46;const float beat=.5+.5*sin(p.t*.83+7.*g.x),reach=.34+.24*beat+.5*g.y;const float body=smoothstep(reach+.18,reach-.12,a.edge)*smoothstep(-.12,.16,f.x+.55*f.y+.20*(1.-a.edge))*smoothstep(0.,.06,a.edge)*.86;if(body<.01)discard_fragment();
    const float3 col=coastAir(sceneLight(float3(.80,.87,.90)*(.62+.42*(1.-p.overcast)),p),length(a.eye.xz)/p.chart.z,0.,a.position.xy,p,sky);return half4(half3(col*body),half(body));
}
// 火山口的烟：一团团往上冒，越高越宽，被风带斜；夜里底下映着火。w 是口子多粗，带小数 .5 的（斯特龙博利）隔一阵喷一次
struct PlumeView {float4 position [[position]];float2 q;float3 eye;float age,seed,burst,height;};
vertex PlumeView plumeV(uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],constant float4& s [[buffer(1)]],constant Place& q [[buffer(3)]]){
    const float2 c=cardCorner(v)*2.-1.;const float seed=hash(uint3(id,5u,9u)),pulse=fract(s.w)>.4?1.:0.,wide=floor(s.w),life=pulse>0.?9.:30.;const float age=fract(p.t/life+float(id)/64.);float a=age;
    const float cycle=fract(p.t/17.),burst=pulse*smoothstep(0.,.03,cycle)*(1.-smoothstep(.06,.22,cycle));
    const float rise=wide*(pulse>0.?5.5:9.)*pow(a,.72),R=wide*(.34+(pulse>0.?1.7:2.9)*pow(a,.85))*(.75+.5*seed);const float3 at=float3(s.xyz)+float3(0.,rise,0.);const float drift=wide*(pulse>0.?5.:11.)*a*a*(.8+.4*seed);
    const float2 loc=q.at.xy+q.axes.xy*at.x+q.axes.zw*at.z;float3 eye=float3(loc.x,(at.y-q.at.w)*q.at.z-p.eye,loc.y);const float2 east=float2(p.world.z,p.world.w);eye.x+=east.x*drift*q.at.z;eye.z+=east.y*drift*q.at.z;
    const float turn=seed*6.28+a*1.3*(seed-.5);const float2 r=float2(c.x*cos(turn)-c.y*sin(turn),c.x*sin(turn)+c.y*cos(turn));eye.xy+=r*R*q.at.z;return {projectHull(eye,p),c,eye,a,seed,burst,(at.y-q.at.w)};
}
fragment half4 plumeF(PlumeView a [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> noise [[texture(1)]],texture2d<half> sky [[texture(2)]]){
    const float r=length(a.q);const float3 g=float3(noise.sample(tile,a.q*.17+float2(a.seed*7.,a.seed*3.-.012*p.t)).rgb)-.46,f=float3(noise.sample(tile,a.q*.46+a.seed*5.).rgb)-.46;const float body=smoothstep(1.,.22,r+1.1*g.x+.55*f.y)*smoothstep(0.,.05,a.age)*pow(1.-a.age,1.35)*.62;if(body<.004)discard_fragment();
    const float3 n=normalize(float3(a.q.x+1.5*g.y,a.q.y+1.5*g.z,-.7));const float sun=saturate(.5+.5*dot(n,sunDir(p)));float3 col=sceneLight(float3(.66,.64,.62)*(.42+.72*sun*(1.-.5*p.overcast)),p);col=coastAir(col,markFar(length(a.eye.xz)/p.chart.z,a.height),a.height,a.position.xy,p,sky);
    col+=float3(1.,.26,.05)*(1.-p.skyTime.y)*(exp(-a.age*9.)*.9+exp(-a.age*4.5)*3.2*a.burst);return half4(half3(col*body),half(body));
}
