// Volumetric battle smoke. Lumps are scattered into a water-fixed grid,
// lit once per cell, and marched at reduced resolution. The full-resolution
// pass only joins the result to the scene along depth edges.
struct Lump84 {float4 at,mix;};             // xyz radius, strength seed kind 活到几成
struct Haze84 {
 float4 origin,extent;                       // grid corner + cell, box size + time
 float4 drift,shape;                         // wind drift + light count, low size + lumps
 float4 lane;                                // unit wind, soot drift
 float4 lay;                                 // 花纹不跟镜头转：转了多少（cos、sin）、挪了多少，见 turn116.inc。记的是撒格子那一刻的
 float4 turn;                                // 撒完以后镜头又转了：画面上一点先转（cos、sin）再挪，就到了格子里。刚撒的那张不转不挪
 uint4 cells;                                // 烟占了多少格；w 是格子眼下开了多大（x、y、z 各十位），跟着烟长，见 roomSmog84
 float4 lamp[32];                            // xyz, power
};
inline float2 still116(float2 v,constant Haze84& g){return float2(g.lay.x*v.x+g.lay.y*v.y,g.lay.x*v.y-g.lay.y*v.x);}
inline float3 along84(float3 v,constant Haze84& g){return float3(g.turn.x*v.x-g.turn.y*v.z,v.y,g.turn.y*v.x+g.turn.x*v.z);}      // 方向：画面 → 格子
inline float3 within84(float3 at,constant Haze84& g){return along84(at,g)+float3(g.turn.z,0,g.turn.w)-g.origin.xyz;}              // 位置：画面 → 格子
inline uint3 grid84(constant Haze84& g){return uint3(g.cells.w&1023u,g.cells.w>>10&1023u,g.cells.w>>20);}
constexpr sampler fog84(coord::normalized,address::clamp_to_zero,filter::linear);
constexpr sampler wrap84(coord::normalized,address::repeat,filter::linear);
inline uint slot84(uint3 c,constant Haze84& g){const uint3 n=grid84(g);return c.x+n.x*(c.y+n.y*c.z);}
kernel void scatter84(constant Haze84& g [[buffer(0)]],constant Lump84* lumps [[buffer(1)]],
 device atomic_uint* bank [[buffer(2)]],texture3d<half> field [[texture(0)]],uint3 id [[thread_position_in_grid]]){
 // Every lump fits an eight-cell stencil.
 constant Lump84& j=lumps[id.z/8u];
 float h=g.origin.w;
 float3 mid=(j.at.xyz-g.origin.xyz)/h;
 // 炮口刚喷的一小团比格子还小，撑到格子装得下才是圆的；撑大多少就摊薄多少，不然浓成一块方饼。黑烟出来就大，不管它
 float real=j.at.w/h,r=max(j.mix.z==1.?1.05:1.35,real);
 if(j.mix.z==1.)r=min(r*(1.+.55*j.mix.w),max(r,3.9f));      // 黑烟越老，顺风扯得越长、横里越细
 int3 c=int3(floor(mid-r))+int3(int2(id.xy),int(id.z%8u));
 if(any(c<0)||any(c>=int3(g.cells.xyz)))return;
 float3 d=(float3(c)+.5-mid)/r;
 // Wind draws soot out into long strands; everything else stays round.
 // A strand is never made finer than the grid can hold.
 if(j.mix.z==1.){float thin=clamp(r/1.25,1.,1.65+1.75*j.mix.w),along=dot(d.xz,g.lane.xy);d=float3((d.xz-g.lane.xy*along)*thin,d.y*thin).xzy+float3(g.lane.x,0,g.lane.y)*along;}
 float d2=dot(d,d);
 if(d2>=1.)return;
 // Dent the ball with noise that travels with it, never two alike.
 d.xz=still116(d.xz,g);float2 n=float2(field.sample(wrap84,d*.21+j.mix.y*float3(1.7,2.9,4.3),level(0)).xy)-.5;
 float w=saturate(1.-d2*(1.12+2.7*n.x));
 float mass=j.mix.x*w*w*max(0.,1.+2.3*n.y);
 if(j.mix.z!=1.&&real<r)mass*=(real/r)*(real/r);
 uint q=uint(clamp(mass,0.,12.)*1024.);
 if(!q)return;
 uint kind=uint(j.mix.z);
 atomic_fetch_add_explicit(&bank[2u*slot84(uint3(c),g)+(kind>>1)],q<<(16u*(kind&1u)),memory_order_relaxed);
}
// Reading the bank also wipes it for the next frame.
kernel void gather84(constant Haze84& g [[buffer(0)]],device uint2* bank [[buffer(2)]],
 texture3d<half,access::write> out [[texture(1)]],uint3 c [[thread_position_in_grid]]){
 if(any(c>=g.cells.xyz)){out.write(half4(0),c);return;}      // 烟缩小以后，紧挨着的一圈还留着前几格的旧数，边上采样会带出来，凭空闪一团烟
 uint k=slot84(c,g);uint2 v=bank[k];
 if(v.x|v.y)bank[k]=0;
 float4 m=float4(v.x&65535u,v.x>>16,v.y&65535u,v.y>>16)/1024.;
 float3 edge=min(float3(c),float3(g.cells.xyz-1u-c));
 m*=saturate(edge.x*.4)*saturate(edge.z*.4)*saturate(float(g.cells.y-1u-c.y)*.4);
 out.write(half4(m),c);
}
inline float optical84(float4 m){return dot(m,float4(.62,.66,.60,.40));}
kernel void illume84(constant Haze84& g [[buffer(0)]],constant Params& p [[buffer(1)]],
 texture3d<half> smoke [[texture(0)]],texture3d<half,access::write> out [[texture(1)]],texture3d<half> coarse [[texture(2)]],uint3 c [[thread_position_in_grid]]){
 float h=g.origin.w;
 float3 at=(float3(c)+.5)*2.*h;
 float3 inv=1./(float3(grid84(g))*h),L=sunDir(p);
 float depth=0.,t=.55*h,step=1.05*h;
 for(int i=0;i<9;i++){
    float3 q=at+L*t;
    if(any(q>g.extent.xyz))break;
    depth+=step*optical84(float4(smoke.sample(fog84,q*inv,level(0))));
    t+=step;step*=1.34;
 }
 // Two scales of extinction stand in for light scattered many times.
 float sun=.72*exp(-.62*depth)+.28*exp(-.13*depth);
 // Clear air only carries the shade that falls on the sea.
 if(any(2u*c>=g.cells.xyz)||coarse.read(c/2u).x<=0.h){out.write(half4(half(sun),1.h,0.h,half(exp(-.5*depth))),c);return;}
 float above=0.;
 {float3 q=at+float3(.7,1.5,.4);if(all(q<g.extent.xyz))above+=1.6*optical84(float4(smoke.sample(fog84,q*inv,level(0))));}      // 往上探四格多，探出烟外就是空的，不许读
 {float3 q=at+float3(-1.4,3.9,-.9);if(all(q<g.extent.xyz)&&all(q>0.))above+=2.9*optical84(float4(smoke.sample(fog84,q*inv,level(0))));}
 float glow=0.;
 for(int i=0;i<int(g.drift.w);i++){
    float3 d=at+g.origin.xyz-g.lamp[i].xyz;
    float r2=dot(d,d);
    // Fire heats what is above it more than what is beside it.
    glow+=g.lamp[i].w/(1.+.36*r2+.018*r2*r2*(d.y>0.?.25:1.));
 }
 out.write(half4(half(sun),half(exp(-.34*above)),half(glow),half(exp(-.5*depth))),c);
}
// The thickest smoke in and next to each block of eight cells, so that the
// march can cross clear air in one stride.
kernel void sparse108(constant Haze84& g [[buffer(0)]],texture3d<half> smoke [[texture(0)]],texture3d<half,access::write> out [[texture(1)]],uint3 c [[thread_position_in_grid]]){
 int3 b=int3(c)*4;half m=0;
 for(int z=-1;z<5;z++)for(int y=-1;y<5;y++)for(int x=-1;x<5;x++){
   int3 k=b+int3(x,y,z);
   if(all(k>=0)&&all(k<int3(grid84(g))))m=max(m,dot(smoke.read(uint3(k)),half4(.62h,.66h,.60h,.40h)));
 }
 out.write(half4(m),c);
}
struct March84 {float4 pos [[position]];float2 ndc;};
vertex March84 marchV84(uint v [[vertex_id]]){
 float2 q=float2((v<<1)&2,v&2)*2.-1.;
 return {float4(q,0,1),q};
}
inline float3 sight84(float2 ndc,constant Params& p){
 return float3(ndc.x*p.width/p.height,ndc.y-1.+2.*skyline(p),2.*focal)/(2.*focal);
}
inline float metres84(float d){return d>=.999999?1.e5:10./(1.-d);}
// 小画一点顶好几个像素，正好踩在一根绳子上，就会以为整点都被挡住，火和烟给挖掉一块。看五处取最远的：细东西骗不了它，盖回去时再单给绳子留影
inline float limit84(depth2d<float> scene,uint2 px,uint tread){
 const int2 last=int2(scene.get_width(),scene.get_height())-1,mid=int2(px*tread+tread/2u);const int r=int(tread+1u)/2;float far=0.;
 for(int i=0;i<5;i++)far=max(far,scene.read(uint2(clamp(mid+(i==0?int2(0):i<3?int2((i*2-3)*r,0):int2(0,(i*2-7)*r)),int2(0),last))));
 return metres84(far);
}
struct Slab84 {half4 colour [[color(0)]];float range [[color(1)]];};
// 烟投在海面和甲板上的影子。跟着烟在小画里算，盖回时就不用整张画面一点一点去查烟格子
inline float cast84(float2 ndc,float z,constant Haze84& g,constant Params& p,texture3d<half> lit){
 if(z>=9.e4||g.extent.x<=0.)return 0.;
 float3 at=within84(float3((p.track-p.focus/p.scale).x,p.eye/p.scale,(p.track-p.focus/p.scale).y)+sight84(ndc,p)*z/p.scale,g);
 // Slide shade that falls outside the box back along the sun ray.
 float3 L=along84(sunDir(p),g);
 if(at.y<1.)at+=L*((1.-at.y)/L.y);
 float3 lo=saturate(at/1.8)*saturate((g.extent.xyz-at)/1.8);
 float inside=lo.x*lo.y*lo.z;
 return inside>0.?inside*(1.-float(lit.sample(fog84,at/(float3(grid84(g))*g.origin.w),level(0)).w))*(1.-p.overcast)*.46:0.;
}
inline Slab84 smoke84(March84 in,constant Haze84& g,constant Params& p,float limit,texture3d<half> smoke,texture3d<half> lit,
 texture3d<half> field,texture2d<half> light,texture3d<half> coarse){
 uint2 px=uint2(in.pos.xy);
 Slab84 o={half4(0),limit};
 float3 ray=sight84(in.ndc,p);
 float3 from=within84(float3((p.track-p.focus/p.scale).x,p.eye/p.scale,(p.track-p.focus/p.scale).y),g);
 float3 dir=along84(ray,g)/p.scale;
 float3 a=-from/dir,b=(g.extent.xyz-from)/dir;
 float3 lo=min(a,b),hi=max(a,b);
 float z0=max(10.,max(lo.x,max(lo.y,lo.z))),z1=min(limit,min(hi.x,min(hi.y,hi.z)));
 if(z1<=z0)return o;
 float unit=length(dir),span=(z1-z0)*unit;
 // Stride through clear air, take fine steps inside the smoke. The length of
 // a step belongs to the ships, however much sea the battle covers.
 float ds=max(1.6,span/110.),dz=ds/unit;
 const float fine=ds,brisk=dz;
 // Interleaved gradient noise: neighbours start at different depths and
 // the join pass averages them, which hides the slicing.
 float jitter=fract(52.9829189*fract(dot(float2(px),float2(.06711056,.00583715))));
 float3 inv=1./(float3(grid84(g))*g.origin.w);
 float3 V=normalize(ray),L=sunDir(p);
 Lighting E=incidentAt(light,ray*mix(z0,z1,.5),p);
 float mu=dot(V,L);
 float phase=.80+.55*pow(saturate(.5+.5*mu),5.);
 float3 sunny=float3(1.,.972,.905)*(.30+.66*E.sun)*phase;
 float3 sky=mix(float3(.50,.60,.70),float3(.56,.61,.66),E.veil)*(.52+.42*E.ambient);
 float3 sum=0.;float T=1.;
 float time=g.extent.w;
 float z=z0+dz*jitter;int near=0; // fine steps left after the last wisp
 for(int i=0;i<150&&z<z1;i++){
    float3 q=from+dir*z;
    // Far off, a step is so few pixels that a longer one shows no slices.
    float pace=clamp(z*unit*.0067,1.,1.8);dz=brisk*pace;ds=fine*pace;
    const float stride=2.*dz;
    if(near<=0){
      float block=4.*g.origin.w;int3 room=clamp(int3(q/block),int3(0),int3(grid84(g))/4-1);
      if(coarse.read(uint3(room)).x<.0115h){
        float3 out=((float3(room)+step(0.,dir))*block-q)/dir;
        int skip=max(1,int(ceil(min(out.x,min(out.y,out.z))/stride)));
        z+=float(skip)*stride;i+=skip-1;continue;
      }
    }
    float4 m=float4(smoke.sample(fog84,q*inv,level(0)));
    float thick=optical84(m);
    if(thick<.012){z+=near>0?dz:stride;near--;continue;}
    if(near<=0&&i){near=4;z-=dz;continue;}
    near=4;z+=dz;
    float3 lie=q+g.origin.xyz;lie.xz=still116(lie.xz-g.lay.zw,g);float3 w=lie-float3(g.drift.x,g.drift.y,g.drift.z);
    // Soot runs with the wind, so its grain does too, drawn out along it.
    bool soot=m.y>.5*dot(m,1.);
    if(soot){
       const float2 lane=still116(g.lane.xy,g);w=lie-float3(g.lane.z,1.6*time,g.lane.w);
       w.xz-=.74*lane*dot(w.xz,lane);
    }
    float2 n1=float2(field.sample(wrap84,w*.047+float3(0,-.012*time,0),level(0)).xy);
    float2 n2=float2(field.sample(wrap84,w*.128+float3(.37,-.031*time,.11)+.05*n1.y,level(0)).xy);
    // The finest grain costs as much as the rest of the step. Wisps too thin,
    // or too far behind others, to show it take its mean.
    float n3=.5;
    if(T*thick>(soot?.022:.06))n3=float(field.sample(wrap84,w*(soot?.21:.31)+float3(.61,-.05*time,.29)+.07*n2.y,level(0)).x);
    float grain=.38*n1.x+.18*n1.y+.22*n2.x+.10*n2.y+.12*n3;
    // 黑烟越薄越用细花纹撕：粗花纹比一团烟还大，刻不进去，剩下的就是一颗颗圆团。也别细过一步（1.6 米），不然走步的错位露成小方格
    if(soot)grain=mix(grain,.16*n1.x+.08*n1.y+.28*n2.x+.16*n2.y+.32*n3,.85*(1.-smoothstep(.10,.60,thick)));
    // Erode the thin rim hard and leave the packed core whole.
    float cut=smoothstep(.37,.58,grain+.21*saturate(thick*.92)-.05);
    // Burning timber: torn strands with clear air between, never a solid wall.
    // 先破后没：越薄，底下垫的那层越少，只剩一绺一绺的，绺子之间透天
    if(soot){const float body=smoothstep(.02,.40,thick);cut=.12*body+(1.-.12*body)*smoothstep(.43-.07*body,.64,grain+.10*saturate(thick)-.02);}
    float d=thick*cut*1.55;
    if(d<.006)continue;
    float4 e=float4(lit.sample(fog84,q*inv,level(0)));
    float total=max(1.e-4,dot(m,1.));
    float3 dye=(m.x*float3(.93,.915,.885)+m.y*mix(float3(.41,.375,.345),float3(.23,.205,.185),saturate(d*.9))+m.z*float3(.60,.485,.355)+m.w*float3(.93,.965,1.))/total;
    float crease=.56+.86*saturate((grain-.34)*2.6);
    float3 c=dye*(sunny*e.x+sky*(.30+.70*e.y))*crease;
    float ember=e.z*(.55+.9*n2.x)*mix(2.6,1.,p.skyTime.y);
    c+=ownLight((dye*.75+.07)*mix(float3(1.9,.74,.17),float3(2.5,1.52,.52),saturate(.31*ember))*ember/(1.+.34*ember),p);
    float keep=exp(-d*ds);
    sum+=T*(1.-keep)*c;T*=keep;
    if(T<.015){T=0.;break;}
 }
 float alpha=1.-T;
 if(alpha>.001)o.colour=half4(half3(shoulder(sceneLight(sum/alpha,p))*alpha),half(alpha));
 return o;
}
fragment Slab84 marchF84(March84 in [[stage_in]],constant Haze84& g [[buffer(0)]],constant Params& p [[buffer(1)]],
 depth2d<float> scene [[texture(0)]],texture3d<half> smoke [[texture(1)]],texture3d<half> lit [[texture(2)]],
 texture3d<half> field [[texture(3)]],texture2d<half> light [[texture(4)]],texture3d<half> coarse [[texture(5)]]){
 const float limit=limit84(scene,uint2(in.pos.xy),uint(g.shape.x));
 Slab84 o=smoke84(in,g,p,limit,smoke,lit,field,light,coarse);
 o.colour.a=half(1.-(1.-float(o.colour.a))*(1.-cast84(in.ndc,limit,g,p,lit)));
 return o;
}
// Join along depth edges. 画面上每一点都要过这一趟，手机上比画烟画火加起来还贵：四角都空的先走
fragment half4 joinF84(March84 in [[stage_in]],constant Haze84& g [[buffer(0)]],constant Params& p [[buffer(1)]],
 depth2d<float> scene [[texture(0)]],texture2d<half> low [[texture(1)]],texture2d<float> range [[texture(2)]]){
 constexpr sampler near(coord::normalized,address::clamp_to_edge,filter::nearest);
 const float2 st=in.pos.xy/g.shape.x-.5,base=floor(st),f=st-base,corner=(base+1.)/g.shape.yz;
 if(all(low.gather(near,corner,int2(0),component::w)<=.002h))return half4(0);
 const float z=metres84(scene.read(uint2(in.pos.xy)));
 const float4 seen=range.gather(near,corner).wzxy;                                       // 排成 左上 右上 左下 右下
 const float4 w=(float4((1.-f.x)*(1.-f.y),f.x*(1.-f.y),(1.-f.x)*f.y,f.x*f.y)+.012)/(.004+abs(seen-z)/z);
 const int2 last=int2(g.shape.yz)-1,b=int2(base);
 float4 sum=0.;
 for(int i=0;i<4;i++)sum+=w[i]*float4(low.read(uint2(clamp(b+int2(i&1,i>>1),int2(0),last))));
 sum/=max(dot(w,1.),1.e-6);
 // 比小画记的都近：绳子、细杆，火光只罩一层。海平线那一行也比上头的天近，八百米开外不算，不然烟里横一条白线
 const float close=min(min(seen.x,seen.y),min(seen.z,seen.w));
 return half4(sum*mix(.62,1.,max(smoothstep(.72,.93,z/close),smoothstep(500.,800.,z/p.scale))));
}
// Sprites and flames are drawn after the smoke. Dim them by what is in front.
inline float veil84(float3 view,constant Haze84& g,constant Params& p,texture3d<half> smoke){
 if(g.shape.w<.5)return 1.;
 float3 from=within84(float3((p.track-p.focus/p.scale).x,p.eye/p.scale,(p.track-p.focus/p.scale).y),g);
 float3 ray=along84(view,g)/p.scale,inv=1./(float3(grid84(g))*g.origin.w);
 float3 a=-from/ray,b=(g.extent.xyz-from)/ray;
 float3 lo=min(a,b),hi=max(a,b);
 float t0=max(0.,max(lo.x,max(lo.y,lo.z))),t1=min(1.,min(hi.x,min(hi.y,hi.z)));
 if(t1<=t0)return 1.;
 float d=0.;
 for(int i=0;i<10;i++)d+=optical84(float4(smoke.sample(fog84,(from+ray*mix(t0,t1,(i+.5)/10.))*inv,level(0))));
 return exp(-.62*d*(t1-t0)*length(ray)/10.);
}
