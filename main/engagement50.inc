// CPU submits compact instanced events in the same camera basis as the hull.
// Only labels use the 1280x720 design coordinates, at native render resolution.
struct VolleyItem50 {float4 at,shape,color,uv;};
struct VolleyRaster50 {
 float4 pos [[position]];
 float2 uv,local;
 half4 color;
 float4 state [[flat]];
 uint kind [[flat]];
};
vertex VolleyRaster50 volleyV50(constant Params& p [[buffer(0)]],device const VolleyItem50* items [[buffer(1)]],device const CrownC* crowns [[buffer(2)]],

#ifdef DUEL_DAMAGE
 constant Haze84& haze [[buffer(12)]],texture3d<half> smoke [[texture(12)]],
#endif
 texture2d_array<half> waves [[texture(0)]],uint v [[vertex_id]],uint id [[instance_id]]){
 VolleyItem50 j=items[id];
 float2 u=float2(v&1u,v>>1u),q=u*2.-1.;
 uint kind=uint(j.at.w);
 float2 r=q*j.shape.xy;
 float2 xy=float2(dot(r,float2(j.shape.z,-j.shape.w)),dot(r,j.shape.wz));
 float4 point;
 if(kind==16||kind==17){
    CrownC mouth=crowns[keyOf(j.uv.y+.5,599)];      // 十艘船，每艘六十门
    float3 axis=mouth.axis.xyz;
    float3 across=cross(axis,normalize(mouth.lip.xyz));
    if(length_squared(across)<1.e-6)across=cross(axis,float3(0,1,0));
    // Real depth at both ends. The strip starts exactly on the muzzle
    // plane, widening only on the outward side of the lip.
    float width=(kind==16?1.08:.56)*j.shape.y;
    float3 point3=mouth.lip.xyz+axis*(j.shape.x*u.x)+normalize(across)*q.y*width;
    point=projectHull(point3,p);
 }else if(kind==10||kind==13){
    float3 at=j.at.xyz;
    float2 f=j.shape.zw;
    at.xz+=f*r.x*cos(j.uv.x)+float2(-f.y,f.x)*r.y;
    if(kind==10){
       float2 st=p.cam+at.xz;
       st-=seaBasis(float2(waves.sample(tile,spectralUV(st,0,p),0,level(0)).xz),p.world.zw);
       at.y=float(waves.sample(tile,spectralUV(st,0,p),0,level(0)).y)+float(waves.sample(tile,spectralUV(st,1,p),1,level(0)).y)-p.eye+.065;
    }else at.y+=r.x*sin(j.uv.x);
    point=projectHull(at,p);
 }else{
    point=projectHull(j.at.xyz+float3(xy.x,-xy.y,0),p);
 }
#ifdef DUEL_DAMAGE
 {
    float3 seen=j.at.xyz;
    if(kind==16||kind==17)seen=crowns[keyOf(j.uv.y+.5,599)].lip.xyz;
    j.color.a*=veil84(seen,haze,p,smoke);
    // Spray, timber and shot only reflect. They follow the hour like the sea.
    if(kind==3||kind==4||kind==5||kind==8||kind==9||kind==10||kind==13||kind==14)
       j.color.rgb=sceneLight(j.color.rgb,p);
 }
#endif
 return {point,j.uv.xy+u*j.uv.zw,q,half4(j.color),j.uv,kind};
}
fragment half4 volleyF50(VolleyRaster50 in [[stage_in]],texture2d<half> noise [[texture(1)]]){
 uint k=in.kind;
 float2 q=in.local;
 float r=length(q),life=in.state.x,seed=in.state.y;
 half4 col=in.color;
 if(k==16||k==17){
    float t=q.x*.5+.5;
    float2 at=float2(1.22*t-1.92*life,q.y*.35+in.state.w);
    float2 haze=float2(noise.sample(tile,at*.58,level(1.)).xy)-.5;
    float hot=float(noise.sample(tile,at*1.47+.18*haze,level(.7)).r)-.5;
    float width=(k==16?.069:.121)+.91*t;
    float edge=abs(q.y/width+t*(.88*haze.x+.41*hot));
    float wave=clamp(.92-.37*t+.68*t*haze.y+.30*hot,.16,.98);
    float fade=(1.-smoothstep(.32,.967,t+.29*t*haze.x))*(1.-smoothstep(.32,1.,life))*(1.-smoothstep(.61,.99,abs(q.y)));
    float shape=1.-smoothstep(wave*.12,wave+.09,edge);
    float core=1.-smoothstep(.0,.70,edge+.25*t);
    float3 color=mix(float3(1.,.195,.025),float3(1.,.79,.225),core);
    if(k==17)color=mix(float3(1.,.53,.055),float3(1.,.99,.85),core);
    return half4(half3(color),half(shape*fade*(k==16?.65:1.)));
 }
 if(k==14){
    float seam=.16*sin(13.*q.x+seed*27.)+.09*sin(23.*q.x-seed*34.);
    float rim=max(abs(q.x)+.16*abs(q.y),abs(q.y+seam)+.28*q.x);
    float cut=length(q-float2(.21-seed,.87));
    if(rim>.94||cut<.33)discard_fragment();
    float hot=max(smoothstep(.54,.94,rim),1.-smoothstep(.33,.58,cut));
    col.rgb*=half(.79+.41*seed+.3*sin(q.y*4.+seed*8.));
    col.rgb+=half3(1.,.38,.044)*half((hot+.15)*exp(-4.6*life));
    return col;
 }
 if(k==10||k==13){
   float2 grain=float2(noise.sample(tile,float2(q.x*.103+seed,q.y*1.2),level(.5)).rg);
   float line=abs(fract(q.y*5.+.12*q.x+seed)-.5);
   float torn=abs(q.y)+.20*(grain.x-.5)+.22*abs(q.x);
   float tip=.76+.26*line+.18*(grain.y-.5);
   if(torn>.90||q.x>tip||-q.x>.77+.19*line)discard_fragment();
   col.rgb*=half(.50+.46*grain.r+.22*q.y+.072*sin(42.*q.y+seed*3.));
   col.rgb+=half3(.24,.135,.053)*half(smoothstep(.77,.93,torn)+(1.-smoothstep(.0,.063,tip-q.x)));
 }else if(k==12){
    // Low-intensity light dispersed beyond the incandescent gas.
    col.rgb=half3(1.,.42,.094);
    col.a*=half(exp(-5.9*r*r)*(1.-smoothstep(.66,1.,r)));
 }else if(k==11||k==1){
    // The gas jet widens along the muzzle axis; the later burst
    // breaks into hot lobes with no hard circular rim.
    float2 t=q*float2(.163,.124)+float2(seed-life*.13,seed*.71);
    float2 warp=float2(noise.sample(tile,t,level(1.)).xy)-.5;
    float v=float(noise.sample(tile,t*2.74+warp*.135,level(1.)).r)-.5;
    float along=q.x*.5+.5;
    float nozzle=abs(q.y+.22*warp.x)/(.17+.97*along);
    float jet=1.-nozzle-.76*along-.44*along*along+.79*warp.y+.52*v;
    float radius=length(q+.64*warp);
    float blast=.84-radius+.61*warp.x+.43*v;
    float heat=k==11?jet:blast;
    float rim=1.-smoothstep(.75,1.,max(abs(q.x),abs(q.y)));
    half3 fire=mix(half3(.91,.127,.018),half3(1.,.669,.109),half(smoothstep(-.21,.34,heat)));
    col.rgb=mix(fire,half3(1.,1.,.85),half(smoothstep(.18,.73,heat-.26*life)));
    col.a*=half(smoothstep(-.24,.21,heat-.22*life)*rim);
 }else if(k==6){
    // Several narrow rising tongues per emitter, cooling to red at the tips.
    float h=saturate(.5-.5*q.y);
    float2 t=float2(q.x*.21,.128*q.y+.34*life)+float2(seed,.65*seed);
    float2 warp=float2(noise.sample(tile,t,level(1.)).xy)-.5;
    float detail=float(noise.sample(tile,2.41*t+warp*.19,level(.84)).x)-.5;
    float bend=q.x+(.44+1.1*h)*warp.y;
    float energy=1.21-.97*h-1.47*abs(bend)+.69*warp.x+.49*detail-.2*life;
    float edge=(1.-smoothstep(.77,1.,r))*smoothstep(.01,.23,h);
    half3 warm=mix(half3(.84,.14,.034),half3(1.,.61,.105),half(smoothstep(-.12,.38,energy)));
    col.rgb=mix(warm,half3(1.,.97,.64),half(smoothstep(.32,.84,energy)));
    col.a*=half(edge*smoothstep(-.18,.29,energy));
 }else if(k==5){
    float2 coord=.19*q+float2(seed,seed*2.43)+float2(.035,.061)*life;
    float2 n=float2(noise.sample(tile,coord,level(1.3)).xy)-.5;
    float f=float(noise.sample(tile,coord*2.1+n*.10,level(.8)).y)-.5;
    float mass=1.-r+.78*n.x+.69*n.y+.61*f;
    col.rgb*=half(clamp(.93-.22*q.y+.49*n.y+.30*f,.47,1.18));
    col.a*=half(smoothstep(.02,.69,mass)*(1.-smoothstep(.73,1.,r)));
 }else if(k==2||k==3||k==4||k==8){
    float t=saturate(.5+.5*q.x);
    float fade=1.-smoothstep(.09,.93,abs(q.y));
    col.a*=half(fade*smoothstep(-1.,.42,q.x)*(1.-smoothstep(.8,1.,q.x)));
    if(k==2){
       col.rgb=mix(half3(1,.215,.025),half3(1,.96,.63),half(saturate(t-.74*life)));
    }
    if(k==4){
       float2 flake=float2(q.x*.085+seed,q.y*.063+life*.032);
       half n=noise.sample(tile,flake,level(.7)).g;
       col.a*=smoothstep(.18h,.65h,n);col.rgb+=half(.14*t);
    }
 }else if(k==9){
    col.a*=half(1.-smoothstep(.7,1.,r));
    col.rgb+=half(.33*saturate(1.-length(q+.34)*1.89));
 }
 return col;
}
