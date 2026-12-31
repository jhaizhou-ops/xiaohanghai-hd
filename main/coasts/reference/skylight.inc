// Orbit, atmosphere and water share one light. The sky texture is already
// in display space. Grade mesh radiance once, before the highlight shoulder.
float3 sunDir(constant Params& p){return p.orbit.xyz;}
float3 sunlightColor(constant Params& p){
    float3 day=mix(float3(1.05,1.,.915),float3(1.45,.81,.42),p.skyTime.z);
    return mix(float3(.41,.674,1.09),day,p.skyTime.y);
}
float3 sceneLight(float3 c,constant Params& p){
    float clear=1.-p.overcast;
    float3 moon=float3(.108,.204,.342)+p.skyTime.w*float3(.05,.072,.10);
    float3 day=float3(1.)+p.skyTime.z*clear*float3(.151,-.103,-.217);
    float3 scale=mix(moon,day,p.skyTime.y);
    scale+=(1.-p.skyTime.y)*p.overcast*float3(.088,.093,.11);
    float3 flash=float3(.47,.61,.83)*p.climate.w;
    return c*(scale+flash);
}
float3 mist(constant Params& p){
    float3 day=mix(float3(.758,.852,.886),float3(.906,.903,.859),p.climate.z);
    float east=1.-smoothstep(7.,16.,p.skyTime.x);
    day=mix(day,mix(float3(.903,.664,.524),float3(.91,.787,.733),east),p.skyTime.z);
    float3 dusk=mix(float3(.098,.166,.267),float3(.151,.233,.348),p.skyTime.w);
    dusk+=p.skyTime.z*mix(float3(.62,.247,.129),float3(.51,.36,.37),east);
    float3 storm=mix(float3(.078,.122,.179),float3(.46,.555,.623),p.skyTime.y);
    return mix(mix(dusk,day,p.skyTime.y),storm,p.overcast)+p.climate.w*float3(.224,.298,.403);
}
// The projected disc remains circular even with a narrow visible sky.
// Its apparent radii are chosen to survive quarter-rate sky evaluation.
float3 celestial(float3 ray,float3 sun,float transmission,constant Params& p){
    float2 xy=ray.xy-sun.xy;
    float d=length(xy);
    float moon=p.skyTime.w*(1.-p.skyTime.y);
    float vis=(1.-p.overcast)*mix(.72,1.,transmission);
    float3 col=0.;
    if(moon>.001){
       float2 a=xy/.011;
       float disc=1.-smoothstep(.865,1.07,length(a));
       float maria=.947+.04*sin(10.*a.x+7.*a.y)*cos(7.*a.x-4.*a.y);
       col+=float3(.987,1.10,1.24)*moon*(disc*maria+.298*exp(-d*29.)+.091*exp(-d*6.));
       // Sidereal drift independent of the cloud field and hull.
       float2 angular=ray.xy/max(.3f,ray.z);
       float2 grid=angular*float2(196,189)+float2(301.+sin(p.skyTime.x*.26179939)*.585,147.);
       uint2 cell=uint2(floor(grid));
       float f=hash(uint3(cell,321));
       float2 star=fract(grid)-float2(hash(uint3(cell,712)),hash(uint3(cell,913)))*.56-.22;
       float sparkle=exp(-dot(star,star)*55.)*smoothstep(.947,1.,f);
       col+=float3(.92,.953,1.)*sparkle*smoothstep(.0,.48,moon)*transmission*smoothstep(.019,.10,ray.y);
    }
    float sunA=p.skyTime.z;

    col+=sunA*(float3(.237,.136,.042)*exp(-d*7.)+float3(.74,.36,.106)*exp(-d*36.));
    return vis*col;
}

// Both limits tend to this veil as the ray grazes the horizon.
float3 horizonVeil(constant Params& p,float gl){
    float sunward=gl*gl*gl*gl;
    return mist(p)+p.skyTime.z*(1.-p.overcast)*sunward*sunward*float3(.237,.146,.056);
}
// The nearest volume does not reach the sea. Place a second, broken bank
// in the distance, with parallax from the low wind and colder tops. All
// coordinates move in world space, including during a turn.
float3 lowDeck(float3 sky,float3 ray,float3 fog,float rim,texture3d<half> volume,constant Params& p){
    if(ray.y>.115)return sky;
    float2 drift=(p.cam-mix(p.airOffset.xy,p.airOffset.zw,.31))*.00066;
    float3 bank=float3(ray.x*1.32+drift.x,ray.y*2.23,ray.z*1.32+5.13+drift.y);
    float2 mass=float2(volume.sample(tile,bank,level(0)).rg);
    float2 fringe=float2(volume.sample(tile,bank*3.44,level(0)).rg)-.5;
    float billow=mass.x+.29*(mass.y-.5)+.31*fringe.x+.155*fringe.y;
    float shape=smoothstep(.29,.735,billow);
    float h=ray.y;
    float crown=.007+.037*shape+.008*p.overcast;
    float updraft=smoothstep(.002,crown-.001,h);
    float deck=(1.-smoothstep(crown-.009,crown+.004,h))*smoothstep(.0,.011,h);
    float sun=(1.-p.overcast)*(.72+.28*rim)*(.18+.82*p.skyTime.y);
    float3 shade=float3(.221,.187,.136)*(.22+.78*p.skyTime.y);
    float3 edge=float3(.34,.29,.24)*sun;
    float3 cloudColor=fog+mix(-shade,edge,updraft+.48*fringe.y+.35*fringe.x);
    return mix(sky,cloudColor,deck*(.05+.78*shape)*(1.-.62*p.climate.z));
}
// Lower both the ray-marched cloud deck and the sun occlusion samples.
float cloudFloor(constant Params& p){return 48.-13.*p.climate.y;}
// The rain sheet joins the underside of the deck and widens as it falls.
// The lowest texels are also the scattering colour for the distant ocean.
float3 rainBand(float3 sky,float3 r,texture3d<half> v,constant Params& p,thread float& curtain){
    float rain=p.climate.y;
    if(rain<.001 || r.y>.164)return sky;
    // Advect the cell at the lower cloud velocity. Trace back from the
    // falling drops to the upwind cloud, curving their tails in the gusts.
    float2 drift=(p.cam-p.airOffset.xy)*.00084;
    float2 wind=p.breeze.xy*p.breeze.z;
    float2 cell=r.xz*.42+drift-(.094-r.y)*.51*wind;
    float3 uv=float3(cell.x,.61+r.y*.83,cell.y);
    float2 a=float2(v.sample(tile,uv,level(0)).rg)-.5;
    float2 b=float2(v.sample(tile,uv*2.47,level(0)).rg)-.5;
    float2 c=float2(v.sample(tile,uv*6.14,level(0)).rg)-.5;
    float s=a.x+.18*a.y+.25*b.x+.11*b.y+.08*c.x+.055*c.y;
    float heavy=smoothstep(-.215,.25,s);
    float veil=1.-smoothstep(.0,.134,r.y+.046*b.x+.032*a.y+.013*c.x);
    float stem=smoothstep(.0,.1,r.y);
    float3 pale=float3(.4,.481,.548)+float3(.051,.066,.064)*b.y;
    float3 dark=float3(.169,.23,.303);
    float3 tint=mix(pale,dark,saturate(.77*heavy+.57*stem+.12*b.x+.17*c.y));
    tint+=float3(.20,.235,.313)*p.climate.w;
    curtain=rain*heavy;
    return mix(sky,sceneLight(tint,p),rain*veil*(.44+.4*heavy));
}
