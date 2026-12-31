// Compact visible trees once. Canopy lobes, brush, and shade share their
// ground height, size and orientation rather than resampling the heightfield.
// Four resident port slots share one indirect instance list with wild trees
// growing from the front.
// Beyond them, out to the haze, whole stands of trees on a wider grid.
constant uint nearCells=160*160,gardenCells=4*128,farSide=240,farTrees=nearCells+gardenCells;
constant float farStep=8.4;
struct GroveTree {float4 base; half4 tint;half4 habit;};
// Walk a grid outward along the view, so the list runs near to far and each
// tree hides the ones behind it before they are shaded.
int2 outward(uint i,int side,constant Params& p){
    float2 ahead=float2(p.world.w,-p.world.z);
    int row=int(i)/side,across=int(i)%side;
    bool flat=abs(ahead.x)>abs(ahead.y);
    if((flat?ahead.x:ahead.y)<0.)row=side-1-row;
    return (flat?int2(row,across):int2(across,row))-side/2;
}
// Nothing grows and no rock stands where a shore battery is. The list follows
// the four harbour slots, see placeReefs.
inline bool cleared104(float2 delta,constant int* slots){
    constant float4* keep=(constant float4*)(slots+4);
    for(int i=0;i<4;i++)if(keep[i].z>0. && distance(delta,keep[i].xy)<keep[i].z)return true;
    return false;
}
// 这一格是不是已经盖了房、留了场（district-lots.bin，每座港一张占地图）
inline bool built(float2 delta,constant int* slots,device const uchar* lots,constant Params& p){
    for(uint i=0;i<p.numTowns;i++){
        const float4 bank=p.district[i];const float2 at=delta-bank.xy,cell=float2(dot(at,bank.zw)+256.,dot(at,float2(bank.w,-bank.z)))*.5;
        if(any(cell<0.)||any(cell>=float2(256.,128.)))continue;
        const uint k=uint(cell.y)*256+uint(cell.x);if(lots[uint(slots[i])*4096+(k>>3)]&(1u<<(k&7u)))return true;
    }
    return false;
}
kernel void findGrove(constant Params& p [[buffer(0)]],device atomic_uint* args [[buffer(1)]],
    device const uchar* occupiedLots [[buffer(3)]],constant int* slots [[buffer(4)]],
    device const float4* pockets [[buffer(6)]],
    device GroveTree* trees [[buffer(2)]],device const half2* heights [[buffer(5)]],device Farmyard& yard [[buffer(7)]],
    texture2d<half> chart [[texture(0)]],texture2d<half> local [[texture(1)]],
    texture2d<half> noise [[texture(2)]],texture2d<half> types [[texture(12)]],uint id [[thread_position_in_grid]]){
    if(id>=farTrees){
        uint j=id-farTrees;
        int2 cell=outward(j,farSide,p)+int2(floor(p.world.xy/farStep));
        uint2 key=uint2(cell);
        float a=hash(uint3(key,83)),b=hash(uint3(key,467));
        float2 at=(float2(cell)+float2(a,b))*farStep,delta=at-p.world.xy;if(unwooded(at)||canalGround(at,p))return;
        float2 coord=toEye(delta,p)*p.chart.z+p.focus;
        float dist=length(delta);
        if(coord.y<3.||abs(coord.x)>(wide(p)+.014)*coord.y+17.||dist<286.||dist>1010.)return;
        float2 zone=climateBelt(at);
        float bare=max(zone.x,zone.y);
        if(b>1.-bare*bare)return;
        float2 patch=float2(noise.sample(tile,at/277.,level(2.)).rg);
        // The same woods as the near grid, and the skin of the far slopes.
        float grove=smoothstep(.246,.598,patch.x+.32*(patch.y-.47));
        float pick=hash(uint3(key,717));
        if(pick>.10+1.1*grove)return;
        float3 ground=treeSite(heights,at,p);
        if(ground.x<2.6||ground.y> -11.)return;
        float amount=leafy97(p,fract(7.31*b+a))*smoothstep(286.,392.,dist)*(1.-smoothstep(780.,1010.,dist))*smoothstep(2.6,7.,ground.x)
            *(1.-smoothstep(.75,1.5,ground.z))*(1.-.6*bare);
        amount*=1.-smoothstep(.02,.3,p.numTowns&&dist<560.?developed(delta,p):0.);
        float4 region=coastRegion(at);
        float H=(5.8+4.8*b)*(.62+.62*patch.x)*(.72+.45*grove)*(1.+dot(region,float4(.22,-.24,.04,.31)))*amount;
        if(H<.6)return;
        // Seated as worldV sinks the land it stands on.
        float cutoff=clamp(.84*p.climate.z+.09*p.overcast,0.,1.);
        float beyond=smoothstep(mix(535.,288.,cutoff),mix(1050.,502.,cutoff),length(coord)/p.chart.z*airThin(p));
        float base=ground.x-beyond*beyond*16.*(1.-smoothstep(0.,49.,ground.x));
        bool spire=hash(uint3(key,337))<dot(region,float4(.83,.075,.8*smoothstep(.46,.62,patch.y),0.));
        float3 tint=mix(float3(.067,.122,.079),float3(.23,.239,.109),saturate(.40*a+.46*patch.y+.10));
        tint*=1.+float3(-.25,.015,.42)*region.x+float3(.22,.06,-.08)*region.y+float3(-.14,.12,.27)*region.z+float3(-.13,.23,.04)*region.w;
        // One card apiece, in a draw of their own.
        uint n=farTrees+atomic_fetch_add_explicit(args+31,1u,memory_order_relaxed);
        trees[n]={float4(at,base,H),half4(float4(tint*(.66+.44*pick),float((spire?12u:20u)+uint(3.999*a)))),half4(spire?.9:1.22+.46*a,a,0.,grove)};
        return;
    }
    if(id>=nearCells){
        uint entry=id-nearCells, port=entry/128u;
        if(port>=uint(p.numTowns))return;
        float4 pocket=pockets[uint(slots[port])*128u+(entry&127u)];
        if(pocket.z<=0.)return;
        float4 axis=p.district[port];
        float2 delta=axis.xy+pocket.x*axis.zw+pocket.y*float2(axis.w,-axis.z);
        if(cleared104(delta,slots))return;
        float2 view=toEye(delta,p)*p.chart.z+p.focus;
        float dist=length(delta);
        if(dist>327. || view.y<3. || abs(view.x)>(wide(p)+.014)*view.y+16.)return;
        float2 at=p.world.xy+delta;
        float3 site=treeSite(heights,at,p);
        // Keep the crown on this exact triangle as the mesh changes LOD.
        float H=pocket.z*smoothstep(.68,1.61,site.x)*(1.-smoothstep(.55,1.16,site.z))
                    *(1.-smoothstep(233.,327.,dist))*leafy97(p,pocket.w);
        if(H<.45 || site.y> -2.)return;
        float r=pocket.w;
        float4 biome=coastRegion(at);
        float dry=climateBelt(at).y;
        bool tall=biome.x>.48 && r>.55;
        uint k=tall?12u+uint(r*3.99):uint(r*11.99);
        float3 tint=mix(float3(.093,.152,.069),float3(.215,.263,.113),r);
        tint*=1.+biome.z*float3(-.21,.12,.31)+biome.w*float3(-.18,.17,.13)+dry*float3(.21,.04,.12);
        float width=tall?.56:.69+.14*r;
        uint n=atomic_fetch_add_explicit(args+36,1u,memory_order_relaxed);
        atomic_fetch_add_explicit(args+13,1u,memory_order_relaxed);
        trees[n]={float4(at,site.x,H),half4(float4(tint,float(k))),half4(width,r,1.-smoothstep(137.,214.,dist),r)};
        return;
    }
    int2 cell=outward(id,160,p)+int2(floor(p.world.xy/5.12));
    uint2 key=uint2(cell);
    float a=hash(uint3(key,671)),b=hash(uint3(key,191));
    float2 at=(float2(cell)+float2(a,b))*5.12,delta=at-p.world.xy;
    if(cleared104(delta,slots)||unwooded(at)||canalGround(at,p))return;
    float2 view=toEye(delta,p);
    float2 coord=view*p.chart.z+p.focus;
    float dist=length(delta);
    if(coord.y<3.||abs(coord.x)>(wide(p)+.014)*coord.y+17.||dist>398.)return;
    float2 patch=float2(noise.sample(tile,at/277.,level(2.)).rg);
    float selection=hash(uint3(key,717));
    float2 zone=climateBelt(at);
    float scarce=max(zone.x,zone.y);
    if(selection>.95*(1.-scarce*scarce)+.019)return;
    float grove=smoothstep(.246,.598,patch.x+.32*(patch.y-.47));
    bool wooded=selection<=.067+.92*grove;
    // Follow bare and scrub slopes into open water. The forced decline is
    // anchored to the site, and vanishes before the local survey unloads.
    float exposure=0.;
    for(uint i=0;i<p.numTowns;i++){
        int code=int(-p.wings[i].w);
        if(code==9 || code==8 || code==23 || code==11 || code==4 || code==15 || code==17){
            float2 centre=delta-p.district[i].xy;
            float reach=1.-smoothstep(90.,498.,length(centre));
            exposure=max(exposure,reach*((code==9||code==11||code==23)?.92:.54));
        }
    }
    if(selection>.98-.75*exposure)return;
    float occupied=p.numTowns?developed(delta,p):0.;
    if(occupied>.01){
        if(built(delta,slots,occupiedLots,p))return;
        if(occupied>.22 && (selection>.61 || groundCoverMask(delta,p)))return;
    }
    float3 ground=treeSite(heights,at,p);
    float4 region=coastRegion(at);
    // 农庄：三格一块地，挨着路口的才盖，见 farms.metal.inc。她院子里不长野树
    const int2 plot=int2(floor((float2(cell)+.5)/3.))*3+1;const uint2 lot=uint2(plot);
    if(dist<385.&&occupied<.01){
        const float2 spot=(float2(plot)+.5+.9*(float2(hash(uint3(lot,671)),hash(uint3(lot,191)))-.5))*5.12,from=spot-p.world.xy;
        if(all(cell==plot)){raiseFarm(spot,from,length(from),hash(uint3(lot,53)),.52*(hash(uint3(lot,877))-.5),p,slots,heights,yard,chart,local,noise,types);return;}
        if(distance(at,spot)<9.2){const Croft place=croftSite(delta,ground.x,ground.y,p);if(place.amount>.3&&(hamlet(place,farmWarp(place.site))>.0||fishingReach(place.site)>.3))return;}
    }
    // The low strand is not selected by the upland forest probability.
    // Reserve the same instance for either a marsh clump or a larger tree.
    if(ground.x>.06 && ground.x<6. && ground.y<-.24 && ground.y> -58.
       && occupied<.01 && dist<327. && !built(delta,slots,occupiedLots,p)){
        float4 bank=banksAt(at,p,types);
        float gap=-ground.y;
        float2 front=waterfront(delta,p);
        float harbour=districtFootprint(front)*smoothstep(51.,119.,front.y);
        float cover=smoothstep(.21,.70,patch.y+.32*patch.x-.13);
        float2 margin=float2(noise.sample(tile,at/144.,level(1.36)).rg)-.46;
        float open=smoothstep(-.16,.18,margin.x+.72*margin.y+.51*(patch.y-.46));
        float wet=smoothstep(-.09,.72,ground.x)*(1.-smoothstep(2.,4.1,ground.x));
        float flats=smoothstep(.14,.69,bank.z)*wet;
        float warm=saturate(region.w+.59*region.z);
        float swamp=flats*warm*(1.-smoothstep(7.,28.,gap));
        float dune=bank.x*smoothstep(7.,18.,gap)*smoothstep(.44,2.09,ground.x);
        float heath=(1.-softShore(bank))*smoothstep(2.4,8.,gap)*smoothstep(1.,3.,ground.x);
        float density=saturate(flats*1.15+dune*.81+heath*.65)*(.21+.91*cover);
        density*=(.12+.86*open)*(1.-harbour)*(1.-smoothstep(.25,.88,ground.z))*(1.-smoothstep(4.,6.,ground.x));
        if(selection<density){
            bool roots=swamp>.14 && b<.28+.76*warm;
            uint family=roots?40u:flats>.18?32u:dune>.19?36u:44u;
            float size=roots?3.27+2.64*b:family==32u?1.17+1.74*b:family==36u?1.33+1.49*a:2.41+1.76*b;
            float H=size*(.73+.49*cover)*(1.-smoothstep(213.,327.,dist))*leafy97(p,fract(7.31*b+a));
            if(H<.18)return;
            float3 pigment=roots?float3(.073,.121,.056):family==32u?float3(.225,.248,.075):family==36u?float3(.413,.354,.17):float3(.165,.19,.079);
            pigment*=.74+.48*patch.x+.18*a;
            float width=roots?1.72:family==44u?1.63:2.57;
            float lod=1.-smoothstep(99.,197.,dist);
            uint j=atomic_fetch_add_explicit(args+36,1u,memory_order_relaxed);
            atomic_fetch_add_explicit(args+13,1u,memory_order_relaxed);
            trees[j]={float4(at,ground.x,H),half4(float4(pigment,float(family+uint(3.999*a)))),half4(width,a,lod,cover)};
            return;
        }
    }
    if(!wooded)return;
    if(ground.x<1.72||ground.y> -5.8)return;
    float4 kind=banksAt(at,p,types);
    if(-ground.y<dot(kind.xyz,float3(19.,12.,33.))+(1.-softShore(kind))*6.)return;
    Croft farm=croftSite(delta,ground.x,ground.y,p);
    float field=fieldCover(farm,ground.z,zone);
    float hedge=0.,spared=1.;
    if(field>.025 && occupied<.01){
        float2 row=farmWarp(farm.site);
        float margin=min(abs(row.y),abs(row.x-72.*round(row.x/72.)));
        hedge=smoothstep(1.,2.8,margin)*(1.-smoothstep(3.6,6.,margin));
        // The slope under a tree shifts a little with the detail of the ground. One on the
        // edge of a field shrinks away with it, and is never there and gone.
        spared=smoothstep(0.,.12,selection-field*(.93-.72*hedge));
        if(spared<=0.)return;
    }
    bool conifer=hash(uint3(key,337))<dot(region,float4(.83,.075,.27,0.));
    float family=hash(uint3(key,414));
    uint group=family<.15+.48*region.y?4u:family>.74-.34*(region.z+region.w)?8u:0u;
    // Palms keep to the warm lowland by the water; deep woods close up.
    float hot=max(region.w,.8*zone.y*step(.02,zone.y));
    bool palm=!conifer && hash(uint3(key,808))<hot*(1.-smoothstep(5.,17.,ground.x))*(1.-smoothstep(24.,70.,-ground.y))*.85;
    bool thick=!palm && !conifer && ground.y< -14. && hash(uint3(key,555))<.50*smoothstep(.55,.95,grove);
    if(palm)group=16u;else if(thick)group=20u;
    uint k=(conifer?12u:group)+uint(3.999*hash(uint3(key,102)));

    float wet=smoothstep(6.,30.,-ground.y);
    float2 town=waterfront(delta,p);
    float district=districtFootprint(town)*smoothstep(74.,135.,town.y);
    wet*=1.-.68*district;
    float mature=hash(uint3(key,209));
    float H=(2.85+5.44*b)*(.71+.76*patch.x)*(.40+.62*wet)*(1.-smoothstep(251.+58.*a,359.+37.*b,dist))*leafy97(p,fract(7.31*b+a));
    H*=smoothstep(1.68,4.59,ground.x)*(1.+dot(region,float4(.29,-.24,.04,.31)));
    H*=1.-smoothstep(.58,.97,district);
    H*=1.-.28*occupied;
    H*=mix(.64,1.24,smoothstep(.11,.81,mature+.17*grove));
    H*=(1.-.59*scarce)*(1.-.84*exposure);
    H*=spared*(1.-field*(.55-.27*hedge));
    // A cliff carries small shrubs in protected ledges. Fade height
    // before rejecting the tree, even on a changing parent triangle.
    H*=1.-smoothstep(.62,1.56,ground.z);
    H*=.78+.32*smoothstep(.13,.74,grove)+.12*(b-.5);
    if(H<.45)return;
    float3 tint=mix(float3(.067,.122,.079),float3(.23,.239,.109),saturate(.52*a+.48*patch.y+.12*(mature-.4)));
    tint*=1.+float3(-.25,.015,.42)*region.x+float3(.22,.06,-.08)*region.y+
          float3(-.14,.12,.27)*region.z+float3(-.13,.23,.04)*region.w;
    float lod=1.-smoothstep(127.,243.,dist);
    float width=conifer?.54+.30*b:mix(.97,1.52,mature)+(group==4?.18:0.);
    if(palm){width=1.06;H=max(H,min(H*1.5,5.2));}
    if(thick)width=1.5+.5*mature;
    // 243 以外只剩一张片，归到远处那一笔，不再空跑另外两张
    uint j=dist>247.?farTrees+atomic_fetch_add_explicit(args+31,1u,memory_order_relaxed):atomic_fetch_add_explicit(args+36,1u,memory_order_relaxed);
    if(j<farTrees)atomic_fetch_add_explicit(args+13,1u,memory_order_relaxed);
    trees[j]={float4(at,ground.x,H),half4(float4(tint*(.64+.53*selection),float(k))),half4(width,a,lod,grove)};
}
// A card is small against the air it hangs in: the haze is worked out at its
// corners, and the light once, not at every leaf.
struct Woods{float4 clip [[position]];float2 uv;half3 crown;half3 tint [[flat]],sun [[flat]],to [[flat]];half4 veil,horizon;};
float2 cardCorner(uint i){
    constexpr float2 corners[6]={float2(0,0),float2(1,0),float2(0,1),float2(0,1),float2(1,0),float2(1,1)};
    return corners[i%6];
}
vertex Woods woodsV(uint id [[instance_id]],uint corner [[vertex_id]],constant Params& p [[buffer(0)]],
    device const GroveTree* trees [[buffer(1)]],texture2d<half> sky [[texture(5)]]){
    GroveTree tree=trees[id];
    uint layer=corner/6;
    float lod=tree.habit.z;
    Woods none={};none.clip=float4(2.,2.,-1.,1.);
    if(layer && lod<.016)return none;
    float2 v=cardCorner(corner);
    float H=tree.base.w;
    float2 centre=toEye(tree.base.xy-p.world.xy,p)*p.chart.z+p.focus;
    float width=tree.habit.x,a=tree.habit.y;
    uint k=uint(tree.tint.w);
    bool salt=k>=32,palm=!salt && k>=16 && k<20,stand=!salt && k>=20;
    if(salt)k-=32;
    bool spire=!salt && k>=12 && k<16;
    float3 tint=float3(tree.tint.xyz);
    tint*=1.+.4*aloft(p);      // 从高处看，留着的几棵和山坡一个深浅，不然是满山小黑点
    float scale=1.,lift=0.,dx=0.,dz=0.;
    if(salt && layer){
        if(layer==2 && k<8)return none;
        scale=(layer==1?.79:.52)*lod;
        dx=(layer==1?-.36:.46)*width*(a>.5?1.:-1.);
        dz=layer==1?.21:-.18;
        k=(k&12u)+((k+layer)&3u);
        tint*=layer==1?.78:.94;
    }else if(layer==1){
        // A second, offset crown changes depth across its width.
        scale=lod*(spire?.78:.69);
        dx=(a-.5)*.59;dz=-.21;
        lift=spire?.012:.104;
        tint*=float3(.79,.86,.78);
        k=spire||palm||stand?(k&~3u)+(k+1)%4:(k+5)%12;
    }else if(layer==2){
        // Low shrubs at the edge of the stand bridge the gap to the ground.
        scale=lod*(.31+.27*a);
        dx=(.5-a)*.95;dz=-.36;width=1.97;lift=.083;
        tint*=float3(.94,.88,.64);k=(k+7)%12;
    }
    if(spire)width*=.60; // their cards are drawn out to the full cell
    float lateral=(v.x-.5)*scale*width;
    float elevation=tree.base.z+H*(lift+v.y*scale)-min((salt?.105:.23)*H*scale+.17,1.79);
    // The cards lean a little, each its own way: where two crowns change places
    // in depth, one passes through the other instead of the whole card flipping.
    float lean=(fract(a*17.3)-.5)*.9;
    float2 xy=centre+H*p.chart.z*float2(lateral+dx,dz+lean*lateral+.22*(v.y-.5)*scale);
    float3 eye=float3(xy.x,elevation*p.chart.z-p.eye,xy.y);
    float flip=fract(a*31.)>.5?1.:-1.;
    float2 uv=(float2(k%4,k/4)+.012+.976*float2(.5-flip*(v.x-.5),1.-v.y))*float2(.25,salt?.25:1./6.);
    float4 clip=projectHull(eye,p);
    Haze air=coastHaze(length(centre)/p.chart.z,elevation,(float2(.5,-.5)*clip.xy/clip.w+.5)*float2(p.width,p.height),p,sky);
    return {clip,uv,half3(half(salt?flip*2.:flip),half(v.y),tree.habit.w),half3(tint),half3(sunlightColor(p)*(1.-p.overcast)),half3(sunDir(p)),half4(half3(air.veil),half(air.clear)),half4(half3(air.horizon),half(air.edge))};
}
fragment DistrictPixel woodsF(Woods v [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> atlas [[texture(4)]],texture2d<half> belt [[texture(5)]]){
    half4 leaf=abs(v.crown.x)>1.5h?belt.sample(tile,v.uv):atlas.sample(tile,v.uv);
    if(leaf.w<.098h)discard_fragment();
    // Alpha-to-coverage keeps subpixel branches rather than stamping
    // the same hard-edged silhouette onto each level of the hillside.
    float coverage=smoothstep(.098,.70,float(leaf.w));
    uint mask=0xffffffffu;
    if(coverage<.999){
        float seed=fract(52.982*fract(dot(floor(v.clip.xy),float2(.06711056,.00583715))));
        mask=p.rasterCount<2.?uint(coverage>seed):((1u<<uint(4.*coverage+seed))-1u);
    }
    float3 pigment=float3(leaf.xyz/leaf.w);
    float3 L=float3(v.to);
    float2 slope=(pigment.yz*2.-1.)*float2(-sign(float(v.crown.x)),1.);
    float3 N=normalize(float3(slope.x,slope.y+.24,-sqrt(max(.09,1.-dot(slope,slope)))));
    float sun=saturate(dot(N,L)*.88+.23);
    float high=smoothstep(.12,.88,float(v.crown.y));
    float ao=mix(.32,1.,high)*mix(1.,.66,float(v.crown.z)*(1.-high));
    float3 c=float3(v.tint)*(.17+1.37*pigment.x);
    c=mix(c,float3(.145,.118,.076),1.-smoothstep(.04,.14,pigment.x));
    c*=ao*(float3(.61,.722,.84)+float3(v.sun)*(.072+.945*sun));
    c+=float3(.081,.064,.022)*high*sun*pigment.x*pigment.x*(1.-p.overcast);
    return {half4(seenThrough(half3(shoreLight(c,p)),{v.veil.xyz,v.horizon.xyz,v.veil.w,v.horizon.w}),1.h),mask};
}
