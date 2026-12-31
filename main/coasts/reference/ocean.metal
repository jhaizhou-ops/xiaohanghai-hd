#include <metal_stdlib>
using namespace metal;
// The horizontal plane uses x (right) and z (away from the viewer), y is up.
struct Params { float t,dt,width,height; uint scene,nx,ny,frame; float2 cam; float rough, chop, overcast;float yaw,scale,distance,travel;float speed,rudder,load,sheet; float2 track,move,focus,shift;float4 brace,fill,flow,wakeBounds;float distanceRun,eye,horizon;float4 flex,spill,wing,escorts[4],vesselSize,vesselSpeed;uint batteries,holds,outfit,hull,identity,escortHulls,drydock,duty; float watchTime; float4 pressure,trianglePressure,windSea,airOffset,waveOffset,breeze,windWaves,reef,haul,skyTime,climate,orbit,seaMix; float patrol,belly;float4 stow,freight;uint ordnance;float liftStock;float4 chart; };
constant int N=256;
constant float sizes[3]={311.f,63.7f,11.37f};
constant float focal=1.015f;
constexpr sampler tile(coord::normalized,address::repeat,filter::linear,mip_filter::linear);
constexpr sampler aniso(coord::normalized,address::repeat,filter::linear,mip_filter::linear,max_anisotropy(2));
constexpr sampler lin(coord::normalized,address::clamp_to_edge,filter::linear);
float2 cm(float2 a,float2 b){return a.x*b+a.y*float2(-b.y,b.x);}
float4 cm2(float4 a,float2 b){return float4(cm(a.xy,b),cm(a.zw,b));}
float2 cis(float p){return float2(cos(p),sin(p));}
// A pair of packed complex transforms. Height and the two components of
// horizontal displacement all come from the same evolving Hermitian spectrum.
kernel void fourier(constant Params& p [[buffer(0)]],device const float4 *seed [[buffer(1)]],
 device const float4 *roughSea [[buffer(7)]],device const float4 *galeSea [[buffer(8)]],device const float4 *slowSea [[buffer(9)]],
 device float4 *tmp [[buffer(2)]],texture2d_array<half,access::write> disp [[texture(0)]],
 constant uint& axis [[buffer(3)]],constant uint& estuary [[buffer(10)]],uint i [[thread_index_in_threadgroup]],uint2 group [[threadgroup_position_in_grid]]){
 threadgroup float4 a[N];
 uint y=group.x, c=group.y, base=c*N*N;
 float4 f;
 if(axis==0){
   uint lo=base+y*N+i,hi=base+((N-y)%N)*N+(N-i)%N;
   float4 k=seed[lo],b=seed[hi];
   // Wave numbers and dispersion are identical across sea states.
   k.xy*=p.seaMix.x;b.xy*=p.seaMix.x;
   if(p.seaMix.y>.00001){k.xy+=roughSea[lo].xy*p.seaMix.y;b.xy+=roughSea[hi].xy*p.seaMix.y;}
   if(p.seaMix.z>.00001){k.xy+=galeSea[lo].xy*p.seaMix.z;b.xy+=galeSea[hi].xy*p.seaMix.z;}
   if(p.seaMix.w>.00001){k.xy+=slowSea[lo].xy*p.seaMix.w;b.xy+=slowSea[hi].xy*p.seaMix.w;}
   // Keep the phase of every wave. Re-weight opposed travelling modes
   // independently, so a veer never rotates the surface under the boat.
   if(c>0){
      float2 direction=float2(i>=128?int(i)-256:int(i),y>=128?int(y)-256:int(y))*k.w;
      float dotWind=dot(direction,c==1?p.windWaves.xy:p.breeze.xy);
      float gain=c==1?p.windWaves.z:p.windWaves.w;
      if(estuary){
         // Energy, not amplitude, is partitioned between wind chop,
         // short reflected waves and irregular spread. The two one-sided
         // lobes use E[max(cos,0)^4] = 3/16. No additional FFT or history.
         float2 shore=normalize(float2(-.284,1.));
         float2 rebound=reflect(c==1?p.windWaves.xy:p.breeze.xy,shore);
         float hit=dot(direction,rebound);
         float2 d=float2(dotWind,-dotWind),h=float2(hit,-hit);
         float2 front=max(d,0.f);front*=front;
         float2 back=max(h,0.f);back*=back;
         float echo=(c==1?.243:.149)*(1.-.46*p.orbit.w);
         float random=c==1?.076:.224;
         float2 energy=5.3333333*((1.-random-echo)*front*front+echo*back*back)+random;
         float2 w=sqrt(energy)*gain;
         k.xy*=w.x;b.xy*=w.y;
      }else{
         float weight=dotWind*dotWind;
         weight*=weight*2.7044936*gain;
         k.xy*=dotWind>0.f?weight:0.f;
         b.xy*=dotWind<0.f?weight:0.f;
      }
   }
   float2 phase=cis(-k.z*p.t);
   float2 h=cm(k.xy,phase)+cm(b.xy*float2(1,-1),phase*float2(1,-1));
   float2 dir=float2(i>=N/2?int(i)-N:int(i),y>=N/2?int(y)-N:int(y))*k.w;
   float2 d=cm(float2(-h.y,h.x),dir)*p.chop;
   f=float4(h,d);
 }else f=tmp[base+y*N+i];
 a[reverse_bits(i)>>24]=f;
 threadgroup_barrier(mem_flags::mem_threadgroup);
 #pragma unroll
 for(uint m=1;m<N;m*=2){
   uint j=i&(m-1), k=(i&~(2*m-1))+j;
   float4 lo=a[k], hi=cm2(a[k+m],cis(3.14159265f*float(j)/float(m)));
   threadgroup_barrier(mem_flags::mem_threadgroup);
   a[i]=(i&m)?lo-hi:lo+hi;
   threadgroup_barrier(mem_flags::mem_threadgroup);
 }
 if(axis==0) tmp[base+i*N+y]=a[i];
 else {
   // Shape the forward face in the FFT output registers before storing.
   float3 P=a[i].zxw;
   if(c!=2){
      float h=c==0?.64:.195;
      float amount=smoothstep(.52,2.35,P.y/h)*(c==0?.91:.44)*p.rough;
      float2 travel=c==0?float2(.514,-.858):p.windWaves.xy;
      P.xz+=travel*(amount*P.y*.64);
      P.y+=amount*h*.75;
   }
   disp.write(half4(float4(P,0)),uint2(y,i),c);
 }
}
kernel void gradient(constant Params& p [[buffer(0)]],
 texture2d_array<half,access::read> d [[texture(0)]],texture2d_array<half> prior [[texture(1)]],
 texture2d_array<half,access::write> field [[texture(2)]],uint3 q [[thread_position_in_grid]]){
 uint c=q.z;
 float scale=0.5f*N/sizes[c];
 float3 dx=(float3(d.read((q.xy+uint2(1,0))&255,c).xyz)-float3(d.read((q.xy+uint2(255,0))&255,c).xyz))*scale;
 float3 dz=(float3(d.read((q.xy+uint2(0,1))&255,c).xyz)-float3(d.read((q.xy+uint2(0,255))&255,c).xyz))*scale;
 dx.x+=1;dz.z+=1;
 float3 norm=cross(dz,dx);
 float jac=norm.y;
 float2 slope=-norm.xz/max(.32f,jac);
 float2 move=c==0?float2(.514,-.858):c==1?p.windWaves.xy:p.breeze.xy;
 float2 drift=-(.58*move+.42*p.breeze.xy*p.breeze.z)*p.dt*(.12+p.rough*.32);
 float old=p.frame?float(prior.sample(tile,(float2(q.xy)+.5)/N+drift/sizes[c],c,level(0)).z):0;
 float start=(c==0?.55f:(c==1?.615f:.54f));
 float burst=1-smoothstep(start-.34,start,jac);
 float foam=max(burst,old*exp(-p.dt*(c==0?.6f:(c==1?.97f:2.2f))));
 field.write(half4(float4(slope,foam,1-jac)),q.xy,c);
}
// Tileable material noise. The same noise volume feeds cloud density and sun occlusion.
float hash(uint3 a){
 uint n=a.x*1597334677u+a.y*3812015801u+a.z*2798796415u;
 n^=n>>16; n*=0x7feb352du;n^=n>>15; n*=0x846ca68bu;n^=n>>16;
 return float(n)*(1.f/4294967296.f);
}
float noiseCell(float3 x, uint period){
    uint3 c=uint3(floor(x)); float3 f=fract(x); f=f*f*(3-2*f);
    float4 v0,v1;
    for(uint k=0;k<4;k++){
       uint3 at=c+uint3(k&1,k>>1,0);
       v0[k]=hash(at%period);
       v1[k]=hash((at+uint3(0,0,1))%period);
    }
    float4 v=mix(v0,v1,f.z);
    float2 xy=mix(v.xz,v.yw,f.x);
    return mix(xy.x,xy.y,f.y);
}
// The first channel stores rolling masses, the second the edge breakup.
// Cache the distances to two overlapping sets of updraft cells once
// at launch. Both shadow rays and camera rays use the same two-channel field.
float billows(float3 uv,int n){
    float3 q=uv*n;
    int3 cell=int3(floor(q));
    float3 f=fract(q);
    float near=4.;
    for(int i=0;i<27;i++){
        int3 k=int3(i%3,i/3%3,i/9)-1;
        uint3 v=uint3((cell+k+n)%n);
        float3 o=float3(hash(v),hash(v.zxy+31),hash(v.yzx+67));
        float3 delta=f-(float3(k)+.13+.74*o);
        near=min(near,dot(delta,delta));
    }
    return saturate(1.-sqrt(near));
}
kernel void noise3(texture3d<half,access::write> out [[texture(0)]],uint3 q [[thread_position_in_grid]]){
 float3 uv=(float3(q)+.5)/128.;
 float v=noiseCell(uv*5,5),b=noiseCell(uv*10,10),c=noiseCell(uv*20,20);
 float d=noiseCell(uv*40,40),e=noiseCell(uv*80,80);
 float cells=.62*billows(uv,9)+.38*billows(uv,22);
 out.write(half4(.55*v+.28*b+.17*c,mix(.48*c+.32*d+.20*e,cells,.57),0,1),q);
}
float vn(float2 x,uint n,uint salt){
 uint2 v=uint2(x);float2 b=fract(x);b=b*b*(3-2*b);
 return mix(mix(hash(uint3(v%n,salt)),hash(uint3((v+uint2(1,0))%n,salt)),b.x),
 mix(hash(uint3((v+uint2(0,1))%n,salt)),hash(uint3((v+1)%n,salt)),b.x),b.y);
}
kernel void noise2(texture2d<half,access::write> out [[texture(0)]],uint2 q [[thread_position_in_grid]]){
 float2 x=float2(q)/512;
 float2 f=0;float w=.46;
 for(uint i=8;i<=256;i*=2){f+=w*float2(vn(x*i,i,i),vn(x*i,i,i+321));w*=.56;}
 float2 uv=x*52.f; float nearest=9,second=10;
 for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
   int2 k=int2(uv)+int2(i,j);uint2 id=uint2(k+52)%52;
   float dist=length(float2(k)+float2(hash(uint3(id,901)),hash(uint3(id,43)))-uv);
   second=min(second,max(nearest,dist));nearest=min(nearest,dist);
 }
 out.write(half4(float4(f,second-nearest,hash(uint3(q,21)))),q);
}
// Short-lived history in wave coordinates, never locked to the screen.
kernel void breakers(constant Params& p [[buffer(0)]],texture2d_array<half> w [[texture(0)]],
 texture2d<half> prior [[texture(1)]],texture2d<half,access::write> out [[texture(2)]],
 texture2d<half> noise [[texture(3)]],uint2 q [[thread_position_in_grid]]){
 float2 st=(float2(q)+.5)/1024;
 float2 uv=st*192+float2(-95,-11)+floor(p.cam/.1875)*.1875;
 float a=float(w.sample(tile,uv/sizes[0],0,level(0)).w);
 float b=float(w.sample(tile,uv/sizes[1],1,level(0)).w);
 float c=float(w.sample(tile,uv/sizes[2],2,level(1)).w);
 float2 turbulence=float2(noise.sample(tile,uv/28,level(0)).xy)-.5;
 // The foam trails stretch under wind shear and rotate in a local eddy field.
 float2 swirl=float2(turbulence.y,-turbulence.x);
 float2 drift=(turbulence*1.3+swirl*1.9-.83*p.breeze.xy*p.breeze.z+float2(-.63,.88)*a)*p.dt;
 float2 priorST=st+(drift+p.shift)/192;
 float old=(p.frame&&all(priorST>0)&&all(priorST<1))?float(prior.sample(lin,priorST,level(0)).x):0;
 float compression=a+b+.45*c;
 float burst=smoothstep(.414,.78,compression+turbulence.x*.21);
 float m=max(old*exp(-p.dt*(.497+turbulence.y*.49)),burst);
 out.write(half4(m,burst,0.,1.),q);
}
// Highlight shoulder in display space, preserving the hue of the sunlit rim.
float3 shoulder(float3 rgb){
 float v=max(rgb.r,max(rgb.g,rgb.b));
 float m=max(v-.79,0.f);
 return rgb*(min(v,.79f)+.21*(1-exp(-m/.21)))/max(.0001f,v);
}
#include "skylight.inc"
#include "shore/sky.inc"
float3 airPosition(float3 world,constant Params& p){
 // The camera and sea travel in water coordinates. These offsets already
 // include ocean drift and integrate turns without a phase jump.
 float height=saturate((world.y-61.)/74.);
 float2 advection=mix(p.airOffset.xy,p.airOffset.zw,height);
 return world+float3(440.-advection.x,0.,122.-advection.y);
}
// Shared world-space cloud deck. A single density definition feeds both
// the camera ray and the slant paths from the ocean toward the sun.
float cloud(texture3d<half> v,float3 world,constant Params& p,bool detail){
 float3 x=airPosition(world,p);
 float h=(world.y-cloudFloor(p))/103.;
 float3 uv=x*float3(.00085,.00151,.00085);
 float2 f=float2(v.sample(tile,uv,level(0)).rg);
 float shape=f.x+.325*(f.y-.5);
 float cover=.744-.33*p.climate.x-.053*p.orbit.w+.069*p.climate.y;
 cover+=.059*(f.y-.5);
 if(p.skyTime.z>.05){
   // Sheared opening in the moving cloud bank, continuous along sun rays.
   float2 plane=world.xz-world.y*sunDir(p).xz/max(.06f,sunDir(p).y);
   float2 offset=plane-float2(-43.,98.)-p.airOffset.xy;
   float width=abs(offset.x+.112*offset.y+7*sin(offset.y*.026));
   float slot=1.-smoothstep(5.,48.,width);
   // Broken shafts vary continuously along the moving aperture.
   float2 windGap=offset*float2(.0041,.00061);
   float2 wisps=float2(v.sample(tile,float3(windGap,1.62),level(0)).xy);
   float braid=smoothstep(.30,.69,wisps.x+.33*(wisps.y-.5));
   cover+=p.skyTime.z*(slot*(.111+.128*braid)+.027*braid-.017)*(1.-p.overcast);
 }
 float3 cuv=uv*3.47+float3(.271,.42,.155);
 // A height-dependent shear breaks the grid before the fine density lookup.
 cuv.xy+=float2(f.y-.5,f.x-.5)*float2(.089,.106);
 cuv.z+=.067*(f.x-f.y);
 float2 knots=float2(v.sample(tile,cuv,level(0)).rg);
 float erosion=(knots.x-.5)*.23+(knots.y-.5)*.15;
 if(detail) {
   float3 rotated=float3(.8*cuv.x+.6*cuv.y,.8*cuv.y-.6*cuv.x,cuv.z);
   float2 curls=float2(v.sample(tile,rotated*3.87,level(0)).rg)-.5;
   erosion+=.134*curls.y+.157*curls.x;
 }
 float profile=.38*powr(abs(h-.26),1.5f)+.205*smoothstep(.45,1.,h);
 float base=smoothstep(.0,.083,h);
 float detailLift=(knots.y-.50)*.105;
 float front=thermal(x,h,f,knots,erosion+detailLift,p);
 erosion+=detailLift*.61;
 return max(front*(1.-.76*p.climate.y),saturate((shape+erosion-cover-profile)*5.5)*base);
}
kernel void occlusion(constant Params& p [[buffer(0)]],texture3d<half> v [[texture(0)]],
 texture2d<half,access::write> sunlit [[texture(1)]],uint2 q [[thread_position_in_grid]]){
 float2 xz=((float2(q)+.5)/float2(320,320))*float2(1152,1536)-float2(576,384);
 float3 L=sunDir(p);
 float sum=0;
 for(int i=0;i<14;i++){
   float z=cloudFloor(p)+2.82+6.79*i;
   float3 world=float3(xz.x+p.cam.x,0,xz.y+p.cam.y)+L*(z/L.y);
   sum+=1.286*cloud(v,world,p,false);
   if(sum>11.3)break; // below half of one R8 code value
 }
 float beam=exp(-sum*.555);
 sunlit.write(half4(beam),q);
}
float sunlight(texture2d<half> light,float2 pt){
 float2 st=(pt+float2(576,384))/float2(1152,1536);
 float edge=max(abs(st.x-.5),abs(st.y-.5));
 return mix(float(light.sample(lin,st,level(0)).x),.48,smoothstep(.39,.50,edge));
}
// Direct light is directional; diffuse irradiance sees a much wider sky.
struct Lighting {float sun,ambient,veil;};
Lighting incident(texture2d<half> light, float2 pt,constant Params& p){
 pt-=p.cam;
 float2 st=(pt+float2(576,384))/float2(1152,1536);
 float2 edge=abs(st-.5);
 float fade=smoothstep(.39,.50,max(edge.x,edge.y));
 float blur=smoothstep(125.,700.,pt.y);
 float narrow=float(light.sample(lin,st,level(.18+2.5*blur)).r);
 float wide=float(light.sample(lin,st,level(4)).r);
 float T=mix(narrow,.56,fade);
 float sky=mix(wide,.56,fade);
 float open=1.-p.overcast;
 float flux=mix(.63*p.skyTime.w,1.,p.skyTime.y);
 float beam=open*open*smoothstep(.035,.965,T)*flux*(1.-.51*p.climate.z);
 float veil=saturate(p.overcast+.72*(1.-sky)*open);
 float diffuse=mix(.745+.255*sky,.46+.08*sky,p.overcast);
 return {beam,diffuse,veil};
}
// Return diffuse foam radiance in the palette's display space. The storm's
// brightest whitewater stays cooler than warm, sunlit spray.
float3 sunlightColor(uint scene){
 return scene==3?float3(1.30,.94,.55):float3(1.05,1.,.91);
}
// Bounded forward lobe for the droplets' phase function. E.sun already
// includes cloud transmission. The forward lobe disappears under overcast.
float forwardScatter(float3 towardSun,float3 beam){
 float c=saturate(dot(towardSun,beam));
 float d=1.35-1.17*c;
 return .079*c*rsqrt(d*d*d);
}
float3 whiteWater(Lighting e,float facing,float fresh){
 float3 cloudWhite=float3(.693,.784,.838);
 float3 daylight=float3(1.,.987,.929);
 float3 ambient=cloudWhite*sqrt(e.ambient)*(.85+.195*facing);
 float3 beam=daylight*(.135+.177*facing)*e.sun;
 return (ambient+beam)*(.81+.278*fresh);
}
float rayLight(texture2d<half> light,float3 r,float dist,float3 L,float2 origin,float cameraHeight){
 float2 from=-cameraHeight*L.xz/L.y;
 float2 sweep=r.xz-r.y*L.xz/L.y;
 float sum=0;
 for(int i=0;i<10;i++){
    sum+=sunlight(light,from+sweep*(dist*((i+.5)*.1)));
 }
 return sum*.1;
}
kernel void atmosphere(constant Params& p [[buffer(0)]],texture3d<half> v [[texture(0)]],
 texture2d<half,access::write> out [[texture(1)]],texture2d<half> light [[texture(2)]],
 constant uint& phase [[buffer(3)]],uint2 coord [[thread_position_in_grid]]){
 uint2 q=(phase==4)?coord:coord*2+uint2(phase&1,(phase>>1)^(phase&1));
 if(q.x>=out.get_width()||q.y>=out.get_height())return;
 float2 uv=(float2(q)+.5)/float2(out.get_width(),out.get_height());
 float3 r=normalize(float3((uv.x-.5)*p.width/p.height,(1-uv.y)*p.horizon,focal));
 float3 sun=sunDir(p),fog=mist(p);
 float z=1.-exp(-r.y*6.8),gl=saturate(dot(r,sun));
 float day=p.skyTime.y,warm=p.skyTime.z*(1.-p.overcast);
 float3 blue=mix(float3(.043,.265,.565),float3(.120,.188,.267),p.overcast);
 blue=mix(float3(.017,.047,.111),blue,day);
 blue=mix(blue,float3(.292,.299,.503),warm*.72);
 blue=mix(blue,fog,.47*p.climate.z);
 blue+=float3(.18,.23,.36)*p.climate.w;
 blue*=1.-p.climate.y*.46;
 float3 sky=mix(fog,blue,powr(z,.69f));
 sky=mix(sky,float3(.935,.966,1.04),cirrus(r,v,p)*.315*(1.-p.overcast)*day);
 sky+=float3(.21,.159,.096)*powr(gl,19.f)*(1.-p.overcast)*day;
 sky+=warm*float3(.266,.131,.052)*exp(-11.*r.y);
 float3 dark=mix(float3(.226,.361,.552),float3(.085,.143,.208),p.overcast);
 float3 bright=mix(float3(1.113,1.104,1.082),float3(.635,.696,.746),p.overcast);
 dark=mix(float3(.016,.038,.079),dark,day);
 bright=mix(float3(.182,.252,.368),bright,day);
 dark=mix(dark,float3(.26,.153,.255),.76*warm);
 bright=mix(bright,float3(1.31,.758,.402),.88*warm);
 float3 col=0;
 float tr=1;
 float skyEye=min(p.eye,25.f);
 float rain=p.climate.y;
 float start=(cloudFloor(p)-skyEye)/max(r.y,.009f);
 // The lowest cloud base goes almost black in the core of a storm.
 dark*=1.-rain*float3(.51,.44,.36);
 bright*=1.-rain*float3(.07,.045,.03);

 float step=min(21.f,1.57/max(r.y,.025f));
 float jitter=.5+.89*(hash(uint3(q,517))-.5);
 float3 origin=float3(p.cam.x,skyEye,p.cam.y);
 float rim=powr(gl,18.);
 if(r.y>.008)for(int j=0;j<59;j++){
    float dist=start+step*(j+jitter);
    float3 a=origin+r*dist;
    float dens=cloud(v,a,p,true);
    if(dens>.008){
       float nearMass=cloud(v,a+sun*6.2,p,false);
       float farMass=cloud(v,a+sun*31.,p,false);
       float sh=nearMass*.61+farMass*.46;
       float ambient=smoothstep(46.,113.,a.y);
       float wrap=saturate(.56+dens-nearMass);
       float lit=saturate(.09+.46*ambient+.49*(1-sh)+.36*(wrap-.52)+.114*(1.-farMass));
       float under=1.-smoothstep(.015,.32,(a.y-cloudFloor(p))*.01);
       lit*=1.-.22*under*(1.-rain);
       lit=mix(lit,.83*lit+.156,rain);
       float edge=(1.-smoothstep(.06,.56,sh))*smoothstep(.03,.37,dens);
       float3 c=mix(dark,bright,lit*mix(1.,.82+.18*lit,rain));
       float silver=powr(gl,8.f)*(1-saturate(sh*1.28))*(1.-p.overcast);
       c+=mix(float3(.076,.128,.186),float3(.235,.195,.135),day)*silver;
       c+=warm*float3(.493,.153,.056)*silver;
       c+=p.climate.w*(.34+.66*lit)*float3(.38,.49,.68);
       c+=edge*float3(.273,.247,.207)*(.46+.54*rim)*(1.-p.overcast)*(.18+.82*day);
       c=mix(c,fog,1-exp(-dist*(.000405+.00019*p.climate.z-.000235*rain)));
       // Sharply lit outer lobes and a cool base, attenuated by the
       // integrated density on the way back to the camera.
       c+=float3(.084,.064,.032)*day*wrap*(1.-rain)*saturate(nearMass-farMass);
       float alpha=1-exp(-step*dens*(.115-.061*rain));
       col+=tr*alpha*c;tr*=1-alpha;
       if(tr<.009)break;
    }
 }
 // Fine lower bank breaks up the gap between the sky ceiling and the sea.
 float3 result=mix(fog,col+sky*tr,smoothstep(.008,.033,r.y));
 result=lowDeck(result,r,fog,rim,v,p);
 float smear=exp(-r.y*31.);
 float cell=exp(-14.*abs(r.x-.41));
 result+=float3(.12,.174,.223)*p.climate.w*(.13+cell);
 result+=float3(.092,.073,.046)*smear*(1-p.overcast)*rim*day;
 if(warm>.05){
    float shaft=rayLight(light,r,295.,sun,p.cam,skyEye);
    result+=warm*float3(1,.815,.49)*(.173*powr(gl,50.f)*(.32+shaft)+.208*powr(gl,320.f)*(.21+tr));
    result+=warm*float3(.12,.101,.061)*shaft*rim;
 }
 // Low sun, light and shadow diverge from the same angular centre.
 if(warm>.02 && r.y<sun.y && gl>.78){
    float2 a=(r.xy-sun.xy)/max(.012f,length(r.xy-sun.xy));
    float3 st=float3(a.x*.84,a.y*.71,p.airOffset.z*.0008);
    float2 l=float2(v.sample(tile,st,level(0)).rg);
    float shafts=smoothstep(.22,.75,l.x+.41*l.y-.19);
    result+=float3(.265,.169,.072)*shafts*warm*powr(gl,14.f)*smoothstep(.0,.074,sun.y-r.y);
 }
 result+=celestial(r,sun,tr,p);
 result=mix(result,fog,p.climate.z*(.23+.41*exp(-r.y*18.))*(1.-.8*rain));
 float radius=length((r.xy-sun.xy)*float2(1.,1.06));
 float core=(1.-smoothstep(.0121,.0138,radius))*warm*(1.-.36*p.climate.z)*(.29+.71*tr);
 result=mix(horizonVeil(p,gl),result,smoothstep(.0,.012,r.y));
 float curtain=0.;
 result=rainBand(result,r,v,p,curtain);

 if(p.chart.w>1.5){
    float daylit=day*(1.-warm)*(.96-.88*p.overcast);
    float veil=daylit*tr*(.089+.154*(1.-smoothstep(.1,.62,r.y)));
    result=mix(result,float3(.716,.818,.844),veil);
    result=mix(result,float3(dot(result,float3(.259,.625,.116))),.156*daylit);
    result*=1.-.064*(1.-tr)*daylit;
 }
 float3 skyDisplay=mix(shoulder(result),float3(1.,.994,.882),core);
 skyDisplay=mix(skyDisplay,float3(.963,.985,1.),saturate(lightning(r,p).g));
 out.write(half4(float4(skyDisplay,1.-curtain)),q);
}
// A small perspective buffer integrates light along camera rays. No per-pixel
// shadow marching is needed in the high resolution ocean fragment pass.
kernel void mistLight(constant Params& p [[buffer(0)]],texture2d<half> light [[texture(0)]],
 texture2d<half,access::write> radiance [[texture(1)]],uint2 q [[thread_position_in_grid]]){
 float2 uv=(float2(q)+.5)/float2(640,320);
 float3 ray=normalize(float3((uv.x-.5)*p.width/p.height,-uv.y*(1.-p.horizon),focal));
 float dist=min(295.f,p.eye/max(.001f,-ray.y));
 radiance.write(half4(rayLight(light,ray,dist,sunDir(p),p.cam,p.eye)),q);
}
struct SkyV{float4 pos [[position]];float2 uv;};
vertex SkyV skyV(uint i [[vertex_id]],constant Params& p [[buffer(0)]]){
 float2 uv=float2(i&1,i>>1);
 if(!p.drydock)uv.y*=min(1.f,p.horizon+.022f);
 return {float4(uv*float2(2,-2)+float2(-1,1),0,1),uv};
}
fragment half4 skyF(SkyV in [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> sky [[texture(0)]]){
 if(p.drydock){
    float2 d=in.uv-float2(.5,.52);
    float glow=exp(-3.*d.x*d.x-5.*d.y*d.y);
    float3 light=mix(float3(.07,.134,.186),float3(.339,.464,.519),glow);
    float y=p.horizon+p.eye*focal/p.distance;
    float guide=1.-smoothstep(.0003,.0015,abs(in.uv.y-y));
    light+=guide*float3(.32,.45,.421);
    return half4(half3(light),1);
 }
 float2 st=in.uv/float2(1,p.horizon);
 float2 px=.66/float2(sky.get_width(),sky.get_height());
 half4 c=(sky.sample(lin,st+px)+sky.sample(lin,st-px)+sky.sample(lin,st+px*float2(-1,1))+sky.sample(lin,st+px*float2(1,-1)))*.25h;
 return half4(c.rgb,1.h);
}
#include "vessel.inc"
#include "joinery.inc"
#include "breaker.inc"
#include "overwash.inc"
#include "shore/land.inc"
#include "shore/crowd.inc"
#include "shore/runoff.inc"
#include "shore/gulls.inc"
struct WaterV{float4 pos [[position]];float3 pos3;float2 uv;half4 irradiance;half4 weather;half4 coast;};
vertex WaterV waterV(uint i [[vertex_id]],constant Params& p [[buffer(0)]],
 texture2d_array<half> dis [[texture(0)]],texture2d<half> light [[texture(1)]],
 texture2d<half> noise [[texture(2)]],texture2d<half> air [[texture(3)]],texture2d<half> wake [[texture(4)]],texture2d<half> tide [[texture(5)]],depth2d<float> sunDepth [[texture(6)]]){
 float2 grid=float2(i%(p.nx+1),i/(p.nx+1))/float2(p.nx,p.ny);
 // The steep face of a crossed sea can uncover the near corners.
 float span=mix(1.085,1.35,p.orbit.w);
 float2 screen=float2((grid.x-.5)*(mix(1.14,1.39,p.orbit.w))*p.width/p.height,.00023+grid.y*span);
 float z=p.eye*focal/screen.y;
 float2 xz=float2(screen.x/focal*z,z);
 float2 uv=xz+p.cam;
 float3 a=0;
 float step=z*z*span/(p.eye*focal*p.ny);
 for(int j=0;j<3;j++){
    float ratio=step*256/sizes[j];
    float weight=1-smoothstep(1.4,7.,ratio);
    if(weight>0.)a+=float3(dis.sample(tile,uv/sizes[j],j,level(clamp(log2(ratio)-.6f,0.f,5.f))).xyz)*weight;
 }
 // Use distance from the actual quay, never distance from the camera.
 // Keep the ship in full swell and attenuate the mooring strip. Transport
 // the smooth distance to the pixel shader for the broad reflection fade.
 float gap=256., exposure=1.;
 if(p.chart.w>1.5){
    float2 q=(xz/p.chart.z+p.chart.xy+float2(512.25,.25))/float2(1024,512);
    if(all(q>=0.) && all(q<1.)){
        gap=float(tide.sample(lin,q,level(0)).r);
        exposure=.098+.902*smoothstep(7.,26.,gap);
        a*=exposure;
    }
 }
 float3 pos=float3(xz.x,-p.eye,z)+a;
 if(p.chart.w==1.)pos.y+=breakerRise(pos.xz,step,p,tide);
 float2 wp=(pos.xz-p.focus)/p.scale;
 if(max(abs(wp.x),abs(wp.y))<94.f){
   pos.y+=sampleTrail(wake,wp).x*p.scale;
 }
 float4 clip=float4(2*focal*pos.x*p.height/p.width,(1-2*p.horizon)*pos.z+2*focal*pos.y,pos.z-nearDepth(p),pos.z);
 float occluded=0;
 if(p.skyTime.z>.05 && z<190.){
   float3 L=sunDir(p);
   for(int i=0;i<4;i++){
     float r=1.3*float(1<<i);
     float2 x=uv+r*L.xz;
     float surface=float(dis.sample(tile,x/sizes[0],0,level(0)).y)+float(dis.sample(tile,x/sizes[1],1,level(1)).y);
     occluded=max(occluded,smoothstep(-.15,.37,surface-a.y-L.y*r));
   }
 }
 // Sun, gusts, low haze and cloud shadow vary much more slowly than a facet.
 Lighting E=incident(light,pos.xz+p.cam,p);
 if(p.chart.w && p.overcast<.998f){
   float2 ground=pos.xz/p.chart.z+p.chart.xy;
   if(ground.y>46. && ground.y<366.){
      float vis=sunVisibility(float3(ground.x,a.y/p.chart.z,ground.y),sunDir(p),sunDepth,.24,p.chart.x);
      E.sun*=vis;
      E.ambient*=.73+.27*vis;
   }
 }
 E.sun*=1.-.20*occluded*p.skyTime.z*(1.-smoothstep(95.,190.,z));
 float2 gustCoord=uv-p.waveOffset.zw;
 float2 gust=float2(noise.sample(tile,gustCoord/209.,level(clamp(log2(step*2.5),0.f,7.f))).rg);
 float2 layer=float2(noise.sample(tile,(uv-p.airOffset.xy)/730.,level(clamp(log2(step*.70),0.f,7.f))).rg);
 float shafts=0;
 if(p.skyTime.z>.05)shafts=float(air.sample(lin,float2(.5+.5*clip.x/clip.w,(.5-.5*clip.y/clip.w-p.horizon)/(1.-p.horizon)),level(0)).r);

 // Resolve the long variations once per water vertex. A gust and the
 // much larger wind shadow travel at different speeds.
 float layerDepth=.51+.87*layer.y;
 float haze=1-exp(-max(0.f,z-39)*(.00095+.0012*p.overcast+.012*p.climate.z)*layerDepth);
 float broadWind=smoothstep(.21,.78,layer.x+.24*(gust.y-.5));
 // Resolve curved wave groups once per projected grid point. Advect in the
 // water frame, independent of camera travel. Store two low frequencies.
 float2 group=0.;
 if(p.chart.w>1.5 && z<276.){
    float2 shear=uv-.71*p.waveOffset.xy+2.94*(gust-.5);
    group=(float2(noise.sample(tile,shear/73.6,level(clamp(log2(step*7.),1.1f,7.f))).rg)-.51);
    group*=1.-smoothstep(175.,276.,z);
 }
 return {clip,pos,uv,half4(E.sun,E.ambient,E.veil,haze),half4(gust.x,gust.y,shafts,broadWind),half4(exposure,gap,half2(group))};

}
// Screen pixel footprint determines when wave slopes are integrated into the specular lobe.
fragment half4 waterF(WaterV v [[stage_in]],constant Params& p [[buffer(0)]],
 texture2d_array<half> w [[texture(0)]],texture2d<half> noise [[texture(1)]],texture2d<half> history [[texture(2)]],texture2d<half> clouds [[texture(3)]],texture2d<half> mir [[texture(4)]],depth2d<float> cast [[texture(5)]],texture2d<half> wake [[texture(6)]],texture2d<half> tide [[texture(8)]],texture2d<half> shoreMirror [[texture(9)]],texture2d<half> dockLights [[texture(10)]],device const Pose& pose [[buffer(1)]]){
 float3 V=normalize(-v.pos3), L=sunDir(p), H=normalize(V+L);
 float2 uv=v.uv;
 float dist=v.pos3.z;
 float px=max(length(dfdx(uv)),length(dfdy(uv)));
 float4 a=float4(w.sample(tile,uv/sizes[0],0));
 float4 b=float4(w.sample(aniso,uv/sizes[1],1));
 float2 group=float2(v.coast.zw);
 float4 c=float4(w.sample(aniso,(uv+group*.83)/sizes[2],2));
 float shelter=float(v.coast.x);
 a*=shelter;
 b*=.41+.59*shelter;
 float2 rippleUV=uv-p.waveOffset.xy;
 // Crossing ripples reflect from the embankment. Transport the short
 // band on the long-wave surface and rotate slopes back into world space.
 float port=p.chart.w>1.5?1.:0.;
 float2 crossing=rippleUV+float2(group.y,-group.x)*1.72+port*(.74*a.xy+.33*b.xy);
 float2 axis=mix(float2(.8,.6),float2(.616,.788),port);
 float2 transverse=float2(-axis.y,axis.x);
 float4 fine=float4(w.sample(tile,float2(dot(crossing,axis),dot(crossing,transverse))/mix(3.65,12.74,port),2));
 float2 crossSlope=axis*fine.x+transverse*fine.y;
 float windPatch=smoothstep(.28,.675,float(v.weather.x)+.24*b.w+.94*group.y);
 float ripple=smoothstep(-.198,.171,group.x-.52*group.y+.218*b.w);
 crossSlope+=port*(ripple-.5)*.55*float2(-crossSlope.y,crossSlope.x);
 float2 slope=a.xy+b.xy+c.xy+crossSlope*(.46+port*(-.131+.457*windPatch));
 // Transport the two oblique, incommensurate small-scale bands with the swell.
 // Keep the two texture bases stationary through a wind shift. Advect in
 // the water frame, then orient the slope distribution, not the entire sea.
 float2 flow=rippleUV+.54*a.xy+.16*b.xy+group*.841;
 float2 wind=float2(.252*flow.x+.197*flow.y,.363*flow.y-.284*flow.x);
 float2 flow2=flow+.32*p.waveOffset.xy;
 float2 wind2=float2(.31*flow2.y-.178*flow2.x,.414*flow2.x+.238*flow2.y);
 float2 capillary=0,criss=0;
 float2 u1=dfdx(wind),v1=dfdy(wind),u2=dfdx(wind2),v2=dfdy(wind2);
 // Both capillary terms vanish beyond their pixel footprint.
 // Keep them next to the ships, where they also modulate the wake.
 if(px<.39 || dist<145.){
   capillary=float2(noise.sample(aniso,wind,gradient2d(u1,v1)).xy)-.5;
   criss=float2(noise.sample(aniso,wind2,gradient2d(u2,v2)).yx)-.49;
 }
 float dissolve=smoothstep(.085,.39,px);
 float gust=smoothstep(.29,.68,float(v.weather.x))*saturate(p.breeze.z);
 float slick=smoothstep(.54,.77,float(v.weather.y))*(1.-gust);
 float2 cap=capillary*.257+criss*.207;
 cap=.83*cap+.31*dot(cap,p.breeze.xy)*p.breeze.xy;
 float localWind=.83+.51*gust+.19*saturate(b.w)+port*(-.28+.587*ripple+.21*gust);
 slope+=cap*(localWind*(1.-dissolve)*min(1.21f,sqrt(p.breeze.z)));
 slope=mix(a.xy+b.xy,slope,.94+.17*gust-.24*slick+port*(.45*ripple-.243));

 float2 hullUV=(v.pos3.xz-p.focus)/p.scale;
 float4 disturbance=0;
 float2 localGrad=0;
 float agitation=0;
 float extent=max(abs(hullUV.x),abs(hullUV.y));
 if(extent<94.){
   disturbance=sampleTrail(wake,hullUV);
   if(abs(disturbance.x)+abs(disturbance.y)+disturbance.z+disturbance.w>.001){
     float2 u=float2(.25,0);
     localGrad=float2(sampleTrail(wake,hullUV+u).x-sampleTrail(wake,hullUV-u).x,
                      sampleTrail(wake,hullUV+u.yx).x-sampleTrail(wake,hullUV-u.yx).x)*2.;
     agitation=saturate(.28*abs(disturbance.y)+length(localGrad)+disturbance.z+disturbance.w*.62);
     slope+=localGrad*1.16+(criss+capillary)*.48*agitation;
   }
 }
 float distant=smoothstep(135.,540.,dist);
 float3 n=normalize(float3(-slope.x,1,-slope.y));
 float2 facetSlope=a.xy+b.xy*.8+localGrad+crossSlope*(.44*port);
 float3 broad=normalize(float3(-facetSlope.x,1,-facetSlope.y));
 float3 R=reflect(-V,n);
 float up=saturate(dot(n,V));
 float gl=saturate(dot(V,-L));
 float height=v.pos3.y+p.eye;
 float crest=saturate(.48+a.w*1.2+b.w*.85+height*.37);
 Lighting E={float(v.irradiance.x),float(v.irradiance.y),float(v.irradiance.z)};
 float shipShade=0;
 if(extent<49. && E.sun>.003){
    float3 rel=(v.pos3-pose.o)/p.scale;
    float weight=.74*(1.-smoothstep(6.,49.,extent));
    float3 penumbra=rel+float3(slope.x,0,slope.y)*min(4.f,extent*.13f);
    float footprint=min(37.f,3.1f+extent*.93f);
    shipShade=weight*E.sun*(1.-visibility(cast,penumbra,L,footprint));
    E.sun-=.94*shipShade;
 }
 float direct=E.sun;
 float swell=smoothstep(.15,.82,p.rough);
 float3 clearDeep=mix(float3(.013,.074,.173),float3(.019,.099,.225),swell);
 float3 clearBody=mix(float3(.034,.385,.536),float3(.031,.369,.521),swell);
 // Sediment suspended in the estuary suppresses the deep open-sea blue.
 float plume=saturate(.38+1.22*(float(v.weather.y)-.46)+.47*(float(v.weather.w)-.5)+.25*b.w);
 clearDeep=mix(clearDeep,float3(.016,.087,.139)+plume*float3(.013,.041,.027),port);
 clearBody=mix(clearBody,mix(float3(.025,.264,.408),float3(.068,.404,.445),plume),port);
 float3 deep=mix(clearDeep,float3(.033,.091,.147),E.veil);
 float3 body=mix(clearBody,float3(.149,.348,.398),E.veil);
 float faceLight=saturate(.40+dot(broad,L)*.59+slope.y*.19+height*.1);
 float faceSky=saturate(.49+.255*height+.48*broad.z+.185*a.w);
 float3 sea=mix(deep,body,saturate(mix(faceSky,faceLight,direct)*(.68+.28*direct)+port*(.155*(ripple-.5)+.11*(windPatch-.5))));
 float glaze=smoothstep(.22,.98,a.w+.70*b.w+height*.237);
 float glass=smoothstep(.12,.78,a.w+.9*b.w+.15*c.w+height*.12);
 // Thin ridge and thick trough have separate colours, with the same light source.
 float edgeLight=saturate(.38+.8*dot(-broad.xz,L.xz));
 sea+=float3(.021,.146,.102)*glass*(.32*E.ambient+direct*edgeLight);
 sea+=float3(.032,.058,.062)*(slick-.26*gust)*(.55+.42*direct);
 sea+=float3(.026,.043,.063)*smoothstep(.05,.31,abs(a.y))*E.ambient;
 // Light through a crest responds to the exposed sun and the diffuse vault separately.
 float3 thin=float3(.019,.191,.132)*crest*crest+float3(.026,.128,.11)*glaze;
 sea+=thin*(direct*(.54+.58*gl)+.36*E.ambient)*(1.-.36*port);
 sea*=.69+.344*smoothstep(-1.33,.36,height);
 // Blue-green transmitted light is strongest on the windward lip.
 sea+=float3(.026,.222,.159)*glaze*glass*edgeLight*(.39+.61*direct);
 sea*=.945+.096*gust;
 float3 fog=mix(float3(.763,.860,.888),float3(.475,.555,.629),p.overcast);
 float3 vault=mix(float3(.246,.49,.706),float3(.247,.317,.391),E.veil);
 float3 sky=mix(fog,vault,saturate(abs(R.y)*1.86));
 float2 skyuv=float2(.5+R.x*focal*.5625/max(.22,R.z),1-abs(R.y)*focal/(p.horizon*max(.22,R.z)));
 
 float viewMask=(1.-smoothstep(.42,.515,abs(skyuv.x-.5)))*smoothstep(.0,.134,skyuv.y)*smoothstep(-.1,.09,R.y);
 float cloudGlint=0.;
 if(viewMask>0. && R.z>0.){
   float3 reflected=float3(clouds.sample(lin,skyuv,level(0)).rgb);
   // The reflection buffer carries the daylight grade already.
   float reflectedDay=p.skyTime.y*(1.-.82*p.skyTime.z);
   // A crest can catch a sunlit opening even when the sun is overhead.
   cloudGlint=smoothstep(.64,.964,reflected.r)*reflectedDay*viewMask*saturate(R.z*1.9);
   sky=mix(sky,reflected,(.48+.19*reflectedDay)*saturate(R.z*1.9)*viewMask);
 }
 // A dim overcast sky produces a wide, softly varying reflection.
 float upWide=saturate(dot(broad,V));
 float incidence=mix(up,upWide,.21+.36*E.veil);
 float gf=1.-max(.074f,incidence);float fres=.032+.94*gf*gf*gf*gf*(.32+.68*gf);
 float integrated=smoothstep(.085,.51,px);
 float reflection=mix(.058+.665*fres+.136*(1-up),.41+.11*gl*direct,.49*integrated+.51*distant);
 // Grazing facets see the back of neighbouring swells. Blend rather
 // than clipping the horizon to a string of white lines.
 float grazing=smoothstep(-.09,.14,R.y);
 reflection*=.64+.36*grazing;
 sky=mix(.38*sky+.62*sea,sky,grazing);
 // Interleaved dark and silver facets survive the phone downsample.
 float flank=saturate(.54+2.17*(upWide-up)+.56*crossSlope.y);
 float sheen=smoothstep(.04,.69,1.-upWide);
 float silver=port*sheen*(1.-integrated)*(.58+.42*gust)*(1.-.63*E.veil);
 reflection=saturate(reflection+silver*(.016+.256*flank*flank)*(.42+.68*windPatch+.31*ripple));
 sea*=1.+port*(.159*(flank-.61)-.072*sheen+.18*(windPatch-.47));
 float3 col=mix(sea,sky,reflection);
 float skySpark=smoothstep(.121,.29,abs(fine.x)+abs(fine.y)+1.62*length(cap));
 col+=float3(.86,.946,1.)*cloudGlint*(.036+.49*skySpark)*(1.-integrated)*direct;
 // Dark troughs and cold, translucent windward ridges carry the shape of
 // the swell even where the cloud deck completely blocks direct light.
 float storm=p.climate.y;
 col*=1.-storm*float3(.266,.221,.159)*(1.-.62*glaze);
 col+=float3(.019,.069,.071)*(storm*glaze*edgeLight);
 // Under a lid of cloud the large facets still pick up the lighter skyline.
 float horizonFill=smoothstep(.10,.75,1.-upWide);
 col+=E.veil*float3(.031,.041,.045)*horizonFill*(.55+.45*faceSky);
 col*=1.-E.veil*.114*(1.-faceSky);
 float2 specS=n.xz/max(n.y,.12f)-H.xz/max(H.y,.08f);
 float variance=.00051*port*windPatch+.005*agitation+.00088+.00083*p.rough+.016*smoothstep(.04,.67,px)+.0019*dissolve+.0038*E.veil;
 variance*=.87+.31*gust;
 float r2=dot(specS,specS);
 float spec=exp(-r2/variance)*.00355/variance;
 spec=1.27*spec/(1.0+.77*spec);
 float glow=exp(-r2/(.031+variance))*.185;
 // Redistribute a small share of direct light into a soft silver halo.
 float disk=exp(-r2/(.074+variance));
 glow+=disk*.076*(.48+.52*gl);
 float3 sunshine=mix(float3(1.0,.979,.937),float3(1.214,.876,.629),p.skyTime.z);
 col*=.845+.155*E.ambient;
 float facet=exp(-r2/(.00032+.00031*p.rough+.012*integrated));
 col+=sunshine*((spec+glow)*(.68+gl*.4)+.64*facet*(1.-integrated))*direct;
 // Keep glints inside the specular footprint. Fade the capillary
 // modulation before individual highlights become smaller than a pixel.
 float band=saturate(.55+2.7*(capillary.x+.72*criss.y));
 col+=sunshine*(.52*spec+.82*facet)*band*band*(1.-integrated)*direct;
 col*=1.-.206*(1.-direct)*(1.-E.veil);
 float warmth=p.skyTime.z*(1.-p.overcast);
 col+=warmth*float3(.158,.074,.031)*direct*(.33+.67*gl);
 // Footprints survive divergent branches. Empty water avoids the expensive lace samples.
 float2 st=(uv-float2(-95,-11)-floor(p.cam/.1875)*.1875)/192;
 float mem=float(history.sample(lin,st,level(0)).r);
 float foam=mix(mem,max(a.z,b.z)+.32*c.z,smoothstep(69.,89.,max(abs(st.x-.5),abs(st.y-.5))*192.))+.12*c.z;
 foam*=shelter;
 float compression=a.w+b.w+.45*c.w;
 float breakage=smoothstep(.31,.76,compression);
 float age=saturate(compression*1.45);
 float active=saturate(foam*2.5+.36*breakage);
 float2 adv=uv-1.38*p.waveOffset.xy+.68*a.xy+.23*b.xy;
 float lod=log2(max(px,.001f)*512);
 float2 local=float2(dot(adv,float2(.858,.514)),dot(adv,float2(.514,-.858)));
 if(p.orbit.w>.01){
   // Crossfade between neighbouring fixed streak axes. Rotating texture
   // coordinates about the world origin would sweep the horizon sideways.
   float2 d=p.breeze.xy;
   float2 q=adv-.11*p.waveOffset.zw;
   float2 axis=abs(d.x)>abs(d.y)?q.yx:q;
   float dir=d.x*d.y<0.?-1.:1.;
   float2 diag=.707107*float2(q.y-dir*q.x,q.x+dir*q.y);
   float2 stretch=float2(.075,.019);
   float axial=float(noise.sample(tile,axis*stretch,level(lod-4.1)).r);
   float diagonal=float(noise.sample(tile,diag*stretch,level(lod-4.1)).r);
   float blend=4.*d.x*d.x*d.y*d.y;
   float streak=mix(axial,diagonal,blend);
   float spume=smoothstep(.59,.82,streak)*(.095+.055*gust);
   col+=float3(.78,.90,.95)*spume*E.ambient*saturate(p.breeze.z)*p.orbit.w;
 }
 // Out at the horizon merge subpixel lacing into a filtered whitecap.
 float merged=smoothstep(.54,1.31,px);
 if(active>.016 && merged<1.){
   float2 low=float2(noise.sample(tile,adv/17.3,level(lod-4.14)).xy);
   float3 mid=float3(noise.sample(tile,(adv+low*.91)/5.9,level(lod-2.36)).xyz);
   float3 high=float3(noise.sample(tile,(adv+low*.42+mid.xy*.14)/2.58,level(lod-1.06)).xyz);
   float2 ribbon=local+.24*(low-.5)+.12*(high.xy-.5);
   float3 fleck=float3(noise.sample(tile,ribbon*float2(.31,.69),level(lod-.74)).xyz);
   float2 swirlUV=adv+.47*(mid.xy-.5)+.27*(high.xy-.5)+.24*c.xy;
   float3 fizz=float3(noise.sample(tile,swirlUV/1.78,level(lod-1.07)).xyz);
   float swirl=.55*(low.y-.5)+.74*(mid.x-.5)+.90*(high.y-.5)+.46*(fleck.y-.5)+.68*(fizz.x-.5);
   float fray=saturate(foam*1.13+swirl);
   float web=1.-smoothstep(.045,.25,mid.z);
   float bubbles=1.-smoothstep(.018,.14,high.z);
   float gaps=smoothstep(.25,.70,mid.z+.16*high.y);
   float skin=fray*(.33+.40*web+.27*bubbles)*(.99-.28*gaps);
   float laceEdge=1-smoothstep(.04,.24,fizz.z);
   float crestInk=smoothstep(.12,.85,foam+.60*swirl)*(.38+.21*breakage+.18*bubbles+.16*laceEdge+.065*web);
   crestInk+=.18*smoothstep(.27,.64,foam+swirl)*saturate(.9*fizz.g+.54*fleck.g);
   float streak=smoothstep(.44,.73,fleck.x+.41*(high.x-.5));
   float lace=mix(skin,crestInk,.18+.78*breakage);
   lace+=.135*streak*saturate(foam*2.6)+.09*bubbles*breakage;
   float buried=foam*(1.-breakage)*(.51+.62*mid.g);
   col=mix(col,float3(.28,.545,.569)*(.74+.24*direct),.36*buried);
   float3 froth=whiteWater(E,mix(faceSky,faceLight,direct),saturate(.50*age+.25*breakage+mid.y-.23));
   float coverage=saturate(lace*1.075*smoothstep(.015,.38,active));
   coverage*=1.-.28*smoothstep(.34,.72,high.z)*smoothstep(.25,.60,fizz.z);
   coverage=max(coverage,.25*breakage*(.34+fizz.g));
   col=mix(col,froth,coverage*(1.-merged));
 }
 if(merged>0. && active>.016){
    float cover=saturate(.61*foam+.22*breakage);
    col=mix(col,whiteWater(E,faceSky,age),merged*cover);
 }
 float haze=float(v.irradiance.w);
 float3 farsea=mix(float3(.093,.254,.351),float3(.203,.306,.366),E.veil);
 col=mix(col,farsea+.082*gl*direct+.055*(E.ambient-.8),distant*.41);
 float broadWind=float(v.weather.w)-.5;
 float3 horizonCol=horizonVeil(p,gl);
 // Scattered light below the skyline keeps remote ripples from
 // collapsing into a dark seam where the perspective grid ends.
 col=mix(col,horizonCol,.15*smoothstep(295.,1010.,dist));
 float sprayHaze=smoothstep(106.,485.,dist)*(.23+.36*broadWind)*p.overcast;
 col=mix(col,float3(.395,.475,.556),sprayHaze);
 float ground=smoothstep(42.,152.,dist)*(1.-p.overcast)*(1.-.42*p.skyTime.z);
 float cloudShade=.21-E.veil;
 col+=float3(.071,.168,.173)*ground*(broadWind+.76*cloudShade)*E.ambient;
 col+=float3(.066,.079,.068)*distant*(gust-.48)*E.ambient;
 if(warmth>.05){
   float shafts=float(v.weather.z);
   float ray=shafts*powr(gl,8.f);
   float scattering=smoothstep(.05,.69,shafts)*powr(gl,6.f);
   float litCloud=mix(.68,1.,smoothstep(.15,.89,shafts));
   col*=mix(litCloud,1.,1.-warmth*.47*(1.-direct));
   col+=warmth*float3(.174,.098,.064)*scattering*smoothstep(40.,142.,dist);
   col+=warmth*float3(.368,.196,.068)*ray*smoothstep(44.,245.,dist);
 }
 if(p.chart.w>0. && dist>max(nearDepth(p),(18.f-p.chart.y)*p.chart.z)){
    float reach=smoothstep(18.,59.,dist/p.chart.z+p.chart.y);
    col=mix(col,littoral(col,v.pos3,slope,crest,px,E,p,tide,noise,shoreMirror,dockLights,float(v.coast.y)),reach);
 }
 col=hullWater(col,p,pose,v.pos3,noise,mir,cast,slope,E,disturbance,localGrad,agitation,shipShade);
 col=sceneLight(col,p)+lanternShimmer(v.pos3,pose,slope,p);
 if(p.chart.w>1.5 && p.skyTime.y<.84 && dist<220.*p.chart.z){
    float2 point=v.pos3.xz/p.chart.z+p.chart.xy;
    float gap=float(v.coast.y);
    if(gap<62. && gap>0.){
       float2 st=point+float2(v.pos3.x*gap/max(1.f,v.pos3.z),gap)+slope*float2(6.3,8.);
       float trail=float(dockLights.sample(lin,(st+float2(256.,-88.))/float2(512,256),level(0)).g);
       float shine=powr(saturate(.54+slope.y*2.13),3.)*exp(-.071*gap);
       col+=float3(.954,.427,.124)*shine*trail*lampsOn(p);
    }
 }
 // Preserve the colour of the hidden light source off the broad faces.
 float path=direct*(spec+.54*glow);
 col+=float3(.19,.289,.398)*path*p.skyTime.w*(1.-p.skyTime.y);
 col+=float3(.238,.094,.024)*(1.-up)*warmth*(.3+.7*gl);
 // Low light paths spread with wave roughness. Resolve individual
 // glints nearby and integrate them once the pixel spans many facets.
 float moonPath=(1.-p.skyTime.y)*p.skyTime.w;
 if(warmth+moonPath>.001){
    float transverse=V.x*L.z-V.z*L.x;
    float longitudinal=V.y-L.y;
    float spread=.019+.039*p.rough+.099*abs(longitudinal);
    float yawShift=transverse+1.23*max(.087f,V.y)*dot(n.xz,float2(L.z,-L.x));
    float lobe=exp(-yawShift*yawShift/(spread*spread));
    float tilt=longitudinal-.57*dot(n.xz,L.xz);
    float pulse=exp(-tilt*tilt/(.014+.042*integrated));
    float layer=exp(-longitudinal*longitudinal*3.28);
    float flicker=1.+.43*(1.-integrated)*clamp((fine.x+cap.x)*19.,-1.f,1.f);
    float glints=lobe*layer*(.157+.668*pulse+1.58*spec)*(.036+.964*direct)*flicker;
    float3 key=warmth*float3(1.68,.933,.325)+moonPath*float3(.613,.778,.922);
    col+=glints*key*(1.-.7*agitation)*(1.-p.overcast);
 }
 col+=float3(.168,.242,.336)*p.climate.w*smoothstep(.13,.64,1.-up);
 col=mix(col,horizonCol,haze*smoothstep(530.,1600.,dist)+(1.-smoothstep(530.,1600.,dist))*.87*haze);
 if(p.chart.w>1.5){
    float amount=.153*p.skyTime.y;
    col=mix(col,float3(dot(col,float3(.259,.625,.116))),amount);
    col*=float3(.936,.966,.924);
 }
 float3 display=shoulder(col);
 // Reuse the horizon's rain transmittance. Bring only the heaviest
 // cores forward, so nearer ridges alternately disappear and re-emerge.
 if(storm>.001 && dist>61.){
    float2 st=float2(.5+v.pos3.x/v.pos3.z*focal*.5625,1.);
    float4 rain=float4(clouds.sample(lin,st,level(0)));
    float curtain=1.-rain.a;
    float limit=mix(695.,182.,curtain);
    float through=smoothstep(.001,.54,storm)*smoothstep(61.,limit,dist)*(.59+.41*haze);
    display=mix(display,rain.rgb,through);
 }
 return half4(float4(display,1));
}
// Lagrangian spindrift. Once a flake lifts, it follows its own ballistic
// trajectory even if the wave that emitted it has already broken.
struct Drop{ float4 birth; float4 flight; };
struct SprayArgs {uint vertices;atomic_uint count;uint start,base;};
kernel void resetArgs(device SprayArgs &args [[buffer(5)]]){
 args.vertices=4;args.start=0;args.base=0;atomic_store_explicit(&args.count,0u,memory_order_relaxed);
}
kernel void launch(device uint* visible [[buffer(4)]],device SprayArgs &args [[buffer(5)]],constant Params& p [[buffer(0)]],device Drop *store [[buffer(1)]],
 texture2d_array<half> d [[texture(0)]],texture2d<half> hist [[texture(1)]],
 uint id [[thread_position_in_grid]]){
 uint2 cell=uint2(id%640,id/640);
 float now=p.t*1.22+hash(uint3(cell,130));
 uint epoch=uint(floor(now)+100);
 if(p.frame==0 || store[id].flight.w!=float(epoch)){
 float2 rand=float2(hash(uint3(cell,epoch+645)),hash(uint3(cell,epoch+81)));
 float2 xz=(float2(cell)+rand)*float2(.211,.223)+float2(-67.52,22.);
 xz+=p.cam;float2 st=(xz+float2(95,11)-floor(p.cam/.1875)*.1875)/192;
 float2 source=float2(hist.sample(lin,st,level(0)).xy);
 float amount=smoothstep(.22,.8,source.y)*smoothstep(.2,.74,source.x);
 float3 pos=float3(xz.x,0,xz.y);
 if(amount>.001){
    for(int j=0;j<3;j++) pos+=float3(d.sample(tile,xz/sizes[j],j,level(.2)).xyz);
 }
 float2 air=p.windSea.xy-p.windSea.zw;
 float2 release=.074*air+float2(-p.breeze.y,p.breeze.x)*(1.56*(rand.x-.5));
 float3 velocity=float3(release.x,1.81+2.98*rand.y,release.y);
 store[id]={float4(pos,amount),float4(velocity,float(epoch))};
 }
 if(store[id].birth.w>.004f && fract(now)<.93f) {
   uint slot=atomic_fetch_add_explicit(&args.count,1u,memory_order_relaxed);
   visible[slot]=id;
 }
}
struct PuffV{float4 position [[position]]; float2 uv; float2 offset; float alpha;half3 tint;};
#include "shore/break.inc"
vertex PuffV sprayV(uint k [[vertex_id]],uint slot [[instance_id]],device const uint* visible [[buffer(2)]],constant Params& p [[buffer(0)]],
 device const Drop* store [[buffer(1)]],texture2d<half> light [[texture(1)]]){
 uint id=visible[slot];
 uint2 cell=uint2(id%640,id/640);
 float age=fract(p.t*1.22+hash(uint3(cell,130)));
 Drop a=store[id];
 PuffV o;
 float opacity=a.birth.w*smoothstep(.0,.12,age)*(1-smoothstep(.14,.92,age));
 if(opacity<.004){o.position=float4(0,0,-1,1);o.uv=o.offset=0;o.alpha=0;o.tint=0;return o;}
 float2 r=float2(hash(uint3(cell,13)),hash(uint3(cell,183)));
 float seconds=age/1.22;
 float3 P=a.birth.xyz-float3(p.cam.x,p.eye,p.cam.y)+seconds*a.flight.xyz;
 P.xz+=p.breeze.xy*(p.breeze.z*3.53*seconds*seconds);
 P.y-=4.905*seconds*seconds;
 float2 uv=float2(k&1,k>>1)*2-1;
 float scale=(.116+.61*age)*(.46+.76*r.y);
 if(r.x<.33)scale*=.15;
 else if(r.x>.78)scale*=1.35;
 float lean=(p.breeze.x-p.breeze.y*P.x/max(10.f,P.z))*saturate(p.breeze.z);
 P.xy+=float2(uv.x*1.46+uv.y*.66*lean,uv.y)*scale;
 o.position=float4(2*focal*P.x*p.height/p.width,(1-2*p.horizon)*P.z+2*focal*P.y,P.z-nearDepth(p),P.z);
 o.uv=uv;o.offset=r+float2(.015,-.017)*age;
 o.tint=half3(sceneLight(whiteWater(incident(light,a.birth.xz,p),.82,1.),p));
 o.alpha=opacity*(.207+.143*p.orbit.w)*(1-smoothstep(60.,107.,P.z))*(r.x<.33?2.65:1.);
 return o;
}
fragment half4 sprayF(PuffV in [[stage_in]],texture2d<half> noise [[texture(0)]]){
 float2 n=float2(noise.sample(tile,in.uv*.109+in.offset).xy);
 float radial=saturate(1-dot(in.uv,in.uv));
 float billow=smoothstep(.28,.67,n.x+.46*(n.y-.5));
 float alpha=in.alpha*radial*billow;
 if(in.alpha<0.){
    // The soft cloud uses a second octave and a feathered perimeter.
    float2 detail=float2(noise.sample(tile,in.uv*.27+in.offset.yx).xy);
    float rift=smoothstep(.28,.56,n.y+.48*(detail.x-.5)+.53*(detail.y-.5));
    alpha=-in.alpha*radial*radial*rift*(.18+.42*billow+.59*detail.x);
 }
 return half4(in.tint,half(alpha));
}
// Sample both the moving ocean and the hull disturbance at particle birth.
// Keep velocity and position in world space until the ballistic arc expires.
struct Spindrift {float4 seed,velocity,info;};
// Keep both sides balanced. Allocate one in eight bow slots to drifting
// mist and another one in eight to a coarser impact fan.
bool vapor(uint id){return id<4096 && (id&15)<2;}
bool fan(uint id){return id<4096 && (id&15)>=2 && (id&15)<4;}
float frequency(uint id,float u){return vapor(id)?.72+.27*u:fan(id)?1.04+.41*u:1.28+.78*u;}
// Integrate XZ in the water frame. A veer changes the next impulse but
// cannot rotate the distance already travelled by an older cloud.
// seed.xy carries the current XZ; seed.z and velocity.y retain launch
// height and vertical speed for the exact ballistic/re-entry solution.
float2 sprayAir(constant Params& p){
 return p.windSea.xy-p.windSea.zw;
}
void windAdvance(thread Spindrift& j,uint id,float dt,constant Params& p){
 float2 wind=sprayAir(p);
 bool fog=vapor(id);
 float grain=abs(j.velocity.w);
 // Reduced wind within the first metres of the boundary layer. The
 // outer portion of the fan is readily entrained, the core stays heavy.
 float exposure=fog?.56+.24*j.info.z:.67;
 float response=fog?(1.68+2.54*grain):j.velocity.w<0.?.136:
                  id<4100?.32+1.04*(1.-grain)*(1.-grain):.19;
 float2 change=(wind*exposure-j.velocity.xz)*(1.-exp(-dt*response));
 j.seed.xy+=(j.velocity.xz+.5*change)*dt;
 j.velocity.xz+=change;
}
float3 driftMist(Spindrift j,float sec,constant Params& p){
 float3 point=float3(j.seed.x-p.track.x,j.seed.z,j.seed.y-p.track.y);
 float drag=2.28+.97*j.info.z;
 point.y+=j.velocity.y*(1.-exp(-drag*sec))/drag-.96*sec*sec;
 return point;
}
float3 flightAt(Spindrift j,float sec,constant Params& p){
 float3 point=float3(j.seed.x-p.track.x,j.seed.z+j.velocity.y*sec,j.seed.y-p.track.y);
 // The dense rim of a breaking sheet rapidly loses its upward speed.
 // Integrate the launch drag analytically so that it falls back into
 // the sea within its lifetime. A negative radius tags that first arc.
 if(j.velocity.w<0.)point.y+=j.velocity.y*((1.-exp(-5.*sec))*.2-sec);
 point.y-=5.51*sec*sec;
 return point;
}
kernel void launchSpray(constant Params& p [[buffer(0)]],device const Pose& q [[buffer(1)]],device Spindrift* store [[buffer(2)]],device const float4* states [[buffer(4)]],device const float4* marks [[buffer(3)]],texture2d_array<half> d [[texture(0)]],texture2d<half> wake [[texture(1)]],uint id [[thread_position_in_grid]]){
 float t=p.t/.82;
 float3 r=float3(hash(uint3(id,21,4)),hash(uint3(id,21,6)),hash(uint3(id,21,7)));
 float freq=frequency(id,r.y);
 float cycle=t*freq+r.x;
 float epoch=floor(cycle);
 if(p.frame && store[id].info.x==epoch){
    // Reuse the particle for one much smaller skip on re-entry, with no
    // extra allocation. A negative phase records its first impact.
    Spindrift j=store[id];
    if(j.seed.w<.002 || p.dt<=0.)return;
    windAdvance(j,id,p.dt/.82,p);
    store[id]=j;
    if(!vapor(id) && id<4100 && j.seed.w>.14 && j.info.w>=0 && p.dt>0.){
       float age=fract(cycle),sec=age/freq;
       float down=11.02*sec-j.velocity.y*(j.velocity.w<0.?exp(-5.*sec):1.);
       if(down>.38 && age<.89){
          float3 point=flightAt(j,sec,p);
          float water=surfaceHeight(point.xz,p,d,wake);
          if(point.y<water){
             float2 drift=.52*j.velocity.xz+q.c.xz*((id&1)?1.:-1.)*(.32+.18*down);
             float kick=clamp(.39*down,.31f,2.6f);
             j.seed=float4(p.track+point.xz,water+.02,j.seed.w*.52);
             j.velocity.xyz=float3(drift.x,kick,drift.y);
             j.velocity.w=abs(j.velocity.w);
             j.info.w=-age;
             store[id]=j;
          }
       }
    }
    return;
 }
 float2 a=float2(hash(uint3(id,uint(epoch+32),37)),hash(uint3(id,uint(epoch+32),57)));
 float sign=(id&1)?1.:-1.;
 // A bounded fraction of the former gunwale spray budget is reserved
 // for gravity drainage. Start on the receding wet surface, inherit the
 // ship's tangential velocity and shed in small clusters from the wales.
 if(id>=4100 && id<4548){
    float slot=float((id-4100)/16);
    float station=7.86+slot*.279+.18*a.x;
    float4 wet=contactLine(marks,station,sign);
    float falling=smoothstep(.43,3.24,-wet.y);
    float exposed=smoothstep(.64,2.2,wet.z-wet.x);
    float charge=falling*exposed*smoothstep(.21,.83,p.rough);
    if(charge<a.y || charge<.015){
       store[id]={float4(0),float4(0),float4(epoch,r.x,r.y,0)};return;
    }
    float h=min(p.hull?2.61f:3.94f,wet.z-.12f);
    float level=max(wet.x+.19f,mix(wet.x,h,.42+.54*r.z));
    float reach=hullRange(level,p.hull).y;
    float X=min(station,reach-.08);
    float breadth=sectionWidth(X,level,p.hull)+.18+.23*a.x;
    float3 rel=q.a*X+q.b*level+q.c*sign*breadth;
    float3 origin=rel+float3(0,(q.o.y+p.eye)/p.scale,0);
    float2 velocity=q.a.xz*(p.speed*(.84+.138*r.x)-.22)+q.c.xz*sign*(.6+1.17*a.x);
    float rise=clamp(.19*X*q.rate.y,-.58,.6)-.88-.74*a.y;
    Spindrift j={float4(p.track+origin.xz,origin.y,charge*(.53+.59*r.z)),
               float4(velocity.x,rise,velocity.y,r.z),float4(epoch,r.x,r.y,a.y)};
    windAdvance(j,id,fract(cycle)/freq,p);
    store[id]=j;
    return;
 }
 // Particle budget is constant. Emission probability, impulse, size and
 // hang time are separate responses to speed through the water.
 float x=id<4100?18.05-5.75*(fan(id)?a.x*a.x:a.x):id<6700?12.3-25.8*a.x:-13.5-4.45*a.x;
 float bow=id<4100?1.:0.;
 float u=clamp(p.speed/15.,0.f,1.25f),energy=u*u;
 float atHull=id<4100?bowAbscissa(x,q.keel,p.hull):x;
 float4 wet=contactLine(marks,atHull,sign);
 float strike=wet.w*smoothstep(.26,1.35,wet.x)*smoothstep(.23,.85,p.rough);
 float slow=displacementBand(p.speed);
 float speedAmount=.19*u+.76*energy+.135*slow;
 float incidence=1.+.53*q.slam*bow+.19*q.ripple*bow-.42*sign*p.rudder;
 float density=saturate((.09*u+.81*powr(u,1.63))*incidence*(id<4100?1.06:id<6700?.77:.91));
 density=saturate(density+.32*strike+.086*slow*bow);
 float dry=smoothstep(-2.11,-.37,wet.x);
 float4 film=0;
 if(id<4100){
   film=ribAt(states+(4+(p.frame&1)*2)*ribs,x,sign);
   density=saturate(density+.42*film.z+.22*strike);
   if(vapor(id))density=saturate(.46*film.w+.48*q.encounter.y+.34*strike+.13*energy);
   if(fan(id))density=saturate(.54*film.z+.48*q.slam+.39*strike+.19*energy);
   density*=mix(.046,1.,max(dry,wet.w));
 }
 float breaker=p.orbit.w>.01?p.orbit.w*max(q.encounter.x,.67*q.slam)*smoothstep(.48,2.4,wet.z)*bow:0.;
 density=max(density,breaker*.92);
 float selection=hash(uint3(id,uint(epoch+119),173));
 if(selection>=density){
    store[id]={float4(0),float4(0),float4(epoch,r.x,r.y,a.y)};return;
 }
 float y=sectionWidth(atHull,wet.x,p.hull)+.21+a.y*(.17+.65*u);
 float3 point=q.o+p.scale*(q.a*atHull+q.c*sign*y);
 float2 wp=(point.xz-q.o.xz)/p.scale;
 float4 wave=sampleTrail(wake,wp);
 float2 uv=p.cam+point.xz;
 float h=float(d.sample(tile,uv/sizes[0],0,level(0)).y)+float(d.sample(tile,uv/sizes[1],1,level(0)).y)+wave.r*p.scale;
 float hit=saturate(.18+.63*(h-p.eye-point.y)/p.scale+.09*wave.y+.5*q.slam);
 float strength=speedAmount*(.64+.48*hit+.23*wave.z)*incidence*(id<4100?1.:id<6700?.72:.85);
 strength+=strike*.51;
 float lateral=(.28+u*1.96+energy*(1.56+3.1*r.z)+1.1*strength);
 float3 vel=q.c*sign*lateral+q.a*p.speed*(.041+.18*r.x);
 vel.y=.54+(.87+1.39*r.x)*u+(.84+3.95*a.y)*strength;
 if(id<4100){
    float4 crest=ribAt(states+(p.frame&1)*2*ribs,x,sign);
    if(r.z<.93){
       float release=smoothstep(.16,.56,crest.x);
       // Lift droplets from the advancing lip and from its point of impact.
       bool rebound=r.z<.31;
       float outward=reachOf(crest)*(rebound?1.06+.54*a.y:.72+.38*a.y);
       float4 root=ribAt(states+(12+(p.frame&1)*2)*ribs,x,sign);
       float spread=.73+.31*saturate(root.w)+.23*crest.w;
       wp=mix(wp,sectionBase(q,root,x,sign,outward*spread).xz,release);
       vel.xz+=q.c.xz*sign*.8*root.w;
       h=mix(h,p.scale*(surfaceHeight(wp,p,d,wake)+crest.x*(rebound?.051:.91-.32*crest.w)),release);
       strength*=mix(1.,rebound?.34+1.15*crest.w:.67+.25*crest.z,release);
       vel.y*=mix(1.,rebound?.74:.52+.24*r.y,release);
       vel+=q.a*((rebound?.27:.56)*p.speed*release);
       vel.xz*=1.-.19*release;
    }
 }
 if(id<4100){
    float crush=saturate(.64*strike+.62*q.slam+.35*q.encounter.x+.26*film.z);
    if(vapor(id)){
       float fog=saturate(.25*film.w+.67*q.encounter.y+.37*strike+.14*energy);
       strength=fog*(.32+.68*r.z);
       vel=q.a*p.speed*(.34+.27*r.x)+q.c*sign*(2.3+3.75*r.z);
       vel.y=2.5+5.5*r.y+10.6*fog;
    }else if(fan(id)){
       float fork=smoothstep(15.1,17.7,x);
       vel=q.c*sign*(2.8+(4.6+5.3*r.z)*crush)+q.a*p.speed*(.34+.73*r.x+.43*fork);
       strength+=.34*fork*crush;
       vel.y=1.28+(4.3+11.25*a.y)*crush+.68*film.z;
       strength*=.46+1.14*crush;
    }else{
       strength*=.88+.25*film.y+.14*crush;
       float stem=smoothstep(15.6,17.9,x);
       vel+=q.c*sign*film.z*(.85+2.48*r.x)+q.a*p.speed*crush*(.13+.51*stem);
       vel.y+=crush*stem*(1.43+3.91*r.x);
       vel.y+=crush*(1.12+2.9*r.z)+.89*film.z;
    }
 }
 if(breaker>.01){
    // Some of the rising crest rebounds across the rail. Wind shear acts
    // on atomised water, the dense spray leaves in a wider ballistic fan.
    if(vapor(id)){
       strength+=breaker*(.69+.46*r.z);
       vel.y+=breaker*(2.3+3.2*r.y);
       vel+=breaker*(q.c*sign*(r.y-.5)*7.1+q.a*p.speed*.54);
    }else if(r.z<.39){
       vel+=breaker*(q.a*(.42*p.speed)-q.c*sign*(lateral+4.6));
       vel.y+=breaker*(6.+4.6*r.y);
       strength+=breaker*1.63;
    }else if(fan(id)){
       vel.y+=breaker*4.1;
       strength+=breaker*.82;
    }
 }
 float radius=r.z;
 if((!p.hull||p.hull>=5) && p.orbit.w>.005 && id<4100){
    float2 packet=rushAt(states+(8+2*(p.frame&1))*ribs,atHull,sign).zw;
    float force=saturate(1.34*packet.x+.42*packet.y);
    if(vapor(id)){
       // The crest atomises before the dense arc falls. Release clouds
       // from the turbulent lip rather than from inside the bow.
       float amount=saturate(force*.87+.44*breaker+.28*packet.y);
       float4 root=ribAt(states+(12+(p.frame&1)*2)*ribs,x,sign);
       float4 crest=ribAt(states+(p.frame&1)*2*ribs,x,sign);
       float reach=reachOf(crest)*(.58+.62*a.y);
       float2 emit=sectionBase(q,root,x,sign,reach).xz;
       wp=mix(wp,emit,amount);
       float top=surfaceHeight(emit,p,d,wake)+.54*crest.x+.74*packet.x;
       h=mix(h,p.scale*top,amount);
       float atom=saturate(length(sprayAir(p))*.028);
       strength=mix(strength,(.82+1.13*atom)*(.55+.7*r.z),amount);
       vel.y=mix(vel.y,4.9+11.8*r.y+7.3*a.x+2.8*atom,amount);
       vel.xz+=amount*(q.c.xz*sign*(.4+3.8*a.y)+q.a.xz*1.85*(a.y-.5));
    }else if(force>.045 && (fan(id)||r.y<.36)){
       float4 root=ribAt(states+(12+(p.frame&1)*2)*ribs,x,sign);
       float4 crest=ribAt(states+(p.frame&1)*2*ribs,x,sign);
       float jet=smoothstep(.045,.49,force);
       float reach=reachOf(crest)*(.62+.48*a.y+.26*packet.y);
       float2 emit=sectionBase(q,root,x,sign,reach).xz;
       wp=mix(wp,emit,jet);
       float top=min(2.95f,.41*crest.x+.81*packet.x);
       h=mix(h,p.scale*(surfaceHeight(emit,p,d,wake)+top),jet);
       // The fork at the stem sprays ahead. Water at the shoulder
       // peels farther out and trails the hull in the water frame.
       float stemEnd=foreWater(p.hull);
       float fork=smoothstep(stemEnd-2.14,stemEnd+1.36,x);
       float outward=2.2+force*(3.5+4.3*r.z);
       float forward=p.speed*(.14+.31*r.x+.72*fork);
       float3 arc=q.c*sign*outward+q.a*forward;
       arc.y=1.4+(3.8+7.3*a.y)*force;
       vel=mix(vel,arc,jet);
       strength=mix(strength,(.54+1.15*force)*(.7+.59*r.x),jet);
       if(jet>.5)radius=-max(.01f,r.z);
    }else if(r.y>.66){
       // Small droplets torn off the windward lip fly higher and
       // receive a larger share of the crosswind than the dense sheet.
       float peel=force*smoothstep(.24,1.,length(sprayAir(p))*.04);
       vel.y+=peel*(3.8+5.1*a.y);
       vel.xz+=q.c.xz*(sign*peel*(1.3+3.7*r.x));
       radius*=1.-.52*peel;
       strength+=.53*peel;
    }
 }
 // Spray sheets and mist are born just outside the solid hull.
 Spindrift j={float4(p.track+wp,h/p.scale+.046,strength),float4(vel,radius),float4(epoch,r.x,r.y,a.y)};
 windAdvance(j,id,fract(cycle)/freq,p);
 store[id]=j;
}
vertex PuffV bowV(uint k [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],
 device const Pose& q [[buffer(2)]],device const Spindrift* store [[buffer(3)]],texture2d<half> light [[texture(0)]]){
 Spindrift j=store[id]; PuffV out;
 float freq=frequency(id,j.info.z);
 float age=fract(p.t/.82*freq+j.info.y);
 float elapsed=age+min(0.f,j.info.w);
 float sec=elapsed/freq;
 bool dense=j.velocity.w<0.;
 float mass=j.seed.w*smoothstep(.0,j.info.w<0?.035:.085,elapsed)*(1.-smoothstep(dense?.66:.34,.98,age));
 if(mass<.005){out.position=float4(0,0,-1,1);out.uv=out.offset=0;out.alpha=0;out.tint=0;return out;}
 float3 P=vapor(id)?driftMist(j,sec,p):flightAt(j,sec,p);
 float2 f=float2(cos(p.yaw),sin(p.yaw));
 float3 pt=float3(p.focus.x,-p.eye,p.focus.y)+P*p.scale;
 float2 uv=float2(k&1,k>>1)*2-1;
 float2 through=p.dt>0.?p.move*(.82/p.dt):f*p.speed;
 float mist=j.info.y<.41?.17:1.;
 bool drip=id>=4100 && id<4548;
 float radius=(.040+.187*abs(j.velocity.w)+.19*elapsed)*(.50+.61*sqrt(j.seed.w))*mist*p.scale;
 if(vapor(id)){
   float gale=p.orbit.w;
   float2 air=j.velocity.xz-through;
   float gust=saturate(length(air)*.044);
   // Project the particle's measured relative velocity, including its
   // z component. Wisps stretch along the stroke of a crosswind.
   float2 v=float2(air.x,.14*j.velocity.y*exp(-2.7*sec))-air.y*pt.xy/max(10.f,pt.z);
   float2 dir=v*rsqrt(.02+dot(v,v));
   float width=(.48+1.82*elapsed)*(.75+.73*j.velocity.w)*p.scale*(1.-gale*(.25+.32*j.info.w));
   float spread=1.+gale*(.18+.37*gust)*smoothstep(0.,.32,elapsed);
   float streak=(.47+gale*1.08)*saturate(length(v)*.051);
   pt.xy+=width*spread*(uv+streak*dot(uv,dir)*dir);
   mass*=1.-.53*gust*smoothstep(.26,.91,age);
 }else if(drip){
   float3 rel=j.velocity.xyz-float3(through.x,11.02*sec,through.y);
   float2 v=rel.xy-rel.z*pt.xy/max(pt.z,10.f);
   float2 dir=v*rsqrt(max(.03f,dot(v,v)));
   pt.xy+=p.scale*(dir*uv.y*(.079+.129*elapsed+.048*j.velocity.w)
                   +float2(-dir.y,dir.x)*uv.x*(.024+.027*j.info.z));
 }else if(id<4100 && j.velocity.w<.93){
   // Falling filaments elongate with projected ballistic velocity.
   float3 rel=j.velocity.xyz-float3(through.x,11.02*sec,through.y);
   if(dense)rel.y+=j.velocity.y*(exp(-5.*sec)-1.);

   float2 v=rel.xy-rel.z*pt.xy/max(pt.z,10.f);
   radius*=fan(id)?.57:mix(1.,.72,smoothstep(.48,1.42,j.seed.w));
   radius*=mix(.61,1.01,j.info.z);
   if(dense)radius*=1.29;
   float2 dir=v*rsqrt(max(.03f,dot(v,v)));
   pt.xy+=radius*(dir*uv.y*(1.08+.68*saturate(length(v)*.09))+float2(-dir.y,dir.x)*uv.x*(.51+.35*j.info.z));
 }else pt.xy+=float2(uv.x*1.28-uv.y*f.x*.52,uv.y)*radius;
 out.position=projectHull(pt,p);out.uv=uv;out.offset=j.info.yz;
 out.alpha=clamp(mass*(drip?.68:j.info.y<.41?.81:.24),0.f,.84f);
 float3 L=sunDir(p);
 float altitude=max(0.f,pt.y+p.eye);
 Lighting E=incident(light,pt.xz+p.cam-L.xz*altitude/L.y,p);
 float lobe=forwardScatter(normalize(pt),L)*E.sun;
 float3 beam=sunlightColor(p)*lobe;
 if(vapor(id)){
    out.offset+=float2(.064,-.086)*elapsed;
    float shear=saturate(length(j.velocity.xz-through)*.049);
    float coarse=1.-p.orbit.w*(.08+.27*shear*smoothstep(.17,.48,elapsed));
    mass*=coarse;
    out.alpha=-mass*(.075+.039*E.sun+.108*lobe+p.orbit.w*.044);
    out.tint=half3(sceneLight(whiteWater(E,.65,.54)*(.93+.29*p.orbit.w)+.78*beam,p));
 }else{
    if(fan(id))out.alpha=min(.78f,out.alpha*1.27);
    out.tint=half3(sceneLight(whiteWater(E,.84,.93)+beam*.43,p));
 }
 return out;
}

// Camera-relative rain volume with wind advection and a depth test against
// both sails and waves. Integrate the air offset rather than resetting seed
// positions on a turn. Attenuate at the volume boundaries.
struct Rain {float4 pos [[position]]; float2 uv; half opacity;};
vertex Rain rainV(uint corner [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]]){
 uint h=id*747796405u+2891336453u;
 h=((h>>((h>>28u)+4u))^h)*277803737u;
 float3 seed=float3(h&1023u,(h>>10)&1023u,(h>>20)&1023u)/1024.;
 float g=fract(seed.x*51.74+seed.y*7.23);
 float3 box=float3(88,52,62);
 // The wave offset is the time integral of wind over water (gain .195).
 // The camera already moves with the ship, including current and leeway.
 float2 travel=p.waveOffset.zw*(.58/.195)-p.cam;
 float3 pos=fract(seed+float3(travel.x,-p.t*(23.+7.*g),travel.y)/box)*box+float3(-44,-26,10);
 float2 uv=float2((corner&1u)?1.:-1.,(corner&2u)?1.:-1.);
 float2 course=p.dt>.00001?p.move*(.82*p.scale/p.dt):p.speed*p.scale*float2(cos(p.yaw),sin(p.yaw));
 float2 air=(p.windSea.xy-p.windSea.zw)*.58-course;
 float fall=-.82*(23.+7.*g);
 pos+=float3(air.x,fall,air.y)*(.014+.012*g)*uv.y;
 float fade=smoothstep(11.,20.,pos.z)*(1.-smoothstep(51.,71.,pos.z))*(1.-smoothstep(22.,26.,abs(pos.y)));
 float4 v=projectHull(pos,p);
 // Widen perpendicular to the projected trajectory, including a crosswind.
 float2 tilt=float2(air.x,fall)-air.y*pos.xy/pos.z;
 float2 normal=float2(-tilt.y,tilt.x)*rsqrt(dot(tilt,tilt)+.0001);
 v.xy+=normal*float2(1.,p.width/p.height)*uv.x*(1.92/p.width+.007/pos.z)*v.w;
 return {v,uv,half(fade*(.097+.132*g)*p.climate.y*(.48+.52*p.skyTime.y))};
}
fragment half4 rainF(Rain in [[stage_in]]){
 return half4(.79h,.881h,.93h,in.opacity*half(saturate(1.-abs(in.uv.x))*saturate(1.-in.uv.y*in.uv.y)));
}
