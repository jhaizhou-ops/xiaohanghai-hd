// World-space sediment fields. No dependence on camera heading, distance,
// wave phase or cache slot. Weights are sand, cobble, tidal mud, headland.
float4 shoreType(float2 at){
    float4 zone=coastRegion(at);
    float2 uv=at/96.;
    float2 b=float2(dot(uv,float2(1.77,2.13)),dot(uv,float2(-2.4,1.73)));
    float swell=sin(b.x+.63*sin(b.y*.61))+ .56*sin(1.93*b.y)+.33*sin(3.41*b.x+.74*b.y);
    float creek=sin(.58*b.x-.67*b.y+.52*sin(b.x*1.57));
    float cap=smoothstep(.49,1.35,swell+.21*zone.x-.32*zone.w);
    float cobble=smoothstep(.29,.92,creek+.43*zone.x+.16*zone.y-.44*zone.w);
    float soft=1.-smoothstep(-.82,.53,swell+.24*zone.x-.23*zone.y-.54*zone.w-.16*zone.z);
    float tidal=smoothstep(.29,.92,-creek+.61*zone.z+.21*zone.w-.39*zone.y-.31*zone.x);
    float4 out=float4(soft*(1.-cobble)*(1.-tidal),soft*cobble,soft*tidal*(1.-cobble),cap);
    // Model the approaches as a sequence of spits and sheltered pockets.
    // Bias sections of each coast, fading back to the regional fields.
    float2 relative=at-float2(1187.,359.)*96.;
    float along=relative.y;
    float reach=1.-smoothstep(335.,565.,abs(relative.x));
    float hollow=reach*smoothstep(186.,278.,along)*(1.-smoothstep(388.,479.,along));
    out=mix(out,float4(.98,.01,0,0),hollow);
    out=mix(out,float4(.02,.95,0,0),reach*smoothstep(424.,500.,along)*(1.-smoothstep(590.,677.,along)));
    out=mix(out,float4(0.,0.,0.,1.),reach*smoothstep(595.,697.,along)*(1.-smoothstep(749.,845.,along)));
    float2 strait=at-float2(1211.,376.)*96.;
    float span=1.-smoothstep(168.,292.,abs(strait.y));
    out=mix(out,float4(.05,.92,0,0),span*smoothstep(122.,181.,-strait.x)*(1.-smoothstep(246.,319.,-strait.x)));
    out=mix(out,float4(0.,0.,0.,1.),span*smoothstep(284.,364.,-strait.x)*(1.-smoothstep(405.,517.,-strait.x)));
    float2 bay=at-float2(2083.,447.)*96.;
    float estuary=(1.-smoothstep(405.,624.,abs(bay.x)))*smoothstep(95.,194.,bay.y)*(1.-smoothstep(385.,486.,bay.y));
    out=mix(out,float4(.055,0.,.945,0.),estuary);
    // Around sheltered northern sounds and limestone coves, keep
    // alternating stretches of raised cobble and exposed, broken rock.
    float2 sound=at-float2(1323.,214.)*96.;
    float northBar=(1.-smoothstep(64.,140.,abs(sound.y)))*smoothstep(-58.,-11.,-sound.x);
    out=mix(out,float4(.02,.98,0.,0.),northBar);
    float2 pocket=at-float2(1414.,357.)*96.;
    float shelf=1.-smoothstep(51.,119.,length(pocket));
    out=mix(out,float4(.018,.945,0.,.03),shelf);
    // Wind-exposed sound with a submerged ridge and two rocky spurs.
    float2 bank=at-float2(1377.,138.)*96.;
    float edge=1.-smoothstep(100.,188.,length(bank));
    out=mix(out,float4(.0,.0,.0,1.),edge);
    // P18. The lagoon is protected by sandy barrier strips, with low
    // marsh bedding behind them. Shape it in the cached sediment field.
    float2 venezia=at-float2(1337.,310.)*96.;
    float lag=1.-smoothstep(350.,657.,length(venezia));
    float dunes=.13+.61*smoothstep(-.16,.84,creek+.37*swell);
    out=mix(out,float4(dunes,0.,1.-dunes,0.),lag);
    return out;
}
float softShore(float4 f){return saturate(f.x+f.y+f.z);}
float intertidal(float2 at,float time){
    // Time follows the water simulation. Tide phase is independent of zoom.
    return .31*sin(.074*time+dot(at,float2(.00037,-.00063)));
}
// A 384² window covers every visible vertex, even at the most distant
// whole-ship framing. Quantize the origin to full cells for stable reuse.
float2 depositOrigin(constant Params& p){return float2((uint2(p.world.xy)+48u)/96u)*96.;}
kernel void deposits(constant Params& p [[buffer(0)]],texture2d<half,access::write> out [[texture(12)]],texture2d<half> load [[texture(14)]],
        uint2 id [[thread_position_in_grid]]){
    float2 world=depositOrigin(p)+(float2(id)-192.)*6.;
    float4 bank=shoreType(world);
    float s=float(load.sample(tile,(world/96.+.5)/float2(2500,1250),level(0)).r);
    float bars=saturate(.33+.31*sin(world.y*.048+world.x*.03)+.23*sin(.057*world.x));
    bank=mix(bank,float4(.14+.34*bars,.017,.835-.34*bars,0.),smoothstep(.04,.88,s));
    out.write(half4(bank),id);
}
// 近岸的水用得着、又只跟地方有关的三样，和上面那张一起存好，每个像素不用现算：
// 0 岸底是沙是石是泥 1 四周五十步的平均（见 waterKind），w 是水下沙洲的纹 2 地貌区
kernel void shoalMap(constant Params& p [[buffer(0)]],texture2d<half> types [[texture(12)]],texture2d_array<half,access::write> out [[texture(13)]],uint2 id [[thread_position_in_grid]]){
    const float2 at=depositOrigin(p)+(float2(id)-192.)*6.,uv=(float2(id)+.5)/384.,s=1./(6.*384.);
    const half4 wide=.25h*(types.sample(lin,uv+float2(51.,19.)*s,level(0))+types.sample(lin,uv+float2(-19.,51.)*s,level(0))
                          +types.sample(lin,uv+float2(-51.,-19.)*s,level(0))+types.sample(lin,uv+float2(19.,-51.)*s,level(0)));
    const float4 region=coastRegion(at);const float2 bands=shoalBands(strataFrame(at,region));
    out.write(types.read(id),id,0);out.write(half4(wide.xyz,half(bands.x*(.47+.53*bands.y))),id,1);out.write(half4(region),id,2);
}
float4 banksAt(float2 at,constant Params& p,texture2d<half> types){
    return float4(types.sample(lin,((at-depositOrigin(p))/6.+192.5)/384.,level(0)));
}
// What hangs in the water drifts: mud and clear sand water run into each other over a
// ship's length and more, where the banks they come from may change within a few steps.
float4 waterKind(float2 at,float4 bank,float depth,constant Params& p,texture2d<half> types){
    float off=smoothstep(2.,20.,depth);
    if(off<=0.)return bank;
    float4 wide=.25*(banksAt(at+float2(51.,19.),p,types)+banksAt(at+float2(-19.,51.),p,types)
                    +banksAt(at+float2(-51.,-19.),p,types)+banksAt(at+float2(19.,-51.),p,types));
    return mix(bank,wide,off);
}
