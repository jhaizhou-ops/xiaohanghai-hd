// Soft climate belts in the compressed game grid. These are art controls,
// not an assertion about geology. The Atlantic is the neutral material.
// Components are northern, Mediterranean, Fujian and humid tropical.
float4 coastRegion(float2 world){
    float2 g=world/96.;
    float north=(1.-smoothstep(247.,307.,g.y)) *
        smoothstep(1090.,1180.,g.x)*(1.-smoothstep(1450.,1600.,g.x));
    float basin=smoothstep(1195.,1242.,g.x)*(1.-smoothstep(1510.,1570.,g.x))
        *smoothstep(274.,329.,g.y)*(1.-smoothstep(400.,455.,g.y));
    float east=1.-smoothstep(.42,1.,length((g-float2(2082.,443.))/float2(85.,65.)));
    float belt=smoothstep(437.,527.,g.y)*(1.-smoothstep(703.,792.,g.y));
    float humid=max(1.-smoothstep(861.,1040.,g.x),smoothstep(1860.,1970.,g.x));
    return saturate(float4(north,basin,east,humid*belt*(1.-east)));
}

// Tundra and dry coastal belts, parameterised in compressed chart cells.
float2 climateBelt(float2 at){
    float2 g=at/96.;
    float euro=smoothstep(1080.,1210.,g.x)*(1.-smoothstep(1480.,1570.,g.x));
    float ice=1.-smoothstep(130.-35.*euro,238.-69.*euro,g.y);
    ice=max(ice,smoothstep(970.,1120.,g.y));
    float dry=smoothstep(1220.,1360.,g.x)*(1.-smoothstep(1660.,1755.,g.x))*
        smoothstep(347.,414.,g.y)*(1.-smoothstep(514.,582.,g.y));
    dry=max(dry,1.-smoothstep(.23,1.,length((g-float2(1348.,784.))/float2(64.,106.))));
    dry=max(dry,1.-smoothstep(.24,1.,length((g-float2(701.,684.))/float2(52.,71.))));
    // Southern Iceland has an open, windswept fringe. Makran and the
    // lower Sindh shore likewise must not inherit a tropical forest belt.
    ice=max(ice,.68*(1.-smoothstep(.18,1.,length((g-float2(1123.,182.))/float2(11.,9.)))));
    dry=max(dry,1.-smoothstep(.31,1.,length((g-float2(1742.,479.))/float2(34.,32.))));
    return saturate(float2(ice,dry));
}

// Broad, stationary outcrop axes in chart space. The same tilted bands
// organize the upper headland, detached rock ledges and the water over them.
float2 strataFrame(float2 at,float4 region){
    // A varying angle times global coordinates amplified a small change
    // in geographic weights into kilometres of UV drift. Offset a fixed
    // basis instead. This keeps the footprint bounded through transitions.
    float2 base=float2(.84118*at.x+.54076*at.y,.84118*at.y-.54076*at.x);
    return base+region.x*float2(-187.,132.)+region.z*float2(173.,-221.);
}
float2 shoalBands(float2 frame){
    float2 s=frame;
    float bend=sin(.034*s.x+.39*sin(.046*s.y));
    float shelf=sin(.158*s.y+.59*bend+.24*sin(.119*s.x));
    float spur=sin(.078*s.x+.041*s.y+.74*bend);
    return float2(smoothstep(-.42,.86,shelf+.31*spur),smoothstep(-.52,.77,spur-.26*bend));
}

// Shared by the detailed terrain and the far silhouette. A warped
// watershed divides the upland into a long crest and oblique spurs.
// Distance from shore is a terrain input, never the distance from the eye.
float mountainChain(float height,float depth,float reference,float2 chart,texture2d<half> noise){
    float rise=smoothstep(54.,203.,depth)*smoothstep(10.,39.,reference);
    if(rise<.002 || height<3.)return height;
    float4 region=coastRegion(chart);
    float2 s=strataFrame(chart,region);
    float2 q=float2(s.x+.32*s.y,s.y-.18*s.x);
    float2 warp=float2(noise.sample(tile,q/2464.,level(3.62)).rg)-.46;
    float2 axis=q+float2(119.,153.)*warp;
    float2 folds=float2(noise.sample(tile,axis/float2(5170.,2260.),level(3.87)).rg)-.46;
    float rib=abs(folds.x+.37*folds.y);
    float spine=1.-smoothstep(.014,.175,rib);
    float pass=1.-smoothstep(.018,.136,abs(folds.y-.33*warp.y));
    float saddle=1.-smoothstep(.008,.129,abs(warp.x+.55*warp.y));
    float arm=smoothstep(.0,.133,abs(warp.y-.62*warp.x))*(1.-smoothstep(.05,.33,rib));
    float uplift=spine*(.49+.58*folds.y)+arm*.32;
    float erosion=.34*pass+.24*saddle+.15;
    float amount=rise*(.82-.39*region.x+.08*region.z);
    // Peaks and notches between the great folds and the mesh itself. Without
    // them a far crest is a handful of long straight edges against the sky.
    float2 crag=float2(noise.sample(tile,(q+31.*warp.yx)/1460.,level(1.9)).rg)-.46;
    float2 tooth=float2(noise.sample(tile,q.yx/1010.+.37,level(2.1)).rg)-.46;
    float jag=.62*(.17-abs(crag.x+.35*crag.y))+.42*(.15-abs(tooth.y+.4*crag.y))+.22*tooth.x;
    return height+amount*min(height,76.)*(uplift-erosion)+rise*min(height,64.)*.78*jag;
}
// The four tiles of relief103.py: worn upland, bedded cliff, canopy, turf.
constexpr sampler ground103(coord::normalized,address::repeat,filter::linear,mip_filter::linear,max_anisotropy(4));
// Relief below the size of the mesh: ridges, gullies and the ravines between
// them, fixed to the chart. x,y: tilt of the normal; z: light, dark in a
// ravine; w: where the slope is too steep to hold soil.
float4 ravines(float2 at,texture2d<half> noise,texture2d_array<half> relief){
    float2 q=float2(.79*at.x+.61*at.y,.79*at.y-.61*at.x);
    q+=96.*(float2(noise.sample(tile,q/2300.).rg)-.46);
    float4 a=float4(relief.sample(ground103,q/930.,0));
    a.xy=a.xy*2.-1.;
    // Each flank is cut again by its own small gullies, a quarter the size.
    float4 b=float4(relief.sample(ground103,float2(.95*q.x-.31*q.y,.95*q.y+.31*q.x)/217.+.37,0,bias(1.2)));
    b.xy=b.xy*2.-1.;
    a.xy+=.62*float2(.95*b.x+.31*b.y,.95*b.y-.31*b.x);
    a.z=saturate(a.z+.42*(b.z-.595));a.w=saturate(a.w+.45*(b.w-.35));
    return float4(.79*a.x-.61*a.y,.61*a.x+.79*a.y,a.z,a.w);
}
