// Combat water contacts live in the same translating grid as the projectiles.
// The visual crossing refines only the surface contact. No result is fed
// back to the gunnery, damage or buoyancy solvers.
inline float sea77(float2 local,constant Params& p,texture2d_array<half> d,texture2d<half> wake){
 float2 world=p.cam+p.focus+local*p.scale;
 float2 uv=world-seaBasis(float2(d.sample(tile,spectralUV(world,0,p),0,level(0)).xz),p.world.zw);
 float y=d.sample(tile,spectralUV(uv,0,p),0,level(0)).y;
 float3 mid=seaVector(float3(d.sample(tile,spectralUV(uv,1,p),1,level(0)).xyz),p);
 return y+mid.y+float(d.sample(tile,spectralUV((uv-mid.xz),2,p),2,level(0)).y)+localTrail(wake,local,p).x*p.scale;
}
#include "model/heights81.inc"
constant uint rounds97=480,contacts97=600;
struct Entry81 { float4 at,drive; };
struct Pulse81 {
 float4 start;    // water-fixed xyz and contact time
 float4 motion;   // horizontal normal, radius, initial vertical speed
 float4 probe;    // previous dry height, sample time, event stamp, armed
 float4 shape;    // energy, directional bias, life, source identity
};
static_assert(sizeof(Pulse81)==64,"contact stride");
kernel void waterEntry81(constant Params& p [[buffer(0)]],constant Entry81* rounds [[buffer(1)]],
 constant Entry81* edges [[buffer(3)]],
 device Pulse81* all [[buffer(4)]],texture2d_array<half> waves [[texture(0)]],
 texture2d<half> grid [[texture(1)]],uint id [[thread_position_in_grid]]){
 float now=p.draft53.z;
 if(!p.frame || now<=0.){all[id]=Pulse81{};return;}
 bool ball=id<rounds97;
 Entry81 e=ball?rounds[id]:edges[id-rounds97];
 if(e.at.w<=0.)return;
 Pulse81 s=all[id];
 float2 axis=e.drive.xz;
 float speed=length(axis);
 axis=speed>.001?axis/speed:float2(1,0);
 float2 point=e.at.xz;
 float energy=0.,radius=0.,up=0.,bias=0.,stamp=now;
 if(ball){
   if(s.probe.z==e.at.w)return;
   s.probe.z=e.at.w;
   // Locate the descending projectile on the *displaced* surface.
   // Never move a missed round backward past the gun or beyond the
   // local impact patch. Shallow entrants skip forward along the face.
   float limit=min(.17f,6.5/max(speed,1.));
   float lo=-min(limit,max(.0f,e.at.y)),hi=limit;
   for(int i=0;i<7;i++){
      float t=.5*(lo+hi);
      float water=sea77(point+e.drive.xz*t-p.track,p,waves,grid)/p.scale;
      if(t*(e.drive.y-5.6*t)>water)lo=t;else hi=t;
   }
   float t=.5*(lo+hi);
   point+=e.drive.xz*t;
   stamp=e.at.y+t;
   float steep=saturate(-e.drive.y/max(1.f,speed));
   energy=clamp((.49+.76*steep+.0038*speed)*sqrt(e.drive.w),.43f,1.22f);
   bias=.34+.49*(1.-steep);
   radius=.45+.63*energy;
   up=(5.92+5.39*energy+2.8*steep)*(.91+.17*hash(uint3(id,73,91)));
 }else{
   // A single crossing per timber.
   // Use the opening or closing speed of the gap including wave motion.
   float h=sea77(point-p.track,p,waves,grid)/p.scale;
   float clearance=e.at.y-h;
   if(e.drive.w<0.)clearance=min(0.f,clearance);
   float dt=now-s.probe.y;
   if(dt<=0.)return;
   float rate=(s.probe.x-clearance)/dt;
   bool wet=clearance<=0. && s.probe.w>.5 && dt<.14 && s.probe.x>0.;
   float dtAfter=clamp(-clearance/max(.01f,rate),0.f,dt);
   s.probe.xy=float2(clearance,now);
   if(clearance>.11 && s.probe.z==0.)s.probe.w=1.;
   if(clearance<=0.)s.probe.w=0.;
   all[id].probe=s.probe;
   if(!wet || rate<.48 || (s.probe.z>0. && now-s.probe.z<.55))return;
   s.probe.z=now;
   stamp=now-dtAfter;
   float mass=abs(e.drive.w);
   energy=clamp(.12*rate*mass,.17f,.67f);
   radius=.33+.69*mass;
   bias=.33;
   up=2.6+3.25*energy;
 }
 float y=sea77(point-p.track,p,waves,grid)/p.scale;
 const float2 lie=base116(point-p.track,p);s.start=float4(lie.x,y,lie.y,stamp);      // 留着以后画，位置、方向存在不转的坐标里
 s.motion=float4(seaInverse(axis,p.base116.xy),radius,up);
 s.shape=float4(energy,bias,ball?2.36:1.28,ball?1.:3.);
 all[id]=s;
}
// One SIMD group performs a stable compaction. Preserve back-to-front
// class order and generate both Metal draw arguments without a CPU read.
#ifdef PLAIN_SUM
// A12 没有成组求和：一条线从头数到尾，次序和那边一样，一共才六百个
kernel void packEntries81(constant Params& p [[buffer(0)]],device const Pulse81* pool [[buffer(1)]],
 device uint* packed [[buffer(2)]],uint lane [[thread_index_in_threadgroup]]){
 if(lane)return;
 uint total=0;
 for(uint index=0;index<contacts97;index++){
    Pulse81 s=pool[index];
    float t=p.draft53.z-s.start.w;
    if(t>=0. && t<s.shape.z && s.shape.x>0.)packed[8+total++]=index;
 }
 packed[0]=50; packed[1]=total*5; packed[2]=0; packed[3]=0;
 packed[4]=4; packed[5]=total*32; packed[6]=50; packed[7]=0;
}
#else
kernel void packEntries81(constant Params& p [[buffer(0)]],device const Pulse81* pool [[buffer(1)]],
 device uint* packed [[buffer(2)]],uint lane [[thread_index_in_simdgroup]],uint width [[threads_per_simdgroup]]){
 uint total=0;
 for(uint base=0;base<contacts97;base+=width){
    uint index=base+lane;
    uint keep=0;
    if(index<contacts97){
       Pulse81 s=pool[index];
       float t=p.draft53.z-s.start.w;
       keep=uint(t>=0. && t<s.shape.z && s.shape.x>0.);
    }
    uint offset=simd_prefix_exclusive_sum(keep);
    if(keep)packed[8+total+offset]=index;
    total+=simd_sum(keep);
 }
 if(!lane){
    packed[0]=50; packed[1]=total*5; packed[2]=0; packed[3]=0;
    packed[4]=4; packed[5]=total*32; packed[6]=50; packed[7]=0;
 }
}
#endif
struct ContactV81 {
 float4 position [[position]];
 float2 st;float2 uv;
 half4 tint;
 uint mode [[flat]];
};
vertex ContactV81 impactV81(constant Params& p [[buffer(0)]],device const Pulse81* pool [[buffer(1)]],
 texture2d_array<half> waves [[texture(0)]],texture2d<half> grid [[texture(1)]],
 constant Haze84& haze [[buffer(12)]],texture3d<half> smoke [[texture(12)]],constant float4* boil83 [[buffer(3)]],texture2d<half> light [[texture(2)]],device const uint* active [[buffer(2)]],uint k [[vertex_id]],uint j [[instance_id]]){
 ContactV81 v={};v.position=float4(0,0,-1,1);
 if(k>=54){
    #include "rebound83.inc"
 }
 bool drop=k>=50;
 uint id=active[drop?j/32:j/5],layer=drop?3:min(j%5,2u);
 Pulse81 s=pool[id];
 float t=p.draft53.z-s.start.w;
 if(t<0. || t>=s.shape.z || s.shape.x<=0.)return v;
 float2 axis=seaBasis(s.motion.xy,p.base116.xy),side=float2(-axis.y,axis.x);
 float radius=s.motion.z,up=s.motion.w,energy=s.shape.x,bias=s.shape.y;
 float2 local=eye116(s.start.xz,p);
 float life=t/s.shape.z;
 uint seed=as_type<uint>(s.start.w)^id;
 float2 wind=p.windSea.xy-p.windSea.zw;
 float alpha=0.,shade=1.;
 float3 P;
 if(!drop){
    uint spoke=(k>>1)%24;
    float f=float(k&1);
    if(layer==2)f=(float(j%5-2)+f)/3.;
    float h=hash(uint3(seed,spoke,76)),r=hash(uint3(seed,spoke,35));
    float2 n=cis(6.2831853*(float(spoke)/24.+hash(uint3(seed,13,3))));
    float2 outward=axis*n.x+side*n.y;
    float fan=.52+.48*n.x;
    float rough=1.+.26*(r-.5)+.073*sin(8.*n.x+seed%113u);
    float2 point;
    float lift=0.;
    if(layer<2){
       // In the wreck field the rail and spar foam already lives in
       // the height grid. A wide centre fan would bridge the wave trough.
       bool heavy=s.shape.w!=1. && p.lost97!=0u;
       if(heavy && (layer==1 || energy<.4 || t>.84))return v;
       // A growing pressure ring and the turbulent return inside it.
       // Both sample the local wave and wake at every spoke, every frame.
       float reach=radius*(.21+3.62*sqrt(t+.001));
       if(heavy)reach=min(2.8f,reach*.67);
       float2 offset=axis*(bias*radius*(.28+1.12*t))+wind*(.008*t);
       float dist=layer==0?reach+(f-.5)*radius*(1.16+.51*t):mix(.0,reach*.95,f);
       point=local+offset+(outward+axis*(n.x*bias*.28))*dist*rough;
       lift=.042+.052*energy*(1.-life);
       alpha=energy*(layer==0?.94:.76)*smoothstep(0.,.062,t)*(1.-smoothstep(.15,1.,life));
       if(heavy){
          lift*=.31;
          alpha*=.44*(1.-smoothstep(.18,.84,t));
       }
       shade=.84+.16*fan;
       v.uv=float2(f,life);
       v.st=(point-local)*.26/radius+float2(h*.031+.16*t,-.11*t)+hash(uint3(seed,1,8));
    }else if(s.shape.w==1.){
       #include "plume82.inc"
    }else{
       float flight=up/6.9;
       if(t>=flight)return v;
       // A forward-flung torn sheet. The near and far lips have a shared
       // root, different launch speed and a heavy, folding back face.
       bool loss83=p.lost97!=0u;
       float spread=radius*(.31+(loss83?.96:1.81)*t);
       float2 run=outward*(.7+.52*r)+axis*(bias*(.97+.31*fan));
       float curl=f*(1.-f);
       point=local+spread*((.52+.65*f+.86*curl)*run+axis*(bias*f*f*1.04))
             +wind*(f*.035*t*t);
       float scallop=.5+.5*sin(4.*n.x+1.71*n.y+12.*hash(uint3(seed,7,8)));
       float arc=t*(up*(.73+.15*h+.13*scallop)*(.74+.34*fan)-6.9*t);
       lift=mix(-.13,fmax(.02f,arc),f)+.39*curl*radius;
       alpha=energy*(.55+.31*h)*smoothstep(0.,.044,t)*(1.-smoothstep(.42,1.,t/flight));
       if(loss83)alpha*=.68*(1.-smoothstep(.55,.96,f));
       shade=.59+.41*f;
       v.st=n*.28+float2(.07*t,.3*f-.12*t)+hash(uint3(seed,5,1));
       v.uv=float2(f,h);
    }
    float water=sea77(point,p,waves,grid);
    float2 xz=p.focus+p.scale*point;
    P=float3(xz.x,water+lift*p.scale-p.eye,xz.y);
 }else{
    uint part=j%32;
    float h=hash(uint3(seed,part,13)),r=hash(uint3(seed,part,55)),z=hash(uint3(seed,part,71));
    if(s.shape.w==1.){
       #include "droplets82.inc"
    }else{
    float speed=up*(.46+.47*h);
    float phase=t/(speed/6.9);
    if(phase>=1.)return v;
    float2 n=cis(6.2831853*r);
    bool mist=(part&7)==0;
    float2 velocity=(axis*n.x+side*n.y)*(1.22+3.38*z)+axis*bias*(2.27+2.23*r);
    float2 point=local+t*velocity+wind*(.021+.055*h)*t*t;
    float2 xz=p.focus+p.scale*point;
    P=float3(xz.x,p.scale*(s.start.y+t*(speed-6.9*t))-p.eye,xz.y);
    float2 uv=float2(k&1,(k-50)>>1)*2.-1.;
    float2 slope=float2(velocity.x,speed-13.8*t)-P.xy*(velocity.y/max(10.f,P.z));
    float2 along=slope*rsqrt(max(.012f,dot(slope,slope)));
    float width=max(.054+.067*z,1.24*P.z/(p.height*focal*p.scale));
    if(mist){
       width=radius*(.35+.89*phase);
       P.xz+=wind*(.066*t*t*p.scale);layer=4;
    }
    P.xy+=p.scale*(along*uv.y*(width+.095*(1.-phase))+float2(-along.y,along.x)*uv.x*width);
    alpha=energy*(.59+.63*z)*smoothstep(.0,.048,t)*(1.-smoothstep(.56,1.,phase));
    if(mist)alpha*=.42*(1.-phase);
    v.st=uv*.14+float2(h,r);v.uv=uv;
    }
 }
 if(P.z<9.99)return v;
 v.position=projectHull(P,p);
 Lighting E=incidentAt(light,P,p);
 v.tint=half4(half3(sceneLight(whiteWater(E,.81,.95),p)),half(saturate(alpha)));
 v.tint.rgb*=half3(mix(float3(.45,.69,.79),float3(1.),shade));
 // Adjacent yard probes and the sinking rail can hit together.
 if(s.shape.w==2.)v.tint.a*=.61h;
 if(s.shape.w==4.)v.tint.a*=.78h;
 v.tint.rgb=min(v.tint.rgb,half3(.93,.978,1.));
 v.tint.a*=half(veil84(P,haze,p,smoke));
 v.mode=layer;return v;
}
fragment half4 impactF81(ContactV81 v [[stage_in]],texture2d<half> noise [[texture(0)]]){
 float3 grain=float3(noise.sample(tile,v.st,level(1.1)).rgb)-.5;
 float mask=0.;
 if(v.mode==5){
   float f=v.uv.x;
   float strand=grain.x+.51*grain.z+.31*grain.y;
   float edge=1.-smoothstep(.71,1.03,f+.37*strand);
   float body=mix(.73,.22,smoothstep(.36,.92,f));
   mask=edge*mix(body,1.,smoothstep(-.14,.17,strand));
   v.tint.rgb*=half(.91+.24*strand);
 }else if(v.mode==6){
   float d=dot(v.uv,v.uv);
   float mist=grain.y+.48*grain.x+.41*grain.z;
   mask=(1.-smoothstep(.0,1.,d+.39*mist))*(.11+.88*smoothstep(-.09,.22,mist));
   v.tint.rgb*=half(.92+.35*mist);
 }else if(v.mode==4){
   mask=saturate(1.-dot(v.uv,v.uv))*smoothstep(-.24,.34,grain.x+.47*grain.z);
 }else if(v.mode==3){
   float2 q=v.uv;
   float pin=1.-smoothstep(.0,.15,dot(q,q));
   mask=max(pin,smoothstep(.06,.30,grain.x+.47*grain.z))*saturate(1.-dot(q,q));
 }else if(v.mode==2){
   float f=v.uv.x;
   float edge=smoothstep(.0,.18,f)*(1.-smoothstep(.49,.98,f+.43*grain.z));
   float tear=smoothstep(-.22,.24,grain.y+.69*grain.x+.25*f);
   mask=edge*(.22+.78*tear)*(.81+.48*grain.z);
 }else{
   float f=v.uv.x;
   float ridge=v.mode==0?saturate(1.-abs(2.*f-1.)):1.-smoothstep(.42,.98,f);
   float islands=smoothstep(-.24,.27,grain.y+.66*grain.z+.55*grain.x-.19*v.uv.y);
   mask=ridge*(.08+.86*islands);
 }
 return half4(v.tint.rgb,half(mask)*v.tint.a);
}
