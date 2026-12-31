// The water sailing hulls push aside, solved as waves on deep water. Long
// waves outrun short ones, so what a hull shoves away fans out by itself into
// the curved crests behind her. Shallow-water steps cannot do that: there all
// waves travel alike and pile up into one straight front.
// What comes out of `seen86` is the only surface there is, for eye and hull.
// Beside the flagship, only the nearest other hull counts at any one place.
uint other86(float2 at,constant Surf86* g){
 uint best=1;float d=1e9;
 for(uint j=1;j<uint(g[0].moved.w);j++){
   if(g[j].ship.w<=0.)continue;
   float l=length(at+g[j].ship.xy*g[0].shift.w-g[j].place.xy)/g[j].ship.z;
   if(l<d){d=l;best=j;}
 }
 return best;
}
// 隔张画才推一回，航行、海战一样。没推的那张，浪和她一起走：按最近那条船的航速，退回推算那一刻该在的地方去取
float2 then120(float2 at,constant Surf86* g){
 if(g[1].sheet.w<=0.)return at;
 uint near=0;float d=1e9;
 for(uint j=0;j<uint(g[0].moved.w);j++)if(g[j].ship.w>0.){float2 r=at-g[j].place.xy;float l=dot(r,r)/(g[j].ship.z*g[j].ship.z);if(l<d){d=l;near=j;}}
 return at-g[near].ship.xy*g[1].sheet.w;
}
constexpr sampler flow86s(coord::normalized,address::clamp_to_edge,filter::linear);
// Distance from her side at the level of the water, in her own units.
float side86At(float2 unit,float level,constant Params& lead,float size,Keel hull,device const Pose& q){
 float3 rel=float3(unit.x*lead.scale+lead.focus.x,level*lead.scale-lead.eye,unit.y*lead.scale+lead.focus.y)-q.o;
 rel/=lead.scale*size;
 float x=dot(rel,q.a),y=dot(rel,q.b),z=abs(dot(rel,q.c));
 float2 ends=hullRange(y,hull);
 // Ahead of the stem there is only its edge, so distance grows fast there.
 return z-sectionWidth(min(x,ends.y),y,hull)*step(ends.x,x)+2.2*max(0.,x-ends.y)+max(0.,ends.x-x);
}
// Share of the cell taken up by timber, and distance to it, for the flagship
// and for the nearest other hull.
float4 timbers86(float2 at,uint mate,constant Surf86* g,KIN_PARAM constant Params& p,
 device const Pose& q0,device const Pose* mates,texture2d_array<half> d){
 float4 body=float4(0,0,8,8);
 for(uint k=0;k<2;k++){
   uint j=k?mate:0u;
   if(g[j].ship.w<=0.)continue;
   // Where the hull was at this step, seen from where it is now.
   float2 unit=at+g[j].ship.xy*g[0].shift.w,axis=g[j].place.zw,rel=(unit-g[j].place.xy)/g[j].ship.z;
   if(abs(dot(rel,axis))>26.||abs(dot(rel,float2(-axis.y,axis.x)))>13.)continue;
   unit=seen86At(unit,g);
   float2 world=unit*p.scale+p.cam+p.focus;
   float level=seaSample(p,world,d)/p.scale;
   float gap=k?side86At(unit,level,p,g[j].ship.z,KEEL_OF(uint(g[j].tune.x),j),mates[mateRow86*(j-1)]):side86At(unit,level,p,g[0].ship.z,KEEL_OF(uint(g[0].tune.x),0),q0),cell=1.1*g[0].corner.z/g[j].ship.z;
   body[k]=smoothstep(cell,-cell,gap);body[k+2]=clamp(gap,-2.,8.);
 }
 return body;
}
// Two complex numbers travel side by side in one float4.
float4 turn86(float4 a,float2 w){return float4(a.x*w.x-a.y*w.y,a.x*w.y+a.y*w.x,a.z*w.x-a.w*w.y,a.z*w.y+a.w*w.x);}
float4 quarter86(float4 a,float s){return s*float4(-a.y,a.x,-a.w,a.z);}
void four86(thread float4& a,thread float4& b,thread float4& c,thread float4& d,float s){
 float4 p=a+c,q=a-c,r=b+d,t=quarter86(b-d,s);a=p+r;b=q+t;c=p-r;d=q-t;
}
void eight86(thread float4* v,float s){
 four86(v[0],v[2],v[4],v[6],s);four86(v[1],v[3],v[5],v[7],s);
 const float h=.70710678;
 float4 o[4]={v[1],turn86(v[3],float2(h,s*h)),quarter86(v[5],s),turn86(v[7],float2(-h,s*h))},e[4]={v[0],v[2],v[4],v[6]};
 for(int k=0;k<4;k++){v[k]=e[k]+o[k];v[k+4]=e[k]-o[k];}
}
// One line of 512 in three rounds of eight, by 64 threads.
void line86(threadgroup float4* a,thread float4* v,uint t,float s){
 for(uint n=1;n<512;n*=8){
   if(n>1){for(uint m=0;m<8;m++)v[m]=a[t+64*m];threadgroup_barrier(mem_flags::mem_threadgroup);}
   uint in=t%n;
   if(in){                                          // the seven turns are powers of the first
     float w=s*6.2831853*float(in)/float(8*n);float2 one=float2(cos(w),sin(w)),r=one;v[1]=turn86(v[1],r);
     for(uint m=2;m<8;m++){r=float2(r.x*one.x-r.y*one.y,r.x*one.y+r.y*one.x);v[m]=turn86(v[m],r);}
   }
   eight86(v,s);
   for(uint m=0;m<8;m++)a[(t/n)*n*8+in+m*n]=v[m];
   threadgroup_barrier(mem_flags::mem_threadgroup);
 }
}
// State: height, its partner a quarter wave behind, potential.
float4 before86(int2 k,texture2d<float,access::read> old){return any(k<0)||any(k>=side86)?float4(0.):old.read(uint2(k));}
kernel void waveRow86(KIN_INPUT constant Surf86* g [[buffer(0)]],constant Params& lead [[buffer(1)]],
 device const Pose& q0 [[buffer(3)]],device const Pose* mates [[buffer(4)]],
#if defined(DUEL_DAMAGE)
 constant float4* swim89 [[buffer(9)]],
#endif
 texture2d<float,access::read> old [[texture(0)]],texture2d<float,access::write> out [[texture(1)]],texture2d_array<half> dis [[texture(2)]],
 texture2d<half,access::read> wood [[texture(3)]],texture2d<half,access::write> woodNow [[texture(4)]],
 threadgroup float4* a [[threadgroup(0)]],uint row [[threadgroup_position_in_grid]],uint t [[thread_index_in_threadgroup]]){
 float dx=g[0].corner.z,dt=g[0].shift.z;
 // Few rows have a hull anywhere near: ships whose timber can reach this one.
 uint near=0;float line=g[0].corner.y+(float(row)+.5)*dx;
 for(uint j=0;j<uint(g[0].moved.w);j++)if(g[j].ship.w>0.&&abs(line+g[j].ship.y*g[0].shift.w-g[j].place.y)<30.*g[j].ship.z)near|=1u<<j;
 float4 v[8];
 for(uint m=0;m<8;m++){
   int2 c=int2(t+64*m,row),k=c+int2(g[0].shift.xy);
   float2 at=g[0].corner.xy+(float2(c)+.5)*dx;uint mate=1;float4 body=float4(0,0,8,8);
   if(near){mate=other86(at,g);body=timbers86(at,mate,g,KIN_ARG lead,q0,mates,dis);}
   woodNow.write(half4(body),uint2(c));
   v[m]=0.;
   if(g[0].corner.w>.5||any(k<0)||any(k>=side86))continue;
   float4 s=old.read(uint2(k)),l=before86(k-int2(1,0),old),r=before86(k+int2(1,0),old),d=before86(k-int2(0,1),old),u=before86(k+int2(0,1),old);
   // A crest steeper than water can stand spills: it loses its edge and its push.
   float steep=length(float2(r.x-l.x,u.x-d.x))/(2.*dx);
   float spill=min(.6,dt*14.*smoothstep(.34,.80,steep));
   float2 wave=mix(s.xy,.25*(l.xy+r.xy+d.xy+u.xy),spill);
   float2 rim=min(float2(c)+.5,float(side86)-float2(c)-.5);
   float calm=saturate(1.-min(rim.x,rim.y)/44.);
   wave*=exp(-dt*(.06+7.*calm*calm+2.5*max(body.x,body.y)));
#if defined(DUEL_DAMAGE)
   // A hill thrown up by a beast is no swell: nothing carries it, so it
   // comes down on itself, the sooner the higher it stands.
   if(lead.beast[0].w>0.)wave*=exp(-dt*2.6*smoothstep(1.7,4.6,abs(s.x)));
#endif
   // Water leaves where timber comes and returns where it goes. A full bow
   // shoves harder than a thin one in theory; round the stern the flow comes
   // loose and closes softer.
   float2 was=float2(wood.read(uint2(k)).xy);
   float2 push=(body.xy-was);push*=select(float2(.85),float2(1.45),push>0.)*float2(g[0].ship.w,g[mate].ship.w)*float2(g[0].ship.z,g[mate].ship.z)/g[0].ship.z;
   float shove=push.x+push.y;
#if defined(DUEL_DAMAGE)
   // A beast has no timber, but it takes up room all the same.
   if(near89(at,lead,swim89))
     shove+=.42*swell89(at,seaSample(lead,seen86At(at,g)*lead.scale+lead.cam+lead.focus,dis)/lead.scale,g[0].shift.w,dt,swim89);
#endif
   v[m]=float4(wave,shove,0.);
 }
 line86(a,v,t,-1.);
 for(uint m=0;m<8;m++)out.write(a[t+64*m]*(1.f/side86),uint2(t+64*m,row));
}
kernel void waveColumn86(constant Surf86* g [[buffer(0)]],texture2d<float,access::read> in [[texture(0)]],texture2d<float,access::write> out [[texture(1)]],
 threadgroup float4* a [[threadgroup(0)]],uint column [[threadgroup_position_in_grid]],uint t [[thread_index_in_threadgroup]]){
 float dt=g[0].shift.z,unit=6.2831853/(float(side86)*g[0].corner.z),draft=2.3*g[0].ship.z;
 float4 v[8];
 for(uint m=0;m<8;m++)v[m]=in.read(uint2(column,t+64*m));
 line86(a,v,t,-1.);
 for(uint m=0;m<8;m++){
   int2 n=int2(column,t+64*m);n-=select(int2(0),int2(side86),n>=side86/2);
   float k=unit*length(float2(n));
   if(k==0.){v[m]=0.;continue;}
   // The hull pushes along its whole depth, and depth muffles short waves.
   float w=sqrt(9.8*k);
   float2 z=a[t+64*m].xy+a[t+64*m].zw*(1.-exp(-k*draft))/k;
   z=turn86(float4(z,0,0),float2(cos(w*dt),-sin(w*dt))).xy*exp(-.012*k*k*dt);
   v[m]=float4(z,z*(9.8/w));
 }
 threadgroup_barrier(mem_flags::mem_threadgroup);
 line86(a,v,t,1.);
 for(uint m=0;m<8;m++)out.write(a[t+64*m],uint2(column,t+64*m));
}
kernel void waveBack86(texture2d<float,access::read> in [[texture(0)]],texture2d<float,access::write> out [[texture(1)]],
 threadgroup float4* a [[threadgroup(0)]],uint row [[threadgroup_position_in_grid]],uint t [[thread_index_in_threadgroup]]){
 float4 v[8];
 for(uint m=0;m<8;m++)v[m]=in.read(uint2(t+64*m,row));
 line86(a,v,t,1.);
 const float all=1./float(side86);
 for(uint m=0;m<8;m++){float4 z=a[t+64*m]*all;out.write(float4(z.xyw,0.),uint2(t+64*m,row));}
}
// Water thrown aside by a bow keeps running outward by itself, breaking as it
// goes, until drag stops it: the two white arms that open behind a fast ship.
// Momentum is handed from cell to cell, so the front runs into still water as
// one steep edge while the tail thins out behind it.
float2 lean86(float2 a,float2 b){return select(float2(0.),select(b,a,abs(a)<abs(b)),a*b>0.);}
float2 passed86(float2 before,float2 a,float2 b,float2 after,uint axis){
 float2 l=a+.5*lean86(a-before,b-a),r=b-.5*lean86(b-a,after-b);
 return .5*(l[axis]*l+r[axis]*r)-max(abs(l[axis]),abs(r[axis]))*(r-l);
}
float2 ran86(int2 k,texture2d<half,access::read> roll,float most){
 float2 q=any(k<0)||any(k>=side86)?float2(0.):float2(roll.read(uint2(k)).xy);
 return q*min(1.,most*rsqrt(dot(q,q)+1e-6));
}
// The open sea does not wait for a ship to run into it. Its crests carry water
// forward, its troughs carry it back, and the hull heaves and rolls against it.
// xy: how that water runs, z: how fast it climbs her side, in her own units a
// second. The long swell and the wind sea each travel as one narrow band.
float3 sea105(float2 at,float x,float z,constant Params& p,constant Surf86* g,device const Pose& q,texture2d_array<half> d){
 float2 world=seen86At(at,g)*p.scale+p.cam+p.focus;
 float4 swell=float4(d.sample(tile,spectralUV(world,0,p),0,level(0))),chop=float4(d.sample(tile,spectralUV(world,1,p),1,level(0)));
 float size=max(.1,q.encounter.z);
 float2 run=1.2*swell.y*float2(.514,-.858)+2.7*chop.y*p.windWaves.xy;
 return float3(run*.82,(swell.w+chop.w)*.82-q.rate.x)/size-float3(0,0,x*q.rate.y+z*q.rate.z);
}
// A wave that meets planking which does not run away from it is thrown back, and
// against the side the two stand on each other: the water there is lifted as far
// again as it came, in step with its speed. That is what laps at a ship lying
// still, long before anything is fast enough to be shot up her side. It thins out
// as real blows take over, and as she gathers way and her own waves with it.
// x: how much higher the water stands at her side, y: how white it breaks there.
// Only the picture has this. Hulls, ports and guns never feel it.
float2 lap104(float meet,float climb,float way,float x,float side,float off,float size,float clock,texture2d<half> noise){
 float still=1.-smoothstep(.7,3.2,way),push=max(0.,meet+.55*max(0.,climb));
 push*=1.-smoothstep(1.1,2.4,push);
 if(still<=0.||push<=0.||off>3.6)return 0.;
 // It comes in tongues, a yard or two long, never as one ridge from stem to stern.
 // They run along her with the sea that brings them, and no two come alike.
 float3 a=float3(noise.sample(tile,float2(x*.023+side*(.37+.011*clock),.041*clock+side*.19),level(1)).xyz),
        b=float3(noise.sample(tile,float2(x*.082-side*(.23+.035*clock),.097*clock+.41),level(0)).xyz);
 float tongue=smoothstep(.22,.76,.55*a.x+.45*b.y);
 float rise=.78*push*(.40+1.15*tongue);
 rise=rise/(1.+rise/.65);
 float white=smoothstep(.06,.25,rise)*smoothstep(.41,.68,.45*a.y+.55*b.x+.55*rise);
 return still*float2(size*rise*exp(-off*off/1.5),white*exp(-3.4*(off-.22)*(off-.22)));
}
// Where the water tears white and how it moves. x height, y tear, zw flow.
kernel void skin86(KIN_INPUT constant Surf86* g [[buffer(0)]],constant Params& lead [[buffer(1)]],
 device const Pose& q0 [[buffer(3)]],device const Pose* mates [[buffer(4)]],
#if defined(DUEL_DAMAGE)
 constant float4* swim89 [[buffer(9)]],
#endif
 texture2d_array<half> dis [[texture(5)]],texture2d<float,access::read> wave [[texture(0)]],
 texture2d<half,access::read> wood [[texture(1)]],texture2d<half,access::write> skin [[texture(2)]],
 texture2d<half,access::read> ran [[texture(3)]],texture2d<half,access::write> roll [[texture(4)]],texture2d<half> noise [[texture(8)]],uint2 c [[thread_position_in_grid]]){
 uint2 lo=max(c,uint2(1))-1,hi=min(c+1,uint2(side86-1));
 float dx=g[0].corner.z,size=g[0].ship.z;
 const float2 at=g[0].corner.xy+(float2(c)+.5)*dx;
 float4 s=wave.read(c),l=wave.read(uint2(lo.x,c.y)),r=wave.read(uint2(hi.x,c.y)),d=wave.read(uint2(c.x,lo.y)),u=wave.read(uint2(c.x,hi.y));
 float2 slope=float2(r.x-l.x,u.x-d.x)/(2.*dx),flow=float2(r.z-l.z,u.z-d.z)/(2.*dx);
 float steep=length(slope);
 float tear=smoothstep(.36,.78,steep)*smoothstep(.05,.45,s.x/size);
 float4 here=float4(wood.read(c)),west=float4(wood.read(uint2(lo.x,c.y))),east=float4(wood.read(uint2(hi.x,c.y))),
        south=float4(wood.read(uint2(c.x,lo.y))),north=float4(wood.read(uint2(c.x,hi.y)));
 // Running water stands as high as its own speed can carry it.
 float2 run=0.,cast=0.;float front=0.,lap=0.;
 float dt=g[0].shift.z;
 if(g[0].corner.w<.5&&dt>0.){
   int2 k=int2(c)+int2(g[0].shift.xy);
   // How fast it may run is a matter of the sea and the ship, never of how
   // finely time is cut. The step only has to be short enough to follow.
   // 一步超过二十分之一秒（海战画得慢，一拍 1/30 秒），这一套两头加起来就要越界，会自己乱碎：上限收到三成
#if defined(DUEL_DAMAGE)
   const float reach=dt>.05?.30:.45;
#else
   const float reach=.45;
#endif
   float most=dx*min(reach/dt,6.6*max(1.,.5+length(g[0].ship.xy)/15.6));
   float2 x[5],y[5];
   for(int m=0;m<5;m++){x[m]=ran86(k+int2(m-2,0),ran,most);y[m]=m==2?x[2]:ran86(k+int2(0,m-2),ran,most);}
   run=(x[2]-dt/dx*(passed86(x[1],x[2],x[3],x[4],0)-passed86(x[0],x[1],x[2],x[3],0)
                   +passed86(y[1],y[2],y[3],y[4],1)-passed86(y[0],y[1],y[2],y[3],1)))*exp(-.10*dt);
   // Where running water piles into still water it stands up and spills.
   front=max(0.,-(x[3].x-x[1].x+y[3].y-y[1].y)/(2.*dx));
 }
#if defined(DUEL_DAMAGE)
 // And what comes down breaks: white from the lip down its steep side.
 if(lead.beast[0].w>0.)tear=max(tear,1.5*smoothstep(.8,2.2,s.x)*smoothstep(.14,.42,steep));
#endif
 float pace=length(run);
 float high=s.x+.80*pace*pace/19.6+.16*size*min(front,2.5);
 // Only that edge breaks. It runs thin over deep water and takes little air
 // down, so it leaves a lane of clear water between itself and the hull.
 // Only the present sea is known. The seconds a hull has run before anybody
 // saw her, and the print other vessels borrow, are made on still water.
 float met=g[0].tune.y>0.?1.-smoothstep(.10,.40,g[0].shift.w):0.;
 tear=max(tear,.88*max(smoothstep(.22,1.0,front),smoothstep(2.2,3.8,pace*rsqrt(size))));
 for(int k=0;k<2;k++){
   float d=here[k+2];
   uint j=k?other86(at,g):0u;
   if(d>=7.5||g[j].ship.w<=0.)continue;
   float2 out=float2(east[k+2]-west[k+2],north[k+2]-south[k+2]);out*=rsqrt(dot(out,out)+1e-6);
   float way=length(g[j].ship.xy)/g[j].ship.z,scale=g[j].ship.z;
   // How fast the planking here runs into the water, and away from it.
   float ram=dot(out,g[j].ship.xy)/scale,off=max(d,0.),before=tear;
   // A stem splits the water, it does not shove it: only the flare behind it does.
   float gone=-ram;ram=min(ram,.46*way);
   // Then comes the sea itself. Where it runs at her side, or the flare drops
   // on it, it breaks there, whether she has way on or not.
   float swash=0.;
   if(met>0.&&d<5.){
     float2 axis=g[j].place.zw,here2=at+g[j].ship.xy*g[0].shift.w,rel=(here2-g[j].place.xy)/scale;
     float x=dot(rel,axis),z=dot(rel,float2(-axis.y,axis.x));Keel hull=KEEL_OF(uint(g[j].tune.x),j);
     float3 sea=k?sea105(here2,x,z,lead,g,mates[mateRow86*(j-1)],dis):sea105(here2,x,z,lead,g,q0,dis);
     float flare=saturate(sectionWidth(x,.9,hull)-sectionWidth(x,0.,hull));
     ram+=met*(dot(out,-sea.xy)+max(0.,sea.z)*(.25+flare));
     swash=met*max(0.,-sea.z);
     float2 lick=met*g[j].ship.w*lap104(dot(out,-sea.xy),sea.z,way,x,sign(z),off,scale,g[0].moved.z,noise);
     lap=max(lap,lick.x);
     // What broke is carried along her side by the wave that brought it, and off
     // her a little by what is thrown back.
     if(lick.y>0.){tear=max(tear,1.05*lick.y);flow+=scale*(1.1*(sea.xy-out*dot(out,sea.xy))+.55*out)*lick.y;}
   }
   if(ram>0.){
     // Water met head on climbs by v*v/2g, leans outward and falls over.
     // The faster it comes, the more of it slips round the sides instead.
     float climb=ram*ram/19.6;climb*=g[j].ship.w/(1.+.13*climb);
     high+=scale*.95*climb*exp(-off*off/(.45+1.7*climb));
     flow+=out*max(0.,ram*scale-dot(flow,out))*exp(-off/1.3)*g[j].ship.w;
     float2 toss=out*(1.55*ram*scale*g[j].ship.w*smoothstep(.10,.55,climb)*exp(-.40*off*off));
     if(dot(toss,toss)>dot(cast,cast))cast=toss;
     float fold=off-.55-1.1*climb;
     tear=max(tear,smoothstep(.03,.50,climb)*exp(-1.1*fold*fold)+smoothstep(.015,.26,climb)*exp(-3.*off*off));
   }else{
     // Astern she leaves a hole faster than it can fill: that water tumbles,
     // and what tumbled stays behind as a white road about as wide as she is.
     tear=max(tear,1.8*smoothstep(1.,3.6,gone)*exp(-(g[0].corner.w<0.?.04:.10)*off*off));      // 一步走得长时（far86）两侧翻出去的白水够不着边，船尾这条放宽来补，整张的白沫一样多
   }
   // What climbed her side runs off it again in streaks.
   tear=max(tear,.62*smoothstep(1.1,3.6,swash)*exp(-1.8*off*off));
   tear=max(tear,.30*smoothstep(4.,9.,way)*exp(-7.*off*off));
   // A hull still coming into the picture, or leaving it, tears less.
   tear=mix(before,tear,g[j].ship.w);
   // Timber drags the water it touches along with it.
   flow=mix(flow,g[j].ship.xy,.45*here[k]*g[j].ship.w);
 }
#if defined(DUEL_DAMAGE)
 float lid=99.;
 if(near89(at,lead,swim89)){
   Wade89 w=wade89(at,seaSample(lead,seen86At(at,g)*lead.scale+lead.cam+lead.focus,dis)/lead.scale,g[0].shift.w,dx,swim89);
   if(w.gap<7.&&w.wet>.02){
     // It slips through the water lengthwise and shoves it sideways. What
     // comes down on the sea drives it out all round, and what bursts up
     // through it drags a skirt of it along.
     // Only a thick blunt head cannot help but push the sea along before it.
     float2 v=w.vel-mix(.60,.22,smoothstep(1.6,4.,w.girth))*w.along*dot(w.vel,w.along);
     float slap=saturate(w.blunt-1.);
     float off=max(w.gap,0.),fall=max(0.,-w.rise-1.5),burst=max(0.,w.rise-3.);
     float ram=(dot(w.out,v)+(mix(.85,1.7,slap)+.9*smoothstep(3.,8.,fall)*smoothstep(1.2,2.6,w.girth))*fall+.55*burst)*mix(w.wet,sqrt(w.wet),slap);
     if(ram>0.){
       // No limb throws water higher than it is thick.
       float climb=ram*ram/19.6;climb/=1.+climb/(.25+.85*w.girth);
       high+=.62*climb*exp(-off*off/(.6+.8*climb+.35*climb*climb));
       flow+=w.out*max(0.,ram-dot(flow,w.out))*exp(-off/1.2);
       float2 toss=w.out*(.74*ram*smoothstep(.40,1.5,climb)*exp(-.5*off*off));
       if(dot(toss,toss)>dot(cast,cast))cast=toss;
       float fold=off-.4-.6*climb;
       // A hard blow takes its air down with it, see froth86.
       tear=max(tear,(.86+1.1*smoothstep(1.1,3.2,climb))*smoothstep(.55,2.0,climb)*exp(-1.6*fold*fold)+.6*smoothstep(.35,1.6,climb)*exp(-4.*off*off));
     }else tear=max(tear,.62*smoothstep(6.,16.,-ram)*exp(-.8*off*off));
     tear=max(tear,.26*w.wet*smoothstep(7.,16.,length(w.vel))*exp(-5.*off*off));
     // Where a whole flank comes down flat, all the sea under it is beaten to milk.
     tear=max(tear,1.7*smoothstep(3.,10.,fall)*smoothstep(.05,.4,w.wet)*smoothstep(1.6,-.4,w.gap)*smoothstep(1.,2.5,w.girth));
     // A great body going down leaves a hole at its sides; the sea falls in from all round.
     float close=smoothstep(1.,4.,-w.rise)*smoothstep(1.4,3.,w.girth)*w.wet;
     tear=max(tear,1.25*close*exp(-.35*off*off));
     flow=mix(flow,w.vel,.35*w.share);
   }
   lid=w.lid;
 }
 if(lead.beast[0].w>0.)high+=.36*swim89[243].w*ring89(at,swim89,0.).x;
 high=min(high,lid);
 if(lead.beast[1].w>0.){float2 arm=seen86At(at,g)-lead.beast[2].zw;float q=dot(arm,arm)/(15.*15.);if(q<4.)high-=lead.beast[1].w*(3.6*exp(-3.2*q)-.55*exp(-2.2*(sqrt(q)-1.15)*(sqrt(q)-1.15)));}
#endif
 skin.write(half4(half(high*(1.-max(here.x,here.y))),half(tear),half2(clamp(flow,-9.,9.))),c);
 roll.write(half4(half2(dot(cast,cast)>dot(run,run)?cast:run),half(lap),0.h),c);
}
float4 skinAt86(float2 at,constant Surf86* g,texture2d<half> skin){
 float2 st=(at-g[0].corner.xy)/(g[0].corner.z*float(side86));
 return any(st<=0.)||any(st>=1.)?float4(0.):float4(skin.sample(flow86s,st,level(0)));
}
// One world-anchored sheet of froth under both ships. x: bubbles on the
// surface, y: air below it, zw: how far the water here has carried its pattern.
#include "churn104.metal.inc"
// The poses of a squadron, side by side.
kernel void gather86(device const Pose* from [[buffer(0)]],device Pose* to [[buffer(1)]]){to[0]=from[0];}
kernel void froth86(constant Surf86* g [[buffer(0)]],
 texture2d<half> old [[texture(0)]],texture2d<half,access::write> out [[texture(1)]],
 texture2d<half> skin [[texture(2)]],texture2d<half> roll [[texture(3)]],texture2d<half> noise [[texture(4)]],
#if defined(DUEL_DAMAGE)
 constant Params& p [[buffer(1)]],FIGHT104,constant float4* swim89 [[buffer(9)]],
#endif
 uint2 c [[thread_position_in_grid]]){
 float cell=g[0].sheet.z,dt=min(.18,g[0].sheet.w);
 float2 at=g[0].sheet.xy+(float2(c)+.5)*cell,then=then120(at,g);
 float4 s=skinAt86(then,g,skin);
 // Past full white, whatever else is beaten in goes down as bubbles.
 float2 flow=s.zw;
#if defined(DUEL_DAMAGE)
 float rain=0.;
 if(p.beast[0].w>0.){
   float2 grid=at*.031+g[0].tune.zw;
   float3 a=float3(noise.sample(tile,grid*2.,level(1)).xyz),b=float3(noise.sample(tile,grid*7.+g[0].moved.z*float2(.03,.05),level(0)).xyz);
   // Torn water has no outline, least of all that of the body that tore it:
   // it was thrown here and there a good way past that, and thins out in shreds.
   float2 far=float2(noise.sample(tile,grid*.6+.37,level(2)).xy);
   s.y=skinAt86(at+26.*(far-.5)+9.*(float2(a.x,a.y)-.5)+3.*(b.xy-.5),g,skin).y;
   s.y*=smoothstep(.14,.52,.6*a.x+.4*b.y+.42*smoothstep(.7,1.9,s.y));
   float2 ring=ring89(at,swim89,2.4*(a.y-.5));float t=swim89[242].z,hard=swim89[242].w;
   s.y=max(s.y,2.6*ring.x*smoothstep(.30,.62,.5*a.x+.5*b.y));
   // Then the crown comes down again, wide of where it rose, in a thousand places.
   float wide=swim89[243].w*(1.6+1.2*t);
   if(ring.y<2.5*wide)rain=hard*smoothstep(.7,1.5,t)*smoothstep(3.4,2.2,t)*exp(-ring.y*ring.y/(wide*wide))*smoothstep(.42,.60,.35*a.y+.65*b.x);
   s.y=max(s.y,.95*rain);
 }
#endif
 // 外翻的浪不是一道笔直的边：水里这儿那儿本来就不匀，浪走到哪里碎、碎多少，跟着水走，不跟着船走
 // 海怪搅起来的水有自己的碎法，不归这一条
 float4 age=float4(.16,.26,2.1,.15);
#if defined(DUEL_DAMAGE)
 if(p.beast[0].w>0.)age=float4(.12,.20,2.3,.115);
#endif
 if(age.x>.13&&(s.y>.02||dot(s.zw,s.zw)>.04)){
   float2 grid=at*.031+g[0].tune.zw;
   float3 big=float3(noise.sample(tile,grid*1.7+.19,level(1.)).xyz),bit=float3(noise.sample(tile,grid*6.1+.43,level(0.)).xyz);
   const float2 bend=float2(noise.sample(tile,grid*.43+.71,level(2.)).xy)-.5;              // 大尺度上也弯：不然开得笔直的船，外沿低着看还是一条直线
   float torn=skinAt86(then+16.*bend+6.*(big.xy-.5)+1.7*(bit.xy-.5),g,skin).y;
   s.y=torn*mix(.78,1.20,smoothstep(.34,.58,.62*big.z+.38*bit.z));
 }
 float tear=min(.90,s.y),sunk=saturate(s.y-.90);
 int2 k=int2(c)+int2(g[0].moved.xy);
 float2 st=(then-g[0].corner.xy)/(g[0].corner.z*float(side86));
 float2 run=any(st<=0.)||any(st>=1.)?float2(0.):float2(roll.sample(flow86s,st,level(0)).xy);
 #if defined(DUEL_DAMAGE)
 // Whatever a fight beats white goes into the same froth.
 Churn104 fight=churned104(seen86At(at,g),g,p,noise,FIGHTS104);
 flow+=laid86At(fight.drift,g);tear=max(tear,fight.froth);sunk=max(sunk,fight.air);
#endif
 if(any(k<1)||any(k>=767)||g[0].corner.w>.5){out.write(half4(half(tear),half(sunk),0,0),c);return;}
 float2 here=(float2(k)+.5)/768.;
 // Froth rides on the running water, but slips and leaves lace behind it.
 flow+=.25*run;
 // 水底下那层气泡会往两旁散：船又直又稳的时候，浪总碎到同一条线上，不散开，尾流外沿就是刀切的一道直边。
 // 每拍读左边或右边一处，隔点隔拍轮着来，不多取一次图
 const float2 ways=g[0].ship.xy;const float pace86=length(ways);const float2 abeam=pace86>.05?float2(-ways.y,ways.x)/pace86:float2(0,1);
 const float hand=((c.x^c.y)&1u)==(uint(g[0].moved.z*61.)&1u)?1.:-1.,reach=2.3*g[0].ship.z;
 const float air=float(old.read(uint2(clamp(k+int2(round(abeam*hand*reach/cell)),int2(0),int2(767)))).y),seep=1.-exp(-5.*dt);
 if(air>.004){
   // Eddies left behind keep turning the froth over.
   float2 world=at*.031+g[0].tune.zw+g[0].moved.z*float2(.006,-.009);
   float e=2./512.;
   float n=float(noise.sample(tile,world,level(2.)).x);
   float2 curl=float2(float(noise.sample(tile,world+float2(0,e),level(2.)).x)-n,n-float(noise.sample(tile,world+float2(e,0),level(2.)).x));
   flow+=curl*(24.*saturate(1.6*air));
 }
 float4 f=float4(old.sample(flow86s,here-flow*dt/(cell*768.),level(0)));
 f.y=mix(f.y,air,seep);
 if(tear<=0.&&sunk<=0.&&f.x+f.y<.0005){out.write(half4(0.h),c);return;}      // clean water, as most of the sheet is
 // The faster she runs, the deeper she beats air under. It keeps coming up
 // behind her and holds the road white for a ship's length and more.
 float deep=smoothstep(6.5,10.,length(g[0].ship.xy)/g[0].ship.z),slip=.16;
#if defined(DUEL_DAMAGE)
 // So does a beast. Its water is flung about, the froth must not smear with it.
 if(p.beast[0].w>0.){deep=max(deep,.38);slip=.42;}
#endif
 float foam=max(tear,f.x*exp(-dt*(age.x+age.y*smoothstep(.22,.85,f.x)+.50*(1.-saturate(2.1*f.y))))+dt*age.z*deep*smoothstep(.36,.62,f.y)*f.y*(1.-f.x));
 float gas=max(max(.46*tear,sunk),f.y*exp(-dt*age.w)+dt*.07*f.x*(1.-f.y));
 float2 carry=(f.zw+.4*flow*dt)*exp(-dt*(.22+slip*length(f.zw)))*(1.-smoothstep(.10,.45,tear));
 // Next to a hull still water lies beside water she drags along, and the pattern
 // between them would be drawn out into hair. So neighbours hold on to each
 // other: froth moves in clots, and no clot is ever pulled to twice its length.
 const float most=.20*cell;float2 hold=0.;
 for(int i=0;i<4;i++){
   float2 gap=float2(old.read(uint2(k+int2(i==0,i==1)-int2(i==2,i==3))).zw)-carry;
   float far=length(gap);if(far>most)hold+=gap*(1.-most/far);
 }
 carry+=.25*hold;
 out.write(half4(half(foam),half(gas),half2(carry)),c);
}
// Her track as it lies on the sea, x y, and in the solver, z w, stern first.
struct Trail86 {float4 head,node[64];};
// 一块十六见方的点先一起筛：离块心最近的那段有多远，比它远出一个块还多的段，块里哪个点都轮不到。每点只细找筛剩的几段，结果和逐段找完全一样
float leg86(float2 at,constant Trail86& t,int i,thread float& u){
 const float2 a=at-t.node[i-1].xy,b=t.node[i].xy-t.node[i-1].xy;
 u=saturate(dot(a,b)/max(1e-6f,dot(b,b)));const float2 gap=a-u*b;return dot(gap,gap);
}
struct Legs86 {float far[64];atomic_uint n;uint at[64];};
float2 solved86(float2 at,float2 heart,float reach,constant Trail86& t,threadgroup Legs86& legs,uint me){
 if(me==0u)atomic_store_explicit(&legs.n,0u,memory_order_relaxed);
 const int all=min(int(t.head.x),64);float along;
 if(t.head.y<.5)return at;
 if(int(me)<64)legs.far[me]=int(me)>=1&&int(me)<all?sqrt(leg86(heart,t,int(me),along)):1e9;
 threadgroup_barrier(mem_flags::mem_threadgroup);
 if(int(me)>=1&&int(me)<all){
   float near=1e9;for(int i=1;i<all;i++)near=min(near,legs.far[i]);
   if(legs.far[me]<=near+2.*reach)legs.at[atomic_fetch_add_explicit(&legs.n,1u,memory_order_relaxed)]=me;
 }
 threadgroup_barrier(mem_flags::mem_threadgroup);
 float best=1e9,s=0.;int k=0;const uint n=atomic_load_explicit(&legs.n,memory_order_relaxed);
 for(uint j=0;j<n;j++){const int i=int(legs.at[j]);const float d=leg86(at,t,i,along);if(d<best||(d==best&&i<k)){best=d;s=along;k=i;}}
 if(!k)return at;
 // Along the track it is paid out, across it nothing changes.
 float4 a=t.node[k-1],b=t.node[k]-a;
 float l=dot(b.xy,b.xy),m=dot(b.zw,b.zw);
 if(l<1e-6||m<1e-6)return at-a.xy+a.zw;
 float2 off=at-a.xy-s*b.xy,u=b.xy*rsqrt(l),v=b.zw*rsqrt(m),c=float2(dot(u,v),u.x*v.y-u.y*v.x);
 return a.zw+s*b.zw+float2(c.x*off.x-c.y*off.y,c.y*off.x+c.x*off.y);
}
#ifdef VOYAGE97
#include "livewake.metal.inc"
#endif
// The one surface there is: living water, and the basin round a foundering ship.
kernel void seen86(constant Surf86* g [[buffer(0)]],constant Params& p [[buffer(1)]],constant Trail86& t [[buffer(2)]],
 texture2d<half> sheet [[texture(1)]],texture2d<half> skin [[texture(2)]],texture2d<half,access::write> out [[texture(4)]],texture2d<half> roll [[texture(7)]],
#if defined(DUEL_DAMAGE)
 FIGHT104,
#endif
#ifdef VOYAGE97
 texture2d<half,access::write> warp [[texture(5)]],constant Track87* tracks [[buffer(5)]],texture2d<half> print [[texture(6)]],uint2 c [[thread_position_in_grid]],uint2 tile_ [[threadgroup_position_in_grid]],uint me [[thread_index_in_threadgroup]],threadgroup Legs86& legs [[threadgroup(0)]]){
#else
 texture2d<half,access::write> warp [[texture(5)]],uint2 c [[thread_position_in_grid]],uint2 tile_ [[threadgroup_position_in_grid]],uint me [[thread_index_in_threadgroup]],threadgroup Legs86& legs [[threadgroup(0)]]){
#endif
 const float2 heart=laid86At(((float2(tile_*16u)+8.)*.25-96.)*p.link45.z+p.sheetAt,g);
 float2 at=solved86(laid86At(((float2(c)+.5)*.25-96.)*p.link45.z+p.sheetAt,g),heart,1.02*sqrt(2.)*7.5*.25*p.link45.z,t,legs,me);
 const float2 then=then120(at,g);
 float2 q=(then-g[0].corner.xy)/(g[0].corner.z*float(side86)),rim=min(q,1.-q);
 float2 st=(at-g[0].sheet.xy)/(g[0].sheet.z*768.);
 float4 f=all(st>0.)&&all(st<1.)?float4(sheet.sample(flow86s,st,level(0))):0.;
 float edge=smoothstep(.01,.10,min(rim.x,rim.y));
 // x is where the water stands, for all who ride on it. y is what only the eye sees on top.
 float4 w=float4(skinAt86(then,g,skin).x,skinAt86(then,g,roll).z,1,1)*float4(edge,edge,f.xy);
#if defined(DUEL_DAMAGE)
 // Once she lies stopped the flooding basin has the word about the level.
 Basin104 b=basin104(((float2(c)+.5)*.25-96.)*p.link45.z+p.sheetAt,p,g,fates97,level97);
 w.x=mix(w.x,b.skin.x,b.own);w.y*=1.-b.own;
#endif
#ifdef VOYAGE97
 traffic87(w,((float2(c)+.5)*.25-96.)*p.link45.z+p.sheetAt,.25*p.link45.z,tracks,print);
#endif
 out.write(half4(w),c);warp.write(half4(half2(f.zw),0.h,0.h),c);
}
// Before there is any water to show, and in the yard, the surface lies flat.
kernel void flat86(texture2d<half,access::write> seen [[texture(0)]],texture2d<half,access::write> warp [[texture(1)]],uint2 c [[thread_position_in_grid]]){
 seen.write(half4(0.h),c);warp.write(half4(0.h),c);
}
kernel void slope86(constant Params& p [[buffer(0)]],texture2d<half,access::read> wave [[texture(0)]],
 texture2d<half,access::read> warp [[texture(2)]],texture2d<half,access::write> gradient [[texture(1)]],uint2 i [[thread_position_in_grid]]){
 uint2 lo=max(i,uint2(1))-1,hi=min(i+1,uint2(767));
 float2 slope=float2(dot(float2(wave.read(uint2(hi.x,i.y)).xy)-float2(wave.read(uint2(lo.x,i.y)).xy),float2(1)),
                     dot(float2(wave.read(uint2(i.x,hi.y)).xy)-float2(wave.read(uint2(i.x,lo.y)).xy),float2(1)));
 gradient.write(half4(half2(slope*(2./p.link45.z)),warp.read(i).xy),i);
}
// Water torn off a breaking front. A drop leaves where the solver says the
// surface tears, with the speed the water has there and the height it fell
// short of, then only weight and wind act on it until it meets the sea.
struct Bead86 {float4 at;float4 fly;float4 kind;}; // xyz age | speed, life | radius, seed, veil, strength
constant uint beads86=8192;
kernel void bead86(KIN_INPUT device Bead86* pool [[buffer(0)]],constant Params& lead [[buffer(1)]],constant Surf86* g [[buffer(2)]],
 device const Pose& q0 [[buffer(3)]],device const Pose* mates [[buffer(4)]],
#if defined(DUEL_DAMAGE)
 constant float4* swim89 [[buffer(9)]],
#endif
 texture2d_array<half> dis [[texture(0)]],texture2d<half> sea [[texture(1)]],
 texture2d<half> skin [[texture(2)]],
#if defined(DUEL_DAMAGE)
 constant Pool85* cuts88 [[buffer(5)]],array<texture2d<half>,seats97> stir97 [[texture(10)]],
#endif
 uint id [[thread_position_in_grid]]){
 Bead86 b=pool[id];
 float dt=min(.06,g[1].tune.y),clock=g[0].moved.z;
 b.at.xz-=g[0].view.zw;
 if(g[0].corner.w>.5){b.at.w=1.;b.fly.w=0.;}
 if(b.at.w<b.fly.w){
   b.at.w+=dt;
   float2 air=laid86At(lead.windSea.xy-lead.windSea.zw,g);
   bool veil=b.kind.z==1.;
   float drag=veil?2.2:b.kind.z==2.?.45:.12+.016/b.kind.x;
   float gain=1.-exp(-drag*dt);
   b.fly.xz=mix(b.fly.xz,air*(veil?.55:.35),gain);
   b.fly.y=mix(b.fly.y,0.,gain)-(veil?3.2:9.8)*dt;
   b.at.xyz+=b.fly.xyz*dt;
   if(b.fly.y<0.&&b.at.y<surfaceHeight(seen86At(b.at.xz,g),lead,dis,sea)-.05)b.at.w=b.fly.w;
   pool[id]=b;return;
 }
 b.fly.w=0.;
 uint bunch=id>>3,ship=id>=beads86/2?1u+bunch%max(1u,uint(g[0].moved.w)-1u):0u,beat=uint(clock*120.+.5);
#if defined(DUEL_DAMAGE)
 // Where timber strikes the surface, drops go up with the water it shoves.
 uint torn97=uint(cuts88[0].fate.w),one97=torn97?bunch%torn97:0u;
 constant Pool85& g85=cuts88[one97];
 if(torn97&&(id&1))for(uint i=0;i<6;i++){
   float r0=hash(uint3(id,beat,111+i)),r1=hash(uint3(id,beat,131+i));
   float4 cut=float4(stir97[one97].sample(flow86s,float2(r0,r1),level(0)));
   if(cut.y<.05||hash(uint3(id,beat,151+i))>1.5*cut.y*min(1.,dt*60.))continue;
   float size=g85.fate.y,h0=hash(uint3(id,beat,5)),h1=hash(uint3(id,beat,6)),h2=hash(uint3(id,beat,7));
   float2 at=outPool116(g85.corner.xy+float2(r0,r1)*g85.corner.z*float2(poolCells85),g85);
   bool veil=(id&15)==3,clot=!veil&&(id&3)==1;
   float up=sqrt(size)*(1.6+5.2*cut.y*(.35+.65*h0*h0));
   float2 out=outPool116(cut.zw,g85)*sqrt(size)*(1.+3.*h1)+float2(h1-.5,h2-.5)*2.;
   b.at=float4(at.x,0,at.y,0.);b.at.y=surfaceHeight(b.at.xz,lead,dis,sea)+.02;
   b.fly=float4(out.x,up*(veil?.6:1.),out.y,veil?.6+.6*h2:1.6);
   b.kind=float4(size*(veil?.40+.5*h1:clot?.045+.085*h2*h2:.012+.026*h2*h2+.009*h1),h0,veil?1.:clot?2.:0.,saturate(.5+.6*cut.y));
   pool[id]=b;return;
 }
#endif
#if defined(DUEL_DAMAGE)
#include "beastsea.metal.inc"
#endif
 if(ship>=uint(g[0].moved.w)||g[ship].ship.w<.5){pool[id]=b;return;}
 Keel hull=KEEL_OF(uint(g[ship].tune.x),ship);
 float3 o=ship?mates[mateRow86*(ship-1)].o:q0.o;
 float size=g[ship].ship.z,way=length(g[ship].ship.xy)/size;
 float2 axis=g[ship].place.zw,beam=float2(-axis.y,axis.x);
 float2 mid=laid86At((o.xz-lead.focus)/lead.scale,g);
 float hit=ship?saturate(.7*mates[mateRow86*(ship-1)].slam+.6*mates[mateRow86*(ship-1)].encounter.x):saturate(.7*q0.slam+.6*q0.encounter.x);
 for(uint i=0;i<3;i++){
   float r0=hash(uint3(bunch,beat,11+i)),r1=hash(uint3(bunch,beat,31+i)),r2=hash(uint3(bunch,beat,51+i));
   float x=r0<.72?18.2-13.*r1:18.-35.*r1;
   float side=(bunch&1)?1.:-1.;
   float z=halfBeam(min(x,foreWater(hull)-.2),hull)+5.2*r2*r2-.15;
   float2 at=mid+size*(axis*x+beam*side*z);
   float4 s=skinAt86(at,g,skin);
   float power=s.y*smoothstep(.10,.75,s.x/size+.35*hit)*smoothstep(1.5,7.,max(way,1.6*length(s.zw)/size)+1.2*hit)*g[ship].ship.w;
   if(hash(uint3(bunch,beat,71+i))>power*(.60+.40*hit)*min(1.,dt*60.))continue;
   float e=g[0].corner.z;
   float2 slope=float2(skinAt86(at+float2(e,0),g,skin).x-skinAt86(at-float2(e,0),g,skin).x,skinAt86(at+float2(0,e),g,skin).x-skinAt86(at-float2(0,e),g,skin).x);
   float2 fall=-slope*rsqrt(dot(slope,slope)+1e-4);
   float h0=hash(uint3(id,beat,5)),h1=hash(uint3(id,beat,6)),h2=hash(uint3(id,beat,7)),h3=hash(uint3(bunch,beat,8));
   bool veil=(id&15)==3,clot=!veil&&(id&3)==1;
   float head=sqrt(19.6*max(.06*size,s.x+.9*size*hit));
   float up=head*(.60+.95*h3*h3)*(.70+.50*h0);
   float2 out=s.zw*(.55+.30*h1)+fall*head*(.18+.42*h3)*(.7+.6*h2)+float2(h1-.5,h2-.5)*.9;
   b.at=float4(float3(at.x,0,at.y)+float3(h0-.5,0,h1-.5)*.34*size,0.);
   b.at.y=surfaceHeight(seen86At(b.at.xz,g),lead,dis,sea)+.02;
   b.fly=float4(out.x,up*(veil?.75:1.),out.y,veil?.7+.7*h2:1.7);
   b.kind=float4(size*(veil?.50+.60*h1:clot?.045+.095*h2*h2:.011+.024*h2*h2+.009*h1),h0,veil?1.:clot?2.:0.,saturate(.55+.6*power));
   break;
 }
 pool[id]=b;
}
struct BeadV86 {float4 pos [[position]];float2 uv;half3 tint;half alpha;half seed [[flat]];half veil [[flat]];half grain [[flat]];};
vertex BeadV86 beadV86(constant Params& p [[buffer(0)]],device const Bead86* pool [[buffer(1)]],constant Surf86* g [[buffer(2)]],
 texture2d<half> light [[texture(0)]],uint v [[vertex_id]],uint id [[instance_id]]){
 Bead86 b=pool[id];BeadV86 o={};
 if(b.at.w>=b.fly.w){o.pos=float4(0,0,-1,1);return o;}
 b.at.xz=seen86At(b.at.xz,g);b.fly.xz=seen86At(b.fly.xz,g);
 float3 P=float3(b.at.x*p.scale+p.focus.x,b.at.y*p.scale-p.eye,b.at.z*p.scale+p.focus.y);
 float2 uv=float2(v&1,v>>1)*2.-1.;
 bool veil=b.kind.z==1.,clot=b.kind.z==2.;
 float grow=veil?1.+1.6*b.at.w:clot?1.+.9*b.at.w:1.;
 float radius=b.kind.x*p.scale*grow,pixel=P.z/(p.height*focal);
 float wide=max(radius,.85*pixel);
 float alpha=b.kind.w*radius*radius/(wide*wide);
 // Drops blur along their path over one exposure.
 float2 path=float2(b.fly.x,b.fly.y)-b.fly.z*P.xy/P.z;
 float speed=length(path);
 float2 along=speed>.01?path/speed:float2(0,1);
 float reach=veil?wide:clot?wide*(1.+min(1.5,.26*speed)):wide+.018*speed*p.scale;
 P.xy+=along*uv.y*reach+float2(-along.y,along.x)*uv.x*wide;
 alpha*=sqrt(wide/reach);
 float t=b.at.w/b.fly.w;
 alpha*=veil?.20*smoothstep(0.,.15,t)*(1.-t):1.-smoothstep(clot?.25:.7,1.,t);
 o.pos=float4(2*focal*P.x*p.height/p.width,(1-2*skyline(p))*P.z+2*focal*P.y,P.z-10,P.z);
 o.grain=half(clamp(b.kind.x/.24,1.,3.6));o.uv=uv;o.seed=half(b.kind.y);o.veil=half(veil?1.:clot?2.+min(.99,b.at.w):0.);o.alpha=half(alpha);
 // One scrap turns its lit side to us, the next its shaded one.
 o.tint=half3(shoulder(sceneLight(whiteWater(incidentAt(light,P,p),clot?.25+.60*b.kind.y:.72,1.)*(clot?.66+.40*b.kind.y:1.),p)));
 return o;
}
fragment half4 beadF86(BeadV86 in [[stage_in]],texture2d<half> noise [[texture(0)]]){
 half radial=saturate(1.h-half(dot(in.uv,in.uv)));
 if(in.veil>1.5h){
   // A torn piece of sheet: a net of threads that opens as it flies.
   half age=in.veil-2.h;
   // A large one holds more holes, not larger ones.
   half3 n=noise.sample(tile,in.uv*float2(.058,.034)*float(in.grain)+float(in.seed)*float2(7.3,3.1)).xyz;
   half web=1.h-smoothstep(.05h,.30h-.17h*age,n.z+.22h*(n.x-.5h));
   half body=smoothstep(.40h+.30h*age,.66h+.30h*age,(.6h*n.x+.4h*n.y)*(.45h+.8h*radial));
   return half4(in.tint*(.74h+.42h*n.y+.16h*web),in.alpha*smoothstep(0.h,.5h,radial)*saturate(.34h*web+.85h*body));
 }
 if(in.veil>.5h){
   half2 n=noise.sample(tile,in.uv*.045+float(in.seed)*float2(7.3,3.1)).xy;
   return half4(in.tint,in.alpha*radial*radial*smoothstep(.22h,.70h,n.x+.5h*(n.y-.5h)));
 }
 return half4(in.tint,in.alpha*smoothstep(0.h,.55h,radial));
}
// Froth of the oars, laid straight into the sheet all hulls share. No second
// full-surface pass and no atomics: each cell has one writer.
kernel void oarTrail(constant Params& p [[buffer(0)]],device const Pose& q [[buffer(1)]],
 device const Bone* bones [[buffer(2)]],constant Surf86* g [[buffer(3)]],texture2d<half,access::read_write> layer [[texture(0)]],uint2 k [[thread_position_in_grid]]){
 if(!p.frame || p.drydock || p.banks.z<.5)return;
 int2 index=int2(k)-64+int2(round((laid86At(p.wing.xy,g)-g[0].sheet.xy)/g[0].sheet.z));
 if(any(index<0)||any(index>=768))return;
 float2 at=(seen86At(g[0].sheet.xy+(float2(index)+.5)*g[0].sheet.z,g)-p.wing.xy)/p.wing.z;
 float2 f=q.a.xz,r=q.c.xz;
 float x=dot(at,f),y=dot(at,r);
 if(abs(x)>15.8||abs(y)<3.5||abs(y)>12.4)return;
 uint count=rowCount(p.hull),side=y<0?0:count;
 float fresh=0,foam=0;
 float t=p.t/.82f;
 for(uint j=0;j<count;j++){
    device const Bone *b=bones+(side+j)*16;
    float2 gap=at-b[15].y.xy;
    float r2=dot(gap,gap);
    if(r2<2.2){
       float drive=b[15].y.z,energy=b[15].z.x;
       float bubble=exp(-4.1*r2);
       fresh=max(fresh,(.52*drive+.87*energy)*bubble);
       foam=max(foam,.79*drive*bubble);
    }
    float age=t-b[10].y.x;
    if(age<0.||age>.64||b[10].y.y<.015)continue;
    float2 diff=at-eye116(b[10].x.xz,p);
    if(dot(diff,diff)>2.89)continue;
    float2 axis=b[10].z.xz;
    float2 c=float2(dot(diff,float2(axis.y,-axis.x))*b[10].y.z,dot(diff,axis));
    float ring=length(c)-(.16+1.56*age);
    float q1=exp(-24.*ring*ring);
    float gain=b[10].y.y*(1.-smoothstep(.12,.64,age));
    // Opposite winding on the two sides of the vortex pair.
    float2 z=float2(c.x+.22*age,abs(c.y)-.29);
    float a=7.8*age+6.8*length(z);
    float spin=saturate(.48+1.8*dot(z,float2(cos(a),sin(a))));
    float swirl=exp(-5.7*dot(z,z))*spin;
    fresh=max(fresh,gain*(.26*q1+.91*swirl));
    foam=max(foam,gain*(.13*q1+.69*swirl));
 }
 if(fresh+foam<.0001)return;
 float4 state=float4(layer.read(uint2(index)));
 state.xy=max(state.xy,1.-pow(1.-saturate(float2(fresh,foam)),float2(1.75,1.4)));
 layer.write(half4(state),uint2(index));
}
