// Hull-local wetting history. Each side keeps a height section in the
// rocking ship's basis. The sea can run up the hull, fall, then drain.
constant int deckX=140,deckZ=40,deckCount=deckX*deckZ;
constant int dampBase=512+2*deckCount+56;
// Sixteen half-metre bands per station hold absorbed moisture separately
// from the fast water film. No feedback into the guns, hull or bow solver.
kernel void paintWash(constant Params& p [[buffer(0)]],device const Pose& q [[buffer(1)]],
 device float4* marks [[buffer(2)]],device const float4* roller [[buffer(4)]],texture2d_array<half> sea [[texture(0)]],
 texture2d<half> wake [[texture(1)]],uint i [[thread_position_in_grid]]){
 float x=-17.+(float(i&255)/255.)*35.,side=i<256?-1.:1.;
 float previousY=p.frame?marks[i].x:0.;
 float breadth=sectionWidth(x,previousY,p.hull);
 float3 tangent=q.o+p.scale*(q.a*x+q.c*side*(breadth+.25));
 float2 uv=p.cam+tangent.xz;
 float4 w=localTrail(wake,(tangent.xz-p.focus)/p.scale,p);
 // Undo the principal horizontal displacement to sample the wave at
 // the plating, not at its undisplaced parameter coordinate.
 float2 base=uv-float2(sea.sample(tile,uv/sizes[0],0,level(0)).xz);
 float h=sea.sample(tile,base/sizes[0],0,level(0)).y+
         sea.sample(tile,base/sizes[1],1,level(0)).y+
         sea.sample(tile,base/sizes[2],2,level(0)).y;
 float level=clamp((h-tangent.y-p.eye)/p.scale+w.x,-4.f,5.f);
 float4 prev=p.frame?marks[i]:float4(level,0,level,0);
 float dt=p.dt/.82;
 float velocity=mix(prev.y,clamp((level-prev.x)/max(dt,.002),-6.f,6.f),1.-exp(-12.*dt));
 float hit=smoothstep(.13,3.9,velocity)*smoothstep(.1,1.8,level+.16);
 float wash=max(prev.w*exp(-3.1*dt),hit);
 float high=max(prev.z-dt*(.24+.27*max(0.f,prev.z)),level+.46*wash);
 // A rising sheet wets the timbers above the contact line. Do not feed
 // wetting back into encounter speed, which would keep the bow breaking.
 if(p.frame && p.wing.w!=1. && x>7.86){
   float4 a=ribAt(roller+(1-(p.frame&1))*2*ribs,bowStation(x,q.keel,p.hull),side);
   high=max(high,level+.88*a.x+.26*a.w);
 }
 marks[i]=float4(level,velocity,high,wash);
 float bow=smoothstep(6.,16.,x);
 float reach=min(high,level+.28+2.8*wash)+wash*(.38+.86*bow)*saturate(p.speed/9.);
 float drying=(.32-.11*p.overcast+.054*p.flow.z)*(1.-.20*bow);
 for(int j=0;j<4;j++){
    int k=dampBase+4*int(i)+j;
    float4 before=p.frame?marks[k]:float4(0);
    float4 heights=float4(-.5,0,.5,1.)+2.*float(j);
    float4 hit=smoothstep(float4(-.32),float4(.29),reach-heights);
    float4 film=before*exp(-dt*drying);
    marks[k]=max(film,mix(before,hit,p.frame?1.-exp(-dt*19.):1.));
 }
}
float4 contactLine(device const float4* marks,float x,float side){
 float u=saturate((x+17.)/35.)*255.;
 int i=(side<0?0:256)+int(floor(u));
 return mix(marks[i],marks[min(i+1,side<0?255:511)],fract(u));
}

float absorbed(device const float4* marks,float x,float side,float y){
 float u=saturate((x+17.)/35.)*255.,v=clamp(2.*y+1.,0.f,14.999f);
 int i=(side<0?0:256)+min(254,int(u));
 float a=u-min(254.f,floor(u));
 int n=int(v),k=dampBase+4*i;
 float2 pair;
 for(int j=0;j<2;j++){
    int offset=k+(n+j)/4,index=(n+j)%4;
    pair[j]=mix(marks[offset][index],marks[offset+4][index],a);
 }
 return mix(pair.x,pair.y,fract(v));
}
// Depth and residual gloss in ship coordinates. Two banks after the 512
// hull samples, so departing water can leave damp wood behind. The last
// two channels carry the lagged horizontal velocity of the film.
float deckLevel(float x){
 float sheer=.94*(x-1.)*(x-1.)/324.+.27*max(0.f,-x-13.);
 return sheer+(x< -12.5?7.71:x< -7.?6.12:x>10.7?5.78:4.52);
}
float4 deckSample(device const float4* grid,float2 xz,uint frame){
 float2 cell=clamp((xz+float2(17,5))*4.-.5,float2(0),float2(deckX-1,deckZ-1));
 int2 lo=min(int2(cell),int2(deckX-2,deckZ-2));
 int k=512+(frame&1)*deckCount+lo.y*deckX+lo.x;
 float2 t=cell-float2(lo);
 return mix(mix(grid[k],grid[k+1],t.x),mix(grid[k+deckX],grid[k+deckX+1],t.x),t.y);
}
float overtop(float4 wet,device const Pose& q,constant Params& p,float x){
 float head=max(0.f,wet.y);
 float rise=wet.x+wet.w*(.41+.078*head*head+.11*p.speed);
 float surge=max(rise,wet.z+q.encounter.x*(1.28+.08*p.speed));
 return smoothstep(10.71,13.6,x)*smoothstep(1.3,3.55,wet.x+.42*wet.w)*
   smoothstep(.09,.54,max(q.encounter.x,q.slam)+.13*wet.w)*
   smoothstep(deckLevel(x)-.84,deckLevel(x)+.51,surge);
}
kernel void drainDeck(constant Params& p [[buffer(0)]],device const Pose& q [[buffer(1)]],
 device float4* grid [[buffer(2)]],uint2 idx [[thread_position_in_grid]]){
 int k=idx.y*deckX+idx.x, dst=512+(p.frame&1)*deckCount+k;
 float2 at=(float2(idx)+.5)*.25-float2(17,5);
 float x=at.x, side=sign(at.y);
 float edge=deckWidth(x,p.hull)-abs(at.y);
 if(!p.frame || edge<0.){grid[dst]=0;return;}
 float4 before=grid[512+((p.frame-1)&1)*deckCount+k];
 float dt=min(.067f,p.dt/.82);
 float level=p.hull?caravelDeck(x,p.hull):deckLevel(x);
 float4 wet=contactLine(grid,x,side);
 // Spray has to clear the freeboard. Strikes can throw a little water
 // over a rail even when the wave itself falls below deck height.
 float runup=wet.x+wet.w*(.43+.084*max(0.f,wet.y)*max(0.f,wet.y)+.095*p.speed);
 float intake=smoothstep(level-.42,level+.74,runup)*(1.-smoothstep(.12,.85,edge));
 float surge=p.orbit.w>.01&&!p.hull?p.orbit.w*overtop(wet,q,p,x):0.;
 intake=max(intake,surge*(1.-smoothstep(.31,1.19,edge)));
 float2 tilt=float2(q.a.y+.0058*(x-1.),q.c.y-.019*at.y);
 float2 flow=mix(before.zw,-5.6*tilt,1.-exp(-3.6*dt));
 flow.y-=side*intake*dt*16.;
 flow+=float2(-14.,-side*9.)*surge*dt;
 if(x>10.7 && p.orbit.w>.01){
    flow*=1.-smoothstep(.46,.96,abs(at.y)/max(.2,deckWidth(x,p.hull)))*dt*p.orbit.w;
    flow.y+=side*dt*p.orbit.w*before.x*4.5*smoothstep(.0,.91,abs(at.y));
 }
 float2 src=at-clamp(flow,-2.7f-p.orbit.w,2.7f+p.orbit.w)*dt;
 float4 parcel=deckSample(grid,src,p.frame-1);
 if((p.hull?caravelDeck(src.x,p.hull):deckLevel(src.x))<level-.5)parcel.x=0;
 float drain=.39+2.8*(1.-smoothstep(.04,.43,edge))*saturate(side*flow.y);
 if(p.orbit.w>.01 && x>10.7)drain+=p.orbit.w*(.68+.46*abs(q.a.y));
 float depth=min(1.f,parcel.x*exp(-dt*drain)+intake*dt*5.5);
 grid[dst]=float4(depth,max(before.y*exp(-dt*.19),sqrt(depth)),flow);
}
