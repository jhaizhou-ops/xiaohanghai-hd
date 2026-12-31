// Orbit, atmosphere and water share one light. The sky texture is already
// in display space. Grade mesh radiance once, before the highlight shoulder.
float3 sunDir(constant Params& p){return p.orbit.xyz;}
// Thin banks survive erosion in daylight. Both the sky march and the
// sun-ray integral see the same moving volume, including wind shear.
// Compile with -DCLOUDS67=0 for the original deck and light response.
#ifndef CLOUDS67
#define CLOUDS67 1
#endif
float fairDay67(constant Params& p){
#if CLOUDS67
    return p.skyTime.y*(1.-p.skyTime.z)*(1.-p.overcast);
#else
    return 0.;
#endif
}
float fairCumulus67(constant Params& p){
    return .068*fairDay67(p)*(1.-p.overcast);
}
float3 sunlightColor(constant Params& p){
    float3 day=mix(float3(1.05,1.,.915),float3(1.45,.81,.42),p.skyTime.z);
    return mix(float3(.41,.674,1.09),day,p.skyTime.y);
}
float3 sceneLight(float3 c,constant Params& p){
    float clear=1.-p.overcast;
    // 天自己走以后，一昼夜有将近一半是黑的：船、岸、敌船在夜里也要认得出，月光比真的亮（2026-12-27）。白天不受影响
    float3 moon=float3(.188,.318,.492)+p.skyTime.w*float3(.07,.10,.14);
    float3 day=float3(1.)+p.skyTime.z*clear*float3(.151,-.103,-.217);
    float3 scale=mix(moon,day,p.skyTime.y);
    scale+=(1.-p.skyTime.y)*p.overcast*float3(.13,.14,.16);
    float3 flash=float3(.47,.61,.83)*p.climate.w;
    return c*(scale+flash);
}
// 山坡和草木底色深，同样的月光照上去还是一团黑：夜里再多给一份，认得出岸在哪儿、哪边高
float3 shoreLight(float3 c,constant Params& p){return sceneLight(c,p)*(1.+.85*(1.-p.skyTime.y));}
// A flame shines by itself. Surfaces are shaded first and dimmed by the hour
// afterwards, so firelight is divided by that hour here and survives it.
// By day the factor is one.
float3 ownLight(float3 c,constant Params& p){
    return c*mix(.62,1.,p.skyTime.y)/max(float3(.05),sceneLight(float3(1.),p));
}
float3 mist(constant Params& p){
    float3 day=mix(float3(.758,.852,.886),float3(.906,.903,.859),p.climate.z);
    float east=1.-smoothstep(7.,16.,p.skyTime.x);
    day=mix(day,mix(float3(.903,.664,.524),float3(.91,.787,.733),east),p.skyTime.z);
    float3 dusk=mix(float3(.118,.199,.32),float3(.181,.28,.418),p.skyTime.w);
    dusk+=p.skyTime.z*mix(float3(.62,.247,.129),float3(.51,.36,.37),east);
    float3 storm=mix(float3(.105,.16,.23),float3(.46,.555,.623),p.skyTime.y);
    return mix(mix(dusk,day,p.skyTime.y),storm,p.overcast)+p.climate.w*float3(.224,.298,.403);
}
// The projected disc remains circular even with a narrow visible sky.
// Its apparent radii are chosen to survive quarter-rate sky evaluation.
// 星星比云图的一格还小，画在云图里就成了四个点的方块，云图一粗还变大变淡。上屏那道按像素画，云挡多少照云图存的来
float3 stars124(float3 ray,float transmission,constant Params& p){
       const float moon=p.skyTime.w*(1.-p.skyTime.y);if(moon<=.001||p.climate.y>.015)return 0.;
       // Sidereal drift independent of the cloud field and hull.
#ifdef VOYAGE97
       // Set along the compass: 1232 cells to the round, so the ends meet.
       float2 way=airRay(ray.xz,p);
       float2 grid=float2(fract(atan2(way.x,way.y)*.15915494)*1232.+sin(p.skyTime.x*.26179939)*.585+1232.,ray.y/max(.3f,length(way))*189.+147.);
       uint2 cell=uint2(uint(grid.x)%1232u,uint(grid.y));
#else
       float2 angular=ray.xy/max(.3f,ray.z);
       float2 grid=angular*float2(196,189)+float2(301.+sin(p.skyTime.x*.26179939)*.585,147.);
       uint2 cell=uint2(floor(grid));
#endif
       float f=hash(uint3(cell,321));
       float2 star=fract(grid)-float2(hash(uint3(cell,712)),hash(uint3(cell,913)))*.56-.22;
       float sparkle=exp(-dot(star,star)*30.)*smoothstep(.947,1.,f);
       return float3(.92,.953,1.)*sparkle*smoothstep(.0,.48,moon)*transmission*smoothstep(.019,.10,ray.y)*(1.-p.overcast)*mix(.72,1.,transmission);
}
// 月亮、落日的边和星星都比云图的一格还利，在上屏那道照像素画。c 是云图上取来的，第四格是云透多少光。
// 云图里的颜色压过亮，先还原，加上光再压回去，和原来画在云图里一个算法
half3 orbs124(float3 ray,half4 c,constant Params& p){
    const float moon=p.skyTime.w*(1.-p.skyTime.y),warm=p.skyTime.z*(1.-p.overcast);
    if(moon<=.001&&warm<=.001)return c.rgb;
    float3 col=float3(c.rgb),light=0.;const float tr=float(c.a);const float3 sun=sunDir(p);const float d=length(ray-sun);
    if(moon>.001){
       light=stars124(ray,tr,p);
       if(d<.0125){const float2 a=(ray.xy-sun.xy)/.011;const float disc=1.-smoothstep(.865,1.07,d/.011);
          light=mix(light,float3(.987,1.10,1.24)*moon*(.947+.04*sin(10.*a.x+7.*a.y)*cos(7.*a.x-4.*a.y))*(1.-p.overcast)*mix(.72,1.,tr),disc);}
       light*=1.-p.climate.z*(.23+.41*exp(-ray.y*18.))*(1.-.8*p.climate.y);
       if(light.z>.002){const float v=max(col.r,max(col.g,col.b)),was=v<.79?v:.79-.21*log(max(.01,1.-(v-.79)/.21));col=shoulder(col*(was/max(.0001,v))+light);}
    }
    if(warm>.001&&d<.016)col=mix(col,float3(1.,.994,.882),(1.-smoothstep(.0121,.0138,length((ray-sun)*float3(1.,1.06,1.))))*warm*(1.-.36*p.climate.z)*(.29+.71*tr));
    return half3(col);
}
float3 celestial(float3 ray,float3 sun,float transmission,constant Params& p){
    float2 xy=ray.xy-sun.xy;
    float d=length(ray-sun);                               // round wherever it stands, and never a second one behind the eye
    float moon=p.skyTime.w*(1.-p.skyTime.y);
    float vis=(1.-p.overcast)*mix(.72,1.,transmission);
    float3 col=0.;
    if(moon>.001){
       col+=float3(.987,1.10,1.24)*moon*(.298*exp(-d*29.)+.091*exp(-d*6.));      // 只有月晕；那一轮由 orbs124 照像素画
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
    float2 drift=airDrift(mix(p.airOffset.xy,p.airOffset.zw,.31),p)*.00066,way=airRay(ray.xz,p)*1.32;
    float3 bank=float3(way.x+drift.x,ray.y*2.23,way.y+5.13+drift.y);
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
    float2 drift=airDrift(p.airOffset.xy,p)*.00084;
    float2 wind=p.breeze.xy*p.breeze.z;
    float2 cell=airRay(r.xz,p)*.42+drift-(.094-r.y)*.51*wind;
    float3 uv=float3(cell.x,.61+r.y*.83,cell.y);
    float2 a=float2(v.sample(tile,uv,level(0)).rg)-.5;
    float2 b=float2(v.sample(tile,uv*2.47,level(0)).rg)-.5;
    // The finest threads only tell against the sky. They run out just below
    // the horizon, before the sheet thins over the nearer water.
    float fine=smoothstep(-.05,-.012,r.y);
    float2 c=fine>0.?fine*(float2(v.sample(tile,uv*6.14,level(0)).rg)-.5):0.;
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

// How much of a ship the air between hides. Everything aboard goes through
// this one: planks, canvas, the hands at the oars, and the timber of a wound.
// The escorts have different model scales at the same camera range, so take
// the common eye position for extinction and scale only the wet edge.
float shipHaze45(float dist,float high,float veil,constant Params& p){
    dist*=(1.-.62*saturate(p.blastInfo54.w))*THIN;const float eye=p.eye*THIN;high*=THIN;    // the look-out lens of a halted battle is farther off, not the ships
    float haze=1.-exp(-dist*(.001+.0016*veil+.005*p.climate.z));
    if(p.wing.w<=0.)return haze;
    // Far out a ship is only the air before her: that is where she comes from.
    if(dist>420.)return max(haze,smoothstep(420.,640.,dist));
    float air=smoothstep(max(37.f,1.34f*eye),max(116.f,3.38f*eye),dist);
    float low=1.-smoothstep(.08*eye,.64*eye,high);
    haze=mix(haze*.70,haze,air);
    return haze+(1.-haze)*air*(.081+.028*low)*(1.+.21*veil);
}
