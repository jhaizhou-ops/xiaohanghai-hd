// Generate only the clumps inside the view. A fixed world cell owns a
// boulder, including all of its angles, so motion cannot reroll the coast.
// Keep the 32-byte instance. World positions need float precision;
// local scales, angles and geological weights fit in half precision.
struct Shingle { float4 at;half4 form;half4 bed; };
kernel void emptyBeach(device uint* args [[buffer(1)]],uint i [[thread_position_in_grid]]){
    for(int j=0;j<40;j++)args[j]=0;
    args[30]=6;args[24]=504;args[35]=18;        // 30 远处的树 35 近处的树，都按点号画
    args[8]=18;args[12]=12;
}
kernel void findReefs(constant Params& p [[buffer(0)]],device atomic_uint* args [[buffer(1)]],
    device const uchar* roomMap [[buffer(3)]],constant int* slots [[buffer(4)]],
    device const half2* heights [[buffer(5)]],device Shingle *stones [[buffer(2)]],texture2d<half> chart [[texture(0)]],
    texture2d<half> local [[texture(1)]],texture2d<half> noise [[texture(2)]],texture2d<half> types [[texture(12)]],uint id [[thread_position_in_grid]]){
    int2 cell=int2(id%160,id/160)+int2(floor(p.world.xy/3.6))-80;
    float a=hash(uint3(uint2(cell),221)),b=hash(uint3(uint2(cell),931));
    float2 at=(float2(cell)+float2(a,b))*3.6,delta=at-p.world.xy;
    float2 view=float2(dot(delta,p.world.zw),delta.x*p.world.w-delta.y*p.world.z);
    float2 coord=view*p.chart.z+p.focus;
    if(coord.y<6.||abs(coord.x)>(wide(p)+.034)*coord.y+6.||dot(delta,delta)>270.*270.||cleared104(delta,slots)||flatLand(at)>.35||canalGround(at,p))return;
    // Salt marshes here carry reed and sand detail, not exposed bedrock.
    float2 lag=at-float2(1337.,310.)*96.;
    if(dot(lag,lag)<334.*334.)return;
    float boundary=bankMask(waterfront(delta,p));
    if(boundary>=.68)return;
    // Keep the working face and the water in front of the piers clear.
    // Only the unbuilt ends of the beach can carry a rock cluster.
    for(uint i=0;i<p.numTowns;i++){
        float2 q=crossing(delta,i,p);
        if(q.y< -44.||q.y>p.apron[i].w+14.||abs(q.x)>p.apron[i].z+9.)continue;
        float2 edge=townRim(q.x,i,p);
        if(q.y<edge.x+7. && (edge.y>.06 || abs(q.x)<p.apron[i].z*.68 || q.y>6.))return;
    }
    float d=coastField(at,delta,p,chart,local,noise,types).x;
    if(d < -28.||d>26.)return;
    float4 kind=banksAt(at,p,types);
    float soft=softShore(kind);
    float chain=sin(dot(at,float2(.096,-.137))+.34*a);
    float outer=smoothstep(1.7,5.,d);
    float reef=max(kind.w,.29*(1.-soft))*smoothstep(-.52,.54,chain)*outer;
    float channel=kind.w*smoothstep(.1,1.1,d)*(1.-smoothstep(3.5,5.5,d));
    // In bays cut back from the original bank, expose an interrupted
    // ridge on the old ledge. Check the unmodified navigation distance,
    // so no cluster reaches the protected route or a patched port.
    float4 region=coastRegion(at);
    float2 frame=strataFrame(at,region);
    float2 seams=shoalBands(frame);
    float original=originalShore(at,delta,p,chart,local).x;
    // Keep each outcrop, including satellite fragments, landward of
    // the original channel. Detached shelves occupy eroded pockets.
    if(original>11.65)return;
    float shoal=0.;
    if(d>7. && kind.w>.36 && boundary<.01){
        float ridge=1.-smoothstep(2.8,6.,abs(original-1.5+1.9*chain));
        shoal=ridge*smoothstep(.3,.82,kind.w)*smoothstep(-.64,.32,chain)*smoothstep(7.,12.,d);
    }
    float reefBelt=smoothstep(-5.,.6,d)*(1.-smoothstep(12.,24.,d));
    float reefSuit=(1.-soft)*(1.-smoothstep(.0,.37,boundary));
    float slab=reefBelt*reefSuit*smoothstep(.16,.85,seams.x+.24*seams.y);
    float point=smoothstep(.05,.88,seams.y+.42*kind.w)*slab;
    if(d>6.4+5.9*reef && shoal<.07 && slab<.12)return;
    float collapse=0.,seat=0.;
    if(d< -5.2-6.7*kind.y){
        if(soft>.34 || boundary>.012 || (p.numTowns && developed(delta,p)>.005))return;
        float3 site=treeSite(heights,at,p);
        float ramp=smoothstep(.24,1.03,site.z)*smoothstep(1.2,4.5,site.x);
        float fracture=abs(fract(frame.x*.034+.011*site.x)-.5);
        float apron=(1.-smoothstep(13.,28.,-d));
        collapse=ramp*apron*(.42+.58*seams.x)*(1.-.77*smoothstep(.09,.48,fracture));
        if(collapse<.095 || hash(uint3(uint2(cell),511))>collapse*.81)return;
        seat=site.x;
    }
    float group=smoothstep(.305,.669,float(noise.sample(tile,at/181.,level(.7)).g));
    float chance=hash(uint3(uint2(cell),49));
    float scatter=mix(.23+.69*group,.018+.91*kind.y+.082*kind.z,soft);
    if(collapse<=0. && chance>max(max(.93*shoal,.94*slab),scatter+.39*kind.w+.65*reef-.86*channel-.61*smoothstep(.1,7.,d)))return;
    float r=hash(uint3(uint2(cell),58));
    float height=(.44+2.38*r*r)*(.49+1.04*group);
    float size=(.5+2.43*r)*(.69+.81*group);
    float scale=mix(1.,.15+.17*b+.11*kind.y,soft);
    size*=scale*(1.+.16*kind.w);
    height*=scale*(1.+.54*kind.w+.28*reef);
    float vis=(1.-smoothstep(164.,268.,length(delta)))*(1.-smoothstep(.04,.68,boundary))*leafy97(p,b);      // 镜头高了，和树一起一块块沉下去
    float base=-.36-.128*max(0.,d)+max(0.,-d)*.43;
    base=mix(base,-.19+.13*max(-d,0.)-.041*d,soft);
    if(d<0.&&kind.y>.26)base=mix(base,.174*(-d)-.19,kind.y);
    base+=1.68*reef;
    if(reef>.09){
        size*=min(1.17,max(.23,(13.45-d)/(2.14*size)));
        height=min(height+1.37*reef,1.25*size+.21);
        base=min(base,.21*size-.15);
    }
    if(shoal>.07){
        size=clamp((1.56+2.08*r)*sqrt(shoal),.45,2.82);
        height=size*(.54+.62*b);
        base=-.47-.61*(1.-shoal);
    }
    if(d< -1.)base+=kind.w*.41*min(-d,6.);
    if(soft>.38 && d<0.){
        float ground=reliefAt(at,delta,view,p,chart,local,noise,types).x;
        base=ground-height*.41;
    }
    float mesa=slab*(.77+.19*region.x);
    float pillar=point*smoothstep(.50,.90,r+.29*group)*(1.-smoothstep(6.,14.,d));
    float strike=.182-.462*region.x+.213*region.z+.044*(a-.5);
    size=mix(size,3.3+1.9*r,mesa);
    float stock=.56+1.28*seams.y+1.31*r;
    float stackHeight=2.31+7.72*region.y+5.61*region.w+2.84*region.z;
    height=mix(height,stock,mesa)+pillar*stackHeight;
    base=mix(base,-.54-.38*(1.-seams.y),slab);
    if(collapse>0.){
        size=1.48+(.85+2.8*r)*sqrt(collapse);
        height=size*(.87+.87*b+.38*region.y);
        base=seat-.51*height;
        mesa=.64;pillar=.31;
        vis*=1.-smoothstep(112.,235.,length(delta));
    }
    // In the global distance grid each component of the gradient is
    // bounded by one. The rendered estuary mask only cuts further inland.
    // A local patch can have much steeper gradients. Its green channel
    // stores distance to the first potentially navigable bilinear corner.
    float room=(13.48-original)*.70;
    for(int i=0;i<4;i++){
        float2 rel=delta-p.sites[i].xy;
        float box=max(abs(rel.x),abs(rel.y));
        if(box<253.){
            uint2 texel=uint2(floor(rel*.5+p.sites[i].zw));
            // 1 cell for interpolation, half a cell for nearest sampling.
            room=min(252.84-box,float(local.read(texel).g)-3.18);
            break;
        }
        room=min(room,box-253.16);
    }
    // A shore can be navigable before its exposed rock caps are generated.
    // Bound each entire clump by the baked swept lanes, independently of
    // which boats or phases happen to be visible in this frame.
    for(uint i=0;i<p.numTowns;i++){
        int port=slots[i];
        if(port<0 || port>=97)continue;
        float4 d=p.district[i];
        float2 q=delta-d.xy;
        int2 cellID=int2(floor(float2(dot(q,d.zw),q.x*d.w-q.y*d.z)/6.))+48;
        if(all(cellID>=0) && all(cellID<96))
            room=min(room,float(roomMap[port*9216+cellID.y*96+cellID.x])*.125);
    }
    float radius=max(0.f,room*(1./2.94));
    size=min(size,radius);
    if(size<.2)return;
    height=min(height,size*(1.46+1.82*pillar));
    // Stone, accompanying fragments and the footprint pass share an axis.
    float angle=mix(a,fract(strike),smoothstep(.13,.62,slab));
    uint j=atomic_fetch_add_explicit(args+25,1u,memory_order_relaxed);
    atomic_fetch_add_explicit(args+9,1u,memory_order_relaxed);
    stones[j]={float4(at,base,vis),half4(float4(size,height,angle,b)),half4(float4(mesa,pillar,collapse,region.x))};
}
inline float2 orientStone(float2 xy,float seed){
    float angle=3.14159*seed;
    float c=cos(angle),s=sin(angle);
    return float2(c*xy.x-s*xy.y,s*xy.x+c*xy.y);
}
inline Shingle rockPart(Shingle s,uint piece){
    if(s.bed.z>0. && piece){
        float phase=6.28*s.form.w+2.45*piece;
        s.at.xy+=float2(cos(phase),sin(phase))*s.form.x*.77;
        s.at.z+=s.form.y*(piece==1?.23:.15);
        s.form.xy*=piece==1?half2(.66h,.71h):half2(.49h,.62h);
        s.form.z=fract(s.form.z+.15*piece);
        return s;
    }
    if(piece==2){
        float2 dir=float2(cos(6.28*s.form.w+2.29),sin(6.28*s.form.w+2.29));
        s.at.xy+=s.form.x*dir*1.42;
        s.at.z=clamp(s.at.z*.53,-.23,.19);
        s.form.xy*=half2(.29+.24*s.form.z,.21+.23*s.form.w);
        s.form.z=fract(s.form.w*3.17);
    }else if(piece==1){
        s.at.xy+=s.form.x*float2(cos(6.28*s.form.w),sin(6.28*s.form.w))*1.21;
        s.at.z=min(.53f,s.at.z+.09);
        s.form.xy*=half2(.58,.47);s.form.z=1.-s.form.z;
    }
    return s;
}
vertex GroundOut shingleV(constant Params& p [[buffer(0)]],device const Shingle* stones [[buffer(1)]],
        constant ushort* corners [[buffer(2)]],uint corner [[vertex_id]],uint j [[instance_id]]){
    // A rounded lump of eight sides, then broken: four planes, thrown by the
    // stone's own seed, shear it off wherever it stands out beyond them.
    // Three pieces of five rings, eight round. The corners are not shared: the
    // GPU would shade two faces in one quad, and their slopes would mix there.
    uint id=corners[corner];
    // 九十个单位外，旁边那两块小的早就看不清了：只画当中一块。两块小的在七十到九十之间缩没，不是一下不见
    const float away=id<40?0.:length(stones[j].at.xy-p.world.xy);
    if(away>90.){GroundOut none={};none.position=float4(2.,2.,-1.,1.);none.clip[0]=none.clip[1]=-1.;return none;}
    Shingle s=rockPart(stones[j],id/40);
    if(away>70.)s.form.xy*=half((90.-away)*.05);
    uint side=id%8,ring=id/8%5;
    float seed=s.form.z*6.28,other=float(s.form.w)*6.28;
    float slab=float(s.bed.x),pillar=float(s.bed.y);
    constexpr float reach[5]={1.24,1.13,.95,.58,0.},rise[5]={-2.,.12,.56,.86,.98};
    float theta=.785398*side+seed*.35+.19*ring+.26*sin(seed*3.+2.4*side);
    float2 axis=float2(cos(theta),sin(theta));
    float jag=.95+.15*sin(seed+4.39*side+other)+.07*sin(5.1*other+2.7*side+1.9*ring);
    float2 xy=axis*reach[ring]*jag*mix(float2(1.18,.80),float2(1.36,.72),slab);
    xy.x+=pillar*(.10-.20*s.form.w)*float(ring);
    float up=rise[ring]*(1.+.09*sin(seed+side*3.41)*float(ring==1||ring==2));
    float3 shape=float3(xy,up),face=float3(axis,ring==4?2.:.35*float(ring));
    if(ring){
        for(uint k=0;k<4;k++){
            float turn=other*(1.+.37*k)+1.83*k,lie=k==0?1.55:.25+.42*fract(.61*k+seed);
            float3 n=normalize(float3(cos(turn),sin(turn),lie));
            float past=dot(shape,n)-(k==0?.74:.70+.18*fract(seed*1.7+.39*k));
            if(past>0.){shape-=past*n;face=mix(face,n*1.6,.8);}
        }
        shape.z=max(shape.z,-.4);
    }
    xy=shape.xy;
    float h=s.at.z+s.form.y*(shape.z*1.12+xy.x*(s.form.w-.5)*.34);
    float2 at=s.at.xy+s.form.x*orientStone(xy,s.form.z);
    float2 d=at-p.world.xy;
    float2 view=float2(dot(d,p.world.zw),d.x*p.world.w-d.y*p.world.z);
    float2 pos=view*p.chart.z+p.focus;
    h=mix(-2.f,h,s.at.w);
    float3 xyz=float3(pos.x,h*p.chart.z-p.eye,pos.y);
    float2 outward=orientStone(face.xy,s.form.z);
    half3 normal=half3(dot(outward,p.world.zw),max(.08,face.z),outward.x*p.world.w-outward.y*p.world.z);
    float tilt=dot(at-s.at.xy,float2(s.form.zw)-.5)*.97+s.form.z*3.3;
    return trimLand({projectHull(xyz,p),xyz,at/247.,-9999.f,h,normal,half(tilt),half4(0.)},p);
}
// 量岸：画出来的岸线离这一点多远（负的在岸里），和导航用的岸线并排。只在 LAND_DUMP 时跑，查船身有没有进陆地
kernel void drawnShore(constant Params& p [[buffer(0)]],device float2* out [[buffer(1)]],constant float4& grid [[buffer(2)]],
    texture2d<half> chart [[texture(0)]],texture2d<half> local [[texture(1)]],texture2d<half> noise [[texture(2)]],texture2d<half> types [[texture(12)]],uint2 id [[thread_position_in_grid]]){
    float2 delta=(float2(id)-.5*grid.y)*grid.x+grid.zw;
    out[id.y*uint(grid.y)+id.x]=float2(coastField(p.world.xy+delta,delta,p,chart,local,noise,types).x,originalShore(p.world.xy+delta,delta,p,chart,local).x);
}
// 空气墙的尺子（main/qa/空气墙）：每一点画出来的地面多高、导航的岸多远、画出来的岸多远。只在 LAND_SWEEP 时跑
kernel void seenLand(constant Params& p [[buffer(0)]],device half4* out [[buffer(1)]],constant float4& grid [[buffer(2)]],
    texture2d<half> chart [[texture(0)]],texture2d<half> local [[texture(1)]],texture2d<half> noise [[texture(2)]],texture2d<half> types [[texture(12)]],uint2 id [[thread_position_in_grid]]){
    float2 delta=(float2(id)-.5*grid.y)*grid.x+grid.zw,at=p.world.xy+delta;const float n=originalShore(at,delta,p,chart,local).x;
    if(n>40.||n<-130.){out[id.y*uint(grid.y)+id.x]=half4(n>0.?-6.:6.,n,n,0.);return;}
    out[id.y*uint(grid.y)+id.x]=half4(half2(reliefAt(at,delta,toEye(delta,p),p,chart,local,noise,types)).x,n,coastField(at,delta,p,chart,local,noise,types).x,0.);
}
