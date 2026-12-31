// One 32-byte packet per slot. Positive mass is airborne, negative mass
// is one short water-bound return. A spent packet cannot fly again.
struct Drop{ float4 birth; float4 flight; };
struct SprayArgs {uint vertices;atomic_uint count;uint start,base;};
kernel void resetArgs(device SprayArgs &args [[buffer(5)]]){
 args.vertices=4;args.start=0;args.base=0;atomic_store_explicit(&args.count,0u,memory_order_relaxed);
}
// Use the same compressed FFT crest as the foam solver.
inline float height81(float2 at,constant Params& p,texture2d_array<half> d){
 return float(d.sample(tile,spectralUV(at,0,p),0,level(0)).y)
       +float(d.sample(tile,spectralUV(at,1,p),1,level(0)).y);
}
inline float2 vector81(float2 v,constant Params& p){
#ifdef VOYAGE97
 return seaBasis(v,p.world.zw);
#else
 return v;
#endif
}
inline float waveContact(float2 pos,constant Params& p,texture2d_array<half> d,texture2d<half> wake,float exposure){
 // Invert the horizontal displacement before sampling height. The
 // last band has the smallest wavelength and needs the refined UV.
 float2 at=pos-seaBasis(float2(d.sample(tile,spectralUV(pos,0,p),0,level(0)).xz),p.world.zw)*exposure;
 float3 mid=seaVector(float3(d.sample(tile,spectralUV(at,1,p),1,level(0)).xyz),p);
 float2 uv=at-mid.xz*exposure;
 float h=float(d.sample(tile,spectralUV(at,0,p),0,level(0)).y)+mid.y+float(d.sample(tile,spectralUV(uv,2,p),2,level(0)).y);
 float2 grid=onSheet((pos-p.cam-p.focus)/p.scale,p);
 float4 stand=sampleTrail(wake,grid);float local=(stand.x+stand.y)*p.scale*sheetEdge(grid);
 return h*exposure+local;
}
#ifdef VOYAGE97
inline float crestExposure(float2 xz,constant Params& p,texture2d<half> tide){
 if(p.chart.w<=1.5)return 1.;
 float2 point=(xz-p.cam)/p.chart.z+p.chart.xy;
 float2 q=(point+float2(512.25,.25))/float2(1024,512);
 if(any(q<0.)||any(q>=1.))return 1.;
#ifdef PLAIN_SEA      // 不读海深，见 roadstead.metal.inc 的 berthCalm
 return mix(1.f,.3f,quayCoverage(point,p));
#endif
 return mix(1.f,.098+.902*smoothstep(7.,26.,float(tide.sample(lin,q,level(0)).r)),quayCoverage(point,p));
}
#define CREST_EXPOSURE(x) crestExposure(x,p,tide)
#else
#define CREST_EXPOSURE(x) 1.f
#endif
kernel void launch(device uint* visible [[buffer(4)]],device SprayArgs &args [[buffer(5)]],device ushort* busy [[buffer(6)]],constant Params& p [[buffer(0)]],device Drop *store [[buffer(1)]],
 texture2d_array<half> d [[texture(0)]],texture2d<half> hist [[texture(1)]],
 texture2d<half> wake [[texture(2)]],
#ifdef VOYAGE97
 texture2d<half> tide [[texture(3)]],constant float4 &late120 [[buffer(7)]],
#endif
 uint id [[thread_position_in_grid]]){
 uint2 cell=uint2(id%640,id/640);
 float now=p.t*1.22+hash(uint3(cell,130));
 uint epoch=uint(floor(now)+100);
 float age=fract(now)/1.22;
 // 二十几万个格子里活着的没几个：先看这本 2 字节一格的小账（第几回、还活着没有），用得着才读那一整份
 const uint mark=(epoch&0x7fffu)<<1,seen=busy[id];const bool released=p.frame==0 || (seen&0xfffeu)!=mark;
 if(!released&&!(seen&1u))return;
 if(released){
 float2 rand=float2(hash(uint3(cell,epoch+645)),hash(uint3(cell,epoch+81)));
 float2 xz=(float2(cell)+rand)*float2(.211,.223)+float2(-67.52,22.);
 xz+=p.cam;float2 st=(xz+float2(95,11)-floor(p.cam/.1875)*.1875)/192;
#ifdef VOYAGE97
 {const float2 lies=xz-p.cam-p.focus;st+=(seaInverse(lies,late120.zw)-lies+late120.xy)/192;}
#endif
 float2 source=float2(hist.sample(lin,st,level(0)).xy);
 float amount=0.;
 float3 pos=float3(xz.x,0,xz.y),velocity=0;
 if(p.frame && source.y>.22 && source.x>.20){
    float4 crest=float4(d.sample(tile,spectralUV(xz,0,p),0,level(0)));
#ifdef VOYAGE97
    crest.xz=seaBasis(crest.xz,p.world.zw);
#endif
    pos+=crest.xyz;
    float4 chop=float4(d.sample(tile,spectralUV(xz,1,p),1,level(0)));
#ifdef VOYAGE97
    chop.xz=seaBasis(chop.xz,p.world.zw);
#endif
    pos+=chop.xyz;
    pos+=seaVector(float3(d.sample(tile,spectralUV(xz,2,p),2,level(0)).xyz),p);
    // Height alone also selects the back of a swell. Require positive
    // prominence and a falling front along the local direction of travel.
    float exposure=CREST_EXPOSURE(xz);
    pos.xz=xz+exposure*(pos.xz-xz);
    pos.y*=exposure;
    float2 wind=vector81(p.windWaves.xy,p);
    float2 swell=vector81(float2(.514,-.858),p);
    float2 orbit=-crest.w*crest.xz-1.65*chop.w*chop.xz;
    float2 travel=mix(wind,swell,.54*smoothstep(.3,1.9,crest.y));
    travel+=.54*orbit*rsqrt(.035+dot(orbit,orbit));
    travel=dot(travel,travel)>.04?normalize(travel):wind;
    float step=.86+1.14*p.rough;
    float mid=crest.y+chop.y;
    float fore=mid-height81(xz+step*travel,p,d);
    float aft=mid-height81(xz-step*travel,p,d);
    float peak=.5*(fore+aft)/step;
    float threshold=.043+.19*p.rough;
    if(exposure>.52 && pos.y>threshold && peak>.011 && fore>0. && aft>-.18*fore){
       float2 crosswind=float2(-travel.y,travel.x);
       float lateral=(height81(xz-step*crosswind,p,d)-height81(xz+step*crosswind,p,d))*(.5/step);
       float face=fore/step;
       float top=smoothstep(threshold,.49+1.28*p.rough,pos.y);
       float breaking=smoothstep(.22,.78,source.y)*smoothstep(.20,.74,source.x);
       // A high smooth swell and a spent, falling breaker should not
       // repeat the same launch. Limit available energy by the local drop.
       float rising=crest.w+chop.w;
       float overturn=smoothstep(.026,.23,face+.48*peak);
       float fresh=1.-.78*smoothstep(.19,.89+1.6*p.rough,-rising);
       float energy=saturate(breaking*(.36+.64*top)*(.34+.76*overturn)*fresh*exposure);

       // Independent thinning changes the actual count at the crest.
       // On the back face do not recycle older, still-bright foam as spray.
       if(hash(uint3(cell,epoch+863))<smoothstep(.013,.57,energy)){
          // A breaking lip sheds water along the local face. Individual
          // packets split at different speeds. Do not launch an entire
          // crest at the phase speed of the propagating wave.
          float grain=hash(uint3(cell,epoch+221));
          float2 axis=normalize(travel+crosswind*(clamp(lateral/(.23+face),-.63f,.63f)+(rand.x-.5)*1.12));
          float head=min(2.3f,fore+.21*peak);
          float release=sqrt(2.*9.81*head)*(.41+.51*energy)*(.61+.63*grain);
          float speed=min(5.95f,release+.48+.73*energy);
          float slope=saturate(1.31*face+.32*peak);
          float up=min(speed*(.21+.27*slope+.14*rand.y),.51+energy*(1.18+1.43*p.rough));
          float2 plane=axis*speed;
          velocity=float3(plane.x,up,plane.y);
          amount=energy*(.74+.26*rand.y);
          float2 grid=onSheet((pos.xz-p.cam-p.focus)/p.scale,p);
          float4 stand=sampleTrail(wake,grid);pos.y+=p.scale*(stand.x+stand.y)*sheetEdge(grid);
          pos.y+=.018;
       }
    }
 }
 const bool alive=amount>=.004f;busy[id]=ushort(mark|(alive?1u:0u));
 if(!alive)return;
 store[id]={float4(pos,amount),float4(velocity,float(epoch))};
#ifdef VOYAGE97
 }
 else{
    store[id].birth.xz=carrySpray(store[id].birth.xz,p);
    store[id].flight.xz=seaBasis(store[id].flight.xz,p.travelStep.zw);
#endif
 }
 // Reject faded and off-screen sea spray before allocating an
 // instance. Integrate only live packets. Wind acts on the detached
 // water, with a shorter relaxation time for smaller fragments.
 Drop a=store[id];
 if(abs(a.birth.w)<.004f){busy[id]=ushort(mark);return;}
 float dt=released?min(age,p.dt):p.dt;
 float seed=hash(uint3(cell,epoch+17));
 float2 air=p.windSea.xy-p.windSea.zw;
 if(a.birth.w>0.){
    float3 old=a.flight.xyz;
    float drag=.44+2.56*seed*seed;
    float3 target=float3(air.x*(.083+.09*seed),-9.81/drag,air.y*(.083+.09*seed));
    float gain=1.-exp(-drag*dt);
    a.flight.xyz=mix(old,target,gain);
    a.birth.xyz+=target*dt+(old-target)*(gain/drag);
    float surface=waveContact(a.birth.xz,p,d,wake,CREST_EXPOSURE(a.birth.xz));
    if(a.birth.y<=surface){
        a.birth.y=surface+.012;
        // Never flash a new bright packet after suspended mist has faded.
        a.birth.w=-a.birth.w*(1.-smoothstep(.19+.07*p.rough,.47+.32*p.rough,age));
        a.flight.y=0.;
        a.flight.xz*=.14;
    }else if(age>.52+.237*p.rough){
        a.birth.w=0.;
    }
 }else{
    a.flight.y+=dt;
    if(a.flight.y>.15+.12*seed)a.birth.w=0.;
    else{
       a.birth.xz+=a.flight.xz*dt;
       a.birth.y=waveContact(a.birth.xz,p,d,wake,CREST_EXPOSURE(a.birth.xz))+.012;
    }
 }
 store[id]=a;
 if(a.birth.w==0.){busy[id]=ushort(mark);return;}
 float3 P=a.birth.xyz-float3(p.cam.x,p.eye,p.cam.y);
 if(P.z<9.999||P.z>107.01||abs(P.x)>.5*P.z*p.width/(focal*p.height)+.66)return;
 if(P.y>skyline(p)*P.z/focal+.64||P.y<(skyline(p)-1.)*P.z/focal-.64)return;
#ifdef PLAIN_SUM
 visible[atomic_fetch_add_explicit(&args.count,1u,memory_order_relaxed)]=id;      // A12 没有成组求和，一粒一粒领号。留下哪些一样，只是排的先后不同，那边本来每帧也不定
#else
 uint count=simd_sum(1u);
 uint first=0;
 if(simd_is_first())first=atomic_fetch_add_explicit(&args.count,count,memory_order_relaxed);
 uint slot=simd_broadcast_first(first)+simd_prefix_exclusive_sum(1u);
 visible[slot]=id;
#endif
}
#undef CREST_EXPOSURE
struct PuffV{float4 position [[position]]; float2 uv; float2 offset; float alpha;half3 tint;};
vertex PuffV sprayV(uint k [[vertex_id]],uint slot [[instance_id]],device const uint* visible [[buffer(2)]],constant Params& p [[buffer(0)]],
 device const Drop* store [[buffer(1)]],texture2d<half> light [[texture(1)]]){
 uint id=visible[slot];
 uint2 cell=uint2(id%640,id/640);
 float age=fract(p.t*1.22+hash(uint3(cell,130)));
 Drop a=store[id];
 PuffV o;
 float3 P=a.birth.xyz-float3(p.cam.x,p.eye,p.cam.y);
 uint epoch=uint(a.flight.w);
 float seed=hash(uint3(cell,epoch+17));
 float2 r=float2(hash(uint3(cell,epoch+13)),hash(uint3(cell,epoch+183)));
 float2 uv=float2(k&1,k>>1)*2.-1.;
 float time=age/1.22;
 float opacity=abs(a.birth.w)*smoothstep(0.,.055,time)*(1.-smoothstep(.72,.99,age));
 bool landing=a.birth.w<0.;
 if(landing){
    // Collapse the last diffuse residue onto the surface. Never spin
    // a velocity-aligned billboard over the apex, or replay a splash.
    float t=a.flight.y/(.15+.12*seed);
    float radius=(.092+.25*t)*(.82+.5*r.y);
    P.xz+=radius*uv;
    opacity*=.34*(1.-smoothstep(.0,1.,t));
 }else{
    float spread=smoothstep(.0,.25,time);
    float radius=(.048+.044*r.y+(.042+.14*seed)*spread)*(1.+.27*p.rough);
    float pixel=P.z/(p.height*focal);
    float filtered=max(radius,1.03*pixel);
    opacity*=radius*radius/(filtered*filtered);
    // The projected core cannot grow with the drifting outer spray.
    float2 turn=cis(6.2831853*r.x);
    P.xy+=cm(uv*float2(1.,.91),turn)*filtered;
    opacity*=(.95-.34*seed)*(1.-smoothstep(.18+.07*p.rough,.43+.31*p.rough,time));
 }
 o.uv=uv;
 o.offset=r+float2(.02,-.09)*time;
 o.position=float4(2*focal*P.x*p.height/p.width,(1-2*skyline(p))*P.z+2*focal*P.y,P.z-10,P.z);
 o.tint=half3(sceneLight(whiteWater(incidentAt(light,P,p),.82,1.),p));
 o.alpha=opacity*(1.-smoothstep(60.,107.,P.z));
 return o;
}
// Compact spray and a ragged skirt. Integrate fine detail before it
// becomes subpixel. The hull, guns and rainfall use their own materials.
fragment half4 crestSprayF(PuffV in [[stage_in]],texture2d<half> noise [[texture(0)]]){
 float2 uv=in.uv;
 float radial=saturate(1.-dot(uv,uv));
 float2 n=float2(noise.sample(tile,uv*.238+in.offset).rg);
 float grains=smoothstep(.38,.73,n.x+.43*(n.y-.5));
 // Dense fragments stay small as the packet widens. At distance
 // integrate them into a soft, subpixel trace rather than a hard spark.
 float fine=1.-smoothstep(.34,1.21,fwidth(uv.x)+fwidth(uv.y));
 float2 q1=uv-float2(.34,.19);
 float2 q2=uv+float2(.28,.31);
 float flecks=max(1.-smoothstep(.0,.063,dot(q1,q1)),1.-smoothstep(.0,.041,dot(q2,q2)));
 float core=1.-smoothstep(.0,.086,dot(uv,uv));
 float edge=.14+.31*grains+mix(.16*radial,.44*max(core,flecks),fine);
 return half4(in.tint,half(in.alpha*radial*edge));
}
