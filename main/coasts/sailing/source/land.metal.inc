#include "sites.h"
#include "../../../play/landmark/ground.h"
// 名胜跟前的通用山坡压低，让后面那座露出来
constant float4 hushes[HUSHES]={HUSH_LIST};
float hushed(float2 at){float k=1.;for(int i=0;i<HUSHES;i++){const float2 v=abs(at/96.-hushes[i].xy);const float r=hushes[i].z;if(max(v.x,v.y)<r)k=min(k,mix(fract(hushes[i].w),1.f,smoothstep(.62*r,r,length(v))));}return k;}
constant float4 flats[FLATS]={FLAT_LIST};
// 低平沙地占几成，见 ground.h
float flatLand(float2 at){float k=0.;for(int i=0;i<FLATS;i++)k=max(k,1.-smoothstep(.66,1.,length((at/96.-flats[i].xy)/flats[i].zw)));return k;}
float idleLand(float2 at){float k=0.;for(int i=0;i<FLATS;i++)k=max(k,1.-smoothstep(1.35,1.6,length((at/96.-flats[i].xy)/flats[i].zw)));return k;}      // 再往外一圈：坡照旧，只是没有田、没有农庄
bool unwooded(float2 at){for(int i=0;i<HUSHES;i++)if(hushes[i].w>=1.&&length(at/96.-hushes[i].xy)<.72*hushes[i].z)return true;return flatLand(at)>.3;}      // 名胜自己的地皮上不长野树
// ---------- 运河：往下切出来的沟 ----------
constant float4 canals[CANALS]={CANAL_LIST};
// 离哪条运河多远：x 顺着沟、中点是 0，y 横着，z 挖到几成，w 半长（正负见下）。不在跟前 z 是 0。全是海图上的单位
float4 canalAt(float2 at,constant Params& p){
    for(int i=0;i<CANALS;i++)if(p.canal[i]>0.){const float2 q=at-canals[i].xy*96.;const float2 u=canals[i].w>.5?q.yx:q;if(abs(u.x)<canals[i].z*96.+80.&&abs(u.y)<300.)return float4(u,p.canal[i],canals[i].w>.5?-canals[i].z*96.:canals[i].z*96.);}      // w 是负的：两边都是地
    return float4(0.);
}
constant float CanalFloor=1.1,CanalPath=8.6,CanalHalf=38.,CanalYard=7.4;      // 沟底、岸上那条路、沟底半宽、两头工地的高低：模型（make/canal.py）照这几个数摆
inline float canalSteps(float h){const float k=h/6.5,f=floor(k);return (f+smoothstep(.50,.94,k-f))*6.5;}      // 边坡一层层台阶
// 地面切成什么样。a.x 顺沟，a.y 横着；y 原来多高；rough 起伏
float canalCut(float4 a,float y,float2 rough){
    const float g=a.z,L=abs(a.w),u=abs(a.x),v=abs(a.y),w=a.w<0.?v:-sign(a.x)*a.y;const bool dry=a.w<0.,mole=v<(dry?104.:57.)&&u>L-265.&&u<L-14.;if(g<=0.||(y<-5.5&&!mole))return y;      // w：朝有地那一侧多远
    const float edge=v+5.*rough.x+3.*rough.y;
    // 两头的工地：头一批活，平出一块
    const float yard=smoothstep(0.,.10,g)*smoothstep(L-250.,L-205.,u)*(1.-smoothstep(L-34.,L-12.,u))*smoothstep(-60.,-57.,w);
    if(mole)y=mix(y,max(y,CanalYard),smoothstep(0.,.05,g)*(dry?(1.-smoothstep(84.,104.,v))*smoothstep(L-265.,L-235.,u):step(w,30.))*(1.-smoothstep(L-22.,L-14.,u)));      // 靠海一侧填出石堤；两边都是低沙地的，整片垫平
    y=mix(y,min(y,CanalYard+.35*rough.x+max(0.f,edge-92.)*.85),yard);
    // 挖出来的土堆在两侧，工棚外头一溜，越挖越高
    const float heap=smoothstep(.04,.30,g)*smoothstep(L-300.,L-230.,u)*(1.-smoothstep(L-60.,L-36.,u))*smoothstep(88.,100.,w)*(1.-smoothstep(112.,132.,w));
    if(heap>0.)y=max(y,CanalYard+heap*(4.+9.*smoothstep(.15,.6,g))*saturate(.55+.45*sin(.071*u+2.3*rough.x)+.35*sin(.163*u+1.)+.8*rough.y));
    // 沟：从两头往中间，前头是一级级台阶的工作面
    const float reach=L*(1.-smoothstep(.16,.66,g))-6.,face=max(0.f,reach-u+7.*rough.y)*.62;
    const float side=max(0.f,edge-CanalHalf-(g>.62?16.:0.))*1.05,deep=max(face,side);
    if(g>.16&&u<L-44.){const float work=1.-smoothstep(.62,.9,g);const float floor_=CanalFloor+.30*rough.x+.22*rough.y+work*(2.6*max(0.f,rough.y+.9*rough.x*sin(.09*a.x)-.06)+.9*max(0.f,sin(.13*a.x+4.*rough.x)*sin(.17*a.y+2.*rough.y)-.45));const float cut=floor_+canalSteps(max(0.f,deep-1.5))+.8*rough.x*step(1.5,deep);y=min(y,cut);}
    if(g>.62){                                                     // 贯通以后：两边砌石壁，壁顶一条路
        const float wall=step(CanalHalf,v)*(1.-smoothstep(CanalHalf+15.,CanalHalf+19.,edge));if(u<L-30.)y=mix(y,CanalPath,wall);}
    if(g>.95&&v<CanalHalf+2.){                                     // 开坝：口上那截土先挖下去，水再从两头往中间灌
        const float shut=L-50.;if(u>shut)y=mix(y,-6.,smoothstep(.95,1.,g));else if(g>1.){const float front=shut*(1.-1.2*(g-1.));y=mix(y,-6.,smoothstep(front-45.,front+8.,u+6.*rough.x));}}
    return y;
}
// 通了水的运河：这一点有几分是深水航道。水面的深浅、岸边的浪照没挖的海图算，河道里要换成这个；出了口往外散开，和外海接上。d 离岸多远：口外两边近岸的地方留着原来的浅滩。
// y 是口外散开的那一片：海图上是地、其实已经挖低淹了水的，至少按浅水画
float2 canalDeep(float2 at,float d,constant Params& p){
    const float4 a=canalAt(at,p);if(a.z<=.95)return float2(0.);const float u=abs(a.x)-abs(a.w),v=abs(a.y),out=max(0.f,u+30.),near=1.-smoothstep(CanalHalf-10.,CanalHalf+2.,v);
    const float all=smoothstep(.95,1.,a.z)*(1.-smoothstep(-20.,75.,u))*(1.-smoothstep(CanalHalf+2.+.5*out,CanalHalf+8.+1.2*out,v));
    return all*float2(mix(1.,max(near,smoothstep(4.,26.,d)),smoothstep(-24.,-8.,u)),1.-smoothstep(CanalHalf+5.,CanalHalf+13.,v));}
bool canalGround(float2 at,constant Params& p){const float4 a=canalAt(at,p);return a.z>0.&&abs(a.y)<(a.z>.16?150.:104.)&&abs(a.x)>(a.z>.16?0.:abs(a.w)-250.);}      // 工地上不长树、不堆石头、不开田
// Intermediate coast in the same projection as the player and the city.
float districtFootprint(float2 at){
    float spread=max(0.f,at.y-205.)*.49;
    return (1.-smoothstep(139.+spread,193.+spread,abs(at.x)))*(1.-smoothstep(425.,537.,at.y));
}
float districtWeight(float2 at,constant Params& p){return p.worldWeight*districtFootprint(at);}
float lowerEdge(float3 at,constant Params& p){
    // Keep the buildings rigid as their coverage changes with range.
    return at.y-2.6*(1.-districtFootprint(at.xz));
}
struct DistrictPixel { half4 color [[color(0)]];uint mask [[sample_mask]]; };
DistrictPixel districtPixel(half4 c,float3 at,float2 screen,constant Params& p){
    float skyline=smoothstep(4.,41.,at.y);
    float transmission=mix(p.cityVisible*p.cityVisible,sqrt(p.cityVisible),.24+.76*skyline);
    float amount=districtFootprint(at.xz);
    if(amount*transmission>=.999)return {c,0xffffffffu};
    // A far district comes out of the haze: half of the change is colour, so
    // the coverage never has to draw a dark house as dots on a pale sky.
    float seen=sqrt(smoothstep(.03,.96,transmission));
    c.xyz=mix(half3(shoulder(mist(p)*float3(.93,.955,.975))),c.xyz,half(seen));
    float seed=fract(52.982*fract(dot(floor(screen),float2(.06711056,.00583715))));
    float a=smoothstep(.043,.93,amount)*seen;
    uint n=uint(4.*a+seed);
    uint mask=(1u<<n)-1u;
    if(p.rasterCount<2.)mask=a>seed?1u:0u;
    return {c,mask};
}
// Anchor the low ground around each district in world space, including
// while turning between two ports or waiting for their meshes to upload.
// Halfway between two ports the grid has points exactly as far from both. Which one they
// follow must not hang on the last bit of her position: the first keeps them (TIE).
constant float TIE=40.;
float2 waterfront(float2 direction,constant Params& p){
    float2 nearest=float2(1200.);
    float best=550.*550.;
    for(int i=0;i<4;i++){
        float2 offset=direction-p.sites[i].xy;
        float d=dot(offset,offset);
        if(d<best-(best<550.*550.?TIE:0.)){
            float2 axis=p.coastAxes[i];
            nearest=float2(dot(offset,axis),104.+offset.x*axis.y-offset.y*axis.x);
            best=d;
        }
    }
    return nearest;
}
#include "hinterland.metal.inc"

float bankMask(float2 a){
    return smoothstep(45.,130.,a.y)*(1.-smoothstep(125.,206.,abs(a.x)))*(1.-smoothstep(178.,256.,a.y));
}
// Offset in world units; the inner navigable envelope (14 units)
 // remains fixed. Coastline, wash, rocks and trees sample this same field.
float2 originalShore(float2 at,float2 direction,constant Params& p,texture2d<half> chart,texture2d<half> local){
    float2 info=float2(chart.sample(tile,(at/96.+.5)/float2(2500,1250),level(0)).xy);
    float d=info.x*96.;
    for(int i=0;i<4;i++){
        float2 xy=direction-p.sites[i].xy;
        if(max(abs(xy.x),abs(xy.y))<253.){
            d=float(local.sample(lin,(xy*.5+p.sites[i].zw)/float2(local.get_width(),local.get_height()),level(0)).r);break;
        }
    }
    return float2(d,info.y*hushed(at));
}
float quayCoverage(float2 local,constant Params& p){
    return p.worldWeight*smoothstep(18.,73.,local.y)*(1.-smoothstep(129.,201.,abs(local.x)))*(1.-smoothstep(154.,212.,local.y));
}
float2 coastField(float2 at,float2 direction,constant Params& p,
    texture2d<half> chart,texture2d<half> local,texture2d<half> noise,texture2d<half> types){
    float2 info=originalShore(at,direction,p,chart,local);
    float d=info.x;
    float original=d;
    if(d<14. && d> -117.){
        float2 q=at/491.;
        float2 broad=float2(noise.sample(tile,q,level(1.)).rg)-.46;
        float2 fine=float2(noise.sample(tile,q*3.43,level(.6)).rg)-.46;
        float bank=1.-bankMask(waterfront(direction,p));
        float carve=clamp(2.15+23.*broad.x-12.*broad.y+5.8*fine.x+3.8*fine.y,-2.9,12.);
        float4 f=banksAt(at,p,types);
        float soft=softShore(f);
        float crescent=sin(.043*at.x+.036*at.y+1.63*broad.x);
        float inlet=soft*(11.6+7.55*crescent+13.7*broad.y+5.8*fine.x);
        float spur=f.w*(7.6+4.7*crescent+5.9*fine.x);
        // Widen bays by cutting land. Taper spurs to zero before
        // reaching the 14-unit navigation margin, including at high tide.
        // A pocket cut behind a ridge leaves space for a detached reef.
        float pocket=f.w*smoothstep(-.52,.77,-crescent+3.1*broad.y);
        float4 zone=coastRegion(at);
        float pocketDepth=18.+9.*zone.x;
        float cut=mix(carve,carve*.36,soft)+inlet-spur+pocketDepth*pocket;
        // Broad inlets and tilted points break the original square tile
        // margins. Only cut inland, taper against the protected fairway.
        float2 longWave=float2(noise.sample(tile,at/2050.,level(1.3)).rg)-.46;
        float basin=smoothstep(-.085,.247,longWave.x+.77*longWave.y+.51*broad.y);
        float broadCut=(23.+15.*soft)*basin*(1.-.85*f.w);
        float channel=1.-smoothstep(.0,.16,abs(longWave.x+.61*broad.y-.34*fine.y));
        float erosion=broadCut+channel*12.*basin;
        float guard=1.-smoothstep(200.,415.,length(waterfront(direction,p)-float2(0.,104.)));
        float2 shelves=shoalBands(strataFrame(at,zone));
        float resistant=(1.-soft)*(.66+.34*smoothstep(-.16,.18,broad.y));
        // Retreat the weaker seams inland. The original sailing margin
        // cannot be narrowed by any of these cuts.
        float cutback=(1.-shelves.x)*(.45+.55*shelves.y);
        cut+=erosion*(1.-guard)+resistant*cutback*(1.-guard)*dot(zone,float4(16.,13.,9.,6.));
        d+=bank*smoothstep(-117.,-44.,d)*(1.-smoothstep(.0,13.8,d))*clamp(cut,-10.4,53.);
    }
    if(p.numTowns)d=bankDistance(direction,original,d,p);
    return float2(d,info.y);
}
float2 reliefAt(float2 at,float2 direction,float2 rel,constant Params& p,
    texture2d<half> chart,texture2d<half> local,texture2d<half> noise,texture2d<half> types){
    float2 info=coastField(at,direction,p,chart,local,noise,types);
    float d=info.x;
    if(d>13.){const float4 cut=canalAt(at,p);return float2(cut.z>0.?canalCut(cut,-6.,float2(0.)):-6.,d);}
    float2 q=at/493.;
    float3 mass=float3(noise.sample(tile,q*.584,level(.1)).rgb)-.46;
    float3 joint=float3(noise.sample(tile,q*2.57,level(1.84)).xyz)-.43;
    float2 grain=float2(noise.sample(tile,q*6.52,level(2.36)).xy)-.45;
    float spine=1.-saturate(abs(mass.y+.43*joint.x)*3.8);
    float ridge=clamp(1.07+1.72*mass.x+.76*mass.y+.43*spine+.38*joint.x,.38,1.87);
    float4 region=coastRegion(at);
    float peak=(info.y+3.)*mix(1.,ridge,.63)*.602*(1.+dot(region,float4(.59,-.09,.32,.14)));
    float rock=smoothstep(-.16,.22,mass.x+.78*mass.y+joint.y*.51);
    float bench=clamp(1.2+(1.8+.211*info.y)*rock+4.4*joint.x+1.92*grain.x,.4,12.);
    bench*=1.+dot(region,float4(.38,.16,-.16,-.44));
    float foot=clamp(.06-d*.39,-6.,1.5);
    float ridgeStart=smoothstep(-1.,108.+32.*mass.y+.77*max(0.f,info.y-24.),-d);
    float massif=smoothstep(35.,89.,info.y);
    float spur=.5+.5*cos(.036*at.x-.024*at.y+4.3*mass.y+1.78*joint.x);
    float ravine=1.-smoothstep(.03,.35,abs(mass.z+.52*joint.y+.23*grain.x));
    float flank=mix(1.,.84+.156*spur-.146*ravine,massif);
    float y=foot+smoothstep(.05,23.-rock*12.,-d)*bench+ridgeStart*peak*flank;
    y+=massif*smoothstep(14.,98.,-d)*(4.2*spur+4.7*mass.x);
    // A lower apron gives the highland room to rise from the sea.
    float rampLimit=12.+.285*max(0.f,-d)+4.71*mass.x+2.1*joint.y+2.1*spur;
    y=mix(y,min(y,rampLimit),smoothstep(12.,28.,y)*.87);
    y+=smoothstep(.6,9.,-d)*(1.53*joint.z+1.39*grain.y+.52*sin(.166*at.x+.283*at.y+2.1*joint.x));
    // A drainage divide survives several grid rings. Keep the high crest
    // and the spur below it on a common axis and taper to the old shoreline.
    if(d< -2.){
        float2 folds=float2(noise.sample(tile,(at+37.*mass.xy)/1135.,level(1.15)).rg)-.46;
        float cleft=abs(folds.x+.67*folds.y+.31*mass.y+.087*joint.x);
        float crest=1.-smoothstep(.012,.245,cleft);
        float spurLine=1.-smoothstep(.018,.194,abs(mass.x-.47*folds.y+.28*joint.x));
        float escarpment=smoothstep(.19,.89,rock)*(.67+.33*region.y);
        float footRise=smoothstep(2.,28.,-d);
        float width=smoothstep(16.,164.,-d);
        float relief=smoothstep(8.,59.,info.y);
        float multiply=.82+.43*region.x+.19*region.z+.25*region.y;
        float fold=(.29*crest-.14+.29*folds.y+.17*mass.x)*width;
        float delta=fold*min(y,94.)+footRise*(1.48+3.89*relief)*(spurLine-.52+joint.y);
        float stepHeight=smoothstep(.21,.73,spurLine+.71*joint.y);
        delta+=escarpment*footRise*(3.6*stepHeight-1.9)*(1.-width);
        y=max(.32*footRise,y+multiply*delta*(.37+.63*relief));
    }
    // Weathered shelves and gullies only inland of the fixed waterline.
    if(d<-.16 && d> -64.){
        float apron=smoothstep(.16,6.2,-d)*(1.-smoothstep(23.,64.,-d));
        float strat=y+dot(at,float2(.139,-.082))+.58*joint.y;
        float planes=sin(strat*1.28+.77*sin(.16*strat))+.36*sin(strat*2.56);
        float recess=1.-smoothstep(.023,.26,abs(fract(dot(at,float2(.037,.048))+.37*mass.x+.095*joint.x)-.5));
        float exposure=apron*(.49+.52*rock)*(1.-bankMask(waterfront(direction,p)));
        // Saw-cut joints split the brow into buttresses. Slumped fans
        // build up at their feet, leaving the waterline intact.
        float2 axis=strataFrame(at,region);
        float fracture=abs(fract(axis.x*.034+.38*mass.y+.16*joint.x+.011*y)-.5);
        float notch=1.-smoothstep(.004,.134,fracture);
        float block=smoothstep(.064,.302,fracture+.17*grain.x);
        float face=smoothstep(3.,17.,-d)*(1.-smoothstep(23.,53.,-d));
        float bedrock=1.-softShore(banksAt(at,p,types));
        float footfall=smoothstep(.3,3.,-d)*(1.-smoothstep(6.,12.,-d));
        float loss=(notch*(3.48+3.*rock)-block*1.76)*face;
        float deposit=footfall*(1.37+1.14*joint.y)*notch;
        y+=exposure*(.19*planes+.71*joint.y-recess*(1.13+.87*rock)+.44+bedrock*(deposit-loss));
    }
    if(d<9. && d> -86.){
        float4 kind=banksAt(at,p,types);
        float soft=softShore(kind);
        float shore=smoothstep(-86.,-37.,d)*(1.-smoothstep(.0,9.,d));
        float ramp=dot(kind.xyz,float3(.104,.174,.038))/max(.001f,soft);
        float inside=max(0.f,-d);
        float shelf=.041+inside*ramp+min(0.f,-d)*.216;
        float ripples=sin(.157*at.x-.108*at.y+1.7*joint.x)+.49*sin(.235*at.y+2.7*grain.x);
        shelf+=smoothstep(.1,7.,inside)*(.169*ripples+.54*grain.y+.88*joint.y);
        // Dune swales run behind a bare intertidal face.
        float lee=smoothstep(7.,29.,inside)*kind.x;
        float dune=.51+.49*sin(.244*inside+.042*at.x-.054*at.y+3.*mass.y+1.42*joint.y);
        shelf+=lee*(.62+.34*ripples+1.62*dune*dune*(.93+1.12*mass.x));
        float runnel=sin(.135*at.x+.058*at.y+.174*inside+5.4*mass.y);
        // The low tidal plain carries an incised trunk and smaller creeks.
        // Excavate inland only. A smooth taper keeps the berth apron intact.
        if(kind.z>.01 && inside>1.){
            float2 drainage=at/248.+mass.xy*.071;
            float2 stream=float2(noise.sample(tile,drainage,level(1.54)).rg)-.46;
            float creek=1.-smoothstep(.025,.099,abs(stream.r+.54*stream.g+.054*runnel));
            float fork=1.-smoothstep(.012,.047,abs(stream.g-.61*stream.r+.12*mass.x));
            creek=max(creek,.81*fork*(1.-smoothstep(16.,60.,inside)));
            float cut=kind.z*smoothstep(1.,8.,inside);
            shelf-=cut*(.89*(1.-smoothstep(.12,.62,abs(runnel)))+creek*(1.32+.037*inside));
            shelf+=cut*.56*smoothstep(.19,.45,stream.g+.22*joint.y);
    
        }
        float ridge=kind.w*smoothstep(.12,11.,inside)*(4.52+6.3*mass.x+3.88*grain.y+.92*ripples);
        y=mix(y+shore*ridge,shelf,soft*shore);
    }
    if(d<-.12 && d> -320. && y>.0 && dot(region,float4(1.))>.001){
        float inside=-d;
        float4 kind=banksAt(at,p,types);
        float edge=smoothstep(.12,12.,inside)*(1.-smoothstep(69.,145.,inside));
        float hard=(1.-softShore(kind))*(1.-bankMask(waterfront(direction,p)));
        float2 s=strataFrame(at,region);
        float2 seams=shoalBands(s+joint.xy*5.);
        float3 folds=float3(noise.sample(tile,(s+mass.xy*62.)/float2(1340.,690.),level(1.64)).rgb)-.46;
        // Long low whaleback ridges, stepped carbonate beds, rounded
        // granite bosses, and steep isolated tropical masses.
        float gully=1.-smoothstep(.034,.219,abs(folds.x+.41*mass.y+.14*joint.x));
        float shoulder=smoothstep(13.,105.,inside)*(1.-smoothstep(186.,320.,inside));
        float cap=smoothstep(2.,20.,y);
        float worn=.68+.47*seams.x+.14*seams.y;
        float stagger=1.12*mass.y+1.85*joint.y+.94*folds.x;
        float ledge=floor((y+stagger)/6.1)+smoothstep(.48,.91,fract((y+stagger)/6.1));
        float limestone=ledge*6.1-y-stagger;
        float dome=smoothstep(-.10,.24,mass.x+.8*folds.g+.32*joint.x);
        float karst=smoothstep(-.05,.15,folds.x+.74*mass.x+.19*joint.y);
        float4 profile=float4(-.31+.21*folds.y-.13*gully,
              .15-.27*gully+.27*folds.y,.19*dome-.22*gully,
              .62*karst-.32-.19*gully);
        float4 lip=float4(4.9*seams.x-1.4,
              3.8*seams.y+limestone*.29-1.6,5.7*dome-1.38,9.6*karst-2.6);
        y+=dot(region,profile)*shoulder*min(y,90.)*cap;
        y+=dot(region,lip)*edge*hard*worn;
        if(inside<59.){
            float seam=1.-smoothstep(.04,.32,abs(sin(.137*s.x+.63*folds.x+.44*joint.y)));
            float arch=region.y*smoothstep(.04,.84,rock+.72*kind.w);
            y+=hard*edge*(arch*(8.7*(1.-seam)-3.6)+1.65*seams.x);
            float shelf=smoothstep(.3,2.5,inside)*(1.-smoothstep(4.,14.+5.*seams.y,inside));
            float terrace=.37+.09*inside+1.25*seams.x+.31*grain.y;
            y=mix(y,min(y,terrace),shelf*hard*(.31+.56*region.x+.43*region.y));
        }
        y=max(y,min(inside*.31,.85)*hard);
    }
    y=mountainChain(y,-d,info.y,at,noise);
    float2 a=waterfront(direction,p);
    if(a.y>40. && a.y<566.){
        float rim=abs(a.x)+24.*joint.x+29.*mass.y;
        float front=(1.-smoothstep(119.,297.,rim))*smoothstep(42.,153.,a.y);
        float town=front*(1.-smoothstep(278.,468.,a.y));
        float ground=min(foot,.89)+.067*max(a.y-160.,0.)*smoothstep(2.,29.,-d);
        y=mix(y,ground,town);
        float inland=smoothstep(272.,395.,a.y)*(1.-smoothstep(426.,548.,a.y));
        y*=1.-.52*inland*(1.-smoothstep(127.,292.,rim));
        // The low natural bank under the quay stays above water until
        // the district has fully covered the transition.
        if(p.worldWeight>0.){
            float2 city=p.chart.xy+rel+p.focus/p.chart.z;
            float mask=districtWeight(city,p)*smoothstep(49.,129.,city.y);
            y=mix(y,-3.2f,smoothstep(.76,.995,mask)*(1.-smoothstep(272.,402.,city.y)));
        }
    }
    if(p.numTowns)y=terrace(direction,d,y,p);
    if(region.z>.05 && y>.57 && y<46. && d< -4.8){
        Croft farm=croftSite(direction,y,d,p);
        if(farm.amount>.01){
            float datum=y+.63*mass.x+.46*joint.y;
            float tier=floor(datum/1.69)+smoothstep(.61,.99,fract(datum/1.69));
            y+=.74*region.z*farm.amount*(tier*1.69-datum);
        }
    }
    const float flat_=flatLand(at);if(flat_>0.)y=mix(y,min(y,1.9+.55*joint.x+.45*grain.y+.35*sin(.11*at.x+.07*at.y+2.*mass.x)),flat_);
    if(const float4 cut=canalAt(at,p);cut.z>0.)y=canalCut(cut,y,float2(joint.x+.6*grain.y,mass.x));
    return float2(y,d);
}
struct Headland{float4 position [[position]];float3 pos;float2 uv;float depth;float ht;half3 plane;half tilt;half4 sediment;};
// The ground ends where it has become sky, and below its own waterline. Cut it
// there in the vertex stage: with a discard or a coverage mask in the fragment
// the GPU has to shade every hill behind the first one, and the ship's hull too.
struct GroundOut{float4 position [[position]];float clip [[clip_distance]][2];float3 pos;float2 uv;float depth;float ht;half3 plane;half tilt;half4 sediment;};
GroundOut trimLand(Headland g,constant Params& p){
    GroundOut a={g.position,{0.,0.},g.pos,g.uv,g.depth,g.ht,g.plane,g.tilt,g.sediment};
    float high=smoothstep(2.,50.,a.ht);
    float weather=clamp(p.climate.z*.84+p.overcast*.09,0.,1.);
    a.clip[0]=mix(1050.+480.*high,502.+316.*high,weather)+12.-length(a.pos.xz)/p.chart.z*airThin(p);
    a.clip[1]=a.ht+2.6;
    return a;
}
// 挖出来的坡到哪儿为止。口子跟前贴着水的不算：那是沙滩
bool digCut(float4 dig,float ht){return dig.z>.16&&(ht>1.8||abs(dig.x)<abs(dig.w)-200.)&&abs(dig.x)<abs(dig.w)&&abs(dig.y)<82.+ht*1.05;}
#include "terrain.metal.inc"
// 运河工地露着的土：热带的红土，切面一层层，沟底潮，岸上那条路是碎石；苏伊士是黄沙。露几分，什么颜色
float digBare(float4 dig,float ht,float3 g){
    const float len=abs(dig.w),u=abs(dig.x),v=abs(dig.y),reach=len*(1.-smoothstep(.16,.66,dig.z))-6.,yard=smoothstep(0.,.10,dig.z)*smoothstep(len-250.,len-215.,u)*(1.-smoothstep(len-30.,len-8.,u))*(1.-smoothstep(118.,142.,v+9.*g.x));
    const float open=dig.z>.16?smoothstep(reach-60.,reach-8.,u+12.*g.x)*(1.-smoothstep(46.+ht*1.05,58.+ht*1.05,v+9.*g.x)):0.;return saturate(max(yard,open));
}
float3 digClay(float4 dig,float2 st,float ht,float3 base,float3 g,float3 t){
    const float v=abs(dig.y);
    const float bed=ht+.9*g.x+.5*sin(.05*(st.x+st.y));const float layer=.5+.5*sin(bed*1.15)+.35*sin(bed*2.9+1.);
    float3 clay=mix(float3(.40,.245,.150),float3(.60,.435,.285),saturate(.45+.42*layer*smoothstep(2.,3.5,ht)*(1.-smoothstep(6.4,7.,ht)*(1.-smoothstep(8.4,10.,ht)))+.75*g.y+.45*t.x));if(dig.w<0.)clay=mix(float3(.60,.485,.325),float3(.80,.69,.50),saturate(.45+.30*layer*smoothstep(2.,3.5,ht)*(1.-smoothstep(6.4,7.,ht))+.75*g.y+.45*t.x));      // 苏伊士：黄沙，不长草
    else clay=mix(clay,float3(.225,.215,.105),.62*smoothstep(.22,.46,t.y+.6*g.x)*(1.-smoothstep(.10,.32,dig.z))*(1.-smoothstep(8.5,11.,ht)));clay=mix(clay,dig.w<0.?float3(.66,.57,.43):float3(.40,.385,.35),smoothstep(26.,58.,ht+12.*g.y)*.75);
    clay*=.80+.42*t.x+.30*g.x;clay*=1.-.30*smoothstep(.25,.9,length(base.xz))*smoothstep(.1,.5,.5+g.y);
    const float rut=smoothstep(.90,1.,abs(sin(.115*dig.y+2.6*g.y+1.7*t.y)))*smoothstep(-.05,.25,g.x+.4*t.x)*(1.-smoothstep(7.,10.,ht));clay*=1.-.20*rut;
    clay=mix(clay,(dig.w<0.?float3(.36,.29,.20):float3(.20,.135,.092))*(1.+.5*t.x),.72*(1.-smoothstep(1.0,2.4,ht+.7*g.x)));
    const float way=dig.z>.62?smoothstep(39.,41.,v)*(1.-smoothstep(50.,55.,v+2.*g.x))*(1.-smoothstep(9.4,11.,ht)):0.;clay=mix(clay,(dig.w<0.?float3(.70,.62,.48):float3(.52,.475,.395))*(.86+.4*t.x),.85*way);
    return clay;
}

// need：这块地用得着哪几段，1 沙滩 2 农田 4 城区，16 跟前有挖开的运河，相加；48 整块都是挖出来的坡，只编它用得着的几段；64 整块都在四百以内，不带远山那一段；8 是五百多以外，只剩远山那一段。用不到的几段只要编在
// 里面，别的像素也跟着慢，所以按块挑（shoreUse 打标，submitShore 分着交）
template<bool outcrop,int need> half4 groundColour(Headland a,constant Params& p,
    texture2d<half> noise,texture2d<half> sky,
    texture2d_array<half> minerals,texture2d<half> imprint,texture2d<half> roofs,
    texture2d_array<half> lanes,constant int* towns){
    // 镜头升高，近处的地也慢慢换成远处那种画法：细处看不见了，成片的样子才要紧。雾仍照真的远近算
    const float range=length(a.pos.xz)/p.chart.z;float distance=outcrop?min(range,399.f):range+560.*aloft(p);      // 礁石一直用石头的画法：换成远山那种就涂成树林的绿，像树长在水里
    // The land below the distant waterline is resolved by depth. Use
    // continuous extinction rather than a screen-space stipple on the sky.
    float hollow=outcrop?0.:float(a.tilt);
    float tilt=outcrop?float(a.tilt):0.;
    // Match the density of the distant canopy to the actual stand.
    // Use the same chart coordinates and species field as findGrove.
    float2 site=a.uv*247.;
    float2 zone=climateBelt(site);
    // 整个露着土的地方，草、岩、山沟、树冠、农田算了也全被土盖掉：earth 是真就跳过，只取土自己要用的纹理
    // 坡面是挖出来的（cut）：没有山沟、没有树冠，岩面只取朝外那一张
    const bool lean=need==48,close=lean||(need&64);float4 dig=0.;float3 soilG=0.;bool earth=false,cut=false;
    if(need&16){dig=canalAt(site,p);soilG=float3(noise.sample(tile,a.uv*1.53,bias(3.2*smoothstep(.07,.30,1.-normalize(float3(a.plane)).y))).rgb)-.46;earth=dig.z>0.&&distance<400.&&digBare(dig,a.ht,soilG)+.25*soilG.y>=.62;cut=lean||earth||(distance<400.&&digCut(dig,a.ht));}
    float2 patch=distance<746.&&!outcrop?float2(noise.sample(tile,site/277.,level(2.)).rg):float2(0.);
    float forest=smoothstep(.246,.598,patch.x+.32*(patch.y-.47))*smoothstep(4.,20.,-a.depth);
    forest*=1.-max(zone.x,zone.y);
    float canopy=forest*smoothstep(166.,358.,distance)*(1.-smoothstep(454.,746.,distance));
    const float town=(need&4)&&!outcrop&&p.numTowns&&distance<460.?developed(site-p.world.xy,p):0.;
    // Tall ground only: a plain stays a plain.
    float body=outcrop||cut?0.:smoothstep(4.,26.,a.ht)*(1.-smoothstep(.0,.5,town));
    float4 rib=body>.004?ravines(site,noise,minerals):float4(0.,0.,.6,0.);
    // Where anything grows, the steep flanks are bare only in broken patches.
    // Unbroken, the pale sides of the gullies hang down a slope like falls.
    if(body>.004){
        float green=1.-max(zone.x,zone.y);
        float2 torn=float2(noise.sample(tile,site/173.+.21,level(1.2)).rg);
        rib.w*=mix(1.,smoothstep(.50,.68,torn.x+.45*(torn.y-.47)),green);
        float worn=smoothstep(.30,.62,torn.y);
        rib.z=mix(rib.z,.60,green*(.30+.45*worn));
        rib.xy*=1.-green*smoothstep(170.,420.,distance)*(.52+.30*worn);
    }
    float2 ribTilt=toEye(rib.xy,p)*body;
    float3 understory=0;
    float2 crownTilt=0.;
    // Seen from afar, forest is a skin of crowns over the same ravines.
    float wood=body*(1.-max(zone.x,zone.y))*(1.-.8*rib.w)*smoothstep(260.,480.,distance)
        *smoothstep(.30,.52,patch.x+.32*(patch.y-.47)+.30*(.62-rib.z)+(distance<746.?0.:.46));
    canopy=cut?0.:max(canopy,wood);
    if(canopy>.005){
        float4 crown=float4(minerals.sample(ground103,site/96.,2));
        crownTilt=toEye(crown.xy*2.-1.,p);
        understory=mix(float3(.047,.088,.050),float3(.152,.205,.098),.75*crown.w+.25*rib.z)*(.34+1.30*crown.z);
    }
    float3 distant=0;
    if(!close&&(need==8||distance>400.)){
        float3 normal=normalize(float3(a.plane));
        float steep=1.-normal.y;
        // 旱地没有树盖着，从高处看，沟和石纹全亮着是一地虫子似的褶子：越高越平
        const float quiet=1.-.78*zone.y*aloft(p);
        normal=normalize(normal+float3(ribTilt.x,0.,ribTilt.y)*(.42+1.1*smoothstep(.04,.35,steep))*quiet);
        // Bare rock belongs to dry and frozen country, or to what stands close.
        float h=smoothstep(.17,.47,steep+.30*rib.w*body)*(1.-.88*(1.-max(zone.x,zone.y)));
        float3 stone=mix(float3(.139,.203,.134),float3(.389,.364,.311),h);
        float3 grain=float3(noise.sample(tile,a.uv*.85).xyz)-.46;
        float dry=zone.y;
        // Open slopes keep their stones and thin turf to the last ridge.
        float4 stony=float4(minerals.sample(ground103,float2(site.y,-site.x)/131.,3));
        float2 lean=toEye(stony.xy*2.-1.,p)*(1.-canopy);
        normal=normalize(normal+float3(lean.x,0.,lean.y)*1.1*quiet);
        grain.xy+=1.3*(stony.z-.54)*(1.-canopy)*quiet;
        float3 tint=mix(stone,float3(.454,.359,.222),.72*dry)*(.87+.50*grain.x+.30*grain.y);
        tint*=mix(1.,.42+.98*mix(.60,rib.z,quiet),body);
        tint=mix(tint,understory*mix(1.,.55+.75*rib.z,body),canopy*smoothstep(.22,.60,1.-steep));
        normal=normalize(normal+float3(crownTilt.x,0.,crownTilt.y)*.62*canopy);
        // 从高处看：平地上一块块的田，水边一圈滩。近处的田和滩另有画法，这里按 aloft 出来
        if(const float high=aloft(p);high>0.){
            const float2 turn=float2(.866*site.x-.5*site.y,.5*site.x+.866*site.y),plot=turn/float2(58.,37.);
            const float2 key=floor(plot),edge=abs(fract(plot)-.5);const float pick=hash(uint3(uint2(int2(key)),911)),kind=hash(uint3(uint2(int2(key)),277));
            const float tilled=high*(1.-canopy)*(1.-smoothstep(9.,22.,a.ht))*smoothstep(14.,40.,-a.depth)*(1.-max(zone.x,zone.y))*smoothstep(.47,.60,float(noise.sample(tile,site/690.+.37,level(1.)).x))*step(.22,pick);
            const float3 crop=mix(mix(float3(.215,.305,.118),float3(.395,.372,.152),kind),float3(.470,.385,.205),step(.82,kind));
            tint=mix(tint,crop*(1.-.38*smoothstep(.45,.49,max(edge.x,edge.y))),.78*tilled);
            tint=mix(tint,tint*1.32+float3(.012,.018,.010),high);
            const float rim=1.-smoothstep(3.,13.,-a.depth+9.*grain.y+5.*grain.x),rocky=smoothstep(.10,.30,steep+.25*(patch.y-.4));
            tint=mix(tint,mix(float3(.760,.655,.455),float3(.430,.410,.370),rocky),high*.88*rim);
            if(const float flat_=flatLand(site);flat_>.004)tint=mix(tint,float3(.60,.505,.355)*(.9+.4*grain.x),high*smoothstep(.10,.55,flat_));
            if(const float4 dig=canalAt(site,p);dig.z>0.){               // 运河挖开的土和岸上那条路：和近处同一个范围，只剩大色块
                const float len=abs(dig.w),u=abs(dig.x),v=abs(dig.y),reach=len*(1.-smoothstep(.16,.66,dig.z))-6.,yard=smoothstep(0.,.10,dig.z)*smoothstep(len-250.,len-215.,u)*(1.-smoothstep(len-30.,len-8.,u))*(1.-smoothstep(118.,142.,v));
                const float open=dig.z>.16?smoothstep(reach-60.,reach-8.,u)*(1.-smoothstep(46.+a.ht*1.05,58.+a.ht*1.05,v)):0.;
                float3 clay=(dig.w<0.?float3(.72,.60,.425):float3(.50,.335,.21))*(.87+.18*smoothstep(-.3,.6,sin(1.15*a.ht)))*(1.+.35*grain.x);
                if(dig.z>.62)clay=mix(clay,dig.w<0.?float3(.70,.62,.48):float3(.52,.475,.395),.85*smoothstep(39.,41.,v)*(1.-smoothstep(50.,55.,v)));
                tint=mix(tint,clay,high*saturate(max(yard,open)));
            }
        }
        tint*=clamp(1.-.52*hollow,.49,1.19);
        distant=shoreLight(tint*(float3(.42,.525,.613)+sunlightColor(p)*(.095+.68*saturate(dot(normal,sunDir(p))))*(1.-p.overcast)),p);
        if(need==8||distance>=520.)return half4(half3(coastAir(distant,range,a.ht,a.position.xy,p,sky)),1.h);
    }
    float3 N=normalize(float3(a.plane));
    if(outcrop){
        float3 face=normalize(cross(dfdx(a.pos),dfdy(a.pos)));
        if(dot(N,face)<0.)face=-face;
        N=normalize(mix(face,N,.54));
    }
    float slope=1.-N.y;
    N=normalize(N+float3(ribTilt.x,0.,ribTilt.y)*(.22+.9*smoothstep(.04,.35,slope)));
    float2 n=float2(dot(N.xz,p.world.zw),N.x*p.world.w-N.z*p.world.z);
    float2 st=a.uv*247.;
    // Seen from above these fields are fine; down a rock face their small end
    // smears into streaks, so only the broad part is kept there.
    float sheer=outcrop?1.:smoothstep(.07,.30,slope);
    float3 g=need&16?soilG:float3(noise.sample(tile,a.uv*1.53,bias(3.2*sheer)).rgb)-.46;
    float3 t=float3(noise.sample(tile,a.uv*6.14+float2(.004,.023)*a.ht).rgb)-.46;
    // Their third channel is a net of cell edges: it belongs to foam, not to
    // ground, where it reads as cross-hatching on every rock and field.
    g.z=.6*(t.x-g.y);t.z=.6*(t.x-t.y);
    float dry=smoothstep(-.42,.743,sin(st.y*.000166+.83)+1.4*g.g+.58*t.g);
    float3 grass=mix(float3(.092,.165,.073),float3(.37,.298,.134),dry)*(.86+.76*g.r+.44*t.g);
    float4 region=coastRegion(st);
    grass*=1.+float3(-.18,.04,.09)*region.x+float3(.27,.12,-.08)*region.y+
              float3(-.16,.19,.14)*region.z+float3(-.23,.29,.06)*region.w;
    float2 climate=zone;
    grass=mix(grass,float3(.56,.411,.234)*(.93+.66*g.r+.46*t.y),climate.y);
    grass=mix(grass,float3(.316,.307,.25)*(.93+.62*g.r+.49*t.y),climate.x);
    float bed=a.ht+tilt+dot(st,float2(.11,-.055))+.58*g.x;
    // Sample the fractured stone layer instead of the striped slab.
    // Warp by large structures first, keeping the normals in chart space.
    float3 uv=float3(st.x+.17*bed+1.44*g.x,bed+.81*g.y,st.y-.21*bed+1.27*g.y);
    float3 runX=dfdx(uv),runY=dfdy(uv);float2 planX=dfdx(st),planY=dfdy(st);
    float cliff=smoothstep(.049,.319,1.-N.y+.23*t.g+.26*g.x);
    float hard=outcrop?1.:max(cliff,1.-smoothstep(1.6,6.,a.ht+2.67*t.x));
    float4 kind=float4(a.sediment);
    float pixel=max(length(dfdx(a.pos)),length(dfdy(a.pos)))/p.chart.z;
    float dist=length(a.pos.xz)/p.chart.z;
    // Tussocks, trodden soil and loose stones underfoot.
    float turfNear=outcrop||earth?0.:1.-smoothstep(200.,380.,dist);
    if(turfNear>.003){
        float4 sward=float4(minerals.sample(ground103,st/21.,3));
        float4 broad=cut?float4(.5,.5,.54,0.):float4(minerals.sample(ground103,float2(st.y,-st.x)/83.,3));
        float worth=sward.z+.8*broad.z-.975;
        grass*=1.+turfNear*(1.25*worth);
        grass=mix(grass,grass*float3(1.09,1.02,.90),turfNear*smoothstep(.02,.22,worth));
        grass=mix(grass,float3(.43,.41,.36),turfNear*.8*sward.w);
        float2 lean=toEye(sward.xy*2.-1.+.7*(broad.xy*2.-1.),p)*turfNear;
        N=normalize(N+float3(lean.x,0.,lean.y)*.8);
    }
    float3 col=grass*mix(1.,.55+.75*rib.z,body);
    float3 baseNormal=N;
    float falloff=1.-smoothstep(255.,385.,length(a.pos.xz)/p.chart.z);
    if(earth){                                               // 土面上的碎裂和起伏：朝哪边就取哪边的一张，不像岩壁那样五张叠起来；平地上是草地那张碎石子
        float3 wt=float3(n.x,N.y,n.y);wt*=wt;wt*=wt;wt/=max(.01,wt.x+wt.y+wt.z);
        const bool flat_=wt.y>.5,east=wt.x>wt.z;const float2 q=flat_?st/21.:east?float2(-uv.z,-uv.y)/14.+.31:float2(-uv.x,-uv.y)/14.+.57,qx=flat_?planX/21.:east?runX.zy/14.:runX.xy/14.,qy=flat_?planY/21.:east?runY.zy/14.:runY.xy/14.;
        const float4 rough=float4(minerals.sample(ground103,q,flat_?3u:1u,gradient2d(qx,qy)));
        if(flat_){const float2 lean=toEye(rough.xy*2.-1.,p)*(1.-smoothstep(200.,380.,dist));N=normalize(N+float3(lean.x,0.,lean.y)*.8);}
        else{t=mix(t,float3(1.5*(rough.w-.5),1.1*(rough.b-.62),rough.b-.62),(1.-wt.y)*hard);const float2 lean=.5-rough.xy;const float3 grad=1.35*(east?float3(0.,lean.y,lean.x):float3(lean.x,lean.y,0.));
            const float2 axis=toEye(grad.xz,p);const float3 dp=float3(axis.x,grad.y,axis.y);N=normalize(N+(dp-N*dot(N,dp))*hard);}
    }else if(hard>.001 && !(softShore(kind)>.97 && a.depth> -10. && slope<.24 && a.ht<2.1)){
        float3 wt=float3(n.x,N.y,n.y);wt*=wt;wt*=wt;wt/=max(.01,wt.x+wt.y+wt.z);
        // Beds lie level on the face. Tiles never meet at the same scale on
        // two sides, and the top of a crag is broken ground, not a wall.
        // A side that does not face this way costs nothing.
        float4 X=float4(.5),Y=X,Z=X,X2=X,Z2=X;
        if(cut){                                             // 挖出来的坡：大块和碎块合用一张
            const bool east=wt.x>wt.z;const float2 q=east?float2(uv.z,-uv.y)/22.:float2(uv.x,-uv.y)/22.;
            const float4 face=float4(minerals.sample(ground103,q,1,east?gradient2d(runX.zy/22.,runY.zy/22.):gradient2d(runX.xy/22.,runY.xy/22.)));
            if(east)X=face,X2=face;else Z=face,Z2=face;
            if(wt.y>.25)Y=float4(minerals.sample(ground103,st/23.,1,gradient2d(planX/23.,planY/23.)));else wt=float3(wt.x,0.,wt.z)/max(.01,wt.x+wt.z);
        }
        if(!lean&&!cut&&wt.x>.012){
            float2 q=float2(uv.z,-uv.y);
            X=float4(minerals.sample(ground103,q/43.,1,gradient2d(runX.zy/43.,runY.zy/43.)));
            X2=float4(minerals.sample(ground103,float2(-q.x,q.y)/11.9+.31,1,gradient2d(runX.zy/11.9,runY.zy/11.9)));
        }
        if(!lean&&!cut&&wt.z>.012){
            float2 q=float2(uv.x,-uv.y);
            Z=float4(minerals.sample(ground103,q/37.,1,gradient2d(runX.xy/37.,runY.xy/37.)));
            Z2=float4(minerals.sample(ground103,float2(-q.x,q.y)/10.7+.57,1,gradient2d(runX.xy/10.7,runY.xy/10.7)));
        }
        if(!lean&&!cut&&wt.y>.012)Y=float4(minerals.sample(ground103,st/23.,1,gradient2d(planX/23.,planY/23.)));
        X.y=1.-X.y;Z.y=1.-Z.y;
        float4 wall=X*wt.x+Y*wt.y+Z*wt.z;
        // The same broken rock again at arm's length, on whichever side faces us.
        X2.x=1.-X2.x;Z2.x=1.-Z2.x;X2.y=1.-X2.y;Z2.y=1.-Z2.y;
        float4 talus=mix((X2*wt.x+Z2*wt.z)/max(.02,wt.x+wt.z),Y,wt.y*wt.y);
        t=mix(t,float3(1.5*(talus.w-.5),1.1*(wall.b-.62),talus.b-.62),(1.-wt.y)*hard);

        float ochre=smoothstep(-.164,.223,g.y+.5*t.x+.031*sin(.68*bed+2.4*t.y));
        float3 rock=mix(float3(.47,.446,.397),float3(.773,.675,.501),ochre);
        rock=mix(rock,float3(.307,.346,.375)*(.87+.35*ochre),region.x*.78);
        rock=mix(rock,float3(.863,.719,.49)*(.79+.29*ochre),region.y*.86);
        rock=mix(rock,mix(float3(.442,.435,.414),float3(.751,.568,.418),ochre),region.z*.81);
        rock=mix(rock,float3(.833,.752,.541),region.w*.59);
        float strata=1.08+.55*(wall.w-.45)*(1.-wt.y);
        if(outcrop)rock*=.716+.327*talus.b;
        rock*=(2.5*(wall.b-.56)+1.*(.98-.10*wt.y))*(.59+.62*talus.b+.21*g.x+.154*t.y)*strata;
        float stain=smoothstep(.25,.86,t.z+.47*g.x+.26);
        // Broad slanted beds and discontinuous joints read at full-ship
        // distance. Vary the exposed layers without a vertical UV stretch.
        float2 strataNoise=float2(wall.w,.46+.6*g.y+.5*(wall.w-.5));
        float ledge=smoothstep(.39,.64,strataNoise.x+.28*t.y);
        float wash=smoothstep(.28,.68,.49+g.x+.74*t.y-.36*strataNoise.y);
        float exposed=smoothstep(.006,.31,slope+.46*float(outcrop));
        // One broken weathering band at large scale. Short patches survive
        // on limestone ledges, while granite shows mostly cross fractures.
        float roughness=smoothstep(.23,.7,.82*strataNoise.y+.43*t.x-.08*g.y);
        rock*=1.-.10*roughness*region.y*exposed;
        rock*=1.+.12*region.x*(strataNoise.y-.6)+.16*region.z*ledge;
        float3 shade=mix(float3(.68,.69,.70),float3(.98,.97,.94),ledge);
        rock*=mix(float3(1.),shade,exposed)*(.79+.22*stain+.101*wash);
        rock*=1.-exposed*.23*smoothstep(.13,.54,hollow);
        rock*=1.+.27*t.x+.15*g.y+.31*(talus.z-.5);
        float scree=smoothstep(.28,.7,.46+.64*t.y+.58*g.x+.75*hollow-.81*slope);
        rock=mix(rock,grass*.78,.48*scree*smoothstep(1.7,7.8,a.ht)*(1.-float(outcrop)));
        float damp=1.-smoothstep(.32,1.69,a.ht-.53*g.y+.52*t.x);
        float splash=1.-smoothstep(.07,.64,a.ht-.12*sin(.58*st.x+.31*st.y+1.8*p.t)-.15*t.x);
        rock=mix(rock,rock*float3(.45,.51,.49)+float3(.033,.048,.044),damp);
        rock+=float3(.137,.164,.152)*splash*(.76+.41*g.x);
        // Reorient the three mineral normal maps into the chart frame
        // before transforming them to the view. Rotation must not relight a cliff.
        float3 dx=float3(0.,X.y-.5,X.x-.5);
        float3 dy=float3(Y.x-.5,0.,Y.y-.5);
        float3 dz=float3(Z.x-.5,Z.y-.5,0.);
        float3 grad=1.35*(dx*wt.x+dy*wt.y+dz*wt.z)+.75*(float3(0.,X2.y-.5,X2.x-.5)*wt.x+float3(Z2.x-.5,Z2.y-.5,0.)*wt.z);
        float2 axis=toEye(grad.xz,p);
        float3 dp=float3(axis.x,grad.y,axis.y);
        N=normalize(N+(dp-N*dot(N,dp))*hard);
        col=mix(grass,rock,hard);
    }
    if(!outcrop&&!earth){
        // Broadleaf understorey in hollows and sparse grass on exposed tops.
        float scrub=smoothstep(.28,.67,.42+.89*g.x+.68*t.y+.53*hollow+.13*forest-.68*slope);
        float cover=scrub*smoothstep(3.,13.,-a.depth)*(1.-max(climate.x,climate.y));
        float3 under=mix(float3(.082,.134,.061),float3(.152,.206,.064),saturate(.43+g.y+t.x));
        under=mix(under,float3(.045,.118,.094),region.x*.72);
        under=mix(under,float3(.172,.167,.056),region.y*.55);
        col=mix(col,under,.76*cover);
    }
    if(!outcrop&&!lean){
        float skin=canopy*smoothstep(.34,.72,baseNormal.y);
        col=mix(col,understory,skin);
        N=normalize(N+float3(crownTilt.x,0.,crownTilt.y)*.62*skin);
    }
    if((need&1) && !outcrop && !earth && softShore(kind)>.025 && dist<475.)
        col=sediment(col,st,a.depth,a.ht,slope,pixel,kind,region,g,t,p,noise,minerals);
    float tended=0.;
    if((need&2) && !outcrop && !earth && distance<535. && a.ht>.57 && a.ht<46. && a.depth< -4.8){
        Croft farm=croftSite(st-p.world.xy,a.ht,a.depth,p);
        tended=fieldCover(farm,length(baseNormal.xz)/max(.11f,baseNormal.y),climate);
        tended*=(1.-smoothstep(365.,535.,distance))*(1.-idleLand(st));
        if(tended>.005)col=farmland(col,farm,tended,pixel,g,t,region);
    }
    if(const float flat_=outcrop||lean?0.f:flatLand(st);flat_>.004){                  // 沙地：浅黄的沙，低处返潮发暗，零星几丛草
        const float tuft=smoothstep(.30,.62,.42+.8*g.x+.6*t.y)*smoothstep(1.2,2.2,a.ht);
        float3 sand=float3(.60,.505,.355)*(.84+.34*t.x+.30*g.y);sand=mix(sand,float3(.36,.315,.235),.6*(1.-smoothstep(.7,1.7,a.ht+.5*g.y)));
        sand=mix(sand,mix(float3(.20,.235,.105),float3(.40,.37,.19),t.y+.5),.62*tuft);
        col=mix(col,sand,smoothstep(.10,.55,flat_+.30*(g.x-.2*t.y)));tended*=1.-flat_;
    }
    if((need&16)&&dig.z>0.){                                 // 运河工地
        const float bare=digBare(dig,a.ht,g);if(bare>.004){col=mix(col,digClay(dig,st,a.ht,baseNormal,g,t),smoothstep(.12,.62,bare+.25*g.y));tended*=1.-bare;}
    }
    if((need&4)&&p.numTowns&&!outcrop){
        // Feather the outer mineral beach to the climate outside the
        // settlement. Keep the tidal band continuous through the lanes.
        for(uint i=0;i<p.numTowns;i++){
            int code=towns[i];
            if(code!=105 && code!=113 && code!=106)continue;
            float2 offset=st-p.world.xy-p.district[i].xy;
            float reach=1.-smoothstep(98.,275.,length(offset));
            float bank=reach*(1.-smoothstep(4.,17.,a.ht))*smoothstep(-.61,.79,a.ht);
            float3 sand=code==105?float3(.104,.103,.111):code==113?float3(.563,.236,.119):float3(.697,.543,.324);
            col=mix(col,sand*(.88+.45*g.y+.33*t.x),bank*(code==105?.74:.49));
        }
        float weight=town;
        float3 street=mix(float3(.205,.231,.132),float3(.5,.426,.316),smoothstep(-.22,.19,.63*t.x+.54*g.y));
        if(weight>.012 && dist<460.){
            for(uint i=0;i<p.numTowns;i++){
                if(towns[i]<0||towns[i]>=CHART_SITES)continue;
                float4 district=p.district[i];
                float2 offset=st-p.world.xy-district.xy;
                float2 local=float2(dot(offset,district.zw)*(p.wings[i].x>0.?.5:1.)+128.,offset.x*district.w-offset.y*district.z);
                if(any(local<0.)||any(local>=256.))continue;
                float4 plan=float4(lanes.sample(lin,local/256.,uint(towns[i]),level(clamp(log2(max(.02f,pixel)*.5),0.f,4.f))));
                float3 yard=mix(float3(.215,.224,.142),float3(.391,.312,.211),plan.w);
                float3 gravel=mix(float3(.413,.350,.272),float3(.687,.576,.397),saturate(plan.w+.24*g.y));
                float3 lane=mix(street*.83,yard,plan.z);
                lane=mix(lane,gravel,plan.y);
                lane*=1.-.69*plan.x;
                float wear=saturate(.63+g.y+.49*t.x+.22*(plan.w-.5));
                float3 herb=mix(float3(.117,.156,.071),float3(.312,.278,.163),wear);
                herb=mix(herb,float3(.39,.321,.216),saturate(region.y*.71+climate.y));
                float patch=plan.z*smoothstep(.16,.64,wear+.32*g.x);
                lane=mix(lane,herb,.71*patch);
                lane*=1.-.14*(1.-plan.y)*smoothstep(.09,.58,plan.x);
                if(towns[i]>=97){
                    // Use the original shore material through unpaved clearings.
                    float3 soil=col;
                    int s=towns[i]-97;
                    if(s==8)soil=mix(soil,float3(.126,.116,.108),.61);
                    if(s==16)soil=mix(soil,float3(.55,.221,.093),.45);
                    if(s==9)soil=mix(soil,float3(.69,.53,.33),.47);
                    float track=(s==2||s==4||s==13||s==17||s==20)?1.:.53;
                    lane=mix(soil*(1.-plan.x*.42),lane,track*saturate(plan.y+.65*plan.x));
                }
                // Preserve gardens and river plots between outer hamlets.
                if(p.wings[i].x>0.){
                    float u=2.*(local.x-128.);
                    float outlying=smoothstep(p.wings[i].x,p.wings[i].x+72.,abs(u));
                    float garden=outlying*(1.-smoothstep(.04,.22,plan.x))*plan.z;
                    if(towns[i]==22 && u< -123.)garden=max(garden,.95*(1.-smoothstep(.12,.42,plan.x)));
                    float3 crop=mix(float3(.178,.212,.092),float3(.317,.295,.158),saturate(.26+plan.w));
                    if(towns[i]==54 && u>151.){
                        float rows=sin(.73*local.y+.28*u+3.*sin(.051*u));
                        crop*=1.+.16*rows;
                        garden=max(garden,.79*plan.z);
                    }
                    lane=mix(lane,crop,garden);
                }
                street=mix(street,lane,1.-smoothstep(310.,460.,dist));
                break;
            }
        }
        col=mix(col,street*(.93+.41*t.x+.42*g.y),weight*.91);
        if(weight>.012 && dist<432.)col*=1.-.48*townShadow(a.pos,p,roofs);
    }
    float localFade=(1.-smoothstep(188.,246.,length(st-p.world.xy)))*(1.-smoothstep(218.,281.,p.shoreRange));
    float shadow=0.;
    if(localFade>0.)shadow=float(imprint.sample(lin,.5+(st-worldOrigin(p))/512.,level(0)).g)*localFade;
    if(!outcrop)col*=1.-(.47-.26*localFade)*forest*falloff*(1.-tended)*(1.-max(climate.x,climate.y));
    col=mix(col,float3(.716,.789,.817)*(.92+.33*t.g),climate.x*smoothstep(3.,15.,a.ht+12.*g.x)*smoothstep(.42,.95,N.y));
    col*=1.-shadow*float3(.64,.62,.49);
    col*=clamp(.98-.43*hollow,.62,1.14);
    col*=.87+.13*smoothstep(-.33,.43,dot(baseNormal,sunDir(p)));
    float3 L=sunDir(p);
    // Only the intertidal toe. The fixed rock stays in the chart, while
    // residual moisture and the outer wash follow the same arriving swell.
    if(!outcrop && !lean && p.numTowns && a.ht<1.42 && distance<290.){
        float base=waterEdge80(st-p.world.xy,p)*(1.-smoothstep(185.,290.,distance));
        if(base>.001){
            float pulse=breakerPulse(st,p);
            float grain=.54*t.r+.36*g.y+.19*t.b;
            float rise=.05+.28*pulse+.58*grain;
            float soak=base*(1.-smoothstep(.03,.89,a.ht-rise+.47*t.g));
            float veil=base*(1.-smoothstep(-.10,.31,a.ht-rise));
            col*=1.-soak*float3(.37,.27,.22);
            float film=smoothstep(-.22,.30,grain+.18*g.z+.28*pulse);
            float3 wet=mix(float3(.075,.225,.245),float3(.36,.495,.50),film*(.37+.56*pulse));
            col=mix(col,wet*(.61+.32*(1.-p.overcast)),veil*.56);
        }
    }
    float occlusion=mix(.58,1.,smoothstep(-.4,3.7,a.ht))*(.84+.16*N.y);
    col=shoreLight(col*(float3(.39,.484,.551)*occlusion+sunlightColor(p)*(.155+.806*saturate(dot(N,L)))*(1.-p.overcast)),p);
    if(!close)col=mix(col,distant,smoothstep(400.,520.,distance));
    return half4(half3(coastAir(col,dist,a.ht,a.position.xy,p,sky)),1.h);
}
#define GROUND_IN Headland a [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> noise [[texture(1)]],texture2d<half> sky [[texture(2)]], \
    texture2d_array<half> minerals [[texture(3)]],texture2d<half> imprint [[texture(11)]],texture2d<half> roofs [[texture(13)]],texture2d_array<half> lanes [[texture(15)]],constant int* towns [[buffer(7)]]
template<int need> [[fragment]] half4 groundOf(GROUND_IN){return groundColour<false,need>(a,p,noise,sky,minerals,imprint,roofs,lanes,towns);}
#define GROUND(n) template [[host_name("worldF" #n)]] fragment half4 groundOf<n>(GROUND_IN);
GROUND(0) GROUND(1) GROUND(2) GROUND(3) GROUND(4) GROUND(5) GROUND(6) GROUND(7) GROUND(8) GROUND(16) GROUND(23) GROUND(48) GROUND(64) GROUND(65) GROUND(66) GROUND(67) GROUND(68) GROUND(69) GROUND(70) GROUND(71)
#undef GROUND
#undef GROUND_IN
fragment half4 stoneF(Headland a [[stage_in]],constant Params& p [[buffer(0)]],
    texture2d<half> noise [[texture(1)]],texture2d<half> sky [[texture(2)]],
    texture2d_array<half> minerals [[texture(3)]],texture2d<half> imprint [[texture(11)]],texture2d<half> roofs [[texture(13)]],
    texture2d_array<half> lanes [[texture(15)]],constant int* towns [[buffer(7)]]){
    return groundColour<true,0>(a,p,noise,sky,minerals,imprint,roofs,lanes,towns);
}
