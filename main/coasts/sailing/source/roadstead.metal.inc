struct CraftVertex {packed_float3 pos;half2 uv;char4 n;uchar4 col;half4 simplify;};
static_assert(sizeof(CraftVertex)==32,"craft stride");
struct CraftPose {float4 anchor,axis,anim,shape,track,close;};
struct JettyVertex {float4 clip [[position]];half3 tone;float2 range;};
struct CraftView {
    float4 clip [[position]];
    half3 tone;
    float2 range;
    float2 uv;
    half2 relief;
    uint mat [[flat]];
    half seen [[flat]];
};
// 一个点落在哪儿：船自己的坐标、镜头坐标、两种朝向。远近两条路和影子共用
struct CraftSite {float3 rest,flat,eye,normal,tint;float2 far;bool gone;};
inline Lighting vertexLight(texture2d<half> light,float3 eye,constant Params& p){return incidentAt(light,eye,p);}
inline CraftSite craftSite(CraftVertex v,CraftPose boat,float4 d,constant Params& p,bool mirror=false){
    CraftSite o;o.gone=false;
    float3 q=float3(v.pos);
    float3 n=float3(v.n.xyz)/127.;
    uint mat=uint(v.n.w);
    float2 side=boat.axis.xy;
    float2 uv=float2(v.uv);
    float span=boat.anim.w;
    if(boat.track.x<0. && mat>=11 && mat<=13){o={};o.gone=true;return o;}
    if(v.simplify.w==0.h){
        q+=float3(v.simplify.xyz)*boat.shape.w;
    }else if(!mirror){
        float blend=v.simplify.w>1.5h?smoothstep(128.,184.,span):smoothstep(55.,92.,span);
        q+=float3(v.simplify.xyz)*(1.-blend);
    }
    if(mat==7){
        // Pin the luff. Only the trailing edge flies free.
        q.z+=uv.x*.24*sin(p.t*4.22-uv.x*7.+boat.anim.x*27.);
        q.y+=.084*uv.x*boat.anim.y;
    }else if(mat==1){
        // 纹理坐标是米：张开的帆轻轻鼓动，卷起来就不动
        q.z+=.045*boat.anim.y*sin(uv.x*1.1)*sin(uv.y*.9)*saturate(1.-boat.shape.w);
    }else if(mat==11||mat==12){
        // 桨、橹和划船的人：贴图坐标里记的是摆幅和抬多高。桨前后摆，橹左右摆
        if(mat==11)q.x+=uv.x*boat.anim.y;else q.z+=uv.x*boat.anim.y;
        q.y+=uv.y*max(0.,boat.shape.w);
    }
    o.rest=q;o.flat=n;
    float2 tilt=boat.axis.wz;
    float lift=dot(q.xz,tilt);
    q.xz-=q.y*tilt;
    q.y+=lift;
    n.y+=dot(n.xz,tilt);
    n.xz-=n.y*tilt;
    q*=boat.anchor.z;
    q.y+=boat.anchor.w;
    float2 local=boat.anchor.xy+q.x*side+q.z*float2(-side.y,side.x);
    float2 delta=d.xy+float2(dot(local,d.zw),local.x*d.w-local.y*d.z);
    float2 loc=toEye(delta,p)*p.chart.z+p.focus;
    o.eye=float3(loc.x,q.y*p.chart.z-p.eye,loc.y);
    float2 N=n.x*side+n.z*float2(-side.y,side.x);
    N=toEye(float2(dot(N,d.zw),N.x*d.w-N.y*d.z),p);
    o.normal=float3(N.x,n.y,N.y);
    // 同一种船，各条旧得不一样：有的发灰，有的发褐，有的深
    const float fate=fract(boat.anim.x*37.73);
    o.tint=float3(v.col.xyz)*(abs(boat.anim.x)/255.);
    if(mat==0||mat==3||mat==4)o.tint*=mix(float3(.86,.89,.92),float3(1.10,1.03,.95),fate);
    o.far=float2(length(loc)/p.chart.z,q.y);
    return o;
}
// 和近处同一条公式，只是一个点算一次。远处看不清影子，挡住的光按遮挡折算
inline half3 craftTone(CraftVertex v,CraftSite s,constant Params& p,Lighting E,bool mirror){
    const uint mat=uint(v.n.w);const float3 L=sunDir(p),N=s.normal;
    const bool thin=mat==1||mat==7||mat==10||mat==6;
    const float cosine=dot(N,L),face=thin?.25+.55*abs(cosine):saturate(cosine);
    const float ao=float(v.col.a)/255.,up=saturate(.5+.5*N.y);
    const float3 air=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient);
    const float3 blue=mix(float3(.102,.367,.451),float3(.095,.182,.252),E.veil),solar=sunlightColor(p)*float3(1.188,1.105,1.047);
    const float beam=E.sun*face*smoothstep(.12,.80,ao);
    float3 col=illuminate(s.tint,air,blue,up,ao,1.,1.,solar*beam);
    if(mat==0||mat==3||mat==4)col+=float3(.075,.044,.014)*ao*beam*(.35+.65*up);
    return half3(mirror?col:sceneLight(col,p));
}
inline CraftView craftView(CraftVertex v,CraftSite s,CraftPose boat,constant Params& p,texture2d<half> light,bool mirror){
    if(s.gone)return {float4(0,0,0,1),0,0,0,0,0,0};
    uint mat=uint(v.n.w);float2 uv=float2(v.uv);const float3 L=sunDir(p),N=s.normal;float3 eye=s.eye;
    const half3 tone=craftTone(v,s,p,vertexLight(light,eye,p),mirror);
    if(mirror)eye.y=-eye.y-2.*p.eye;
    if(mat==0 || mat==4)uv*=float2(.251,.603);
    if(mat==1)uv*=.11;
    if(mat==3)uv*=float2(1.,.46);
    if(mat==5)uv*=.85;
    return {projectHull(eye,p),tone,s.far,
            uv,half2(dot(L.xz,float2(N.y,-N.x)),L.y)*(1.h-half(p.overcast)),mat,half(boat.track.y)};
}
inline CraftView portCraft(CraftVertex v,CraftPose boat,float4 d,constant Params& p,texture2d<half> light,bool mirror){
    return craftView(v,craftSite(v,boat,d,p,mirror),boat,p,light,mirror);
}
#define CRAFT_NEAR uint vid [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],device const CraftVertex* hull [[buffer(1)]],constant float4& d [[buffer(3)]],device const CraftPose* boats [[buffer(4)]],constant ShadeFrame* frames [[buffer(5)]],texture2d<half> light [[texture(0)]]
#include "harbour_finish.metal.inc"
#define CRAFT_INPUT uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],device const CraftVertex* hull [[buffer(1)]],constant float4& d [[buffer(3)]],device const CraftPose* boats [[buffer(4)]],texture2d<half> light [[texture(0)]]
vertex CraftView coasterV(CRAFT_INPUT){return portCraft(hull[v],boats[id],d,p,light,false);}
vertex JettyVertex coasterMirrorV(CRAFT_INPUT){
    CraftView a=portCraft(hull[v],boats[id],d,p,light,true);
    // Her image goes when she is half lost to sight herself.
    return {a.clip,a.tone,a.seen<.5h?float2(a.range.x,-1.):a.range};
}
#undef CRAFT_INPUT
inline half4 craftColour(CraftView a,constant Params& p,texture2d<half> sky,texture2d_array<half> finish){
    half3 c=a.tone;
    if(a.mat<6){
        half4 tex=finish.sample(tile,a.uv,a.mat);
        half bump=dot(tex.zw-.5h,a.relief);
        half warmth=tex.g-.5h;
        c*=1.6h*tex.r+.52h*bump;
        if(a.mat==0){
            half wet=1.h-smoothstep(.03h,.49h,half(a.range.y)+.16h*warmth);
            c=mix(c,c*half3(.64h,.75h,.81h)+half3(.009h,.027h,.029h),wet);
        }
    }
    return half4(half3(coastAir(float3(c),a.range.x,a.range.y,a.clip.xy,p,sky)),1.h);
}
#define CRAFT_LIGHT CraftView a [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> sky [[texture(2)]],texture2d_array<half> finish [[texture(17)]]
fragment half4 coasterF(CRAFT_LIGHT){return craftColour(a,p,sky,finish);}
// Coming into sight: a share of the samples in each pixel, spread over its neighbours.
struct FarCraft {half4 colour [[color(0)]];uint mask [[sample_mask]];};
fragment FarCraft coasterFarF(CRAFT_LIGHT){
    float grain=fract(52.9829189*fract(dot(a.clip.xy,float2(.06711056,.00583715))));
    uint n=get_num_samples(),mask=0;
    for(uint s=0;s<n;s++)if(float(a.seen)*float(n)>float(s)+grain)mask|=1u<<s;
    if(!mask)discard_fragment();
    return {craftColour(a,p,sky,finish),mask};
}
#undef CRAFT_LIGHT
fragment half4 coasterMirrorF(JettyVertex v [[stage_in]]){
    if(v.range.y<-.1)discard_fragment();
    return half4(v.tone,1.h);
}
// Project the actual chart location through the same spectral origin as the sea.
inline float2 craftLocalToEye(float2 q,float4 d,constant Params& p){
    return toEye(d.xy+float2(dot(q,d.zw),q.x*d.w-q.y*d.z),p)*p.chart.z+p.focus;
}
// Inside the quays of a city with its own scene the water lies as quiet as that scene draws it.
inline float berthCalm(float2 q,float4 d,constant Params& p,texture2d<half> tide){
    if(p.chart.w<1.5)return 1.;
#ifdef PLAIN_SEA      // 骁龙 8s 四代、8 至尊（Adreno 825、830）：走到下面读海深的这条岔路就掉线，读哪张图都一样，回回出不了里斯本、进不了休达（内测 某位玩家）。给个定数：港里水面多半是这么静
    return .3;
#endif
    float2 at=craftLocalToEye(q,d,p)/p.chart.z+p.chart.xy,uv=(at+float2(512.25,.25))/float2(1024.,512.);
    if(any(uv<0.) || any(uv>=1.))return 1.;
    return mix(1.f,.098+.902*smoothstep(7.,26.,float(tide.sample(lin,uv,level(0)).r)),quayCoverage(at,p));
}
inline float berthLevel(float2 q,float4 d,constant Params& p,texture2d_array<half> dis){
    return seaSample(p,p.cam+craftLocalToEye(q,d,p),dis)/p.chart.z;
}
kernel void floatHarbour(constant Params& p [[buffer(0)]],constant CraftPose *inbound [[buffer(1)]],
              device CraftPose *outbound [[buffer(2)]],device const uchar* bodies [[buffer(4)]],constant float4& d [[buffer(3)]],
              texture2d_array<half> dis [[texture(0)]],texture2d<half> tide [[texture(1)]],uint i [[thread_position_in_grid]]){
    CraftPose a=inbound[i];
    float calm=berthCalm(a.anchor.xy,d,p,tide),heel=a.axis.z;      // heel：被我们顶了一下，正晃着
    if(a.anim.z>.5){
        uint slot=uint(a.anim.z)-1;
        device const Pose& q=*reinterpret_cast<device const Pose*>(bodies+256*slot);
        a.axis.zw=clamp(ROCK*q.response.zy,float2(-.235,-.18),float2(.235,.18));
        a.anchor.w=q.response.x/p.chart.z;
        a.anim.z=saturate(.22+q.slam+.55*q.encounter.x+.27*q.ripple);
    }else{
    float2 q=a.anchor.xy,t=a.axis.xy;
    float x=max(1.,a.shape.x*.71),z=max(.7,a.shape.y*.82);
    float2 right=float2(-t.y,t.x);
    float bow=berthLevel(q+x*t,d,p,dis),stern=berthLevel(q-x*t,d,p,dis);
    float star=berthLevel(q+z*right,d,p,dis),port=berthLevel(q-z*right,d,p,dis);
    float mid=berthLevel(q,d,p,dis);
    float pitch=clamp((bow-stern)*.42/x,-.104,.104);
    float roll=clamp((star-port)*.37/z,-.14,.14);
    a.axis.zw=float2(roll,pitch);
    a.anchor.w=mid*.32+.17*(bow+stern+star+port);
    // Smoothed entry response of the forward shoulder.
    a.anim.z=clamp(.5+1.1*(bow-a.anchor.w-pitch*x),0.,1.);
    }
    a.axis.zw*=calm;a.anchor.w*=calm;a.axis.z+=heel;
    // One continuous stroke per pose, with a dry recovery. Stationary
    // tenders rest their oars. Both passes use exactly the same clock.
    float beat=6.283185*a.anim.y+p.t*4.6;
    float row=saturate(a.shape.z*.65);
    if(a.shape.w<0.){
        a.anim.y=sin(beat)*row;
        a.shape.w=max(0.,cos(beat))*row;
    }else a.anim.y=sin(.61*beat)*(.96-.83*a.shape.w);
    outbound[i]=a;
}
struct BoatWash {float4 position [[position]];float2 uv;float2 foam;float2 site;};
vertex BoatWash tenderWashV(uint v [[vertex_id]],constant uint* indices [[buffer(6)]],constant Params& p [[buffer(0)]],
    constant float4& d [[buffer(3)]],device const CraftPose* boats [[buffer(4)]],texture2d<half> water [[texture(1)]],texture2d_array<half> dis [[texture(0)]],texture2d<half> tide [[texture(2)]]){
    uint id=indices[1u+v/96u],run=v%96u;
    CraftPose a=boats[id];
    float2 centre=a.anchor.xy,axis=a.axis.xy;
    float hand=run<48?-1.:1.;
    float2 st=cardCorner(v);
    float u=(float((run/6)%8)+st.x)/8.;
    float2 q;
    float speed=saturate(a.shape.z*.44);
    float power;
    {
        float along=1.04-2.04*u;
        float fullness=along<0. && a.shape.y>1.05?.43:.08;
        float side=a.shape.y*max(.0,.843-(.843-fullness)*pow(min(1.,abs(along)*1.071),2.42));
        q=centre+axis*a.shape.x*along+hand*float2(-axis.y,axis.x)*
            (side+(st.y-.28)*(.94+.83*speed+.56*a.shape.y));
        power=(.065+.13*p.rough+.29*speed)*(.68+.64*a.anim.z);
        power*=.77+.38*smoothstep(.36,1.43,a.shape.y);
        // 近处停着的船另有拍浪，这条匀匀的沫线让开
        power*=1.-smoothstep(80.,150.,a.anim.w)*(1.-smoothstep(.5,2.2,a.shape.z));
    }
    float2 eye=craftLocalToEye(q,d,p);
    float2 grid=onSheet((eye-p.focus)/p.scale,p);
    float lift=sampleTrail(water,grid).x*sheetEdge(grid);
    float y=seaSample(p,p.cam+eye,dis)*berthCalm(centre,d,p,tide)+.027*p.chart.z+lift*p.scale;
    float4 clip=projectHull(float3(eye.x,y-p.eye,eye.y),p);
    return {clip,float2(u,st.y),float2(power*a.track.w,-1.),
            q+float2(.43,-.23)*p.t};
}
fragment half4 tenderWashF(BoatWash a [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> noise [[texture(1)]]){
    float2 n=float2(noise.sample(tile,a.site*.19).rg);
    float u=a.uv.x,r=a.uv.y;

    float2 micro=float2(noise.sample(tile,a.site*.77-.19*p.t).rg);
    float breakup=(micro.x-.5)*.146+(n.x-.5)*.29;
    float edge=.391+.046*sin(u*17.);
    float lobe=1.-smoothstep(.022,.258,abs(r-edge+breakup));
    float fringe=1.-smoothstep(.013,.11,abs(r-edge-.195+breakup*.78));
    float bubbles=smoothstep(.285,.825,.59*n.y+.72*micro.y);
    float alpha=a.foam.x*(lobe*(.168+.85*bubbles)+fringe*bubbles*.45);
    float taper=(smoothstep(.0,.101,u)*(1.-smoothstep(.887,1.,u)));
    alpha*=.409+.82*(1.-smoothstep(.14,.59,u));
    float shade=.61*(1.-smoothstep(.23,.68,r));
    float border=smoothstep(0.,.16,r)*(1.-smoothstep(.826,1.,r));
    alpha*=border*taper;
    shade*=taper*border*(min(1.,a.foam.x*4.1));
    float3 tint=mix(float3(.028,.105,.116),float3(.77,.94,.95),saturate(alpha/(alpha+shade+.0001)));
    return half4(half3(sceneLight(tint,p)),half(saturate(alpha+shade)));
}
// 停着的船、立在水里的炮台：浪迎面撞上板子，水贴着它抬起来，碎一点沫，再落下去。
// 和玩家那艘船是同一条算式（海战线 surf86.metal.inc 的 lap104），水流取自同一片海，所以迎浪的一侧才有，
// 一阵一阵、一段一段，邻船不会同步。船走起来就退场，让给她自己的浪。
struct Lap {float4 position [[position]];float3 eye;float2 along;float off,rise,white,show;half3 light;};
inline float2 sideLap(float meet,float climb,float x,float side,float off,float clock,texture2d<half> noise){
    float push=max(0.,meet+.55*max(0.,climb));push*=1.-smoothstep(1.1,2.4,push);
    if(push<=0.)return 0.;
    const float3 a=float3(noise.sample(tile,float2(x*.023+side*(.37+.011*clock),.041*clock+side*.19),level(1)).xyz),
                 b=float3(noise.sample(tile,float2(x*.082-side*(.23+.035*clock),.097*clock+.41),level(0)).xyz);
    const float tongue=smoothstep(.22,.76,.55*a.x+.45*b.y);
    float rise=.78*push*(.40+1.15*tongue);rise/=1.+rise/.65;
    const float white=smoothstep(.06,.25,rise)*smoothstep(.41,.68,.45*a.y+.55*b.x+.55*rise);
    return float2(rise,white);
}
vertex Lap harbourLapV(uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],constant float4& d [[buffer(3)]],device const CraftPose* boats [[buffer(4)]],
    constant float2* rims [[buffer(5)]],constant uint* list [[buffer(6)]],texture2d_array<half> dis [[texture(0)]],texture2d<half> water [[texture(1)]],texture2d<half> tide [[texture(2)]],
    texture2d<half> noise [[texture(3)]],texture2d<half> light [[texture(4)]]){
    const CraftPose a=boats[list[1+id]];const uint cell=v/6,ring=cell/64;const float2 st=cardCorner(v);const uint i=(cell%64+uint(st.x>.5))%64;
    constant float2* line=rims+64*uint(a.close.w);
    const float2 here=line[i],run=line[(i+1)%64]-line[(i+63)%64];const float2 out=normalize(float2(run.y,-run.x)+float2(1e-5,0.));
    constexpr float stops[5]={-.22,.06,.42,1.05,2.2};
    const float reach=stops[ring+uint(st.y>.5)];                        // 离船板几米
    const float2 q=here+out*(reach/a.anchor.z),side=a.axis.xy;
    const float2 site=a.anchor.xy+a.anchor.z*(q.x*side+q.y*float2(-side.y,side.x)),turned=out.x*side+out.y*float2(-side.y,side.x);
    const float2 eye=craftLocalToEye(site,d,p),face=toEye(float2(dot(turned,d.zw),turned.x*d.w-turned.y*d.z),p);
    // 板子跟前的水：往哪边流，升得多快
    const float2 at=p.cam+craftLocalToEye(a.anchor.xy+a.anchor.z*(here.x*side+here.y*float2(-side.y,side.x)),d,p);
    const float4 swell=float4(dis.sample(tile,spectralUV(at,0,p),0,level(0))),chop=float4(dis.sample(tile,spectralUV(at,1,p),1,level(0)));
    const float2 mid=p.cam+craftLocalToEye(a.anchor.xy,d,p);const bool wall=a.close.z>.5;
    const float ride=wall?0.:.8*(float(dis.sample(tile,spectralUV(mid,0,p),0,level(0)).w)+.5*float(dis.sample(tile,spectralUV(mid,1,p),1,level(0)).w));
    const float2 flow=seaBasis(1.2*swell.y*float2(.514,-.858)+2.7*chop.y*p.windWaves.xy,p.world.zw)*.82;
    const float calm=wall?1.:berthCalm(a.anchor.xy,d,p,tide),size=p.scale;
    const float still=1.-smoothstep(.7,3.2,a.shape.z/.699),seed=fract(a.anim.x*37.73)*61.;
    float2 lap=sideLap(calm*dot(face,-flow)/size,calm*((swell.w+chop.w)*.82-ride)/size,(here.x+here.y*.6)/.699+seed,here.y>0.?1.:-1.,0.,p.t+seed,noise)*(wall?1.:still);
    // 小艇船舷低，水不会漫过去
    const float room=wall?.9:max(.10,.42*a.shape.y);lap.x/=1.+lap.x*.699/room;lap.y*=mix(.40,.92,smoothstep(.15,.95,room));
    const float off=max(0.,reach)/.699,lift=lap.x*size*exp(-off*off/1.5);
    const float2 grid=onSheet((eye-p.focus)/p.scale,p);
    const float y=seaSample(p,p.cam+eye,dis)*calm+(.045+.022*float(ring))*p.chart.z+lift+sampleTrail(water,grid).x*sheetEdge(grid)*p.scale;
    Lap o;o.eye=float3(eye.x,y-p.eye,eye.y);o.position=projectHull(o.eye,p);o.along=site+float2(.21,-.13)*p.t;o.off=off;o.rise=lap.x;o.white=lap.y*exp(-1.9*(off-.22)*(off-.22));
    o.show=smoothstep(80.,150.,a.anim.w)*a.track.w*(1.-smoothstep(1.4,3.1,off));
    const Lighting E=incidentAt(light,o.eye,p);o.light=half3(E.sun,E.ambient,E.veil);return o;
}
fragment half4 harbourLapF(Lap a [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> noise [[texture(1)]]){
    if(a.show<.01)discard_fragment();
    Lighting E={float(a.light.x),float(a.light.y),float(a.light.z)};
    // 泡沫和大船边上同一种网（foam86.inc）：新沫一团实的，散开了成网，再散成几根线
    const float2 at=a.along/.699;const float px=a.eye.z/(p.scale*focal*min(1260.f,p.height)),lod=log2(max(px,.001f)*512.);
    const float3 wide=float3(noise.sample(tile,at*.026,level(lod-5.2)).xyz);float2 bent=at+1.9*(wide.xy-.5);
    const float3 mid=float3(noise.sample(tile,bent*.071+.31,level(lod-3.8)).xyz);bent+=1.1*(mid.xy-.5);
    const float3 fine=float3(noise.sample(tile,bent*.213+.67,level(lod-2.2)).xyz),pore=float3(noise.sample(tile,bent*.59+.11,level(lod-.76)).xyz);
    const float near=exp(-1.6*a.off),up=a.rise*exp(-a.off*a.off/1.5),patch=.55*wide.x+.45*mid.y;
    // 一段一段的，离船板有远有近
    const float gone=a.off-.15-.8*mid.x;float foam=saturate(a.white*(.30+.85*exp(-3.*gone*gone))+.10*near*smoothstep(.03,.2,a.rise));foam*=mix(mix(.25,1.25,smoothstep(.32,.62,patch)),1.,smoothstep(.7,1.,foam));
    const float grain=.62*(wide.x-.5)+.80*(mid.y-.5)+.60*(fine.x-.5),mass=smoothstep(.62,1.14,foam+1.15*grain+.36*(pore.x-.5)),skin=.055+.24*foam;
    const float net=1.-smoothstep(.35*skin,skin,mid.z+.07*(fine.x-.5)),mesh=1.-smoothstep(.40*skin,1.15*skin,fine.z+.10*(pore.x-.5));
    const float lace=saturate(net*(.45+.55*fine.y)+.62*mesh*smoothstep(-.20,.24,grain))*smoothstep(.05,.38,foam+.34*grain);
    const float cover=saturate(mass*(.70+.34*fine.y)+(1.-mass)*.72*lace)*smoothstep(.02,.10,foam);
    const float body=saturate(3.4*up)*.62*near,shade=.40*near;
    const float3 deep=float3(.018,.075,.085)*(.55+.45*E.ambient),green=float3(.045,.215,.215)*(.45+.4*E.ambient+.35*E.sun);
    float3 c=mix(deep,green,saturate(4.*up));float alpha=max(body,shade);
    c=mix(c,whiteWater(E,saturate(.45+.5*(fine.x-.5)),.4+.5*foam)*(.55+.35*pore.y+.2*mid.x),cover);alpha=mix(alpha,.88,cover);
    return half4(half3(sceneLight(c,p)),half(saturate(alpha)*a.show));
}
