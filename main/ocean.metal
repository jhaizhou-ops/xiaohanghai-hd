#include <metal_stdlib>
using namespace metal;
// The horizontal plane uses x (right) and z (away from the viewer), y is up.
#ifdef FORGE_SHIP
#define AIM_LANE uint4                                      // 捏的船借这六十格装自己的船形，按整数读：当小数读，有的显卡会把太小的数抹成零
#else
#define AIM_LANE float4
#endif
struct Params { float t,dt,width,height; uint scene,nx,ny,frame; float2 cam; float rough, chop, overcast;float yaw,scale,distance,travel;float speed,rudder,load,sheet; float skyFloor;float2 track,move,focus,shift;float4 brace,fill,flow;float distanceRun,eye,horizon;float4 flex,spill,wing,escorts[9];float vesselSize[9];uint batteries,holds,outfit,hull,identity;ulong escortHulls;uint drydock,duty; float watchTime; float4 pressure,trianglePressure,windSea,airOffset,waveOffset,breeze,windWaves,reef,haul,skyTime,climate,orbit,seaMix; float patrol,belly;float4 stow,freight;uint ordnance;float liftStock;float4 rowing,banks,link45,battery50,gun50,impact50,times50[3],damage51,rig51,fire51,breach51[16],wake51[10],fracture52,glint52[10],strike53,flex53,impactWake53[10],hearth53[6],draft53,fuse54[3],blastLocal54,blastInfo54,ventWake54[10];AIM_LANE aimC[60];float2 sheetAt;uint rigFit; uint stowG; uint clay,stowHi,lost97,sails34; float4 surge,run15,far74,fend107,beast[5];float4 dome;uint4 crest;
#ifdef VOYAGE97
 float4 chart,shadowSun,world;float4 sites[4];float2 coastAxes[4];float worldWeight,shoreRange,rasterCount,cityVisible;float2 portTurn,canal;float4 district[4],apron[4];float4 reliefTown[4],landform[4],wings[4];uint numTowns;float quayMirror,rock;float4 waterTone;uchar2 rim[100];float4 waveBase[3],travelStep;float shutter,swift;float2 roam,pivot,loft;float4 base116,castFrom;
#endif
 };
// The living water round sailing hulls: battle and world voyage.
#if defined(DUEL_DAMAGE)
#include "hull52.inc"
#endif
constant int N=256;
constant float sizes[3]={311.f,63.7f,11.37f};
// 取景照画面中间 16:9 的那一块定。屏幕更高，就往上下多看出去，东西的大小不变；更宽就往左右多看。p.horizon 说的是中间那块里的高度
inline float stretch(constant Params& p){return min(1.f,p.width/p.height*.5625f);}
inline float skyline(constant Params& p){return .5f+(p.horizon-.5f)*stretch(p);}
// 天空那张贴图从地平线往上画多高。平时就是画面里露出来的那一截；镜头升高、地平线快出画面时留一小截，倒影和雾还要用它
// 云图是一整圈天，只有这一张：横着是罗盘方位，首尾相接；竖着是仰角的正切，刻度固定，最底下是地平线。镜头转动、抬高都不用动它，换个地方取，新露出来的几列几行补上就是
// dome：x 镜头朝哪边（几分之几圈），y 整张图从地平线往上管到多大的正切，z 看云的眼睛多高，w 眼下算到了哪儿，再往上没有（最上面那行的纵坐标）
constexpr sampler skyRound(coord::normalized,s_address::repeat,t_address::clamp_to_edge,filter::linear);
inline float2 skyLook(float3 r,constant Params& p){return float2(atan2(r.x,r.z)*(.5f/M_PI_F)+p.dome.x,clamp(1.f-r.y/(length(r.xz)*p.dome.y),p.dome.w,1.f));}
#define focal (1.015f*stretch(p))
#ifdef VOYAGE97
#define THIN p.loft.x
#define FAST (6.f*p.swift)
#define STEADY (.92f*p.swift)
#else
#define THIN 1.f
#define FAST 0.f
#endif
// 岸、城、停着的船蒙多厚的雾，按多远算。玩家把镜头推远，退的是镜头，雾照没推远时算，和自家的船一个规矩（skylight.inc 的 shipHaze45）；
// 漏了这条，风暴的清晨岸和船就比海白得多，像剪纸（内测 某位玩家）。只管雾天、雨天，晴天照旧。沉进天边、远处不画的那几道也用它，不然露出切边
#ifdef VOYAGE97
inline float airThin(constant Params& p){return p.loft.x*(1.-.62*saturate(p.blastInfo54.w)*clamp(.84*p.climate.z+.09*p.overcast,0.,1.));}
#endif
// 镜头升起来以后省到第几步，和船模换档用同一把尺子：一个船身单位在屏上占几个像素（fleet.inc 的 px126，四档 8.8、6.6、3.3）。
// 只在近处才看得清的画法从 6.6 淡到 3.3，淡完就换不含它们的短画法（kin108 为 6），换的那一下没有差别；树片从 1.8 退到 .75。
// 镜头没抬（p.loft.x 是 1）一概不算，平常推远了看还是全套。sea.h 的 aloft97 是同一个数
#if defined(VOYAGE97)&&!defined(DUEL_DAMAGE)
inline float grain97(constant Params& p){return p.scale*focal*p.height/max(p.distance,1.f);}
inline float aloft(constant Params& p){return (1.-smoothstep(.55,.9,p.loft.x))*(1.-smoothstep(3.3,6.6,grain97(p)));}
// 树片：每棵按自己的先后（who，0 到 1）很快缩掉。一起慢慢缩，半路上满山都是小黑点
inline float smooth97(constant Params& p){return (1.-smoothstep(.55,.9,p.loft.x))*(1.-smoothstep(4.,13.,grain97(p)));}
inline float leafy97(constant Params& p,float who){const float all=1.-(1.-smoothstep(.55,.9,p.loft.x))*(1.-smoothstep(.75,1.8,grain97(p)));return smoothstep(.8*who,.8*who+.2,all);}
#else
inline float aloft(constant Params& p){return 0.;}
inline float smooth97(constant Params& p){return 0.;}
inline float leafy97(constant Params& p,float who){return 1.;}
#endif
inline float wide(constant Params& p){return .5f*p.width/p.height/focal;}      // 一个单位远处，画面半边有多宽，同 sea.h 的 slope()。16:9 是 .876，手机横屏 1.07；挑看得见的东西一律拿它算
// 画面上的一点（横竖都是几分之几）朝哪边看
inline float3 skyRay(float2 at,constant Params& p){return float3((at.x-.5f)*p.width/p.height,skyline(p)-at.y,focal);}
constexpr sampler tile(coord::normalized,address::repeat,filter::linear,mip_filter::linear);
constexpr sampler aniso(coord::normalized,address::repeat,filter::linear,mip_filter::linear,max_anisotropy(2));
constexpr sampler lin(coord::normalized,address::clamp_to_edge,filter::linear);
#ifdef VOYAGE97
#include "water_frame.metal.inc"
#else
// 单独出海没有海图，画面的坐标就是海面的坐标：这几个换算原样还回
#define spectralUV(uv,k,p) ((uv)/sizes[k])
#define seaBasis(v,turn) (v)
#define base116(at,p) ((at)+(p).track)
#define eye116(at,p) ((at)-(p).track)
#define seaInverse(v,turn) (v)
#define seaVector(v,p) (v)
#define seaPoint(uv,p) (uv)
#define airPoint(at,p) (at)
#define airRay(way,p) (way)
#define airDrift(air,p) ((p).cam-(air))
#endif
float2 cm(float2 a,float2 b){return a.x*b+a.y*float2(-b.y,b.x);}
float4 cm2(float4 a,float2 b){return float4(cm(a.xy,b),cm(a.zw,b));}
float2 cis(float p){return float2(cos(p),sin(p));}
// Height and the two components of horizontal displacement all come from the
// same evolving Hermitian spectrum: here is what one wave adds at this moment.
float4 swell120(uint i,uint y,uint c,uint base,constant Params& p,device const float4 *seed,device const float4 *roughSea,device const float4 *galeSea,device const float4 *slowSea){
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
    float weight=dotWind*dotWind;
    // A broader fan breaks the long, parallel ridges without synthesizing new phases.
    float fan68=saturate(.91*p.seaMix.x+.35*p.seaMix.w);
    // Short breaking seas have appreciable crosswind power. Distribute
    // that energy into a pair of oblique lobes with the same dispersion.
    float oblique=9.5*weight*(1.-weight)*(1.-weight);
    weight=mix(weight*weight*2.7044936,1.65*weight+.98*oblique,fan68);
    weight*=1.+fan68*(c==1?.081:.074);
    weight*=c==1?p.windWaves.z:p.windWaves.w;
    k.xy*=dotWind>0.f?weight:0.f;
    b.xy*=dotWind<0.f?weight:0.f;
 }
 float2 phase=cis(-k.z*p.t);
 float2 h=cm(k.xy,phase)+cm(b.xy*float2(1,-1),phase*float2(1,-1));
 float2 dir=float2(i>=N/2?int(i)-N:int(i),y>=N/2?int(y)-N:int(y))*k.w;
 float2 d=cm(float2(-h.y,h.x),dir)*p.chop;
 // Pack i * dh/dt into the unused imaginary component of the height
 // transform. The two travelling modes have opposite time derivatives.
 h+=(cm(k.xy,phase)-cm(b.xy*float2(1,-1),phase*float2(1,-1)))*k.z;
 return float4(h,d);
}
void face120(float4 out,uint2 at,uint c,constant Params& p,texture2d_array<half,access::write> disp){
 // Shape the forward face in the FFT output registers before storing.
 float3 P=out.zxw;
 if(c!=2){
    float h=c==0?.64:.195;
    float amount=smoothstep(.52,2.35,P.y/h)*(c==0?.91:.44)*p.rough;
    float2 travel=c==0?float2(.514,-.858):p.windWaves.xy;
    // The focused wave can meet the wind sea almost head-on. Infer
    // propagation from orbital displacement and signed vertical velocity.
    float rise=out.y;
    float2 orbit=P.xz;
    float swing=dot(orbit,orbit);
    float2 forward=-orbit*rise*rsqrt((swing+.034*h*h)*(rise*rise+.08));
    float falling=smoothstep(-.19,1.04,-rise);
    float fold=h*p.rough*smoothstep(.69,2.37,P.y/h)*falling;
    P.xz+=mix(travel,forward,.81)*(amount*P.y*.60)+.54*forward*fold;
    P.y+=amount*h*.74-fold*(.11+.32*falling);
 }
 disp.write(half4(float4(P,out.y)),at,c);
}
// A pair of packed complex transforms, 256 long, in four rounds of four by 64
// threads. Threads swap what they hold between the rounds.
kernel void fourier(constant Params& p [[buffer(0)]],device const float4 *seed [[buffer(1)]],
 device const float4 *roughSea [[buffer(7)]],device const float4 *galeSea [[buffer(8)]],device const float4 *slowSea [[buffer(9)]],
 device float4 *tmp [[buffer(2)]],texture2d_array<half,access::write> disp [[texture(0)]],
 constant uint& pass126 [[buffer(3)]],uint t [[thread_index_in_threadgroup]],uint2 group [[threadgroup_position_in_grid]]){
 threadgroup float4 work[N];
 const uint axis=pass126&1u;                                // 高位是从第几层推起
 uint y=group.x, c=group.y+(pass126>>4), base=c*N*N;
 float4 v[4];
 for(uint m=0;m<4;m++){const uint i=t+64*m;v[m]=axis==0?swell120(i,y,c,base,p,seed,roughSea,galeSea,slowSea):tmp[base+y*N+i];}
 for(uint n=1;n<N;n*=4){
   const uint in=t%n;
   if(n>1){
     for(uint m=0;m<4;m++)v[m]=work[t+64*m];
     threadgroup_barrier(mem_flags::mem_threadgroup);
     const float2 one=cis(6.28318530718f*float(in)/float(4*n)),two=cm(one,one);
     v[1]=cm2(v[1],one);v[2]=cm2(v[2],two);v[3]=cm2(v[3],cm(two,one));
   }
   const float4 a=v[0]+v[2],b=v[0]-v[2],d=v[1]+v[3],q=v[1]-v[3],r=float4(-q.y,q.x,-q.w,q.z);
   v[0]=a+d;v[1]=b+r;v[2]=a-d;v[3]=b-r;
   if(n<64){
     for(uint m=0;m<4;m++)work[(t/n)*n*4+in+m*n]=v[m];
     threadgroup_barrier(mem_flags::mem_threadgroup);
   }
 }
 for(uint m=0;m<4;m++){const uint i=t+64*m;if(axis==0)tmp[base+i*N+y]=v[m];else face120(v[m],uint2(y,i),c,p,disp);}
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
 // Store the fractional area of breaking medium waves. This is the
 // otherwise sparse foam channel, not a new compute pass or history.
 if(c==1){
   float exposure=saturate(p.breeze.z)*(.93-.43*p.rough);
   float broken=smoothstep(.239,.405,1.-jac)*exposure;
   burst=max(burst,broken);
 }
 float foam=max(burst,old*exp(-p.dt*(c==0?.6f:(c==1?2.71f:2.2f))));
 field.write(half4(float4(slope,foam,1-jac)),q.xy,c);
}
// 三张 256 见方的图一路缩到 1 见方，同系统那一步一样，每格取四格的平均。系统的做法是一层一层、一张一张画，四十八次小活；这里一趟缩到 4 见方，再一趟收尾。
kernel void shrink120(texture2d_array<half,access::read> from [[texture(0)]],array<texture2d_array<half,access::write>,6> to [[texture(1)]],
 threadgroup half4 *hold [[threadgroup(0)]],uint3 at3 [[thread_position_in_threadgroup]],uint3 tile3 [[threadgroup_position_in_grid]]){
 const uint2 at=at3.xy;
 const uint2 q=(tile3.xy*32+at)*2;const uint c=tile3.z;
 half4 v=.25h*(from.read(q,c)+from.read(q+uint2(1,0),c)+from.read(q+uint2(0,1),c)+from.read(q+1,c));
 to[0].write(v,q/2,c);hold[at.y*32+at.x]=v;
 for(uint k=1,step=1;k<6;k++,step*=2){
   threadgroup_barrier(mem_flags::mem_threadgroup);
   if(any(at%(2*step)!=0u))continue;
   const uint i=at.y*32+at.x;v=.25h*(hold[i]+hold[i+step]+hold[i+32*step]+hold[i+33*step]);
   to[k].write(v,(tile3.xy*32+at)/(2*step),c);hold[i]=v;
 }
}
kernel void shrink121(texture2d_array<half,access::read> from [[texture(0)]],array<texture2d_array<half,access::write>,2> to [[texture(1)]],uint c [[thread_position_in_grid]]){
 half4 all=0.h;
 for(uint i=0;i<4;i++){const uint2 a=uint2(i&1,i>>1),q=a*2;half4 v=.25h*(from.read(q,c)+from.read(q+uint2(1,0),c)+from.read(q+uint2(0,1),c)+from.read(q+1,c));to[0].write(v,a,c);all+=.25h*v;}
 to[1].write(all,uint2(0),c);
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
// Heads of a cumulus: round and closed outward, with sharp folds between.
float billow106(float3 x,uint n){
 int3 c=int3(floor(x));float near=9.;
 for(int k=0;k<27;k++){
   int3 at=c+int3(k%3,(k/3)%3,k/9)-1;uint3 id=uint3(at+int(n))%n;
   float3 d=float3(at)+float3(hash(id+uint3(0,0,401)),hash(id+uint3(0,0,733)),hash(id+uint3(0,0,977)))-x;
   near=min(near,dot(d,d));
 }
 return saturate(1.-sqrt(near));
}
// The first channel stores rolling masses, the second the edge breakup,
// the third the heads.
kernel void noise3(texture3d<half,access::write> out [[texture(0)]],uint3 q [[thread_position_in_grid]]){
 float3 uv=(float3(q)+.5)/128.;
 float v=noiseCell(uv*5,5),b=noiseCell(uv*10,10),c=noiseCell(uv*20,20);
 float d=noiseCell(uv*40,40),e=noiseCell(uv*80,80);
 float heads=.52*billow106(uv*7,7)+.31*billow106(uv*14,14)+.17*billow106(uv*28,28);
 out.write(half4(.55*v+.28*b+.17*c,.48*c+.32*d+.20*e,heads,1.),q);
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
 float4 front68=float4(w.sample(tile,spectralUV(uv,0,p),0,level(0)));
 float a=front68.w;
 float b=float(w.sample(tile,spectralUV(uv,1,p),1,level(0)).w);
 float c=float(w.sample(tile,spectralUV(uv,2,p),2,level(1)).w);
 // Read the breakup along the crest it tears: a sea breaks in ragged lines
 // that follow the ridge, not in round spots scattered over it.
 float2 ridge=float2(-front68.y,front68.x)*rsqrt(.006+dot(front68.xy,front68.xy));
 float2 torn=seaPoint(uv,p)-1.38*p.waveOffset.xy,turbulence=0;
 for(int i=-1;i<2;i+=2)turbulence+=.5*float2(noise.sample(tile,(torn+1.9*i*ridge)/28,level(.6)).xy);
 turbulence=1.15*(turbulence-.5);
 // The foam trails stretch under wind shear and rotate in a local eddy field.
 float2 swirl=float2(turbulence.y,-turbulence.x);
 float2 drift=(turbulence*1.3+swirl*1.9-.57*p.breeze.xy*p.breeze.z+float2(-.63,.88)*a)*p.dt;
#ifdef VOYAGE97
 float2 offset=uv-p.cam-p.focus;
 float2 priorST=st+(previousWake((offset+seaBasis(drift,p.world.zw))/p.scale,p)*p.scale-offset+p.shift-p.move*p.scale)/192;
#else
 float2 priorST=st+(drift+p.shift)/192;
#endif
 float old=0;
 if(p.frame&&all(priorST>0)&&all(priorST<1)){
   // Spent froth is drawn out along the ridge that left it.
   float2 pull=ridge*(.46*sqrt(min(4.,p.dt*73.))/192.);
   // One side a frame.
   old=float(prior.sample(lin,priorST+(p.frame&1?pull:-pull)*.82,level(0)).x);
 }
 float compression=a+b+.35*c;
 float white68=p.seaMix.x*p.seaMix.x;
 float calm106=1.-white68;
 float burst=smoothstep(.40-.151*white68+.05*calm106,.76-.239*white68+.03*calm106,compression+turbulence.x*.37+.39*a*white68);
 // The impact strip lies a short way ahead of the elevated crest.
 // Deposit air there and carry it away in the same history texture.
 if(a>.115 && p.rough>.35){
   float2 frontDir=-front68.xy*rsqrt(.092+dot(front68.xy,front68.xy));
   float2 ahead=uv-seaBasis(frontDir,p.world.zw)*(1.84*p.rough);
   float4 rear=float4(w.sample(tile,spectralUV(ahead,0,p),0,level(0)));
   float slip=saturate(-dot(rear.xy,frontDir)*.89);
   burst=max(burst,smoothstep(.23,.64,rear.w+.43*slip+.19*turbulence.y)*smoothstep(.115,.37,a));
 }
 float m=max(old*exp(-p.dt*(.59+turbulence.y*.66)),burst);
 out.write(half4(m,burst,0.,1.),q);
}
// Highlight shoulder in display space, preserving the hue of the sunlit rim.
float3 shoulder(float3 rgb){
 float v=max(rgb.r,max(rgb.g,rgb.b));
 float m=max(v-.79,0.f);
 return rgb*(min(v,.79f)+.21*(1-exp(-m/.21)))/max(.0001f,v);
}
#include "skylight.inc"
#ifdef VOYAGE97
#include "shore/sky.inc"
#endif
float3 airPosition(float3 world,constant Params& p){
 // The camera and sea travel in water coordinates. These offsets already
 // include ocean drift and integrate turns without a phase jump.
 float height=saturate((world.y-61.)/74.);
 float2 advection=mix(p.airOffset.xy,p.airOffset.zw,height);
#ifdef VOYAGE97
 world.xz=airPoint(world.xz,p);
 return world+float3(440.-advection.x,0.,122.-advection.y);
#else
 return world+float3(563.-advection.x,0.,-49.-advection.y);
#endif
}
// 云投下来的影子图钉在云上：同一片云的影子一直在图里同一处，船走、镜头转都不用重铺。图首尾相接，管船周围 LIGHTSPAN 见方
#define LIGHTSPAN 2304.f
#ifdef VOYAGE97
inline float2 lightCell(float2 at,constant Params& p){return (airPoint(at,p)-p.airOffset.xy)/LIGHTSPAN;}
inline float2 lightGround(float2 air,constant Params& p){return p.pivot+seaBasis(air+p.airOffset.xy,p.world.zw);}
#else
inline float2 lightCell(float2 at,constant Params& p){return (at-p.airOffset.xy)/LIGHTSPAN;}
inline float2 lightGround(float2 air,constant Params& p){return air+p.airOffset.xy;}
#endif
inline float lightEdge(float2 at,constant Params& p){return smoothstep(.39f,.50f,length(at-p.cam-p.focus)/LIGHTSPAN);}      // 快到图边了：淡成平均数
// Shared world-space cloud deck. A single density definition feeds both
// the camera ray and the slant paths from the ocean toward the sun.
// `reach` is the length of ray one reading stands for. Billows much smaller than
// that cannot be told apart by it and are read already averaged.
// `head.x` tells how far out on a billow the reading lies: folds are negative.
// `head.y` is the density before clipping: how close clear air is to a cloud.
float cloud(texture3d<half> v,float3 world,constant Params& p,bool detail,float reach,thread float2& head){
 float3 mip103=max(float3(0.),log2(max(1.f,reach)*float3(.109,.378,1.25))-float3(.6,1.1,1.5));
 float3 x=airPosition(world,p);
 float h=(world.y-cloudFloor(p))/103.;
 float3 uv=x*float3(.00085,.00151,.00085);
 float2 f=float2(v.sample(tile,uv,level(0)).rg);
 float shape=f.x+.325*(f.y-.5);
 float cover=.744-.33*p.climate.x-.053*p.orbit.w+.069*p.climate.y;
 cover+=.059*(f.y-.5);
 cover-=fairCumulus67(p);
 if(p.skyTime.z>.05){
   // Sheared opening in the moving cloud bank, continuous along sun rays.
   float2 plane=airPoint(world.xz-world.y*sunDir(p).xz/max(.06f,sunDir(p).y),p);
   float2 offset=plane-float2(-43.,98.)-p.airOffset.xy;
   float width=abs(offset.x+.112*offset.y+7*sin(offset.y*.026));
   float slot=1.-smoothstep(5.,48.,width);
   // Broken shafts vary continuously along the moving aperture.
   float2 windGap=offset*float2(.0041,.00061);
   float2 wisps=float2(v.sample(tile,float3(windGap,1.62),level(0)).xy);
   float braid=smoothstep(.30,.69,wisps.x+.33*(wisps.y-.5));
   cover+=p.skyTime.z*(slot*(.111+.128*braid)+.027*braid-.017)*(1.-p.overcast);
 }
 // The two erosion octaves are bounded by .245 and .115 respectively.
 // Skip reads only when even their maxima cannot produce cloud density.
 float vdist=abs(h-.26);
 float profile=.38*vdist*sqrt(vdist)+.205*smoothstep(.45,1.,h);
 float signal=shape-cover-profile;
 head=float2(0.,signal);
 if(signal<(detail?-.36f:-.245f))return 0;
 // Over a long reach the billows average out to nothing: the great shape is all.
 if(reach>18.f)return saturate(signal*mix(6.,12.,smoothstep(.02,.30,h)))*smoothstep(.0,.083,h);
 float3 cuv=uv*3.47+float3(.271,.42,.155);
 float3 knots=float3(v.sample(tile,cuv,level(mip103.y)).rgb);
 // The underside stays torn and level, the heads stand above it.
 float heads=smoothstep(.02,.30,h);
 head.x=1.9*(knots.z-.46);
 float erosion=(knots.x-.5)*.13+(knots.y-.5)*.06+mix(.10,.36,heads)*(knots.z-.46);
 if(detail && signal+erosion>-.115) {
   float3 curls=float3(v.sample(tile,cuv*3.32,level(mip103.z)).rgb);
   erosion+=.05*(curls.y-.5)+mix(.06,.17,heads)*(curls.z-.46);
   head.x+=1.1*(curls.z-.46);
 }

 float base=smoothstep(.0,.083,h);
 head.y=signal+erosion;
 return saturate(head.y*mix(6.,12.,heads))*base;
}
inline float cloud(texture3d<half> v,float3 world,constant Params& p,bool detail,float reach){
 float2 head;return cloud(v,world,p,detail,reach,head);
}
kernel void occlusion(constant Params& p [[buffer(0)]],texture3d<half> v [[texture(0)]],
 texture2d<half,access::write> sunlit [[texture(1)]],constant uint& turn [[buffer(3)]],uint2 q [[thread_position_in_grid]]){
 // 十六格一轮，每格更新散开的十六分之一；turn 是 16 就整张铺
 if(turn<16u){const uint k=turn*7u&15u;q=q*4+uint2(((k&1u)<<1)|(k>>2&1u),(((k>>1)&1u)<<1)|(k>>3&1u));}
 // 这一格是云里的哪一块地方：离船最近的那一份。图首尾相接，船走远了，转到后面的格子自然改记前面的
 const float n=float(sunlit.get_width());const float2 cell=lightCell(p.cam+p.focus,p)*n,here=float2(q)+.5,at=(here+n*round((cell-here)/n))*(LIGHTSPAN/n);
 const float2 xz=lightGround(at,p);
 float3 L=sunDir(p);
 float sum=0;
#ifdef VOYAGE97
 for(int i=0;i<14;i++){
   float z=cloudFloor(p)+2.82+6.79*i;
#else
 for(int i=0;i<18;i++){
   float z=cloudFloor(p)+2.+5.28*i;
#endif
   float3 world=float3(xz.x,0,xz.y)+L*(z/L.y);
#ifdef VOYAGE97
   sum+=1.286*cloud(v,world,p,false,9.);
   if(sum>11.3)break; // below half of one R8 code value
#else
   sum+=cloud(v,world,p,false,9.);
#endif
 }
 float beam=exp(-sum*.555);
 sunlit.write(half4(beam),q);
}
float sunlight(texture2d<half> light,float2 pt,constant Params& p){
 return mix(float(light.sample(tile,lightCell(pt+p.cam,p),level(0)).x),.48,lightEdge(pt+p.cam,p));
}
// Direct light is directional; diffuse irradiance sees a much wider sky.
struct Lighting {float sun,ambient,veil;};
#include "light43.inc"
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
float rayLight(texture2d<half> light,float3 r,float dist,float3 L,constant Params& p,float cameraHeight){
 float2 from=-cameraHeight*L.xz/L.y;
 float2 sweep=r.xz-r.y*L.xz/L.y;
 float sum=0;
 for(int i=0;i<10;i++){
    sum+=sunlight(light,from+sweep*(dist*((i+.5)*.1)),p);
 }
 return sum*.1;
}
#ifdef PLAIN_SEA
#include "plainsky.inc"
#endif
kernel void atmosphere(constant Params& p [[buffer(0)]],texture3d<half> v [[texture(0)]],
 texture2d<half,access::write> out [[texture(1)]],texture2d<half> light [[texture(2)]],
 constant uint& schedule [[buffer(3)]],constant uint2& corner [[buffer(4)]],device half4* cloudHistory [[buffer(10)]],uint2 coord [[thread_position_in_grid]]){
 const bool shadeOnly=(schedule&63u)==16u,storeCloud=(schedule&63u)>=32u,slow=schedule>=64u;
 uint phase=shadeOnly?4u:(schedule&15u);
 // 四格一轮（0–3）、整块（4），或者十六格一轮（schedule 里 64 以上是第几格，从一数起：从零数的话第零格不到 64，一直没人补，停船时天上露一片点阵）。corner 是从哪一列起，图是一圈，过了头接着从零数
 uint2 q=coord;
 if(phase<4)q=coord*2+uint2(phase&1,(phase>>1)^(phase&1));
 if(slow){const uint k=((schedule>>6)-1u)*7u&15u;q=coord*4+uint2(((k&1u)<<1)|(k>>2&1u),(((k>>1)&1u)<<1)|(k>>3&1u));}
 q.y+=corner.y;if(q.y>=out.get_height())return;q.x=(q.x+corner.x)%out.get_width();
 const float2 uv=(float2(q)+.5)/float2(out.get_width(),out.get_height());
 const float way=(uv.x-p.dome.x)*(2.f*M_PI_F);float3 r=normalize(float3(sin(way),(1.-uv.y)*p.dome.y,cos(way)));
 float3 sun=sunDir(p),fog=mist(p);
 float z=saturate(r.y*8.5),gl=saturate(dot(r,sun));
 float day=p.skyTime.y,warm=p.skyTime.z*(1.-p.overcast);
 // Clear midday retains a cool zenith and a warmer haze near the horizon.
 float sky59=day*(1.-warm)*(1.-p.overcast);
 float3 blue=mix(float3(.247,.494,.717),float3(.120,.188,.267),p.overcast);
 blue=mix(blue,float3(.222,.438,.705),.89*sky59);
 blue=mix(float3(.017,.047,.111),blue,day);
 blue=mix(blue,float3(.292,.299,.503),warm*.72);
 blue=mix(blue,fog,.47*p.climate.z);
 blue+=float3(.18,.23,.36)*p.climate.w;
 blue*=1.-p.climate.y*.46;
 float height59=mix(z,saturate(r.y*3.62),.88*sky59);
 float3 sky=mix(fog,blue,powr(height59,.69f));
#ifdef VOYAGE97
 sky=mix(sky,float3(.935,.966,1.04),cirrus(r,v,p)*.315*(1.-p.overcast)*day);
#endif
 sky+=float3(.21,.159,.096)*powr(gl,19.f)*(1.-p.overcast)*day;
 sky+=warm*float3(.266,.131,.052)*exp(-11.*r.y);
#ifdef PLAIN_SEA
 if((schedule&63u)>=32u)return;                            // 闪电用的那份存底，简单版没有
 out.write(half4(plainSky(sky,fog,r,sun,gl,v,p)),q);return;
#endif
 float3 dark=mix(float3(.314,.417,.551),float3(.085,.143,.208),p.overcast);
 float3 bright=mix(float3(1.12,1.10,1.067),float3(.635,.696,.746),p.overcast);
 dark=mix(float3(.016,.038,.079),dark,day);
 bright=mix(float3(.182,.252,.368),bright,day);
 dark=mix(dark,float3(.26,.153,.255),.76*warm);
 bright=mix(bright,float3(1.31,.758,.402),.88*warm);
 float3 col=0;
 // During a storm, the integrated radiance depends linearly on flash
 // intensity. Cache both coefficients and shade the fast part each frame.
 const uint third=out.get_width()/3u;const uint address=2*(q.y*third+q.x%third);      // 看得见的不到三分之一圈，雨天那份只留这么宽，转着圈用
 float3 response=0;
 float tr=1;
 float skyEye=p.dome.z;
 float rain=p.climate.y;
 float start=(cloudFloor(p)-skyEye)/max(r.y,.009f);
 // The lowest cloud base goes almost black in the core of a storm.
 dark*=1.-rain*float3(.51,.44,.36);
 bright*=1.-rain*float3(.07,.045,.03);

 float step=min(21.f,1.57/max(r.y,.025f));
 // 每条视线从哪儿起步错开着来，不然云上一道道横纹。四个一组，两格一轮；云图分四拍轮着补，新旧格子也是两格一轮。
 // skyF 四点平均正好把两格一轮的花纹整个抵掉，两样一起没。原来三格一轮，补的那样抵不干净，云图一画粗、镜头一转就露纱眼
 const float jitter=(float((q.x&1u)*2u^(q.y&1u)*3u)+.5f)/4.f;
#ifdef VOYAGE97
 // Seen from the ship, not from the lens that swings round her: a turning head must not stir the clouds.
 float3 origin=float3(p.pivot.x,skyEye,p.pivot.y);
#else
 float3 origin=float3(p.cam.x,skyEye,p.cam.y);
#endif
 float rim=powr(gl,18.);
 if(shadeOnly){
    float4 base=float4(cloudHistory[address]);
    tr=base.w;col=base.xyz+p.climate.w*float3(cloudHistory[address+1].xyz);
 }else if(r.y>.008){
  // Long strides through open air, short ones once a cloud is met. The edge is
  // then read finely enough to keep its billows, and clear sky costs less.
  // 云里的步子是云外的七八成。原来一半，手机太费；再稀到一样长，小云絮就丢了，云上还有编织纹（作者 2026-12-24 看过三档）
  const float last=start+59.f*step,stride=mix(.69f,.84f,smoothstep(12.f,21.f,step))*step,near106=.003f+.0032f*step;
  float dist=start+step*jitter,sh=0;int clear=0,turn=0;bool inside=false;float was=-.1,before=0,span=0;
  for(int j=0;j<150 && dist<last;j++){
    float3 a=origin+r*dist;
    float2 head=0.;float dens=cloud(v,a,p,inside&&tr>.45,inside?stride:step,head);
    if(!inside){
       // Slow down before the cloud, not in it: a thin one lies between two
       // strides for every other ray and comes out hatched.
       if(head.y<-near106){was=head.y;dist+=head.y<-.50?2.*step:step;continue;}
       inside=true;clear=0;before=0;span=0;
       // Back to where the edge was crossed, no further.
       dist-=step*saturate(head.y/max(.001f,head.y-was))+stride*(1.f-jitter);continue;
    }
    clear=head.y<-near106-.02?clear+1:0;
    if(clear>1){inside=false;dist+=step;continue;}
    // Fine on the outline, wider the less of what lies deeper still shows.
    float go=stride*(dens>.008?1.+2.2*(1.-tr)*(1.-tr):1.15);
    // The stretch just crossed is as thick as its two ends on average. One end
    // alone leaves the pattern of the starting offsets woven into grey cloud.
    float mean=.5f*(dens+before);before=dens;
    if(mean>.006 && ((turn++&1)==0||tr>.55)){
       sh=cloud(v,a+sun*14,p,false,14.)*.66+cloud(v,a+sun*45,p,false,32.)*.44;
    }
    if(mean>.006){
       float ambient=smoothstep(46.,113.,a.y);
       float lit=saturate(.256+.736*ambient+.39*(1-sh)+.505*(dens-sh)-.186*dens);
       // Under a clear sun one billow shades the next: white only where the
       // light arrives, grey in the folds and underneath.
       float fold=saturate(.02+.36*ambient+.60*exp(-1.75*sh)+.16*(dens-sh)+.75*head.x);
       lit=mix(fold,lit,saturate(p.overcast+rain));
       float edge=(1.-smoothstep(.06,.56,sh))*smoothstep(.03,.37,dens);
       float3 c=mix(dark,bright,lit*mix(1.,.82+.18*lit,rain));
       float silver=rim*(1-saturate(sh*1.28))*(1.-p.overcast);
       c+=mix(float3(.076,.128,.186),float3(.235,.195,.135),day)*silver;
       c+=warm*float3(.493,.153,.056)*silver;
       float3 radiance=(.34+.66*lit)*float3(.38,.49,.68);
       c+=p.climate.w*radiance;
       c+=edge*float3(.165,.139,.099)*(.3+.7*rim)*(1.-p.overcast)*(.18+.82*day);
       float fogWeight=1-exp(-dist*(.000405+.00019*p.climate.z-.000235*rain));
       c=mix(c,fog,fogWeight);
       float alpha=1-exp(-span*mean*(.076-.022*rain));
       if(storeCloud)response+=tr*alpha*mix(radiance,float3(.224,.298,.403),fogWeight);
       col+=tr*alpha*c;tr*=1-alpha;
       if(tr<.02)break;
    }
    dist+=go;span=go;
  }
 }
 if(storeCloud){
    cloudHistory[address]=half4(half3(col-p.climate.w*response),half(tr));
    cloudHistory[address+1]=half4(half3(response),0.h);
    return;
 }
 // Fine lower bank breaks up the gap between the sky ceiling and the sea.
 float3 result=mix(fog,col+sky*tr,smoothstep(.008,.033,r.y));
 result=lowDeck(result,r,fog,rim,v,p);
 float smear=exp(-r.y*31.);
 float cell=exp(-14.*abs(r.x+.29+.16*sin(.52*p.t)));
 result+=float3(.34,.417,.57)*p.climate.w*(.13+cell);
 result+=float3(.092,.073,.046)*smear*(1-p.overcast)*rim*day;
 if(warm>.05){
    float shaft=rayLight(light,r,295.,sun,p,skyEye);
    result+=warm*float3(1,.815,.49)*(.173*powr(gl,50.f)*(.32+shaft)+.208*powr(gl,320.f)*(.21+tr));
    result+=warm*float3(.12,.101,.061)*shaft*rim;
 }
 result+=celestial(r,sun,tr,p);
 result=mix(result,fog,p.climate.z*(.23+.41*exp(-r.y*18.))*(1.-.8*rain));
 result=mix(horizonVeil(p,gl),result,smoothstep(.0,.012,r.y));
 float curtain=0.;
 result=rainBand(result,r,v,p,curtain);
 result*=1.-sky59*float3(.045,.065,.071)*smoothstep(.005,.104,r.y);
 float3 skyDisplay=shoulder(result);
 out.write(half4(float4(skyDisplay,tr)),q);      // 第四格存云透多少光，画星星用
}
// A small perspective buffer integrates light along camera rays. No per-pixel
// shadow marching is needed in the high resolution ocean fragment pass.
kernel void mistLight(constant Params& p [[buffer(0)]],texture2d<half> light [[texture(0)]],
 texture2d<half,access::write> radiance [[texture(1)]],uint2 q [[thread_position_in_grid]]){
 float2 uv=(float2(q)+.5)/float2(640,320);
 float3 ray=normalize(float3((uv.x-.5)*p.width/p.height,-uv.y*(1.-skyline(p)),focal));
 float dist=min(295.f,p.eye/max(.001f,-ray.y));
 radiance.write(half4(rayLight(light,ray,dist,sunDir(p),p,p.eye)),q);
}
struct SkyV{float4 pos [[position]];float2 uv;};
vertex SkyV skyV(uint i [[vertex_id]]){
 float2 uv=float2((i<<1)&2,i&2);
 return {float4(uv*float2(2,-2)+float2(-1,1),1,1),uv};
}
[[early_fragment_tests]] fragment half4 skyF(SkyV in [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> sky [[texture(0)]]){
 if(p.drydock){
    float2 d=in.uv-float2(.5,.52);
    float glow=exp(-3.*d.x*d.x-5.*d.y*d.y);
    float3 light=mix(float3(.07,.134,.186),float3(.339,.464,.519),glow);
    float y=skyline(p)+p.eye*focal/p.distance;
    float guide=1.-smoothstep(.0003,.0015,abs(in.uv.y-y));
    light+=guide*float3(.32,.45,.421);
    return half4(half3(light),1);
 }
 const float2 st=skyLook(skyRay(in.uv,p),p);
 float2 px=.5/float2(sky.get_width(),sky.get_height());
 half4 c=(sky.sample(skyRound,st+px)+sky.sample(skyRound,st-px)+sky.sample(skyRound,st+px*float2(-1,1))+sky.sample(skyRound,st+px*float2(1,-1)))*.25h;
 return half4(orbs124(normalize(skyRay(in.uv,p)),c,p),1.h);
}
#include "exposure70.inc"
#if defined(DUEL_DAMAGE)
#include "pool85.metal.inc"
#endif
#include "vessel.inc"
#include "joinery.inc"
// How high the sea stands at a place, ships' waves and all, in hull units.
float surfaceHeight(float2 pos,constant Params& p,texture2d_array<half> d,texture2d<half> wake){
 float2 world=pos*p.scale+p.cam+p.focus;
 float2 u=world-seaBasis(float2(d.sample(tile,spectralUV(world,0,p),0,level(0)).xz),p.world.zw);
 float3 a=seaVector(float3(d.sample(tile,spectralUV(u,0,p),0,level(0)).xyz),p);
 float3 b=seaVector(float3(d.sample(tile,spectralUV(u,1,p),1,level(0)).xyz),p);
 return (a.y+b.y+float(d.sample(tile,spectralUV((u-b.xz),2,p),2,level(0)).y))/p.scale+sampleTrail(wake,onSheet(pos,p)).x;
}
#ifdef VOYAGE97
#include "frontage.metal.inc"
#include "regions.metal.inc"
#include "shoretypes.metal.inc"
#include "sediment.metal.inc"
#include "air.metal.inc"
#include "land.metal.inc"
#include "farms.metal.inc"
#include "grove.metal.inc"
#include "skyline.metal.inc"
#include "strand.metal.inc"
#include "roadstead.metal.inc"
#include "reefs.metal.inc"
#include "imprint.metal.inc"
#include "fetch.metal.inc"
#include "spindrift.metal.inc"
#include "breakers.metal.inc"

#include "shore/land.inc"
#include "shore/crowd.inc"
#include "shore/runoff.inc"
#include "shore/gulls.inc"
#if !defined(DUEL_DAMAGE)
// 停船时岸上那张底贴回来，见 stillshore.inc。边上半透的点按盖住几成挑几个采样，边不起锯齿
struct ShoreBack{half4 ink [[color(0)]];float far [[depth(any)]];uint hold [[sample_mask]];};
fragment ShoreBack shoreBackF(SkyV in [[stage_in]],constant uint& n [[buffer(1)]],texture2d<half,access::read> ink [[texture(0)]],depth2d<float,access::read> far [[texture(1)]]){
 const uint2 q=uint2(in.pos.xy);const half4 c=ink.read(q);const uint k=uint(float(c.a)*float(n)+.5);if(k==0u)discard_fragment();
 const uint turn=(q.x+q.y)&1u;uint m=0;for(uint i=0;i<k&&i<n;i++)m|=1u<<(turn?n-1u-i:i);
 return {half4(c.rgb/max(c.a,.004h),1.h),far.read(q),m};
}
#endif
#endif
struct WaterV{float4 pos [[position]];float3 pos3;float2 uv;half4 irradiance;half4 weather;half turned;half nearest;half lamp113;half3 basin61;half2 banks69;
#ifdef VOYAGE97
 half3 coast;half4 beach;half quay;
#endif
};
#if defined(VOYAGE97)&&!defined(DUEL_DAMAGE)
#include "omensea.metal.inc"
#endif
float waterSpan(constant Params& p){return mix(1.085,1.35,p.orbit.w)+max(0.,-skyline(p));}
// 网格上的一点在没有浪的海面上落在哪儿
float2 waterFlat(float2 grid,constant Params& p){
 const float2 screen=float2((grid.x-.5)*(mix(1.14,1.39,p.orbit.w))*p.width/p.height,.00023+grid.y*waterSpan(p));
 const float z=p.eye*focal/screen.y;return float2(screen.x/focal*z,z);
}
// 水面网格的一个点：在哪儿、多亮、离岸多远。每格由 waterMesh 逐点算好存下来，画的时候只取用
inline WaterV waterPoint(uint i,constant Params& p,
#if defined(VOYAGE97)&&!defined(DUEL_DAMAGE)
 constant Omen& omens,
#endif
 device const Pose& lead,device const Pose* wings,KIN_PARAM
 texture2d_array<half> dis,texture2d<half> light,texture2d<half> noise,texture2d<half> air,texture2d<half> wake,texture2d_array<half> w69
#ifdef VOYAGE97
 ,texture2d<half> tide,depth2d<float> sunDepth,texture2d<half> planet,texture2d<half> localShore,texture2d<half> types
#endif
 ){
 float2 grid=float2(i%(p.nx+1),i/(p.nx+1))/float2(p.nx,p.ny);
 // The steep face of a crossed sea can uncover the near corners.
 // Looking down from above a shore puts the horizon over the picture; the grid then reaches further in.
 const float span=waterSpan(p);const float2 xz=waterFlat(grid,p);const float z=xz.y;const float2 screen=xz*focal/z*float2(1.,0.)+float2(0.,p.eye*focal/z);
 float2 uv=xz+p.cam;
 float3 a=0;
 float step=z*z*span/(p.eye*focal*p.ny);
 for(int j=0;j<3;j++){
    float ratio=step*256/sizes[j];
    float weight=1-smoothstep(1.4,7.,ratio);
    if(weight>0.)a+=seaVector(float3(dis.sample(tile,spectralUV(uv,j,p),j,level(clamp(log2(ratio)-.6f,0.f,5.f))).xyz),p)*weight;
 }
#ifdef VOYAGE97
 float gap=256., exposure=1.;
 if(p.chart.w>1.5){
    float2 q=(xz/p.chart.z+p.chart.xy+float2(512.25,.25))/float2(1024,512);
    if(all(q>=0.) && all(q<1.)){
#ifdef PLAIN_SEA      // 不读海深，见 roadstead.metal.inc 的 berthCalm
        exposure=mix(1.f,.3f,quayCoverage(xz/p.chart.z+p.chart.xy,p));
#else
        gap=float(tide.sample(lin,q,level(0)).r);
        float extent=quayCoverage(xz/p.chart.z+p.chart.xy,p);
        exposure=mix(1.f,.098+.902*smoothstep(7.,26.,gap),extent);
        gap=mix(256.f,gap,extent);
#endif
        a*=exposure;
    }
 }
 half4 beach=half4(64.,0.,0.,0.);
 float silt=0.,basin=1.;
 if(p.shoreRange<430. && z<395.*p.chart.z && length(xz-p.focus)>(p.shoreRange-140.f)*p.chart.z){      // 船离岸多远减去这点离船多远，还超过 140，就一定不是浅水。照离镜头的远近省不行：海战镜头拉在船后，画面底下可能正靠着岸
    float2 rel=(xz-p.focus)/p.chart.z;
    float2 delta=float2(dot(rel,p.world.zw),rel.x*p.world.w-rel.y*p.world.z);
    float d=coastField(p.world.xy+delta,delta,p,planet,localShore,noise,types).x;
    const float2 cut=canalDeep(p.world.xy+delta,d,p);const float dug=cut.x;if(dug>0.){d=mix(d,max(d,64.f),dug);a*=1.-.55*dug;}
    float open=1.-quayCoverage(xz/p.chart.z+p.chart.xy,p);
    open*=1.-smoothstep(245.,375.,z/p.chart.z);
    float settlement=p.numTowns && d<34.?developed(delta,p):0.;
    float calm=1.-.86*settlement;
    float energy=0.,pulse=0.;
    float4 kind=banksAt(p.world.xy+delta,p,types);
    silt=waterKind(p.world.xy+delta,kind,d,p,types).z*open*(1.-smoothstep(18.,138.,d));
    a*=1.-.31*silt;
    if(d<39. && open>.001){
        float2 at=p.world.xy+delta;

        float soft=softShore(kind);
        energy=shoreEnergy(p)*fetchAt(at,p,planet)*calm;
        pulse=breakerPulse(at,p)*calm;
        float shelter=1.-smoothstep(.14,.68,energy);
        float shallow=1.-smoothstep(8.,35.,d);
        a*=1.-open*shallow*(.17+.41*shelter);
        float tide=intertidal(at,p.t)*(kind.z+.42*kind.x+.18*kind.y);
        float littoral=open*smoothstep(-9.,-1.,d)*(1.-smoothstep(9.,36.,d));
        a.y=mix(a.y,a.y*(1.-soft*.66)+tide,littoral);
        // Short run-up at developed banks. The existing pulse and the
        // signed shore distance stay fixed to the chart during turns.
        if(p.numTowns && d<7.5){
            float lap=open*calm*(1.-smoothstep(2.,7.5,d))*smoothstep(-4.,-.3,d);
            float packet=sin(dot(fract(at/2400.),float2(111.,-68.))*6.2831853-.97*p.t);
            a.y+=p.chart.z*lap*waterEdge80(delta,p)*(.19+.12*energy)
                 *(.57*packet+.94*(pulse-.28));
        }
        d+=tide*3.1;
    }
    // Coves are cut back out of the land, so what lies inside the old shore is
    // flooded ground, not a trench: its bed never falls to the open sea's.
    float bed=d;
    if(d>13. && dug<.5 && originalShore(p.world.xy+delta,delta,p,planet,localShore).x<14.)bed=13.+.5*(d-13.);
    bed=mix(bed,max(bed,11.f),cut.y);      // 只补颜色，水面高低不动：抬平了会淹进旁边的低地
    beach=half4(clamp(bed,-12.f,64.f),open,energy,pulse);
    basin=calm;
    // The run-up is 7.7 units long. Where the rows of the grid lie farther
    // apart than that, it can only come out as a row of teeth.
    float fine=1.-smoothstep(1.1,3.2,step/p.chart.z);
    if(d<14.)a.y+=open*calm*fine*(1.-smoothstep(4.,14.,d))*(.086+.34*energy+.13*pulse)*p.chart.z*sin(.82*d+1.8*p.t);
    // Behind the wash the sea goes down under the land, or a swell would
    // come up through every low meadow.
    if(d<0.)a.y=mix(a.y,-.9*p.chart.z,open*smoothstep(mix(.4,2.6,fine),mix(3.,9.,fine),-d));
 }
#endif
#if defined(VOYAGE97)&&!defined(DUEL_DAMAGE)
 // 高处：岸离多远直接看海图，滩边那圈浅水和白浪要用（highShore）
 if(const float high=aloft(p);high>0.&&p.shoreRange<1900./p.loft.x){
    const float2 rel=(xz-p.focus)/p.chart.z,delta=float2(dot(rel,p.world.zw),rel.x*p.world.w-rel.y*p.world.z),at=p.world.xy+delta;
    // 和地形同一条岸线，见 terrainSamples。海图上离岸的数在河口、浅湾里走得慢，照坡度摊开，浪才是窄窄一道
    float d=gap97(at,delta,p,planet,localShore,noise,types);if(d>=13.)d=64.;else{const float2 e=float2(9.,0.);      // 岸往里切过的地方，原岸外 14 处留着一道谷，不是岸，别给它镶边
        const float steep=clamp(length(float2(gap97(at+e,delta+e,p,planet,localShore,noise,types)-gap97(at-e,delta-e,p,planet,localShore,noise,types),gap97(at+e.yx,delta+e.yx,p,planet,localShore,noise,types)-gap97(at-e.yx,delta-e.yx,p,planet,localShore,noise,types)))/(2.*e.x),.25,1.);d/=steep;}
    beach.x=mix(beach.x,half(clamp(d,-12.,64.)),half(high));
 }
#endif
 float3 pos=float3(xz.x,-p.eye,z)+a;
#ifdef VOYAGE97
#ifndef DUEL_DAMAGE
 if(omens.head.x>0.)pos.y+=p.scale*omenHigh((pos.xz-p.focus)/p.scale,omens);
#endif
#endif
 float2 wp=onSheet((pos.xz-p.focus)/p.scale,p);
 if(max(abs(wp.x),abs(wp.y))<93.f){
   float4 trail=sampleTrail(wake,wp);pos.y+=(trail.x+trail.y)*p.scale*sheetEdge(wp);
 }
#if defined(DUEL_DAMAGE)
 float turned=0.;
 float3 saved51=pos;
 // The pool in sink85 already runs under, round and over a sinking hull.
 if(p.wake51[0].w<2.4){
   float open=max(smoothstep(.55,2.4,p.wake51[0].w),smoothstep(0.,.35,p.wake51[0].x));
   turned=divertSea(pos,lead,p.scale,KEEL_OF(p.hull,0))*(1.-open);
   pos=mix(pos,saved51,open);
 }
 for(int j=0;j<int(p.wing.w);j++){
   if(p.wake51[j+1].w>=2.4)continue;
   saved51=pos;
   float open=max(smoothstep(.55,2.4,p.wake51[j+1].w),smoothstep(0.,.35,p.wake51[j+1].x));
   turned=max(turned,divertSea(pos,wings[mateRow86*j],p.scale*p.vesselSize[j],KEEL_OF(uint(p.escortHulls>>(6*j))&63u,j+1))*(1.-open));
   pos=mix(pos,saved51,open);
 }
#else
 float turned=divertSea(pos,lead,p.scale,KEEL_OF(p.hull,0));
 for(int j=0;j<int(p.wing.w);j++)
   turned=max(turned,divertSea(pos,wings[mateRow86*j],p.scale*p.vesselSize[j],KEEL_OF(uint(p.escortHulls>>(6*j))&63u,j+1)));
#endif
 float4 clip=float4(2*focal*pos.x*p.height/p.width,(1-2*skyline(p))*pos.z+2*focal*pos.y,pos.z<10.01?1e-4*pos.z*pos.z:pos.z-10,pos.z);
 // Pin the outside of the projected grid, not the visible waterline.
 // A crest near the camera can lift the last row into the viewport,
 // revealing the sky underneath. The CPU always draws at least 8%
 // vertical overscan; the narrowest side margin is 7% on either side.
 // Fade the *projection* of that fringe toward the undisturbed grid.
 // Keep physical heights, normals, foam and ship probes untouched.
 float2 flat67=float2(2.f*screen.x*p.height/p.width,1.f-2.f*(skyline(p)+screen.y));
 float2 border67=smoothstep(float2(1.002f),float2(1.135f,1.152f),float2(abs(flat67.x),-flat67.y));
 clip.xy=mix(clip.xy,flat67*pos.z,border67);
 if(p.eye>4.5f)clip.z=max(clip.z,.001f);
 float occluded=0;
 if(p.skyTime.z>.05 && z<190.){
   float3 L=sunDir(p);
   for(int i=0;i<4;i++){
     float r=1.3*float(1<<i);
     float2 x=uv+r*L.xz;
     float surface=float(dis.sample(tile,spectralUV(x,0,p),0,level(0)).y)+float(dis.sample(tile,spectralUV(x,1,p),1,level(1)).y);
     occluded=max(occluded,smoothstep(-.15,.37,surface-a.y-L.y*r));
   }
 }
 // Sun, gusts, low haze and cloud shadow vary much more slowly than a facet.
 Lighting E=incidentAt(light,pos,p);
#ifdef VOYAGE97
 if(p.chart.w && p.overcast<.998f){
   float2 ground=pos.xz/p.chart.z+p.chart.xy;
   if(ground.y>46. && ground.y<366.){
      float vis=sunVisibility(float3(ground.x,a.y/p.chart.z,ground.y),p.shadowSun.xyz,sunDepth,.24,p.chart.x);
      vis=shadeSettled(mix(1.f,vis,quayCoverage(ground,p)),p);
      E.sun*=vis;
      E.ambient*=.73+.27*vis;
   }
 }
#endif
 E.sun*=1.-.20*occluded*p.skyTime.z*(1.-smoothstep(95.,190.,z));
 float2 gustCoord=seaPoint(uv,p)-p.waveOffset.zw;
 float2 gust=float2(noise.sample(tile,gustCoord/209.,level(clamp(log2(step*2.5),0.f,8.f))).rg);
 float2 layer=float2(noise.sample(tile,(seaPoint(uv,p)-p.airOffset.xy)/730.,level(clamp(log2(step*.70),0.f,8.f))).rg);
#ifdef VOYAGE97
 // At many times the pace these wide patches race past and the whole sea pulses, light and
 // dark. Nobody could make them out by then: they settle to their mean as she gathers way.
 const float2 calm113=float2(noise.sample(tile,float2(0.),level(16.)).rg);
 gust=mix(gust,calm113,STEADY);layer=mix(layer,calm113,STEADY);
#endif
 float shafts=0;
 if(p.skyTime.z>.05)shafts=float(air.sample(lin,float2(.5+.5*clip.x/clip.w,(.5-.5*clip.y/clip.w-skyline(p))/(1.-skyline(p))),level(0)).r);

 // Resolve the long variations once per water vertex. A gust and the
 // much larger wind shadow travel at different speeds.
 float layerDepth=.51+.87*layer.y;
 float haze=1-exp(-max(0.f,z*THIN-39)*(.00095+.0012*p.overcast+.012*p.climate.z)*layerDepth);
 float broadWind=smoothstep(.21,.78,layer.x+.24*(gust.y-.5));
 // Sample large-scale water colour once per projected vertex. Filter
 // its footprint along the coarser world-space axis near the horizon.
 half3 basin61=0;
 if(p.skyTime.y>0. && p.overcast<1. && p.skyTime.z<1.){
    float2 w=seaPoint(uv,p)-.39*p.waveOffset.zw;
    float2 coord=float2(dot(w,float2(.83,.56)),dot(w,float2(-.56,.83)))/float2(260.,357.);
    float crossSea=gust.y-.5,large=broadWind-.5;
    float2 drift=float2(crossSea,large)*float2(.041,.022);
    float2 patch=float2(noise.sample(tile,coord+float2(.37,.56)+drift,level(clamp(log2(step*1.87),1.5f,8.f))).rg)-.5;
#ifdef VOYAGE97
    patch=mix(patch,calm113-.5,STEADY);
#endif
    float shelf=smoothstep(-.23,.25,patch.x+.56*patch.y+.31*crossSea);
    float pocket=smoothstep(-.06,.27,patch.y-.35*crossSea+.25*large);
    basin61=half3(shelf,pocket,.82*patch.y+.21*crossSea);
 }
 // The second swell modulates only the broad shape of a distant
 // breaker. Sample it once on the displaced grid, preserving the primary
 // wave and fine crest coverage per pixel. Avoid sub-vertex frequencies.
 half2 banks69=0;
 if(z>39. && z<930. && p.breeze.z>.03){
   float2 bend=seaPoint(uv,p)-.58*p.waveOffset.xy+.44*seaInverse(a.xz,p.world.zw);
   float2 cell=float2(.704*bend.x+.536*bend.y,.784*bend.y-.597*bend.x);
   half4 ribs69=w69.sample(tile,cell/154.7,0,level(log2(max(.25f,step*1.04))+FAST));
   banks69=half2(dot(ribs69.xy,half2(.63h,.94h)),ribs69.w);
 }
 // How far off the nearest fire is, less the size of a facet, so that the many
 // that see none do not ask after each flame in turn.
 float lamp113=99.;
#if defined(DUEL_DAMAGE)
 for(int k=0;k<seats97&&p.glint52[k].z>=.025;k++)lamp113=min(lamp113,length((pos.xz-p.focus)/p.scale-p.glint52[k].xy));
 lamp113-=2.*(step+z*2.78*p.width/(p.height*focal*p.nx))/p.scale;
#endif
#ifdef VOYAGE97
 return {clip,pos,uv,half4(E.sun,E.ambient,E.veil,haze),half4(gust.x,gust.y,shafts,broadWind),half(turned),nearest47((pos.xz-lead.o.xz)/p.scale,p),half(lamp113),basin61,banks69,half3(silt,gap,basin),beach};
#else
 return {clip,pos,uv,half4(E.sun,E.ambient,E.veil,haze),half4(gust.x,gust.y,shafts,broadWind),half(turned),nearest47((pos.xz-lead.o.xz)/p.scale,p),half(lamp113),basin61,banks69};
#endif

}
// Screen pixel footprint determines when wave slopes are integrated into the specular lobe.
// A central difference commutes with bilinear filtering. Compute it
// once at the simulation texels instead of doing four fetches per pixel.
#include "farwake74.inc"
#ifdef DUEL_DAMAGE
#define BED_INPUT82 texture2d<half> sub83 [[texture(14)]],
#define BED_ARG82 sub83,
#define BED_PARAM82 texture2d<half> sub83,
#else
#define BED_INPUT82
#define BED_ARG82
#define BED_PARAM82
#endif
// 航行才有的贴图：别的船的尾流、潮线、岸影、码头灯、岸线印痕、地貌；异象只在航行，不在海战
#ifdef VOYAGE97
#define LANES_PARAM texture2d<half> lanes87,
#define LANES_INPUT texture2d<half> lanes87 [[texture(20)]],
#define LANES_ARG lanes87,
#define SHORE_PARAM texture2d<half> tide,texture2d<half> shoreMirror,texture2d<half> dockLights,texture2d<half> imprint,texture2d_array<half> shoals,
#define SHORE_INPUT texture2d<half> tide [[texture(8)]],texture2d<half> shoreMirror [[texture(9)]],texture2d<half> dockLights [[texture(10)]],texture2d<half> imprint [[texture(11)]],texture2d_array<half> shoals [[texture(12)]],
#define SHORE_ARG tide,shoreMirror,dockLights,imprint,shoals,
#else
#define LANES_PARAM
#define LANES_INPUT
#define LANES_ARG
#define SHORE_PARAM
#define SHORE_INPUT
#define SHORE_ARG
#endif
#if defined(VOYAGE97)&&!defined(DUEL_DAMAGE)
#define OMEN_PARAM ,constant Omen& omens
#define OMEN_ARG ,omens
#define OMEN_INPUT ,constant Omen& omens [[buffer(13)]]
#else
#define OMEN_PARAM
#define OMEN_ARG
#define OMEN_INPUT
#endif
#include "foam86.inc"
#ifdef PLAIN_SEA
#include "plainsea.inc"
#endif
// thin：横着隔两点算一点时是一半，细纹照原来的点宽取，不先磨平
template<bool daylight,bool blackout=false> inline half4 waterColor(KIN_PARAM float thin,BED_PARAM82 LANES_PARAM texture3d<half> vapour,texture2d<half> distant74,texture2d<half> wakeSlope,WaterV v,constant Params& p,  texture2d_array<half> w,texture2d<half> noise,texture2d<half> history,texture2d<half> clouds,texture2d<half> mir,depth2d<float> cast,texture2d<half> wake,SHORE_PARAM device const Pose& pose OMEN_PARAM,constant HullRow *flagRows){
#ifdef PLAIN_SEA
 return plainSea<daylight,blackout>(v,p,w,history,wake,clouds,noise);
#endif
 float3 V=normalize(-v.pos3), L=sunDir(p), H=normalize(V+L);
 float2 uv=v.uv;
 float dist=v.pos3.z;
#ifdef VOYAGE97
 float px=max(.081*p.shutter,max(length(thin*dfdx(uv)),length(dfdy(uv))));
#else
 float px=max(length(thin*dfdx(uv)),length(dfdy(uv)));
#endif
 float4 a=float4(w.sample(tile,spectralUV(uv,0,p),0));
#ifdef VOYAGE97
 float4 b=float4(w.sample(aniso,spectralUV(uv,1,p),1,bias(p.shutter*.58)));
#else
 float4 b=float4(w.sample(aniso,uv/sizes[1],1));
#endif
 // At two pixels or less a capillary ripple has no coherent slope.
 // Reject it smoothly; do not spend anisotropic taps at the horizon.
#ifdef VOYAGE97
 float2 fineUV=spectralUV(uv,2,p);
 float2 rippleX69=thin*dfdx(fineUV)*exp2(p.shutter),rippleY69=dfdy(fineUV)*exp2(p.shutter);
#else
 float2 rippleX69=thin*dfdx(uv)/sizes[2],rippleY69=dfdy(uv)/sizes[2];
#endif
 const float high=kin108==6u?1.:aloft(p),close97=1.-high;
 a.xyw*=1.-.88*smooth97(p);      // 长涌从高处看是一排排顺着走的暗条，像刷子刷的：压平，白头留着
 const float caps97=1.-smooth97(p)*(1.-.7*smoothstep(.47,.60,.5f*float(v.weather.y+v.weather.w)));      // 白头本是一格浪重复铺的，从高处看一粒粒排得整整齐齐：越高越稀，只剩几片几片的
 float4 c=0;
#ifdef VOYAGE97
 if(kin108!=6u&&px<1.44) c=float4(w.sample(aniso,fineUV,2,gradient2d(rippleX69,rippleY69)))*(1.-smoothstep(.63,1.44,px));
#else
 if(px<1.44) c=float4(w.sample(aniso,uv/sizes[2],2,gradient2d(rippleX69,rippleY69)))*(1.-smoothstep(.63,1.44,px));
#endif
 // The shortest band runs almost all one way and combs the sea into threads.
 // Cross it with itself, turned aside, so that the ripples break up as chop.
 if(kin108!=6u&&px<1.44){
   constexpr float cs86=.743,sn86=.669,k86=1.31;
#ifdef VOYAGE97
   float2 sea86=seaPoint(uv,p),turn86=k86*float2(cs86*sea86.x-sn86*sea86.y,sn86*sea86.x+cs86*sea86.y)/sizes[2];
#else
   float2 turn86=k86*float2(cs86*uv.x-sn86*uv.y,sn86*uv.x+cs86*uv.y)/sizes[2];
#endif
   float4 d86=float4(w.sample(tile,turn86,2));
   d86.xy=float2(cs86*d86.x+sn86*d86.y,cs86*d86.y-sn86*d86.x);
   c=(.60*c+.66*d86*(1.-smoothstep(.55,1.30,px)))*close97;
 }
 // The oblique wave train crosses the local wind. Bend its phase by
 // the long-wave orbit without rotating the water when the wind veers.
 float2 rippleUV=seaPoint(uv,p)-p.waveOffset.xy+.83*a.xy+.19*b.xy;
 float2 shortUV=float2(rippleUV.x*.6-rippleUV.y*.8,rippleUV.y*.6+rippleUV.x*.8)/6.17;
 float2 gradU=thin*dfdx(shortUV),gradV=dfdy(shortUV);
 // Integrated short-wave normals tend to zero at grazing distances.
 float2 fine=0;
 if(kin108!=6u&&px<.58)fine=close97*float2(w.sample(tile,shortUV,2,gradient2d(1.07*gradU,1.07*gradV)).xy)*(1.-smoothstep(.23,.58,px));
 float2 slope=a.xy+b.xy+c.xy+float2(.6*fine.x+.8*fine.y,.6*fine.y-.8*fine.x)*(.54-.12*p.rough);
 // Transport the two oblique, incommensurate small-scale bands with the swell.
 // Keep the two texture bases stationary through a wind shift. Advect in
 // the water frame, then orient the slope distribution, not the entire sea.
 float2 flow=rippleUV-.81*p.waveOffset.xy;
 float2 wind=float2(.252*flow.x+.197*flow.y,.363*flow.y-.284*flow.x);
 float2 flow2=flow+1.13*p.waveOffset.xy+.13*c.xy;
 float2 wind2=float2(.31*flow2.y-.178*flow2.x,.414*flow2.x+.238*flow2.y);
 float2 capillary=0,criss=0;
 float2 u1=thin*dfdx(wind),v1=dfdy(wind),u2=thin*dfdx(wind2),v2=dfdy(wind2);
 // The two rotated, subpixel noise bands are isotropic. Filter once per
 // band with a common bias while retaining anisotropy on real wave maps.
 // Both capillary terms vanish beyond their pixel footprint.
 // Keep them next to the ships, where they also modulate the wake.
 if(kin108!=6u&&(px<.39 || dist<145.)){
   capillary=float2(noise.sample(tile,wind,gradient2d(.80*u1,.80*v1)).xy)-.5;
   criss=float2(noise.sample(tile,wind2,gradient2d(.80*u2,.80*v2)).yx)-.49;capillary*=close97;criss*=close97;
 }
 float dissolve=smoothstep(.085,.39,px);
 float gust=smoothstep(.29,.68,float(v.weather.x))*saturate(p.breeze.z);
 float slick=smoothstep(.54,.77,float(v.weather.y))*(1.-gust);
 float2 cap=capillary*.145+criss*.138;
 cap=.83*cap+.31*dot(cap,p.breeze.xy)*p.breeze.xy;
 slope+=cap*((1.-dissolve)*min(1.21f,sqrt(p.breeze.z)));
 float steep70=smoothstep(-.17,.31,a.w+.89*b.w);
 slope=mix(a.xy+b.xy,slope,.84+.18*steep70+.19*gust-.26*slick);

#ifdef VOYAGE97
 // Subpixel crests must not flash as the camera crosses several wavelets.
 float blur=smoothstep(.16,2.,p.shutter);
 slope=seaBasis(mix(slope,a.xy+.68*b.xy,.78*blur),p.world.zw);
#endif
 float2 hullUV=(v.pos3.xz-p.focus)/p.scale;
 float4 disturbance=0;
 float2 localGrad=0;
 float2 warp86=0;
 float agitation=0;
 const float extent=max(abs(hullUV.x),abs(hullUV.y));
 const float2 trailUV=onSheet(hullUV,p);const float radius74=max(abs(trailUV.x),abs(trailUV.y));
 if(radius74<93.){
   float fade74=sheetEdge(trailUV);
   disturbance=sampleTrail(wake,trailUV);
   disturbance.xy*=fade74;
   if(abs(disturbance.x)+abs(disturbance.y)+disturbance.z+disturbance.w>.001){
     float4 near86=float4(wakeSlope.sample(lin,trailUV/192.+.5,level(0)));
     localGrad=fade74*near86.xy;warp86=near86.zw;
     agitation=saturate(.28*abs(disturbance.y)+length(localGrad)+disturbance.z+disturbance.w*.62);
     slope+=localGrad*1.16+(criss+capillary)*.48*agitation;
   }
 }
#ifdef VOYAGE97
#ifndef DUEL_DAMAGE
 OmenSea omen={0.,0.,0.,0.,float2(0.),hullUV};
 if(omens.head.x>0.){omen=omenWater(hullUV,omens,noise,px/p.scale);localGrad+=omen.grad;slope=slope*(1.-.35*omen.whole)+omen.grad;agitation=saturate(agitation+.8*omen.foam+.5*omen.gas+.3*length(omen.grad));}
#endif
#endif
 float distant=smoothstep(135.,540.,dist);
 float3 n=normalize(float3(-slope.x,1,-slope.y));
#ifdef VOYAGE97
 float2 broadSlope=seaBasis(a.xy+.8*b.xy,p.world.zw)+localGrad;
 float3 broad=normalize(float3(-broadSlope.x,1,-broadSlope.y));
#else
 float3 broad=normalize(float3(-a.x-b.x*.8-localGrad.x,1,-a.y-b.y*.8-localGrad.y));
#endif
 float3 R=reflect(-V,n);
 float up=saturate(dot(n,V));
 float gl=saturate(dot(V,-L));
#ifdef VOYAGE97
 float height=(v.pos3.y+p.eye)*(1.f-.7f*p.swift);
#else
 float height=v.pos3.y+p.eye;
#endif

 Lighting E={float(v.irradiance.x),float(v.irradiance.y),float(v.irradiance.z)};
 float shipShade=0;
 if(blackout){E.sun=0;E.veil=1;}
 if(kin108!=6u && !blackout && extent<49. && E.sun>.003 && p.overcast<.98){
    float3 rel=(v.pos3-pose.o)/p.scale;
    float weight=close97*.74*(1.-smoothstep(6.,49.,extent));
    float3 penumbra=rel+float3(slope.x,0,slope.y)*min(4.f,extent*.13f);
    float footprint=min(37.f,3.1f+extent*.93f);
    shipShade=weight*E.sun*(1.-visibility(cast,penumbra,L,footprint));
    E.sun-=.94*shipShade;
 }
 float direct=E.sun;
 float clarity59=p.skyTime.y*(1.-p.overcast)*(1.-.78*p.skyTime.z);
 float swell=smoothstep(.15,.82,p.rough);
 #include "sea68.inc"
 // Dark troughs and cold, translucent windward ridges carry the shape of
 // the swell even where the cloud deck completely blocks direct light.
 half stormH=daylight?0.h:half(p.climate.y);
 colH*=1.h-stormH*half3(.266h,.221h,.159h)*(1.h-.62h*glazeH);
 colH+=half3(.019h,.069h,.071h)*(stormH*glazeH*edgeLight);
#ifndef CREST67
#define CREST67 1
#endif
#if CREST67
 // A high point on a long swell is still thick. Transmit light through
 // the compressed lip, below the foam, glitter and reflected hull.
 half pinch67=aH.w+.79h*bH.w+.30h*cH.w;
 half lip67=smoothstep(.01h,.40h,pinch67)*smoothstep(-.14h,1.24h,heightH+.93h*aH.w);
 half wall67=saturate(.22h+1.35h*dot(broadH.xz,VH.xz)+.49h*upWide);
 half window67=(.13h+.87h*swellH)*(1.h-agitationH)*(1.h-distantH)*(1.h-.42h*integratedH);
 half trough67=smoothstep(.06h,1.83h,-heightH-1.26h*pinch67);
 half path67=window67*trough67*(1.h-.74h*reflectionH);
 colH*=1.h-path67*half3(.25h,.20h,.105h);
 half shaft67=directH*(.34h+.96h*glH*glH)*(.47h+1.18h*edgeLight);
 half fill67=ambientH*(.36h+.56h*veilH);
 // Short waves modulate transmission. Their normals already account
 // for the projected pixel footprint.
 half facet67=clamp(1.h+1.78h*(upH-upWide)+.41h*cH.w,.56h,1.46h);
 half scatter67=lip67*window67*(.38h+.78h*wall67)*(1.h-reflectionH)*facet67;
 colH+=scatter67*(half3(.050h,.244h,.186h)*fill67+half3(.115h,.336h,.193h)*shaft67);
#endif
 // Under a lid of cloud the large facets still pick up the lighter skyline.
 half horizonFill=smoothstep(.10h,.75h,1.h-upWide);
 colH+=veilH*half3(.031h,.041h,.045h)*horizonFill*(.55h+.45h*faceSkyH);
 colH*=1.h-veilH*.114h*(1.h-faceSkyH);
 float shore68=shore68H,faceSky=faceSkyH,glaze=glazeH,integrated=integratedH,reflection=reflectionH,storm=stormH;
 float3 sky=float3(skyH),col=float3(colH);
 float warmth=(daylight||blackout)?0.f:p.skyTime.z*(1.-p.overcast);
 col*=.845+.155*E.ambient;
 float spec=0,glow=0;
 if(!blackout && (daylight || p.overcast<.98)){
 float2 specS=n.xz/max(n.y,.12f)-H.xz/max(H.y,.08f);
 float variance=.005*agitation+.00105+.00083*p.rough+.016*smoothstep(.04,.67,px)+.0019*dissolve+.0038*E.veil;
 // Spread unresolved sun flecks in fast foreground ripples. Keep
 // integrated specular energy rather than clipping individual flashes.
 variance+=.00042*smoothstep(.028,.19,length(p.move)*p.scale)*(1.-integrated);
 variance*=.87+.31*gust;
 float r2=dot(specS,specS);
 if(r2<.75){                                          // 再偏的浪面照不到太阳，亮度不到一级，整段不算
 spec=exp(-r2/variance)*.00355/variance;
 spec=1.27*spec/(1.0+.77*spec);
 glow=exp(-r2/(.031+variance))*.185;
 // Redistribute a small share of direct light into a soft silver halo.
 float disk=exp(-r2/(.074+variance));
 glow+=disk*.076*(.48+.52*gl);
 float3 sunshine=mix(float3(1.0,.979,.937),float3(1.214,.876,.629),p.skyTime.z);
 // Restrict bloom without removing isolated glints on small facets.
 float focus59=clarity59*(1.-.7*distant);
 glow*=1.-focus59*.57;
 spec*=1.+focus59*(.22-.54*integrated);
 col+=sunshine*(spec+glow)*direct*(.68+gl*.4);
 }}
 col+=warmth*float3(.158,.074,.031)*direct*(.33+.67*gl);
 // Footprints survive divergent branches. Empty water avoids the expensive lace samples.
 float2 st=(uv-float2(-95,-11)-floor(p.cam/.1875)*.1875)/192;
#ifdef VOYAGE97
 {const float2 lies=uv-p.cam-p.focus;st+=(seaInverse(lies,p.travelStep.zw)-lies+p.travelStep.xy)/192;}      // 那张图隔一张画才算，见 foam120
#endif
 float2 whitecap=0;
 if(kin108!=6u&&all(abs(st-.5)<float2(.465)))whitecap=float2(history.sample(lin,st,level(0)).rg);
 float mem=whitecap.x;
 float foam=mix(mem,max(a.z,b.z*.29)+.32*c.z,max(high,smoothstep(69.,89.,max(abs(st.x-.5),abs(st.y-.5))*192.)))+.12*c.z;
 float compression=a.w+b.w+.45*c.w;
 float breakage=smoothstep(.31,.76,compression);
 // Breaking crests of the open sea: how much froth, not yet what it looks like.
 float active=saturate(foam*2.5+.36*breakage);
 float crest86=0.,lip106=1.;
 {
   float crush68=.79*a.w+b.w+.41*c.w-.17*dot(b.xy,p.windWaves.xy);
   float pack70=saturate(.50+1.76*a.w+.48*height+.63*float(v.banks69.y)*smoothstep(43.,76.,dist));
   float limit68=.155+.212*swell+(.59-pack70)*(.14-.12*swell);
   float lip86=smoothstep(limit68-.05,limit68+.26,crush68);
   // Let only the strong crests turn white, or a gale would lie under snow.
   // In a moderate breeze they come in packs, where a gust has just passed, and
   // each leaves a thin net behind it on the back of the wave.
   float pack106=mix(.42+1.05*gust,1.,swell);
   crest86=mix(.74,.90,swell)*smoothstep(.20,1.06,pack106*(max(mix(1.12,.70,swell)*foam,.80*lip86)+.40*foam*lip86));
   // Solid white only on the lip that is falling now.
   lip106=mix(smoothstep(.22,.85,max(whitecap.y,.9*lip86)),1.,swell);
   crest86*=(.72+.28*lip106)*caps97;
 }
 #include "distance45.inc"
 #include "offshore69.inc"
 if(warmth>.05){
   float shafts=float(v.weather.z);
   float ray=shafts*powr(gl,8.f);
   float scattering=smoothstep(.05,.69,shafts)*powr(gl,6.f);
   float litCloud=mix(.68,1.,smoothstep(.15,.89,shafts));
   col*=mix(litCloud,1.,1.-warmth*.47*(1.-direct));
   col+=warmth*float3(.174,.098,.064)*scattering*smoothstep(40.,142.,dist);
   col+=warmth*float3(.368,.196,.068)*ray*smoothstep(44.,245.,dist);
 }
#if defined(DUEL_DAMAGE)
 // Follow the mirrored ray from this ripple to the flames. Each facet of
 // the sea finds the fire on its own, which breaks the streak by itself.
 if(v.lamp113<51.5h)for(int k=0;k<seats97;k++){
    float4 lamp=p.glint52[k];
    if(lamp.z<.025)break;
    float3 to=float3(lamp.x-hullUV.x,lamp.w+2.6,lamp.y-hullUV.y);
    float far2=dot(to,to);
    if(far2>2600.)continue;
    float along=max(0.,dot(to,R));
    float3 miss=to-R*along;miss.y*=.42;
    float wide=2.1+.10*along,off=dot(miss,miss)/(wide*wide);
    if(off>6. && agitation<.03)continue; // most of the sea sees no fire
    float mirror=exp(-off);
    float bounce=.05+.95*powr(1.-saturate(dot(n,V)),5.);
    float froth85=.02*agitation/(1.+.022*far2);
    col+=ownLight(float3(1.25,.55,.13)*lamp.z*mix(2.4,1.,p.skyTime.y)*(2.6*mirror*bounce+froth85),p);
 }
#endif
#ifdef VOYAGE97
 float crest=saturate(.50+a.w*1.2+b.w*.85+height*.37);
 // kin108：3 远海 4 近岸，没有礁石也没有专属港池 5 近岸，有礁石、没有专属港池 0 全的。海图和船也用这个数，各说各的
 if(kin108==0u && p.chart.w>0. && dist>max(10.f,(18.f-p.chart.y)*p.chart.z)){
    float reach=smoothstep(18.,59.,dist/p.chart.z+p.chart.y)*quayCoverage(v.pos3.xz/p.chart.z+p.chart.xy,p);
    col=mix(col,littoral(col,v.pos3,slope,crest,px,E,p,tide,noise,shoreMirror,dockLights,float(v.coast.y)),reach);
 }
 if(kin108!=3u&&kin108!=6u)col=mix(col,beachWater(px/p.chart.z,col,v.pos3,float(v.coast.z),float(v.beach.x),float(v.beach.y),float2(v.beach.zw),crest,slope,E,p,noise,imprint,shoals),close97);
 if(kin108!=3u&&kin108!=6u)col=mix(col,waterfrontReflection<!daylight>(float(v.quay),col,sky,v.pos3,slope,float(v.beach.x),uv,p,shoreMirror,noise,px,E,float2(v.beach.zw)),close97);
#ifndef DUEL_DAMAGE
 if(kin108!=3u&&high>0.)col=highShore(col,float(v.beach.x),v.pos3,high,E,p,noise);
#endif
#endif
 // Past the near sheet the same froth goes on in the coarse one, under one brush.
 if(radius74>70.){
    float over=smoothstep(70.,91.,radius74);
    disturbance.zw=mix(disturbance.zw,farFroth74(hullUV,p,distant74),over);warp86*=1.-over;
#ifdef VOYAGE97
    constexpr sampler open87(coord::normalized,address::clamp_to_zero,filter::linear);
    disturbance.zw=max(disturbance.zw,float2(lanes87.sample(open87,hullUV/512.+.5,level(0)).xy));
#endif
 }
 // What a breaker leaves behind is a film with the sea showing through, over
 // a cloud of its own bubbles.
#ifdef VOYAGE97
#ifndef DUEL_DAMAGE
 disturbance.zw=max(disturbance.zw,float2(omen.foam,omen.gas));col*=1.-float3(.62,.46,.38)*omen.deep;
#endif
#endif
 float own106=smoothstep(-.05,.12,crest86-disturbance.z);float3 bare106=col;
 disturbance.z=max(disturbance.z,crest86);
 disturbance.w=max(disturbance.w,.62*(1.-swell)*smoothstep(.20,.80,mem)*(1.-distant));
#ifdef VOYAGE97

#ifdef DUEL_DAMAGE
 const float2 lies86=wakePoint(hullUV,p)-warp86;
#else
 const float2 lies86=omen.whole>.02?omen.at:wakePoint(hullUV,p)-warp86;
#endif
 col=foamWater86(col,lies86,disturbance,localGrad+seaBasis(a.xy+b.xy,p.world.zw),noise,px/p.scale,E,p);
#else
 col=foamWater86(col,uv/p.scale-warp86,disturbance,localGrad+a.xy+b.xy,noise,px/p.scale,E,p);
#endif
 col=mix(bare106,col,1.-own106*(1.-lip106)*.58);
 if(kin108!=6u)col=mix(col,hullWater(KIN_ARG float(v.nearest),col,sky,p,pose,v.pos3,noise,mir,cast,slope,E,localGrad,agitation,shipShade,flagRows),close97);
 if(v.turned>.005h){
    float t=float(v.turned);
    float froth=saturate(.55+1.65*capillary.x+.76*criss.y+.24*t);
    col=mix(col,whiteWater(E,faceSky,.76),t*(.21+.60*froth));
 }
 if(!daylight){
#ifdef VOYAGE97
 if(kin108==0u && !daylight && p.chart.w>1.5 && p.skyTime.y<.84 && dist<220.*p.chart.z){
    float2 point=v.pos3.xz/p.chart.z+p.chart.xy;
    float gap=float(v.coast.y);
    if(gap<62. && gap>0.){
       float2 st=point+float2(v.pos3.x*gap/max(1.f,v.pos3.z),gap)+slope*float2(6.3,8.);
       float trail=float(dockLights.sample(lin,(st+float2(256.,-88.))/float2(512,256),level(0)).g);
       float shine=powr(saturate(.54+slope.y*2.13),3.)*exp(-.071*gap);
       col+=float3(.954,.427,.124)*shine*trail*lampsOn(p);
    }
 }
#endif
 col=sceneLight(col,p)+lanternShimmer(v.pos3,pose,slope,p);
 // Preserve the colour of the hidden light source off the broad faces.
 float path=direct*(spec+.54*glow);
 col+=float3(.19,.289,.398)*path*p.skyTime.w*(1.-p.skyTime.y);
 col+=float3(.238,.094,.024)*(1.-up)*warmth*(.3+.7*gl);
 // Low light paths spread with wave roughness. Resolve individual
 // glints nearby and integrate them once the pixel spans many facets.
 float moonPath=(1.-p.skyTime.y)*p.skyTime.w;
 if(!blackout && warmth+moonPath>.001){
    float transverse=V.x*L.z-V.z*L.x;
    float longitudinal=V.y-L.y;
    float spread=.019+.039*p.rough+.099*abs(longitudinal);
    float yawShift=transverse+1.23*max(.087f,V.y)*dot(n.xz,float2(L.z,-L.x));
    float lobe=exp(-yawShift*yawShift/(spread*spread));
    float tilt=longitudinal-.57*dot(n.xz,L.xz);
    float pulse=exp(-tilt*tilt/(.014+.042*integrated));
    float layer=exp(-longitudinal*longitudinal*3.28);
    float flicker=1.+.43*(1.-integrated)*clamp((fine.x+cap.x)*19.,-1.f,1.f);
    float glints=lobe*layer*(.157+.668*pulse+1.58*spec)*(.24+.76*direct)*flicker;
    glints*=smoothstep(0.,.4,-dot(V.xz,L.xz));          // only towards the light: with it behind the eye there is no path to see
    float3 key=warmth*float3(1.68,.933,.325)+moonPath*float3(.613,.778,.922);
    col+=glints*key*(1.-.7*agitation)*(1.-p.overcast);
 }
 col+=float3(.168,.242,.336)*p.climate.w*smoothstep(.13,.64,1.-up);
 }
 col=mix(col,horizonCol,haze*smoothstep(530.,1600.,dist*THIN)+(1.-smoothstep(530.,1600.,dist*THIN))*.87*haze);
 // At subpixel grazing angles the first projected row straddles the
 // horizon. Its extrapolated UV and slope no longer represent a facet.
 float rim59=smoothstep(.0f,2.4f,v.pos.y-p.height*skyline(p));
 col=mix(horizonCol,col,rim59);
 float3 display=shoulder(col);
 // The sky's rain sheets hang on down in front of the far sea. Bring only the
 // heaviest cores forward, so nearer ridges alternately disappear and re-emerge.
 if(storm>.001 && dist>78.){
    float curtain=0.;
    // Each sheet stands on the horizon and is seen whole down its own bearing. Taken along
    // the line of sight instead, a high eye spreads them over the water as black clouds.
    const float2 bearing=normalize(v.pos3.xz);const float lift=clamp(p.eye/14.f,1.f,3.f);      // 眼睛高，同样远的水落在画面更低处，雨幕跟着推远
    float3 rain=rainBand(horizonVeil(p,gl),normalize(float3(bearing.x,max(normalize(v.pos3).y,-.012f),bearing.y)),vapour,p,curtain);
    const float low=float(vapour.sample(tile,float3(bearing.x*2.9,.31,bearing.y*2.9),level(0)).r)-.5;     // 底边高高低低，不是一条齐线
    const float nearer=78.*lift,limit=mix(695.,430.,curtain)*lift*(1.+1.1*low);
    const float fall=saturate((dist-nearer)/(limit-nearer));
    float through=smoothstep(.001,.54,storm)*mix(smoothstep(0.f,1.f,fall),fall*fall*fall,curtain)*(.59+.41*haze);
    display=mix(display,shoulder(rain),through);
 }
#ifdef DUEL_DAMAGE
 #include "immersion82.inc"
#endif
 // Only the sea writes eligibility. The hull footprint and white
 // water retain a sharp core. Keep the far field and horizon at one.
 float open70=0.;
 if(p.surge.y>0.){
    float near70=1.-smoothstep(.64,1.48,dist/max(p.distance,1.f));
    float2 axis70=float2(cos(p.yaw),sin(p.yaw));
    float2 lane70=abs(float2(dot(hullUV,axis70),dot(hullUV,float2(-axis70.y,axis70.x))));
    float hull70=smoothstep(.0,5.,max(lane70.x-20.,lane70.y-5.));
    open70=near70*hull70*(1.-smoothstep(.15,.88,agitation))*(1.-.81*active);
 }
 return half4(half3(display),half(1.-open70));
}
// 水面每个像素只上一次色。网格一格才五个像素宽，直接拿它上色，抗锯齿时同一个像素要被相邻的
// 三角重算一遍半到两遍。所以分三步：waterMesh 把网格上每个点算好；seatF 只记下每个像素落在海面
// 哪一处；waterF 照着那一处上色。主画面里的网格只管把颜色贴上去，遮挡和抗锯齿照旧归它。
kernel void waterMesh(KIN_INPUT constant Params& p [[buffer(0)]],device const Pose& lead [[buffer(1)]],device const Pose* wings [[buffer(2)]],device float4* place [[buffer(3)]],
#if defined(VOYAGE97)&&!defined(DUEL_DAMAGE)
 constant Omen& omens [[buffer(13)]],
#endif
 texture2d_array<half> dis [[texture(0)]],texture2d<half> light [[texture(1)]],texture2d<half> noise [[texture(2)]],texture2d<half> air [[texture(3)]],texture2d<half> wake [[texture(4)]],texture2d_array<half> w69 [[texture(5)]],
#ifdef VOYAGE97
 texture2d<half> tide [[texture(6)]],texture2d<half> planet [[texture(7)]],texture2d<half> localShore [[texture(8)]],depth2d<float> sunDepth [[texture(9)]],texture2d<half> types [[texture(12)]],
#endif
 texture2d_array<half,access::write> out [[texture(10)]],uint2 q [[thread_position_in_grid]]){
 const uint i=q.y*(p.nx+1)+q.x;
 WaterV v=waterPoint(i,p,
#if defined(VOYAGE97)&&!defined(DUEL_DAMAGE)
  omens,
#endif
  lead,wings,KIN_ARG dis,light,noise,air,wake,w69
#ifdef VOYAGE97
  ,tide,sunDepth,planet,localShore,types
#endif
  );
 place[i]=v.pos;
 const float2 flat=v.uv-p.cam;
 out.write(half4(half3(v.pos3-float3(flat.x,-p.eye,flat.y)),v.turned),q,0);
 out.write(v.irradiance,q,1);out.write(v.weather,q,2);
 out.write(half4(v.basin61,v.nearest),q,3);
#ifdef VOYAGE97
 out.write(half4(v.banks69,v.lamp113,v.coast.x),q,4);
 out.write(v.beach,q,5);
 half quay=0.h;const float weight=p.quayMirror-floor(p.quayMirror*.5)*2.;
 if(kin108!=3u&&weight>.001&&v.beach.x<52.h)quay=half(quayContact(toEye((v.pos3.xz-p.focus)/p.chart.z,p),p));
 out.write(half4(v.coast.yz,quay,0.h),q,6);
#else
 out.write(half4(v.banks69,v.lamp113,0.h),q,4);
#endif
}
struct SeatV{float4 pos [[position]];float2 flat;};
vertex SeatV waterV(uint i [[vertex_id]],constant Params& p [[buffer(0)]],device const float4* place [[buffer(3)]]){
 return {place[i],waterFlat(float2(i%(p.nx+1),i/(p.nx+1))/float2(p.nx,p.ny),p)};
}
// 记的是在网格上的哪儿，横竖各 16 位，0 是没有海水。记海面坐标要 8 字节一点，手机上一张 17 MB，写一遍再读两三遍，是水面这几道里最大的一笔内存来回。
// 竖着先开方：越靠天边一格盖的海面越长，要记得越细
ushort2 seatPack(float2 flat,constant Params& p){
 const float down=p.eye*focal/flat.y,across=flat.x*focal/flat.y;
 const float2 grid=saturate(float2(across/(mix(1.14,1.39,p.orbit.w)*p.width/p.height)+.5,(down-.00023)/waterSpan(p)));
 return ushort2(1.+rint(float2(grid.x,sqrt(grid.y))*65534.));
}
float2 seatOpen(ushort2 q,constant Params& p){
 if(!q.y)return 0.;const float2 g=(float2(q)-1.)/65534.;return waterFlat(float2(g.x,g.y*g.y),p);
}
fragment ushort2 seatF(SeatV v [[stage_in]],constant Params& p [[buffer(0)]]){return seatPack(v.flat,p);}
// 没有海水的像素照平海面补一处，免得旁边的像素求变化率时算出坏数
float2 seatAt(texture2d<ushort> seat,float2 pos,constant Params& p){
 const float2 flat=seatOpen(seat.read(uint2(pos)).xy,p);if(flat.y>0.)return flat;
 const float z=p.eye*focal/max(.00023f,pos.y/p.height-skyline(p));return float2((pos.x/p.width-.5)*p.width/p.height/focal*z,z);
}
WaterV waterSeat(float4 pos,float2 flat,constant Params& p,texture2d_array<half> mesh){
 // 从海面上那一处倒回网格上的格子
 const float down=p.eye*focal/flat.y,across=flat.x*focal/flat.y;
 const float2 grid=float2(across/(mix(1.14,1.39,p.orbit.w)*p.width/p.height)+.5,(down-.00023)/waterSpan(p));
 const float2 st=(grid*float2(p.nx,p.ny)+.5)/float2(p.nx+1,p.ny+1);
 const half4 a=mesh.sample(lin,st,0,level(0)),b=mesh.sample(lin,st,1,level(0)),c=mesh.sample(lin,st,2,level(0)),d=mesh.sample(lin,st,3,level(0)),e=mesh.sample(lin,st,4,level(0));
 WaterV v;v.pos=pos;v.pos3=float3(flat.x,-p.eye,flat.y)+float3(a.xyz);v.uv=flat+p.cam;
 v.irradiance=b;v.weather=c;v.turned=a.w;v.nearest=d.w;v.lamp113=e.z;v.basin61=d.xyz;v.banks69=e.xy;
#ifdef VOYAGE97
 v.coast=half3(e.w,256.h,1.h);v.beach=half4(64.h,0.h,0.h,0.h);v.quay=0.h;
 if(kin108!=3u){v.beach=mesh.sample(lin,st,5,level(0));const half4 shore=mesh.sample(lin,st,6,level(0));v.coast.yz=shore.xy;v.quay=shore.z;}
#endif
 return v;
}
// 上色按 16 像素见方一块一块来。主画面里真露出水的块，pasteNoteF 会记上是第几回；之后只画
// 最近一回露过水的块和它的八个邻居。被船、岸、城挡住的不算
// 远处的水横着只算一半的点：斜着看过去波纹全是横条，横向本来就没有细节。算好的挤在底图左半边，贴的时候再拉开。ask.x 高 16 位：到第几行块为止
// “老电脑”那档竖着也只算一半（ask.y 的第 16 位）：四个点算一个，挤在左上那四分之一里
// 手机没有那一档，编的时候带 PHONE_SEA，这几样整个不在里头（app/ios/build.py、port/gpu/all.sh）
#ifdef PHONE_SEA
#define QUARTER(...)
#define WASH_ROW in.pos.yzw
struct WashV{float4 pos [[position]];float wide [[flat]];};
#else
#define QUARTER(...) __VA_ARGS__
#define WASH_ROW in.pos.y*in.high+.5*(in.high-1.),in.pos.zw
struct WashV{float4 pos [[position]];float wide [[flat]];float high [[flat]];};
#endif
constant int washSide=16;      // 和 sea_draw.mm 里 ask97 的 16 是同一个数
vertex WashV washV(uint i [[vertex_id]],uint b [[instance_id]],constant Params& p [[buffer(0)]],constant uint4& ask [[buffer(4)]],device const uint* shown [[buffer(5)]]){
 const int wide=int(ask.x&65535u);const int2 at=int2(int(b)%wide,int(b)/wide),size=int2(wide,int(ask.y QUARTER(&65535u)));
 bool need=ask.w>0u&&(at.y+1)*washSide>=int(ask.w);
 if(!ask.w)for(int y=max(0,at.y-1);y<=min(size.y-1,at.y+1);y++)for(int x=max(0,at.x-1);x<=min(size.x-1,at.x+1);x++)need=need||shown[y*wide+x]==ask.z;
 if(!need)return {float4(0.,0.,-1.,1.),1. QUARTER(,1.)};
 const float broad=at.y<int(ask.x>>16)?2.:1. QUARTER(,high=ask.y>>16&1u?broad:1.);
 const float2 q=float2(at+int2(i&1,i>>1))*float(washSide)/float2(p.width*broad,p.height QUARTER(*high));
 return {float4(q.x*2.-1.,1.-q.y*2.,0.,1.),broad QUARTER(,high)};
}
// Let Metal drop night, shaft, rain, lightning and gale work in full daylight.
#define WATER_INPUT KIN_INPUT BED_INPUT82 LANES_INPUT texture3d<half> vapour [[texture(15)]],texture2d<half> distant74 [[texture(13)]],texture2d<half> wakeSlope [[texture(7)]],WashV in [[stage_in]],texture2d<ushort> seat [[texture(16)]],texture2d_array<half> mesh [[texture(17)]],constant Params& p [[buffer(0)]],constant HullRow *flagRows [[buffer(12)]],  texture2d_array<half> w [[texture(0)]],texture2d<half> noise [[texture(1)]],texture2d<half> history [[texture(2)]],texture2d<half> clouds [[texture(3)]],texture2d<half> mir [[texture(4)]],depth2d<float> cast [[texture(5)]],texture2d<half> wake [[texture(6)]],SHORE_INPUT device const Pose& pose [[buffer(1)]] OMEN_INPUT
#define WATER_ARGS KIN_ARG 1.f/in.wide,BED_ARG82 LANES_ARG vapour,distant74,wakeSlope,waterSeat(spot,flat,p,mesh),p,w,noise,history,clouds,mir,cast,wake,SHORE_ARG pose OMEN_ARG,flagRows
#define WATER_SEAT const float4 spot=float4(in.pos.x*in.wide+.5*(in.wide-1.),WASH_ROW);const float2 flat=seatAt(seat,spot.xy,p);
fragment half4 waterF(WATER_INPUT){WATER_SEAT return waterColor<false>(WATER_ARGS);}
fragment half4 daylightF(WATER_INPUT){WATER_SEAT return waterColor<true>(WATER_ARGS);}
fragment half4 squallF(WATER_INPUT){WATER_SEAT return waterColor<false,true>(WATER_ARGS);}
#undef WATER_SEAT
#undef WATER_ARGS
#undef WATER_INPUT
// 贴色。浪尖的边上，像素正中那一处未必是自己：从四邻里找和自己同在一处的那个颜色
half4 paste(SeatV v,texture2d<ushort> seat,texture2d<half> tint,uint broad QUARTER(,bool quarter),constant Params& p){
 const int2 at=int2(v.pos.xy);
 float2 here=seatOpen(seat.read(uint2(at)).xy,p);
 float miss=here.y>0.?abs(here.y/v.flat.y-1.):9.;int2 best=at;
 if(miss>.02){
   const int2 top=int2(seat.get_width(),seat.get_height())-1;
   for(int k=0;k<4;k++){
     const int2 q=clamp(at+int2(k<2?2*k-1:0,k<2?0:2*k-5),int2(0),top);
     here=seatOpen(seat.read(uint2(q)).xy,p);const float m=here.y>0.?abs(here.y/v.flat.y-1.):9.;
     if(m<miss*.7){miss=m;best=q;}
   }
 }
 if(best.y>=int(broad)*washSide)return half4(tint.read(uint2(best)).rgb,1.h);

#ifndef PHONE_SEA
 if(quarter){                                               // 第 (i,j) 点算的是第 (2i+1,2j+1) 个像素：四邻里和自己同在一处水面的拉平
   const int2 lo=max((best+1)/2-1,int2(0)),hi=min(best/2,int2(int(seat.get_width())/2,int(broad)*washSide/2)-1);float3 sum=0.;float all=0.;
   for(int k=0;k<4;k++){const int2 c=int2(k&1?hi.x:lo.x,k&2?hi.y:lo.y);const float off=abs(seatOpen(seat.read(uint2(2*c+1)).xy,p).y/v.flat.y-1.),w=off<.02?1.:1e-3/(off+.1);sum+=w*float3(tint.read(uint2(c)).rgb);all+=w;}
   return half4(half3(sum/all),1.h);
 }
#endif
 // 远处那几行横着只有一半的点：第 i 点算的是第 2i+1 个像素，两点之间拉直。浪脊边上两点可能一前一后两层水，只取和自己同在一处的
 if(best.x&1)return half4(tint.read(uint2(best.x>>1,best.y)).rgb,1.h);
 const int most=int(seat.get_width())/2-1,i=max(0,(best.x>>1)-1),j=min(best.x>>1,most);
 const float a=abs(seatOpen(seat.read(uint2(2*i+1,best.y)).xy,p).y/v.flat.y-1.),b=abs(seatOpen(seat.read(uint2(2*j+1,best.y)).xy,p).y/v.flat.y-1.);
 const half w=a<.02&&b<.02?.5h:a<b?0.h:1.h;
 return half4(mix(tint.read(uint2(i,best.y)).rgb,tint.read(uint2(j,best.y)).rgb,w),1.h);
}
[[early_fragment_tests]] fragment half4 pasteF(SeatV v [[stage_in]],constant Params& p [[buffer(0)]],constant uint4& ask [[buffer(4)]],texture2d<ushort> seat [[texture(0)]],texture2d<half> tint [[texture(1)]]){return paste(v,seat,tint,ask.x>>16 QUARTER(,ask.y>>16&1u),p);}
// 贴色，顺手记下露出水的块。带着写内存的活显卡就不肯先挑掉盖住的，慢半毫秒，所以不是格格都记
[[early_fragment_tests]] fragment half4 pasteNoteF(SeatV v [[stage_in]],constant Params& p [[buffer(0)]],constant uint4& ask [[buffer(4)]],device uint* shown [[buffer(5)]],texture2d<ushort> seat [[texture(0)]],texture2d<half> tint [[texture(1)]]){
 const int2 at=int2(v.pos.xy);shown[at.y/washSide*int(ask.x&65535u)+at.x/washSide]=ask.z;return paste(v,seat,tint,ask.x>>16 QUARTER(,ask.y>>16&1u),p);
}
#include "whitecaps77.inc"
#include "atom71.inc"
fragment half4 sprayF(PuffV in [[stage_in]],texture2d<half> noise [[texture(0)]]){
 if(in.offset.y>5.5)return beads71(in,noise);
 float2 n=float2(noise.sample(tile,in.uv*.109+in.offset).xy);
 float radial=saturate(1-dot(in.uv,in.uv));
 float billow=smoothstep(.28,.67,n.x+.46*(n.y-.5));
 float alpha=in.alpha*radial*billow;
 if(in.offset.x>1.8){
    // A tenuous jet with a bright core and separated beads. Screen-space
    // filtering keeps the narrow threads from turning into dotted lines.
    float t=in.uv.y;
    float d=abs(in.uv.x+.18*t*t-.19*(n.x-.5));
    float core=1.-smoothstep(.06,.39+min(.47f,.42*fwidth(d)),d);
    float bead=smoothstep(.24,.68,n.g+.28*cos(10.*t+in.offset.y*17.));
    alpha=in.alpha*radial*(.31*billow+.74*core*(.56+.58*bead));
 }
 if(in.alpha<0.){
    // The soft cloud uses a second octave and a feathered perimeter.
    // A curl in the existing two-octave coverage cuts thin gaps into
    // the wind-borne edge. No extra sample or additional draw.
    float2 curl65=(n.yx-.5)*saturate(in.offset.y-2.);
    float2 detail=float2(noise.sample(tile,in.uv*.27+in.offset.yx+.16*curl65).xy);
    float rift=smoothstep(.28,.56,n.y+.48*(detail.x-.5)+.53*(detail.y-.5));
    float tear65=smoothstep(.31,.72,detail.y+.67*curl65.x+.36*(n.x-.5));
    rift*=mix(1.,.24+1.31*tear65,saturate(in.offset.y-2.));
    alpha=-in.alpha*radial*radial*rift*(.18+.42*billow+.59*detail.x);
 }
 return half4(in.tint,half(alpha));
}
bool fan(uint id){return id<4096 && (((id&15)>=2 && (id&15)<4) || ((id&31)>=16 && (id&31)<18));}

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
#ifdef VOYAGE97
 // The drops hang in the air, not before the lens: a square of them round a point
 // ahead, squared to the compass, so a turning head sweeps across them.
 float2 travel=p.waveOffset.zw*(.58/.195)-p.roam+airRay(p.focus,p),ahead=airRay(float2(0.,41.),p);
 float3 pos;pos.y=fract(seed.y-p.t*(23.+7.*g)/box.y)*box.y-26.;
 float2 out=fract(seed.xz+(travel-ahead)/88.)*88.-44.;
 pos.xz=seaBasis(out+ahead,p.world.zw);
 float rim=1.-smoothstep(34.,44.,max(abs(out.x),abs(out.y)));
#else
 float2 travel=p.waveOffset.zw*(.58/.195)-p.cam;
 float3 pos=fract(seed+float3(travel.x,-p.t*(23.+7.*g),travel.y)/box)*box+float3(-44,-26,10);const float rim=1.;
#endif
 float2 uv=float2((corner&1u)?1.:-1.,(corner&2u)?1.:-1.);
 float2 course=p.dt>.00001?p.move*(.82*p.scale/p.dt):p.speed*p.scale*float2(cos(p.yaw),sin(p.yaw));
 float2 air=(p.windSea.xy-p.windSea.zw)*.58-course;
 float fall=-.82*(23.+7.*g);
 pos+=float3(air.x,fall,air.y)*(.014+.012*g)*uv.y;
 float fade=rim*smoothstep(11.,20.,pos.z)*(1.-smoothstep(51.,71.,pos.z))*(1.-smoothstep(22.,26.,abs(pos.y)));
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

#include "fleck.inc"
// Reduce wet power alone. The following frame never waits for this sample.
kernel void oarMeasure(constant Params& p [[buffer(0)]],device const Bone *b [[buffer(2)]],constant int &boat [[buffer(5)]],device float4* out [[buffer(6)]]){
 float2 force=0.;
 uint n=rowCount(p.hull);
 for(uint i=0;i<2*n;i++)force[i/n]+=b[16*i+15].y.z;
 out[boat+1]=float4(force/(float(n)*.32),0.,0.);
}

#include "crownsC.inc"
#include "spars107.metal.inc"
#if defined(DUEL_DAMAGE)
#include "smog84.metal.inc"
#endif
#include "engagement50.inc"

#if defined(DUEL_DAMAGE)
#include "flotsam52.inc"
#include "entry81.metal.inc"
#include "beast.metal.inc"
#include "mast52.inc"
#include "combustion53.inc"
#include "fire85.metal.inc"
#include "touch88.metal.inc"
#include "sink85.metal.inc"
#include "marks111.metal.inc"
#include "brawl114.metal.inc"
#include "tally115.metal.inc"
#endif
#include "surf86.metal.inc"
#include "clearance34.inc"
#ifdef VOYAGE97
#include "scale.metal.inc"
#endif

#if defined(VOYAGE97)&&!defined(DUEL_DAMAGE)
#include "level52.metal.inc"
#include "beast.metal.inc"         // 白鲸的皮，航行里也要
#include "omen.metal.inc"
#endif
#ifdef VOYAGE97
#include "slipway.inc"
#endif
#ifdef FORGE_SHIP
#include "forge/ship.metal.inc"     // 玩家捏的船
#endif
