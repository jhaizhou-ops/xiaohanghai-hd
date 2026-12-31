// Burning ships. A small box of air travels with each hull. Timber gives off
// gas, the gas burns, hot air rises and drags cold air in behind it. The
// shape of the flames is whatever that flow makes of them.
struct Fire85 {
 float4 origin;   // world corner, cell size
 float4 axis;     // hull heading xz, seconds stepped, clock
 float4 wind;     // air past the hull in box axes, 1 on a fresh start
 float4 frame;    // track xz, hull scale, low picture step
 float4 slip;     // this box in cells of the last: scale, shift xz
};
struct Seat85 {float4 at,gas,push;}; // cell centre + radius, fuel heat flat seed, velocity
constant int3 cells85=int3(48,24,24);
constant float wide85=2.;          // 一格有原来的几格宽。火苗的细碎是花纹画出来的，不靠格子；花纹照原来的尺寸走
constant uint seats85=36;
// How far the separate beds have grown into one: 0 a few small fires, 1 a hull alight.
inline float crowd107(constant Params& p){
 float s=0.;for(int i=0;i<6;i++)s+=p.hearth53[i].y;
 return smoothstep(1.2,3.,s);
}
constexpr sampler air85(coord::normalized,address::clamp_to_edge,filter::linear);
inline float3 toBox85(constant Fire85& g,float3 w){
 float3 d=w-g.origin.xyz;
 return float3(dot(d.xz,g.axis.xy),d.y,dot(d.xz,float2(-g.axis.y,g.axis.x)));
}
// Seats of the fire: five patches round each burning bed, one on each
// burning sheet, and the two throats of an exploding ready locker.
kernel void seats85K(constant Params& lead [[buffer(0)]],constant Params& p [[buffer(1)]],device const Pose& q [[buffer(2)]],
 constant Fire85& g [[buffer(3)]],device Seat85* out [[buffer(4)]],
 texture2d_array<half> dis [[texture(0)]],texture2d<half> wake [[texture(1)]],threadgroup Seat85* all [[threadgroup(0)]],uint i [[thread_position_in_grid]]){
 Seat85 o={float4(0,0,0,-1),float4(0),float4(0)};
 float t=g.axis.w,seed=fract(.3713*float(i)+.077);
 float3 root=0;float radius=0.,power=0.,heat=.7,flat85=.45;float3 push=0;
 if(i<30){
   uint bed=i/5,limb=i%5;
   float4 fire=p.hearth53[bed];
   float side=bed<3?-1.:1.,grown=fire.z+.35*fire.y,crowd=crowd107(p);
   float x=fire.x,z=.66;
   power=fire.y;
   if(limb){
     float away=limb==1?-1.:limb==2?1.:limb==3?-.45:.5;
     x+=away*(1.3+1.4*seed+mix(3.1,2.,crowd)*grown);
     z=limb==3?.18:limb==4?.93:.42+.3*seed;
     power*=(.66+.34*sin(t*(.7+.6*seed)+seed*39.))*smoothstep(.14+.08*float(limb),.55+.08*float(limb),grown);
   }
   x=clamp(x,-14.6,14.6);
   float3 deck=plankAt(p,x);
   root=bentPoint53(p,q,float3(x,deck.x+.15,side*z*deck.y));
   radius=(.62+mix(.95,.70,crowd)*grown+mix(.55,.48,crowd)*power)*(limb?.8+.4*seed:1.15);
 }else if(i<33){
   uint m=i-30;
   if(p.fuse54[m].y>.018){
     float4 r=rigRoot54(p,m);
     root=q.o+p.scale*(q.a*r.x+q.b*r.y+q.c*r.z);
     power=1.1*smoothstep(.01,.24,r.w);radius=.55+1.6*r.w;flat85=1.3;
   }
 }else if(p.blastLocal54.w>0.){
   float age=p.blastInfo54.x-(i==33?0.:.10);
   float3 src=p.blastLocal54.xyz;
   float side=sign(src.z);
   if(age>=0.&&age<.15&&i<35){
     if(i==34){src.y=plankAt(p,src.x).x+.4;src.z*=.6;src.x-=1.1;}
     else src.z+=.7*side;
     root=bentPoint53(p,q,src);
     power=p.blastLocal54.w*9.;radius=1.75*p.blastLocal54.w;heat=1.25;flat85=1.;
     float2 out85=q.c.xz*side;
     float3 v=i==33?float3(out85.x,.32,out85.y)*17.:float3(out85.x*3.,15.,out85.y*3.);
     push=float3(dot(v.xz,g.axis.xy),v.y,dot(v.xz,float2(-g.axis.y,g.axis.x)));
   }
 }
 if(power>.015){
   float2 uv=(root.xz-lead.focus)/lead.scale;
   float y=(root.y+lead.eye)/lead.scale;
   power*=smoothstep(-.09,.31,y-surfaceHeight(uv,lead,dis,wake));
   float h=g.origin.w;
   o.at=float4(toBox85(g,float3(uv.x+g.frame.x,y,uv.y+g.frame.y))/h,max(1.,radius*g.frame.z/h));
   o.gas=float4(power,heat,flat85,seed);o.push=float4(push,0);
 }
 all[i]=o;
 threadgroup_barrier(mem_flags::mem_threadgroup);
 if(i)return;
 // Every cell of air walks this list, so close it up and end it early.
 uint n=0;
 for(uint k=0;k<seats85;k++)if(all[k].at.w>0.)out[n++]=all[k];
 if(n<seats85)out[n].at=float4(0,0,0,-1);
}
kernel void burn85(constant Fire85& g [[buffer(0)]],constant Seat85* seats [[buffer(1)]],constant Params& lead [[buffer(2)]],
 constant Params& p [[buffer(3)]],device const Pose& q [[buffer(4)]],
 texture3d<half> vel [[texture(0)]],texture3d<half> gas [[texture(1)]],
 texture3d<half,access::write> vo [[texture(2)]],texture3d<half,access::write> go [[texture(3)]],texture3d<half> field [[texture(4)]],uint3 c [[thread_position_in_grid]]){
 float dt=g.axis.z,h=g.origin.w,t=g.axis.w;
 float3 inv=1./float3(cells85),at=float3(c)+.5;
 float4 V=0.,G=0.;
 if(g.wind.w<.5){
   // 顺着风往回找，取上一步的气。不再试走一遍回头校正：格子粗，火苗的利落是花纹给的
   float3 back=(at*g.slip.x+float3(g.slip.y,0,g.slip.z)-float3(vel.read(c).xyz)*(dt/h))*inv;
   V=float4(vel.sample(air85,back,level(0)));G=float4(gas.sample(air85,back,level(0)));
 }
 // Fuel first, with a ragged footprint that crawls over the timber.
 float n=-1.;
 for(uint i=0;i<seats85;i++){
   constant Seat85& s=seats[i];
   if(s.at.w<0.)break;
   float3 d=at-s.at.xyz;d.y/=s.gas.z;
   float r2=dot(d,d)/(s.at.w*s.at.w);
   if(r2>2.)continue;
   if(n<0.)n=float(field.sample(wrap84,at*.043*wide85+float3(0,-.11*t,.05*t),level(0)).x);
   float w=smoothstep(1.,.35,sqrt(r2)+1.5*(n-.5));
   G.x+=w*s.gas.x*dt*5.4;
   V.w=max(V.w,w*s.gas.y*saturate(s.gas.x*3.));
   V.xyz+=(s.push.xyz-V.xyz)*w*step(.01,dot(s.push.xyz,s.push.xyz));
 }
 G.x=min(G.x,2.4);
 // Gas burns fast where it is already hot, and leaves soot behind.
 float burnt=G.x*(1.-exp(-dt*(1.1+3.6*saturate(V.w*1.6))));
 G.x-=burnt;
 V.w+=burnt*1.75;
 // Over a hull the sea is closing on, gas that has lost its fuel meets spray
 // and cold air and goes out. It must not hang there as a red curtain.
 // The same goes for any deck the sea has reached.
 float awash=p.damage51.w>0.?1.-smoothstep(.8,2.6,g.origin.y/g.frame.z+2.4):0.;
 float drowned=max(p.fracture52.y>0.?3.4:0.,5.*awash)*(1.-saturate(G.x*7.));
 G.y=G.y*exp(-dt*(.42+.7*drowned))+burnt*.80;
 // Bright gas radiates itself cold in well under a second.
 float T=max(0.,V.w);
 T*=exp(-dt*(.75+drowned));T/=pow(1.+dt*4.6*T*T*T,1./3.);
 V.w=T;
 V.y+=dt*27.*T;
 // Eddies smaller than the box can feed by itself. Cold air has none, and
 // most of the box is cold.
 if(T>.0005){
   float3 e=at*.071*wide85+float3(.13*t,-.34*t,.09*t);
   float2 n1=float2(field.sample(wrap84,e,level(0)).xy)-.5,n2=float2(field.sample(wrap84,e*1.9+.37,level(0)).xy)-.5;
   V.xyz+=dt*150.*min(1.,T*1.3)*float3(n1.x+n2.y,.7*n1.y,n2.x-n1.x*.3);
 }
 float3 edge=min(at,float3(cells85)-at);
 float rim=saturate(1.-min(edge.x,min(edge.z,float(cells85.y)-at.y))*.22*wide85);
 float lift85=at.y*h/g.frame.z;
 float3 air=g.wind.xyz*mix(.30,1.,smoothstep(3.,15.,lift85));
 V.xyz+=(air-V.xyz)*(1.-exp(-dt*(.5+.8*(1.-saturate(T*2.))+9.*rim)));
 G*=1.-rim*.5;V.w*=1.-rim*.5;
 // Planking stops the draught. A hull in two pieces is left open.
 float solid=0.;
 if(p.fracture52.y<=0.){
   float3 b=at*h;
   float2 xz=g.origin.xz+g.axis.xy*b.x+float2(-g.axis.y,g.axis.x)*b.z-g.frame.xy;
   float3 view=float3(lead.focus.x+xz.x*lead.scale,(g.origin.y+b.y)*lead.scale-lead.eye,lead.focus.y+xz.y*lead.scale);
   float3 l=view-q.o;l=float3(dot(l,q.a),dot(l,q.b),dot(l,q.c))/p.scale;
   if(abs(l.x)<17.2){
     float3 deck=plankAt(p,l.x);
     if(l.y<deck.x-.12&&abs(l.z)<deck.y)solid=1.;
   }
 }
 if(solid>.5){V=0.;G=0.;}
 G.z=burnt/max(dt,1e-4);G.w=solid;
 vo.write(half4(V),c);go.write(half4(G),c);
}
kernel void swell85(constant Fire85& g [[buffer(0)]],texture3d<half> vel [[texture(0)]],texture3d<half> gas [[texture(1)]],
 texture3d<half,access::write> out [[texture(2)]],uint3 c [[thread_position_in_grid]]){
 int3 k=int3(c),top=cells85-1;
 float d=0.;
 for(int a=0;a<3;a++){
   int3 s=0;s[a]=1;
   d+=float(vel.read(uint3(min(k+s,top)))[a])-float(vel.read(uint3(max(k-s,int3(0))))[a]);
 }
 // Which of the six cells around are planking: the pressure asks that of
 // every cell fourteen times over, and it is the same answer each time.
 uint wood=0;
 for(int i=0;i<6;i++){
   int3 s=0;s[i>>1]=(i&1)?1:-1;
   int3 n=k+s;
   if(all(n>=0)&&all(n<cells85)&&gas.read(uint3(n)).w>.5h)wood|=1u<<i;
 }
 // Burning gas expands. That is what throws a powder flash outward.
 out.write(half4(half(.5*d-g.origin.w*.34*float(gas.read(c).z)),half(wood),0,0),c);
}
kernel void settle85(texture3d<half> from [[texture(0)]],texture3d<half> div [[texture(1)]],
 texture3d<half,access::write> out [[texture(2)]],uint3 c [[thread_position_in_grid]]){
 int3 k=int3(c);
 half2 made=div.read(c).xy;uint wood=uint(made.y);
 float here=float(from.read(c).x),sum=0.;
 for(int i=0;i<6;i++){
   int3 s=0;s[i>>1]=(i&1)?1:-1;
   int3 n=k+s;
   if(any(n<0)||any(n>=cells85))continue;
   sum+=(wood>>i&1u)?here:float(from.read(uint3(n)).x);
 }
 out.write(half4(half((sum-float(made.x))/6.)),c);
}
kernel void release85(texture3d<half> vel [[texture(0)]],texture3d<half> gas [[texture(1)]],texture3d<half> press [[texture(2)]],
 texture3d<half,access::write> out [[texture(3)]],uint3 c [[thread_position_in_grid]]){
 int3 k=int3(c);
 float4 v=float4(vel.read(c));
 float here=float(press.read(c).x);
 for(int a=0;a<3;a++){
   int3 s=0;s[a]=1;
   int3 u=k+s,d=k-s;
   float pu=u[a]>=cells85[a]?0.:gas.read(uint3(u)).w>.5h?here:float(press.read(uint3(u)).x);
   float pd=d[a]<0?0.:gas.read(uint3(d)).w>.5h?here:float(press.read(uint3(d)).x);
   v[a]-=.5*(pu-pd);
 }
 v.xyz=clamp(v.xyz,-34.,34.);
 if(gas.read(c).w>.5h)v=0.;
 out.write(half4(v),c);
}
// Blocks of two cells each way tell the eye where nothing burns: what is in
// each, and then what is in it or next to it.
kernel void block85(texture3d<half> vel [[texture(0)]],texture3d<half> gas [[texture(1)]],texture3d<half,access::write> out [[texture(2)]],uint3 c [[thread_position_in_grid]]){
 half m=0;
 for(uint i=0;i<8;i++){uint3 k=c*2+uint3(i&1,(i>>1)&1,i>>2);m=max(m,max(vel.read(k).w,gas.read(k).y));}
 out.write(half4(m),c);
}
kernel void sparse85(texture3d<half> own [[texture(0)]],texture3d<half,access::write> out [[texture(1)]],uint3 c [[thread_position_in_grid]]){
 // The flames are bent by a few cells at most, and seldom by that much both
 // ways at once: a block at a corner counts for less than one at a face.
 const half4 share=half4(1.h,.75h,.5h,.35h);
 half m=0;
 for(int z=-1;z<2;z++)for(int y=-1;y<2;y++)for(int x=-1;x<2;x++)m=max(m,share[abs(x)+abs(y)+abs(z)]*own.read(uint3(clamp(int3(c)+int3(x,y,z),int3(0),cells85/2-1))).x);
 out.write(half4(m),c);
}
// 火直接画进烟的那张小画：先烟后火，每条火船盖一层。远近照烟那道记的（这一点上景物多远），盖回去时一起认边
fragment half4 fireF85(March84 in [[stage_in]],constant Fire85& g [[buffer(0)]],constant Params& p [[buffer(1)]],constant Haze84& haze [[buffer(2)]],
 depth2d<float> scene [[texture(0)]],texture3d<half> vel [[texture(1)]],texture3d<half> gas [[texture(2)]],texture3d<half> coarse [[texture(3)]],
 texture3d<half> field [[texture(4)]],texture3d<half> smoke [[texture(5)]],texture2d<half> light [[texture(6)]]){
 const float limit=limit84(scene,uint2(in.pos.xy),uint(g.frame.w));
 float3 ray=sight84(in.ndc,p);
 float2 eye=(p.track-p.focus/p.scale);
 float h=g.origin.w;
 float3 from=toBox85(g,float3(eye.x,p.eye/p.scale,eye.y))/h;
 float3 r=ray/p.scale;
 float gap107=.85*crowd107(p);
 float3 dir=float3(dot(r.xz,g.axis.xy),r.y,dot(r.xz,float2(-g.axis.y,g.axis.x)))/h;
 float3 a=-from/dir,b=(float3(cells85)-from)/dir;
 float3 lo=min(a,b),hi=max(a,b);
 float z0=max(10.,max(lo.x,max(lo.y,lo.z))),z1=min(limit,min(hi.x,min(hi.y,hi.z)));
 if(z1<=z0)discard_fragment();
 // Where a cell of the box is lost in a pixel or two, so is a finer step.
 float pace=clamp(3.4-1151.*h/wide85*p.scale*focal/max(z0,10.),1.,2.8);
 float unit=length(dir),dz=.48*pace/unit;
 float jitter=fract(52.9829189*fract(dot(in.pos.xy,float2(.06711056,.00583715))));
 float3 inv=1./float3(cells85);
 float ds=.48*pace*h/g.frame.z;           // optical length in hull units
 float3 glow=0.,lit=0.;float T=1.,mid=0.,all=0.,black=0.;
 float t=g.axis.w;
 float z=z0+dz*jitter;int near=3;
 for(int i=0;i<150&&z<z1;i++,z+=dz){
   float3 q=from+dir*z;
   int3 room=clamp(int3(q)/2,int3(0),cells85/2-1);
   if(coarse.read(uint3(room)).x<.12h){
     // Nothing burns in this block: go on from the far side of it.
     float3 out=(float3(room*2)+2.*step(0.,dir)-q)/dir;
     z+=max(0.,ceil(min(out.x,min(out.y,out.z))/dz)-1.)*dz;
     continue;
   }
   // Wisps finer than a cell ride up with the gas.
   float3 w=q*.052*wide85+float3(0.,-.40*t,0.);
   float2 n1=float2(field.sample(wrap84,w,level(0)).xy)-.5;
   float2 n2=float2(field.sample(wrap84,w*2.7+float3(.3,-.35*t,.6),level(0)).xy)-.5;
   float3 bend=float3(n1.x+.45*n2.x,.5*n2.y,n1.y-.45*n2.y)*5.6/wide85;
   float3 st=(q+bend)*inv;
   float hot=float(vel.sample(air85,st,level(0)).w);
   float2 soot=float2(gas.sample(air85,st,level(0)).xy);
   // Separate tongues with air between them. The cool tips are thin already.
   hot-=.20*(n2.x+.5*n1.y)-.03+gap107*saturate(1.7*hot-.25)*max(0.f,n1.x+.55*n2.y+.02);
   float j=smoothstep(.16,.62,hot);
   // Whatever still reaches the wall of the box thins out before it.
   float2 wall=min(q.xz,float2(cells85.xz)-q.xz);
   float inside=smoothstep(.5,11.,min(min(wall.x,wall.y),float(cells85.y)-q.y)*wide85+9.*n1.x);
   j*=inside;
   float s=max(0.,soot.y-.12)*(1.-.75*j)*inside;
   // Twice the pace between tongues, and back a step on meeting the next one.
   if(j+s<.004){if(--near<0)z+=dz;continue;}
   if(near<0){near=3;z-=2.*dz;continue;}
   near=3;
   // Thin cool sheets glow red, thick hot gas goes yellow, then white.
   float3 tint=mix(float3(1.,.215,.022),float3(1.,.47,.105),smoothstep(.22,.95,hot));
   float k=j*(.22+1.5*hot*hot);
   glow+=T*tint*k*ds*1.25;
   float veil=T*s*ds*1.1;
   black+=veil;lit+=veil*float3(.30,.095,.018)*saturate(1.6*hot+.25);
   T*=exp(-(s*1.25+k*.42)*ds);
   mid+=z*(j+s);all+=j+s;
   if(T<.035)break;
 }
 if(all<=0.)discard_fragment();
 Lighting E=incidentAt(light,ray*z0,p);
 float3 dark=lit+black*sceneLight(float3(.115,.103,.094)*(.45+.55*E.sun+.4*E.ambient),p);
 float3 col=1.-exp(-glow*float3(1.8,1.42,1.));
 float clear=mix(1.,veil84(ray*(mid/all),haze,p,smoke),.8);
 float cover=saturate(max(1.-T,.86*max(col.r,col.g)));
 return half4(half3(saturate(col+dark)*clear),half(cover*clear));
}
