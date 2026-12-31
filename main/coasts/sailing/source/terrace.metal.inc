// 连排民居和街面（terrace.inc 画，buildkit.py、streets.py、elevations.py 备料）。
struct KitPoint {packed_short3 o;packed_char4 f;packed_uchar2 h;packed_char3 n;uchar ao,mat,aux,slope,spare;packed_short2 uv;};
static_assert(sizeof(KitPoint)==24,"kit stride");
// 一座城摆在镜头前的哪里，见 terrace.inc
struct Place {float4 at,axes,more;};
struct Home {
    float4 position [[position]];float3 eye;float2 uv,skin;half3 n;half4 tint;half2 lee;float height;float3 world;
    uint key [[flat]];                // 材质 2 | 立面或料的层号 8 | 压脊 1 | 花色 14
};
constant half3 trims[19]={half3(.30,.21,.145),half3(.50,.38,.25),half3(.88,.85,.77),half3(.76,.70,.58),half3(.57,.31,.22),half3(.13,.115,.10),half3(.27,.37,.29),half3(.80,.75,.64),
    half3(.30,.315,.33),half3(.74,.57,.25),half3(.33,.49,.43),half3(.55,.21,.15),half3(.60,.50,.32),half3(.72,.63,.47),half3(.90,.87,.80),half3(.42,.46,.49),half3(.16,.27,.47),half3(.72,.50,.36),half3(.40,.27,.19)};
constant uchar trimSkin[19]={12,12,12,13,10,8,12,13,4,8,8,12,5,8,8,8,12,8,14};
// 码头上的货和木架单有一套颜色：旧木、麻绳、铁件，和港里的船一路。第二张表是料：0 木 1 绳和布 2 铁 3 石、陶、菜
constant half3 goodsTint[19]={half3(.235,.190,.150),half3(.405,.330,.245),half3(.74,.71,.63),half3(.56,.53,.46),half3(.50,.29,.215),half3(.105,.100,.098),half3(.25,.33,.25),half3(.66,.62,.53),
    half3(.28,.29,.30),half3(.60,.47,.22),half3(.30,.43,.38),half3(.46,.18,.13),half3(.50,.44,.33),half3(.585,.52,.40),half3(.74,.71,.65),half3(.38,.42,.45),half3(.15,.25,.42),half3(.72,.50,.36),half3(.345,.245,.180)};
constant uchar goodsKind[19]={0,0,1,3,3,2,3,3,2,3,3,3,1,1,1,3,1,3,0};
// ref：哪户 14 位 | 构件的哪个角 18 位。航行里直接拿它当顶点号，几个角共用的点只算一次
inline Home homeShape(const Parcel b,uint ref,constant Params& p,device const KitPoint* kit,const Place q){
    const KitPoint k=kit[ref&0x3ffffu];
    const float2 half_=.5*b.size.zw;const float H=b.body.y,R=b.body.z;const float3 o=float3(k.o)/256.;const float4 f=float4(k.f)/100.;
    float3 at=float3(f.x*half_.x+f.z*half_.y+o.x,float(k.h.x)/200.*H+float(k.h.y)/200.*R+o.y,f.y*half_.y+f.w*half_.x+o.z);
    float3 n=float3(k.n)/100.;const float pitch=k.slope==1?R/half_.y:k.slope==2?R/half_.x:1.;
    if(k.slope)n=float3(n.x*pitch,1.,n.z*pitch);
    n=normalize(n);
    if(k.spare==7u){                                                 // 旗：越往外摆得越大，16 号是三角旗
        const float t=saturate((o.x-.06)/4.2),w=3.1*p.t+float(b.palette.z&0x3fffu)*.0173;if((b.palette.x&255u)==16u)at.y=mix(8.05,at.y,1.-.98*t);
        at.z+=t*(.42*sin(5.2*t-w)+.16*sin(9.7*t-1.7*w));at.y-=.55*t*t+.12*t*sin(3.1*t-w);n=normalize(float3(-(.9*cos(5.2*t-w)+.5*cos(9.7*t-1.7*w))*(.25+t),0.,1.))*(k.n.z<0?-1.:1.);
    }
    // 吊着的货：慢慢升上去，停一停，再放下来
    else if(k.spare==6u)at.y+=2.1*smoothstep(-.72,.72,sin(.34*p.t+float(b.palette.z&0x3fffu)*.0173));
    else if(k.spare>0u&&k.spare<6u){
        // 人：来回走一段路，步子按走过的路算，脚不打滑；到头转身。w 是路长，d 是个头
        const float span=max(0.,b.size.z),pace=1.15,lap=max(.01,2.*span/pace),mine=float(b.palette.z&0x3fffu)*.0173;
        const float turn=span>.5?fract(p.t/lap+mine):0.,half0=turn<.5?turn*2.:2.-2.*turn,gone=half0*span;
        const float heading=span>.5?3.14159265*(turn<.5?smoothstep(.5-.45/lap,.5,turn):1.+smoothstep(1.-.45/lap,1.,turn)):0.;
        const float swing=span>.5?.46*sin(gone*4.49):0.,idle=span>.5?0.:.03*sin(p.t*1.3+mine);
        const float bend=k.spare==2u?swing:k.spare==3u?-swing:k.spare==4u?-.8*swing:k.spare==5u?.8*swing:0.,joint=k.spare<4u?.92:1.40;
        if(k.spare>1u){const float y=at.y-joint,cs=cos(bend),sn=sin(bend);at=float3(at.x*cs-y*sn,joint+at.x*sn+y*cs,at.z);n=float3(n.x*cs-n.y*sn,n.x*sn+n.y*cs,n.z);}
        at.y+=.028*abs(cos(gone*4.49))*(span>.5?1.:0.);at.x+=idle*at.y*.4;at*=b.size.w;
        const float ch=cos(heading),sh=sin(heading);at=float3(at.x*ch-at.z*sh+gone-.5*span,at.y,at.x*sh+at.z*ch);n=float3(n.x*ch-n.z*sh,n.y,n.x*sh+n.z*ch);
    }
    const bool deckish=abs(n.y)>.3;const float steep=1./max(.25,abs(n.y));
    float2 skin;
    if(deckish)skin=abs(n.x)>abs(n.z)?float2(at.z,abs(at.x)*steep):abs(n.z)>.02?float2(at.x,abs(at.z)*steep):at.xz;
    else skin=float2(abs(n.x)>abs(n.z)?at.z:at.x,-at.y);
    const float c=cos(b.body.w),s=sin(b.body.w);
    const float2 local=b.size.xy+float2(c*at.x-s*at.z,s*at.x+c*at.z);
    const bool ward=q.more.w>0.;const float2 loc=q.at.xy+q.axes.xy*local.x+q.axes.zw*local.y;
    float3 world=float3(local.x,b.body.x+at.y,local.y)*q.more.y+float3(0.,0.,q.more.z);
    const float height=ward?lowerEdge(world,p)/q.more.y:b.body.x+at.y-q.at.w;
    const float3 eye=float3(loc.x,height*q.at.z-p.eye,loc.y);
    float2 dir=float2(c*n.x-s*n.z,s*n.x+c*n.z);dir=(q.axes.xy*dir.x+q.axes.zw*dir.y)/q.at.z;
    const uint style=b.palette.w>>8&255u,seed=b.palette.z&0x3fffu;
    const uint side=abs(float(k.n.x))>abs(float(k.n.z))?(k.n.x>0?1u:3u):(k.n.z>0?2u:0u);
    const float shut=deckish?0.:mix(float(b.palette.x>>(24+2*side)&3u),float(b.palette.y>>(24+2*side)&3u),saturate(at.y/max(.1,H)))/3.;
    uint layer;half3 tint=half3(decodeTone(k.mat==1?b.palette.y:b.palette.x));float2 uv=float2(k.uv)/4096.;
    if(k.mat==0){layer=(style-1u)*6u+k.aux;if(k.aux<4||k.aux==5)uv.x+=.25*float(seed>>(k.aux+side)&3u);}
    else if(k.mat==1)layer=b.palette.z>>18&15u;
    else if(k.mat==2){layer=k.aux==1?7u:b.palette.z>>14&15u;if(k.aux==1)tint=mix(tint,half3(.52,.47,.40),.72h);}
    else{layer=trimSkin[min(18u,uint(k.aux))];tint=trims[min(18u,uint(k.aux))];}
    // 带了米制纹理坐标的是货和木架
    const bool goods=(b.palette.w&0x340000u)==0x340000u&&k.mat>=2&&any(short2(k.uv)!=0);
    if(goods){const uint aux=k.mat==3?min(18u,uint(k.aux)):12u;layer=goodsKind[aux];tint=goodsTint[aux]*half(.84+.32*fract(float(seed)*.0173+float(ref&63u)*0.));}
    // 城防：石头按墙面上的米数排，圆塔按弧长排
    const bool fort=style>=40u;float2 lee=float2(H-at.y,H<2.?9.:at.y);
    if(fort){
        const bool cloth=k.spare==7u;if(cloth)lee.y=float(b.palette.x&255u);
        uv=cloth?float2(k.uv)/4096.:k.uv.y==-32768?float2(float(k.uv.x)/4096.*3.14159265*half_.x,-at.y):skin;if(!cloth)skin=uv;
        if(k.mat==2){layer=4u+style-40u;tint=half3(decodeTone(b.palette.x));}
        else if(k.aux==3){layer=8u;tint=half3(decodeTone(b.palette.y));}
        else if(k.aux==7){layer=9u;tint=mix(half3(decodeTone(b.palette.y)),half3(.50,.46,.38),.5h);}
        else if(k.aux==15){layer=10u;tint=half3(.012h);uv=float2(k.uv)/4096.;}
        else if(cloth){layer=11u;tint=half3(.4h);}
        else{layer=goodsKind[min(18u,uint(k.aux))];tint=goodsTint[min(18u,uint(k.aux))];uv+=1.;uv.y=abs(uv.y);}
    }
    const bool wide=style==7||style==13||style==17||style==11;
    return {projectHull(eye,p),eye,uv,skin/6.4+float2(seed&63u,seed>>6&63u)*.137,half3(dir.x,n.y,dir.y),half4(tint,half(float(k.ao)/255.*(1.-.45*shut))),
        fort?half2(lee):half2(half(H-at.y),half(wide?.95:style>=8&&style<=10?.02:style==15||style==16?.72:.42)),height,world,uint(k.mat)|layer<<2|(k.mat==1&&k.aux==1?1024u:0u)|seed<<11|(goods||fort?1u<<25:0u)};
}
inline Home homeVertex(uint ref,constant Params& p,device const Parcel* rows,device const KitPoint* kit,constant Place& q){return homeShape(rows[ref>>18],ref,p,kit,q);}
#define HOME_INPUT uint v [[vertex_id]],constant Params& p [[buffer(0)]],device const Parcel* rows [[buffer(1)]],constant Place& q [[buffer(3)]],device const KitPoint* kit [[buffer(4)]]
vertex Home homeV(HOME_INPUT){return homeVertex(v,p,rows,kit,q);}
vertex BlockMark homeCastV(HOME_INPUT){
    const float3 m=cityProjection(homeVertex(v,p,rows,kit,q).eye,p);return {float4(m.x*2.-1.,1.-m.y*2.,0.,1.),m.z};
}
vertex Home homeMirrorV(HOME_INPUT){
    Home a=homeVertex(v,p,rows,kit,q);float3 m=a.eye;m.y=-m.y-2.*p.eye;a.position=projectHull(m,p);return a;
}
fragment half4 homeMirrorF(Home a [[stage_in]],constant Params& p [[buffer(0)]]){
    if(a.height<-.1)discard_fragment();
    const float sun=saturate(dot(float3(a.n),sunDir(p))),dark=1.-p.skyTime.y;
    float3 tint=float3(a.tint.rgb)*(.25+.65*(1.-p.overcast)*sun)*float(a.tint.w);
    if((a.key&3u)==0u){
        const float2 bay=abs(fract(float2(a.uv.x*4.,a.uv.y))-.5);tint*=.92-.45*(1.-smoothstep(.17,.27,max(bay.x,bay.y*.8)));
        if(dark>.02){const float h=hash(uint3(uint(int(a.uv.x*4.)+16),a.key>>11,a.key>>2&255u));tint=mix(tint,float3(1.,.5,.12),dark*step(.84,h));}
    }
    return half4(half3(tint),1.h);
}
// 各种料反光多少：瓦釉、石板、磨光的石头亮一点，草和土不反光
constant float gloss16[16]={.16,.12,.20,.14,.24,.04,.07,.06,.03,.10,.06,.0,.07,.12,.0,.02};
// 一面墙、一片瓦的颜色和光。cast：别的房子挡掉多少太阳，两种场景各有各的影子图
// 颜色、法线、权重用半精度；贴图坐标、远近用全精度。
// all：连货物、旗、城防的料也编进来。那几段只要编在里面，房子哪怕一步不走，每个像素也跟着慢一倍多，
// 所以房子单用不带它们的一份（见 terrace.inc 的 Street::rich）
template<bool all> half4 homeColour(Home a,float cast_,constant Params& p,texture2d<half> noise,texture2d<half> sky,texture2d_array<half> fronts,texture2d_array<half> deep,texture2d_array<half> skins,texture2d_array<half> craft){
    const uint mat=a.key&3u,layer=a.key>>2&255u,seed=a.key>>11&0x3fffu;const bool goods=all&&(a.key>>25&1u),piece=a.key>>26&1u;
    const half3 N=normalize(a.n),L=half3(sunDir(p)),sunny=half3(sunlightColor(p));const half ao=a.tint.w,cast=half(cast_),open=half(1.-p.overcast),day=half(p.skyTime.y),dark=1.h-day;
    const half3 T=abs(N.y)>.995h?half3(1.h,0.h,0.h):normalize(half3(-N.z,0.h,N.x));half3 n=N,col;half glow=0.h,shade=0.h,shine=0.h,bed=1.h,gloss=.03h;
    // 一个像素盖住多大一块墙：盖得越大，起伏越淡，行船时细纹不闪
    const float2 fx=dfdx(a.skin),fy=dfdy(a.skin);const half crisp=half(1.-smoothstep(.016,.05,sqrt(max(dot(fx,fx),dot(fy,fy)))));
    if(mat==0u){
        const half4 face=fronts.sample(homeWrap,a.uv,layer,bias(.45)),cut=deep.sample(homeWrap,a.uv,layer,bias(.45));
        col=mix(face.rgb,2.h*face.rgb*a.tint.rgb,face.a);
        n=normalize(N+crisp*(T*(cut.r-.5h)*1.5h+half3(0.h,(cut.g-.5h)*1.5h,0.h)));
        // 太阳照不到窗洞深处：从洞底朝太阳走到墙面，那里还是墙，就是影子
        const half facing=dot(L,N);
        if(facing>.02h&&cut.b>.05h){
            const float2 slip=float2(half2(dot(L,T)/8.6h,-L.y/2.75h)*(.38h*cut.b/max(.22h,facing)));
            shade=saturate(1.9h*(cut.b-deep.sample(homeWrap,a.uv+slip,layer).b));
        }
        if(cut.a>0.h){
            const uint bay=uint(int(floor(a.uv.x*4.))+32);const half h=half(hash(uint3(bay,seed,uint(max(0.f,float(a.lee.x))/2.75))));
            glow=cut.a*dark*smoothstep(.62h,.80h,h)*(.55h+.5h*h);shine=cut.a*(.35h+.65h*fract(h*7.h));
        }
    }else if(goods){
        float2 rough=0.;float3 c;
        if(layer==11u){c=2.1*portFlag(int(a.lee.y+.5h),a.uv,max(.004,fwidth(a.uv.y)));n=dot(n,L)<0.h?-n:n;}
        else if(layer==10u){                                          // 射孔和窗：夜里有的亮着灯
            c=float3(a.tint.rgb);glow=1.3h*dark*half(step(.48,finishSeed(floor(a.uv.x*250.+.5)+float(seed&255u),3.)));
        }
        else if(layer>=4u)c=fortMatter(layer-4u,a.uv,float(a.lee.x),float(a.lee.y),fract(float(seed)*.0173),float3(a.tint.rgb),craft,noise,rough);
        else c=goodsMatter(layer,a.uv,fract(float(seed)*.0173),float3(a.tint.rgb),craft,noise,rough);
        n=normalize(N+crisp*(T*half(rough.x)+normalize(cross(N,T))*half(rough.y)));col=half3(c)*(.70h+.30h*ao);
    }else{
        const half4 s=skins.sample(homeTile,a.skin,layer,bias(.3));const bool cap=a.key&1024u;
        const half lum=s.r*1.6h,relief=mix(1.h,lum*mix(1.h,lum,.35h),cap?.5h:.70h+.30h*crisp),warm=s.g-.5h;bed=lum;gloss=half(gloss16[min(layer,15u)])*(.5h+.5h*lum);
        col=a.tint.rgb*relief*(1.h+half3(.46h,.05h,-.40h)*warm);
        if(piece){const half w=half(fwidth(a.uv.x)),rim=1.h-abs(half(a.uv.x));col*=1.h-.55h*(1.h-smoothstep(0.h,max(.07h,1.5h*w),rim))*saturate(1.2h-1.6h*w);}      // 单根的板、单块的石：边上磨圆、缝里暗
        if(cap)col=col*1.12h+.02h;
        n=normalize(N+(T*(s.b-.5h)+normalize(cross(N,T))*(s.a-.5h))*(crisp*(mat==1u?1.5h:1.15h)));
        if(mat==1u){
            // 一片屋面上大块的新旧：补过的瓦、雨水道、背阴长的苔
            const half3 g=noise.sample(tile,a.skin*.42+float2(seed&31u)*.071).rgb-.5h;
            const half red=saturate(6.h*(a.tint.r-a.tint.b));col=mix(half3(dot(col,half3(.3h,.59h,.11h))),col,.88h)*mix(half3(.74h,.80h,.90h),half3(.97h,.93h,.84h),red)*(.86h+.46h*g.x+.34h*g.y);col=mix(col,col*half3(.66h,.72h,.56h),.7h*smoothstep(.02h,.32h,g.z+.3h*g.y));
        }
    }
    if(!goods&&mat!=1u&&abs(N.y)<.3h){
        // 檐影：檐口挑多远、太阳多高，影子就落多低；檐下另有一层散不进的天光
        const half below=a.lee.x,out=a.lee.y,edge=out*L.y/max(.12h,dot(L,N));
        if(below>-.2h){shade=max(shade,1.h-smoothstep(edge-.12h,edge+.14h,below));col*=1.h-.30h*exp(-1.6h*max(0.h,below)/max(.2h,out));}
        const half3 g=noise.sample(tile,a.skin*.6).rgb-.5h;col*=1.h+.16h*g.x;
        if(!piece){
            // 三百年的墙：雨水从檐口、窗台往下淌，墙脚溅着泥、返着潮，向阳处晒褪了色
            const half rise=half((float(seed>>6&63u)*.137-a.skin.y)*6.4);const half2 run=noise.sample(tile,float2(a.skin.x*2.3,a.skin.y*.10)).rg-.5h;
            const half streak=smoothstep(.02h,.34h,run.x+.35h*g.y)*(.35h+.65h*exp(-.35h*max(0.h,below)));
            const half foot=exp(-max(0.h,rise)*(1.05h-.9h*g.z))*smoothstep(-.9h,.1h,rise+1.h);
            col*=mix(half3(1.h),half3(.70h,.69h,.66h),.62h*streak);
            col=mix(col,col*half3(.50h,.47h,.37h)+half3(.018h,.020h,.010h),saturate(foot*(.62h+1.1h*g.y)));
            const half worn=smoothstep(.10h,.36h,run.y+.55h*g.z)*(1.h-foot),grey=dot(col,half3(.3h,.59h,.11h));const bool plaster=layer==6u||layer==12u;
            col=mix(col,plaster?mix(half3(grey),half3(.46h,.41h,.34h)*bed,.62h):mix(half3(grey),col,.5h)*1.10h,(plaster?.52h:.38h)*worn);
        }
    }
    const half sun=saturate(dot(n,L))*(1.h-.93h*max(cast,shade*open));
    // 天光从上来，偏冷；地上的反光从下来，偏暖。缝里两样都进不去
    const half up=.5h+.5h*n.y,cave=mix(1.h,smoothstep(.40h,1.02h,bed),.62h*crisp);
    const half fill=(.395h+.205h*up+.075h*n.x)*(1.h-.24h*cast)*ao*cave;
    half3 lit=col*(mix(half3(1.02h,.90h,.74h),half3(.74h,.92h,1.09h),up)*fill+sunny*((.065h+.91h*sun*mix(1.h,cave,.45h))*mix(1.h,ao,.35h)*open));
    if(!goods&&mat!=0u&&crisp>0.h){                                  // 瓦、磨过的石头、旧漆：斜着看带一层天光，对着太阳有一道亮
        const half3 V=half3(normalize(-a.eye)),H=normalize(V+L);half edge=1.h-saturate(dot(n,V));edge*=edge;edge*=edge;
        lit+=(gloss*crisp)*(sunny*(open*(1.h-cast)*1.1h*pow(saturate(dot(n,H)),26.h))+half3(.50h,.62h,.74h)*(day*edge*(1.h-.6h*cast)));
    }
    lit+=col*half3(thrownBack(float3(n),float3(L),p))*(ao*(1.h-.35h*cast));
    lit+=shine*half3(.055h,.08h,.10h)*(day*(1.h-.5h*cast));
    half3 warm=glow*half3(1.30h,.76h,.27h);const float range=length(a.eye.xz)/p.chart.z;
    if(dark>.02h&&mat==0u&&range<520.&&a.uv.y>.0){
        const half h=half(hash(uint3(uint(int(a.uv.x)+16),seed,91u)));const half2 off=half2(float2((fract(a.uv.x)-.3-.4*float(h))*8.6,(1.-a.uv.y)*2.7-1.7));
        warm+=(dark*step(.45h,h)*step(half(layer%6u),1.5h)*exp(-.24h*dot(off,off))*(.4h+.6h*h))*(.05h+.62h*col)*half3(.92h,.52h,.21h);
    }
    return half4(coastAir(sceneLight(lit,p)+warm,range*(1.-.043*smoothstep(235.,525.,range)*smoothstep(4.,24.,a.height)),a.height,a.position.xy,p,sky),1.h);
}
#define HOME_SKINS_ texture2d<half> noise,texture2d<half> sky,texture2d_array<half> fronts,texture2d_array<half> deep,texture2d_array<half> skins,texture2d_array<half> craft
#define HOME_SKINS texture2d<half> noise [[texture(1)]],texture2d<half> sky [[texture(2)]],texture2d_array<half> fronts [[texture(19)]],texture2d_array<half> deep [[texture(20)]],texture2d_array<half> skins [[texture(21)]],texture2d_array<half> craft [[texture(22)]]
template<bool all> [[fragment]] half4 homeLit(Home a [[stage_in]],constant Params& p [[buffer(0)]],HOME_SKINS,texture2d<half> roofs [[texture(13)]]){
    return homeColour<all>(a,wallShadow(a.eye,normalize(float3(a.n)),p,roofs),p,noise,sky,fronts,deep,skins,craft);
}
template [[host_name("homeF")]] fragment half4 homeLit<false>(Home a [[stage_in]],constant Params& p [[buffer(0)]],HOME_SKINS,texture2d<half> roofs [[texture(13)]]);
template [[host_name("goodsF")]] fragment half4 homeLit<true>(Home a [[stage_in]],constant Params& p [[buffer(0)]],HOME_SKINS,texture2d<half> roofs [[texture(13)]]);
float shadeSettled(float vis,constant Params& p);
float townVisibility(float3 P,float3 N,float3 L,depth2d<float> map,float eyeX);      // 在 shore/eclipse.inc
float wardShade(float3 world,float3 n,constant Params& p,depth2d<float> sun){
    return p.overcast<.998&&p.chart.w<3.?1.-shadeSettled(townVisibility(world,n,p.shadowSun.xyz,sun,p.chart.x),p):0.;
}
template<bool all> half4 wardLit(Home a,constant Params& p,HOME_SKINS_,depth2d<float> sun){
    const float3 n=normalize(float3(a.n));const float2 t=p.portTurn;const float3 m=float3(n.x*t.x+n.z*t.y,n.y,n.z*t.x-n.x*t.y);
    return homeColour<all>(a,wardShade(a.world+m*.12,m,p,sun),p,noise,sky,fronts,deep,skins,craft);
}
// 整条街都在这座城的地界里、城也完全显出来了，就不带遮罩：带遮罩的像素，显卡没法先挑掉被挡住的
#define WARD_IN Home a [[stage_in]],constant Params& p [[buffer(0)]],HOME_SKINS,depth2d<float> sun [[texture(7)]]
fragment half4 wardHomeF(WARD_IN){return wardLit<false>(a,p,noise,sky,fronts,deep,skins,craft,sun);}
fragment half4 wardGoodsF(WARD_IN){return wardLit<true>(a,p,noise,sky,fronts,deep,skins,craft,sun);}
fragment DistrictPixel wardF(WARD_IN){return districtPixel(wardLit<true>(a,p,noise,sky,fronts,deep,skins,craft,sun),a.world,a.position.xy,p);}
#undef WARD_IN
struct Way {float4 position [[position]];float3 eye;float2 at;float height;float3 n,world;uint style [[flat]];};
vertex Way pavingV(uint v [[vertex_id]],constant Params& p [[buffer(0)]],device const packed_short4* data [[buffer(1)]],constant Place& m [[buffer(3)]]){
    const short4 raw=short4(data[v]);const float3 q=float3(raw.xyz)/64.;
    const float2 loc=m.at.xy+m.axes.xy*q.x+m.axes.zw*q.z;const float3 eye=float3(loc.x,q.y*m.at.z-p.eye,loc.y);float3 n=float3(0.,1.,0.);float2 at=q.xz;
    if(raw.w){const float t=float(raw.w-1)*.00628318531;const float2 d=float2(cos(t),sin(t)),e=(m.axes.xy*d.x+m.axes.zw*d.y)/m.at.z;n=float3(e.x,0.,e.y);at=float2(q.z+q.x,q.y*1.6);}
    return {projectHull(eye,p),eye,at,q.y,n,q*m.more.y+float3(0.,0.,m.more.z),uint(m.at.w)};
}
half4 wayColour(Way a,float cast,constant Params& p,texture2d<half> noise,texture2d<half> sky,texture2d_array<half> skins,float tread,float near,float dry){
    const uint k=a.style;const bool wall=a.n.y<.5;const bool earth=!wall&&(k==13u||k==20u||k==17u||k==11u||k==9u||k==10u),brick=!wall&&(k==2u||k==14u);
    const float2 fx=dfdx(a.at/5.2),fy=dfdy(a.at/5.2);const float crisp=1.-smoothstep(.016,.06,sqrt(max(dot(fx,fx),dot(fy,fy))));
    float4 s=float4(skins.sample(homeTile,a.at/5.2,wall?7u:earth?11u:brick?10u:9u));const float3 g=float3(noise.sample(tile,a.at/23.).rgb)-.5,m=float3(noise.sample(tile,a.at/6.1+.4).rgb)-.5;
    float3 col=earth?float3(.53,.415,.285):brick?float3(.50,.39,.32):k==15u||k==16u?float3(.52,.50,.45):k==8u||k==5u||k==6u?float3(.62,.565,.47):float3(.50,.465,.40);
    float grass=0.;
    if(earth){
        // 走得多的地方露碎石、发白，两道车辙；没人走的地方长草。高的盖低的，边界跟着石子和草根走
        const float4 stone=float4(skins.sample(homeTile,a.at/4.3+.31,15u)),turf=float4(skins.sample(homeTile,a.at/4.7+.17,14u));
        const float path=smoothstep(.25,.75,tread+.9*m.x+.35*(stone.r-.6));
        // 草从边上稀下去：先是连片，再成丛，最后剩零星几撮，丛间露土。疏密看三层：地块、一两米的丛、巴掌大的撮；草叶取糊一级的，免得抠出锯齿
        const float thick=(1.-tread)*1.05+.80*g.y+.45*m.y-.25*near,tuft=float(skins.sample(homeTile,a.at/4.7+.17,14u,bias(1.6)).r),clump=.95*(float(noise.sample(tile,a.at/3.1+.23).r)-.5)+.70*(float(noise.sample(tile,a.at/1.05+.61).g)-.5)+1.1*(tuft-.62);
        const float edge=thick+clump-.60,soft=max(.10f,1.2f*fwidth(thick+clump));grass=smoothstep(-soft,soft,edge)*(.72+.28*smoothstep(0.,.5,edge));
        s=mix(s,stone,path);col=mix(col,float3(.645,.53,.385)*(1.+.22*g.y),path);
        // 车辙只在路心断断续续有几道，顺着路微微弯
        const float bend=a.at.y+1.6*g.x+.5*m.z,rut=float(noise.sample(tile,float2(a.at.x/57.,bend/7.3)).g)-.5;col*=1.-.20*smoothstep(.10,.30,rut)*smoothstep(.55,.95,tread)*smoothstep(-.05,.25,g.z);
        col*=1.-.16*smoothstep(.08,.30,m.y);                          // 泼过水、踩湿的地方深一些
        s=mix(s,turf,grass);col=mix(col,mix(float3(.235,.255,.118)+float3(.11,.075,.0)*smoothstep(-.1,.3,m.z),float3(.47,.375,.205),dry)*(1.+.5*g.x),grass);
    }
    const float lum=s.r*1.6;col*=mix(1.,lum*mix(1.,lum,.4),.65+.35*crisp)*(1.+float3(.40,.04,-.34)*(s.g-.5))*(1.+.34*g.x+.18*m.x);
    if(!earth)col=mix(col,float3(.36,.30,.215)*(1.+.5*g.x),.75*smoothstep(-.02,.30,g.z+.4*g.y));      // 泥、马粪、碎草
    if(wall){const float wet=1.-smoothstep(.1,1.3,a.height+.6*g.y);col=mix(float3(.52,.48,.41)*lum*(1.+.4*g.x),float3(.17,.19,.13)*(1.+g.x),.8*wet);}
    const float range=length(a.eye.xz)/p.chart.z,cave=mix(1.,smoothstep(.40,1.02,lum),.6*crisp),lee=1.-.58*near*near;const float3 n=normalize(a.n+float3(s.b-.5,0.,s.a-.5)*(wall?0.:1.1*crisp));
    const float3 lit=col*(float3(.37,.465,.545)*(wall?.62:.90)*(1.-.3*cast)*cave*lee+sunlightColor(p)*(wall?.06:.10)*lee+sunlightColor(p)*(.90*saturate(dot(n,sunDir(p)))*(1.-.9*cast))*mix(1.,cave,.4)*(1.-p.overcast));
    return half4(half3(coastAir(sceneLight(lit,p),range,a.height,a.position.xy,p,sky)),1.h);
}
half4 wayColour(Way a,float cast,constant Params& p,texture2d<half> noise,texture2d<half> sky,texture2d_array<half> skins){return wayColour(a,cast,p,noise,sky,skins,.62,0.,0.);}
#define WAY_SKINS texture2d<half> noise [[texture(1)]],texture2d<half> sky [[texture(2)]],texture2d_array<half> skins [[texture(21)]]
fragment half4 pavingF(Way a [[stage_in]],constant Params& p [[buffer(0)]],WAY_SKINS,texture2d<half> roofs [[texture(13)]]){return wayColour(a,townShadow(a.eye,p,roofs),p,noise,sky,skins);}
fragment DistrictPixel wardPavingF(Way a [[stage_in]],constant Params& p [[buffer(0)]],WAY_SKINS,depth2d<float> sun [[texture(7)]]){
    return districtPixel(wayColour(a,wardShade(a.world+float3(0.,.1,0.),float3(0.,1.,0.),p,sun),p,noise,sky,skins),a.world,a.position.xy,p);
}
