// 野地里的小村：田间小路的路口上聚着几座农庄。选址在 findGrove，摆法和样式由 farms.py、farms.inc 备好，画在 farmdraw.metal.inc。
// 山坡留给田和树：只盖在平缓的低地上；名胜、奇观、名山的地盘整片让开。
constant uint farmCalls=27u,farmMost=256u;                   // 三座港 × 三个版本 ×（近、远），后面再加投影子的九份
struct FarmLot {float4 base;float4 way;};                    // base：海图坐标、地面高、显出来几成；way：院子横向朝哪、地面沿横向和纵向的坡
struct Farmyard {atomic_uint calls[farmCalls*5],lots,spare[24];uint list[farmCalls*farmMost];FarmLot lot[farmMost];};
struct FarmCalls {uint calls[farmCalls*5];};
kernel void emptyFarms(constant FarmCalls& fresh [[buffer(0)]],device Farmyard& yard [[buffer(1)]]){
    for(uint i=0;i<farmCalls*5u;i++)atomic_store_explicit(&yard.calls[i],fresh.calls[i],memory_order_relaxed);
    atomic_store_explicit(&yard.lots,0u,memory_order_relaxed);
}
// near：xyz 离船多远、让开多少（炮台四处之后接着名胜四处），再接着最近的三座港
inline void raiseFarm(float2 at,float2 delta,float dist,float pick,float turn,constant Params& p,constant int* slots,device const half2* heights,device Farmyard& yard,
    texture2d<half> chart,texture2d<half> local,texture2d<half> noise,texture2d<half> types){
    constant float4* near=(constant float4*)(slots+4);
    for(int i=0;i<8;i++)if(near[i].z>0.&&distance(delta,near[i].xy)<near[i].z)return;
    if(hushed(at)<.985||idleLand(at)>.02||unwooded(at)||canalGround(at,p))return;
    const float2 block=waterfront(delta,p);if(districtFootprint(block)*smoothstep(49.,129.,block.y)>.28)return;
    const Croft place=croftSite(delta,4.,-30.,p);if(place.amount<.35)return;
    const float2 road=farmWarp(place.site);const float across=road.x-72.*round(road.x/72.);
    const bool fisher=fishingReach(place.site)>.3&&abs(landingPath(place.site).y)>6.;
    if(!fisher&&(hamlet(place,road)<=0.||min(abs(road.y),abs(across))<6.))return;
    const float2 level=reliefAt(at,delta,toEye(delta,p),p,chart,local,noise,types);
    if(level.y>-13.||level.x<1.7||level.x>14.)return;
    const float2 u=place.east*6.,v=float2(u.y,-u.x);float side[4];const float2 step[4]={u,v,-u,-v};
    for(int i=0;i<4;i++)side[i]=reliefAt(at+step[i],delta+step[i],toEye(delta+step[i],p),p,chart,local,noise,types).x;
    const float2 grade=float2(side[0]-side[2],side[1]-side[3])/12.;const float bow=max(abs(side[0]+side[2]-2.*level.x),abs(side[1]+side[3]-2.*level.x));
    if(length(grade)>.13||bow>1.9)return;
    // 挨着大路的顺大路、门脸都朝海，从船上看不见光背墙；挨着岔路的横过来，朝着岔路
    const float x=place.site.x,lane=atan(.14*sign(x)+.375*cos(.025*x+.3)+.342*cos(.057*x-1.2));
    const float t=(abs(road.y)<=abs(across)||fisher?lane:across>0.?-M_PI_2_F:M_PI_2_F)+turn;
    const float c=cos(t),s=sin(t);const float2 e=place.east,way=c*e+s*float2(e.y,-e.x);
    const uint n=atomic_fetch_add_explicit(&yard.lots,1u,memory_order_relaxed);if(n>=farmMost)return;
    const float ground=treeSite(heights,at,p).x;
    yard.lot[n]={float4(at,ground,1.-smoothstep(300.,385.,dist)),float4(way,grade.x*c+grade.y*s,grade.y*c-grade.x*s)};
    uint k=0;for(uint i=1;i<3;i++)if(near[8+i].z>0.&&distance(delta,near[8+i].xy)<distance(delta,near[8+k].xy))k=i;
    const uint one=k*3u+uint(pick*2.999),b=one*2u+(dist>115.?1u:0u);
    yard.list[b*farmMost+atomic_fetch_add_explicit(&yard.calls[b*5u+1u],1u,memory_order_relaxed)]=n;
    if(dist<262.){const uint q=18u+one;yard.list[q*farmMost+atomic_fetch_add_explicit(&yard.calls[q*5u+1u],1u,memory_order_relaxed)]=n;}
}
