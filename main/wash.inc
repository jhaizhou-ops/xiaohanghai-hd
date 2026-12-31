// Hull-local wetting history. Each side keeps a height section in the
// rocking ship's basis. The sea can run up the hull, fall, then drain.
#include "freeboard.inc"
constant int deckX=140,deckZ=40,deckCount=deckX*deckZ;
constant int dampBase=512+2*deckCount+60;
constant int inletBase=dampBase+512*4;
// A reservoir at the rim and a short history of the water that has
// already left it. Only the last 80 stations of each side need history.
constant int rimBase=inletBase+512,dropBase=rimBase+512,dropN=11,dropStride=160;
constant float dropStep=.069f;
#include "shoulder58.inc"
float4 deckSample(device const float4* grid,float2 xz,uint frame,uint hull);
// Sixteen half-metre bands per station hold absorbed moisture separately
// from the fast water film. No feedback into the guns, hull or bow solver.
kernel void paintWash(constant Params& p [[buffer(0)]],device const Pose& q [[buffer(1)]],
 device float4* marks [[buffer(2)]],texture2d_array<half> sea [[texture(0)]],
 texture2d<half> wake [[texture(1)]],uint i [[thread_position_in_grid]]){
 float x=-17.+(float(i&255)/255.)*35.,side=i<256?-1.:1.;
 float previousY=p.frame?marks[i].x:0.;
 float breadth=sectionWidth(x,previousY,p);
 float3 tangent=q.o+p.scale*(q.a*x+q.c*side*(breadth+.25));
 float2 uv=p.cam+tangent.xz;
 float4 w=localTrail(wake,(tangent.xz-p.focus)/p.scale,p);
 // Undo the principal horizontal displacement to sample the wave at
 // the plating, not at its undisplaced parameter coordinate.
 float2 base=uv-seaBasis(float2(sea.sample(tile,spectralUV(uv,0,p),0,level(0)).xz),p.world.zw);
 float h=sea.sample(tile,spectralUV(base,0,p),0,level(0)).y+
         sea.sample(tile,spectralUV(base,1,p),1,level(0)).y+
         sea.sample(tile,spectralUV(base,2,p),2,level(0)).y;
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
   // The forefoot throws water well above the crest she stands in.
   float v=saturate(p.speed/15.5),fore=smoothstep(7.86,15.6,x)*(1.-.63*smoothstep(17.53,18.27,x));
   float drive=(.34+1.02*v)*v*(.66+.34*smoothstep(-1.57,.08,level))+.43*q.slam+.35*p.orbit.w*q.encounter.x;
   high=max(high,level+.95*fore*drive);
 }
 marks[i]=float4(level,velocity,high,wash);
 carry58(p,q,marks,i,x,side,level,velocity,wash);
 // A second contact at the actual rail, including overhanging platforms.
 // Keep the crest and its release independent of absorbed moisture.
 float3 plank=plankAt(p,x);
 float lip=plank.x+plank.z;
 float3 rail=q.o+p.scale*(q.a*x+q.b*lip+q.c*side*(plank.y+.075));
 float2 ruv=rail.xz+p.cam;
 // The sloping face of a breaker can be displaced horizontally by
 // more than a rail width. Invert the offset before testing freeboard.
 float2 st=ruv;
 for(int k=0;k<2;k++){
    float2 shift=seaBasis(float2(sea.sample(tile,spectralUV(st,0,p),0,metal::level(0)).xz),p.world.zw)
                +seaBasis(float2(sea.sample(tile,spectralUV(st,1,p),1,metal::level(0)).xz),p.world.zw);
    st=ruv-shift;
 }
 float surface=float(sea.sample(tile,spectralUV(st,0,p),0,metal::level(0)).y)
              +float(sea.sample(tile,spectralUV(st,1,p),1,metal::level(0)).y)
              +float(sea.sample(tile,spectralUV(st,2,p),2,metal::level(0)).y)
              +p.scale*localTrail(wake,(rail.xz-p.focus)/p.scale,p).x;
 float head=clamp((surface-p.eye-rail.y)/(p.scale*q.b.y),-10.f,5.f);
 float4 old=p.frame?marks[inletBase+i]:float4(head,0,0,0);
 float speed=mix(old.y,clamp((head-old.x)/max(.002f,dt),-8.f,8.f),1.-exp(-dt*13.));
 float front=smoothstep(6.,17.8,x);
 float kinetic=max(0.f,speed);
 float impact=front*saturate(.66*q.slam+.72*q.encounter.x);
 float runup=min(2.1f,.032*kinetic*kinetic+.18*wash+impact*(.46+.067*p.speed));
 // A breaking lip carries momentum up a wall even if the following
 // trough is already exposed. Bound its reach by the instantaneous line.
 float reflected=max(0.f,min(1.52f,high-level))*(.36+.44*front);
 float crest=head+(runup+reflected)*smoothstep(-3.2,-.42,head);
 float pour=smoothstep(-.04,.81,crest);
 float influx=mix(old.z,pour,1.-exp(-dt*(pour>old.z?22.:7.)));
 float release=smoothstep(.13,1.32,-speed)*smoothstep(.05,.69,old.z);
 marks[inletBase+i]=float4(head,speed,influx,max(release,old.w*exp(-dt*2.65)));
 // Head below the sill does not mean a dry side. Store the water
 // accelerated over the top separately from drainage at deck level.
 float falling=smoothstep(.24,3.7,-speed);
 float exposed=smoothstep(.015,.88,-head);
 float4 last=p.frame?marks[rimBase+i]:float4(0);
 float4 film=p.frame?deckSample(marks,float2(x,side*max(.01f,plank.y-.21)),p.frame-1,p.hull):float4(0);
 float charge=max(influx,smoothstep(-.20,.49,head));
 float reservoir=mix(last.y,charge,1.-exp(-dt*(charge>last.y?11.:1.94)));
 float spout=film.x*saturate(.36+.52*side*film.w+.24*falling);
 float flux=saturate(1.43*reservoir*(.52+.48*falling)+1.74*spout)*exposed;
 float out=mix(last.x,flux,1.-exp(-dt*(flux>last.x?21.:5.2)));
 float rise=(q.rate.x/p.scale+q.rate.y*x+q.rate.z*side*plank.y);
 float headFoam=max(last.w*exp(-dt*3.9),saturate(.59*influx+
     .47*charge*smoothstep(.2,3.4,speed)+.34*out));
 marks[rimBase+i]=float4(out,reservoir,clamp(rise,-4.f,4.f),headFoam);
 if((i&255u)>=176u){
    int lane=int(i&255u)-176+(i>=256?80:0);
    int to=dropBase+(p.frame&1)*dropN*dropStride+lane;
    int from=dropBase+(1-(p.frame&1))*dropN*dropStride+lane;
    float crestDrain=reservoir*smoothstep(.05,.75,reservoir+film.x*.54);
    float4 stream=float4(out,crestDrain,clamp(rise,-4.f,4.f),headFoam);
    marks[to]=stream;
    float4 upstream=p.frame?marks[from]:float4(0);
    for(int j=1;j<dropN;j++){
       float4 prior=p.frame?marks[from+j*dropStride]:float4(0);
       marks[to+j*dropStride]=mix(prior,upstream,saturate(dt/dropStep));
       upstream=prior;
    }
 }
 float bow=smoothstep(6.,16.,x);
 float reach=min(high,level+.28+2.8*wash)+max(0.,w.y)+wash*(.38+.86*bow)*saturate(p.speed/9.);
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
float4 deckSample(device const float4* grid,float2 xz,uint frame,uint hull){
 float2 cell=clamp(float2((xz.x+17.)*4.,xz.y/deckDZ[hull]+20.)-.5,float2(0),float2(deckX-1,deckZ-1));
 int2 lo=min(int2(cell),int2(deckX-2,deckZ-2));
 int k=512+(frame&1)*deckCount+lo.y*deckX+lo.x;
 float2 t=cell-float2(lo);
 return mix(mix(grid[k],grid[k+1],t.x),mix(grid[k+deckX],grid[k+deckX+1],t.x),t.y);
}
// Face flux on a quarter-unit grid. Each internal face is evaluated in
// identical order by its neighbours. Dry cells cannot donate water.
// Abrupt rises are bulkheads, not ramps to the next deck.
float deckFlux(float a,float b,float u,float v){
 float speed=.5*(u+v);
 return max(speed,0.f)*a+min(speed,0.f)*b+.42*(a-b);
}
kernel void drainDeck(constant Params& p [[buffer(0)]],device const Pose& q [[buffer(1)]],
 device float4* grid [[buffer(2)]],uint2 idx [[thread_position_in_grid]]){
 int k=idx.y*deckX+idx.x,dst=512+(p.frame&1)*deckCount+k;
 float dz=deckDZ[p.hull];
 float2 at=(float2(idx)+.5-float2(68,20))*float2(.25,dz);
 float x=at.x, side=sign(at.y);
 float3 deck=plankAt(p,x);
 float edge=deck.y-abs(at.y);
 if(!p.frame || edge<0.){grid[dst]=0;return;}
 device const float4* src=grid+512+((p.frame-1)&1)*deckCount;
 float4 before=src[k],wet=contactLine(grid+inletBase,x,side);
 float dt=clamp(p.dt/.82f,0.f,.033f);
 float fore=smoothstep(6.,17.,x);
 float entry=wet.z*(1.-smoothstep(.12,.75,edge));
 float apron=smoothstep(16.92,17.95,x);
 entry=max(entry,wet.z*apron);
 float3 back=plankAt(p,x-.25),front=plankAt(p,x+.25);
 bool a=idx.x>0 && abs(back.x-deck.x)<.32 && abs(at.y)<back.y;
 bool b=idx.x+1<deckX && abs(front.x-deck.x)<.32 && abs(at.y)<front.y;
 bool l=idx.y>0 && abs(at.y-dz)<deck.y;
 bool r=idx.y+1<deckZ && abs(at.y+dz)<deck.y;
 float4 A=a?src[k-1]:float4(0),B=b?src[k+1]:float4(0);
 float4 L=l?src[k-deckX]:float4(0),R=r?src[k+deckX]:float4(0);
 float d=before.x;
 float2 slope=float2(q.a.y,q.c.y-.025*at.y);
 slope.x+=2.*((b?front.x:deck.x)-(a?back.x:deck.x));
 slope+=.82*float2((b?B.x:d)-(a?A.x:d),(.25/dz)*((r?R.x:d)-(l?L.x:d)));
 float2 gravity=-9.81/max(.65f,p.stow.z)*slope;
 float2 current=float2(-(.38+fore*(1.08+.17*p.speed)),-side*(1.56+.69*fore));
 float2 flow=before.zw+dt*gravity;
 // Advect momentum from the upstream cells so the leading edge continues
 // to run inboard after the outside crest has dropped.
 float2 transport=A.zw*A.x+B.zw*B.x+L.zw*L.x+R.zw*R.x;
 float neighbours=A.x+B.x+L.x+R.x;
 float mixRate=saturate(dt*6.*neighbours/(d+.04));
 flow=mix(flow,transport/max(.001f,neighbours),mixRate);
 flow=mix(flow,current,1.-exp(-dt*entry*19.));
 flow.y+=dt*side*(.54+1.35*wet.w)*(1.-entry);
 flow*=exp(-dt*(1.15+.81*smoothstep(0.,.24,d)));
 if(!a && flow.x<0.)flow.x*=.31;
 if(!b && flow.x>0.)flow.x*=.31;
 flow=clamp(flow,float2(-3.58,-2.68),float2(2.65,2.68));
 float net=(a?deckFlux(A.x,d,A.z,before.z):0.)-(b?deckFlux(d,B.x,before.z,B.z):0.)
          +(.25/dz)*((l?deckFlux(L.x,d,L.w,before.w):0.)-(r?deckFlux(d,R.x,before.w,R.w):0.));
 float depth=max(0.f,d+4.*dt*net);
 float head=saturate(wet.x*.46+.43);
 depth+=dt*entry*(2.2+3.7*head)*(1.-saturate(d));
 float outlet=(1.-smoothstep(.10,.78,edge))*(1.-wet.z);
 float drain=.56+outlet*(1.28+2.23*max(0.f,side*flow.y)+1.13*wet.w);
 depth=min(1.f,depth*exp(-dt*drain));
 float damp=max(before.y*exp(-dt*.21),sqrt(depth));
 grid[dst]=float4(depth,damp,flow*smoothstep(.0002,.015,depth));
}
