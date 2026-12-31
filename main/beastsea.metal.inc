 // Water off a beast, see wade89 for its limbs. In its company the pool is twice as large.
 if(lead.beast[0].w>0.&&id>=beads86/2){
  int limbs=int(swim89[0].x);
  // Between its brow and her side the water is caught. It can only go up,
  // along the planking, and over the rail when the blow is hard enough. This
  // lasts an instant, so some drops are kept back for it.
  if(id>=2*beads86){
   if(!limbs){pool[id]=b;return;}
   constant float4* l=swim89+2;float h0=hash(uint3(id,beat,5)),h1=hash(uint3(id,beat,6)),h2=hash(uint3(id,beat,7)),h3=hash(uint3(id>>2,beat,8)),h4=hash(uint3(id,beat,9)),h5=hash(uint3(id>>2,beat,10));
   float4 n=l[0],v=(n-l[2])*swim89[0].y;
   Keel hull=KEEL_OF(uint(g[0].tune.x),0);float size=g[0].ship.z,r=max(l[4].x,1.2);float2 fore=g[0].place.zw,beam=float2(-fore.y,fore.x),mid=laid86At((q0.o.xz-lead.focus)/lead.scale,g),rel=(n.xy-mid)/size;
   float x=dot(rel,fore),z=dot(rel,beam),face=z<0.?-1.:1.,room=abs(z)*size-r-halfBeam(clamp(x,-17.,17.),hull)*size;
   float close=length(v.xy-g[0].ship.xy)*step(0.,-face*dot(v.xy-g[0].ship.xy,beam)),low=n.z-n.w-surfaceHeight(seen86At(n.xy,g),lead,dis,sea);
   if(abs(x)<18.&&room<4.&&close>3.&&low<5.&&h4<22.*dt*smoothstep(3.,9.,close)){
     float spread=(h5*2.-1.)*(3.+1.3*r),x1=clamp(x+spread/size,-17.4,17.4);bool veil=(id&15)==3,clot=!veil&&(id&7)<5;
     float2 at=mid+(fore*x1+beam*face*halfBeam(x1,hull))*size+beam*face*(.3+.7*h2);
     float up=(3.6+min(close,14.)*(.28+.95*h3))*(.60+.5*h0)*exp(-.018*spread*spread);
     b.at=float4(at.x,surfaceHeight(seen86At(at,g),lead,dis,sea)+.4*h1,at.y,0.);
     float2 out=g[0].ship.xy*.6+beam*face*(.4+2.4*h2*h2)+fore*(spread*(.4+.5*h1)+(h0-.5)*2.);
     b.fly=float4(out.x,up,out.y,veil?.8+.8*h2:1.3+.16*up);
     b.kind=float4(veil?.6+.9*h1:clot?.24+.46*h2*h2:.028+.05*h1*h1,h0,veil?1.:clot?2.:0.,veil?.5:.95);
   }
   pool[id]=b;return;
  }
  if(limbs)for(uint i=0;i<6;i++){
   float r0=hash(uint3(bunch,beat,11+i)),r1=hash(uint3(bunch,beat,31+i)),r2=hash(uint3(bunch,beat,51+i)),r3=hash(uint3(bunch,beat,91+i));
   constant float4* l=swim89+2+5*min(limbs-1,int(r0*limbs));
   float4 n=mix(l[0],l[1],r1),v=(n-mix(l[2],l[3],r1))*swim89[0].y,k=l[4];
   float r=mix(k.x,k.y,r1),pace=length(v.xyz),long_=length(l[1].xyz-l[0].xyz);
   float2 along=normalize(l[1].xy-l[0].xy+1e-4),side=float2(-along.y,along.x);
   float h0=hash(uint3(id,beat,5)),h1=hash(uint3(id,beat,6)),h2=hash(uint3(id,beat,7)),h3=hash(uint3(bunch,beat,8)),h4=hash(uint3(id,beat,9));
   float sea0=surfaceHeight(seen86At(n.xy,g),lead,dis,sea),low=n.z-n.w-sea0,top=n.z+n.w-sea0;
   float share=min(1.,dt*60.)*long_/12.;
   if(low>.5){
     // Out of the sea and still wet: it runs off the under side in strings.
     if(hash(uint3(bunch,beat,71+i))>2.6*k.z*k.z*share*min(1.6,.35+.3*r))continue;
     float a=r3*2.-1.;float2 at=n.xy+side*(a*r*.9);
     b.at=float4(at.x+(h0-.5)*.35,n.z-n.w*sqrt(1.-.8*a*a)+(h1-.5)*.6,at.y+(h2-.5)*.35,0.);
     b.fly=float4(v.x*.8+(h1-.5)*.8,min(v.z*.7,6.)-h2,v.y*.8+(h0-.5)*.8,2.6);
     bool clot=(id&3)==1||(k.z>.45&&(id&3)==2);
     b.kind=float4(clot?.16+.17*r*h2*k.z:.028+.03*h2*h2*min(r,4.),h0,clot?2.:0.,.35+.5*k.z);
     break;
   }
   if(top<-.3)continue;
   // In the surface: where the solver says it tears there, and by how hard it strikes.
   float turn=6.2832*r3;float2 way=r2<.6?side*(r3<.5?-1.:1.):cis(turn);
   float2 at=n.xy+way*(r*(.95+.25*h3)+2.6*r2*r2);
   float4 s=skinAt86(at,g,skin);
   float hit=min(14.,max(0.,-v.z-1.5)+.7*max(0.,v.z-3.)),power=s.y*(smoothstep(.12,.9,s.x)*smoothstep(4.,15.,pace)+smoothstep(2.,9.,hit));
   if(hash(uint3(bunch,beat,71+i))>min(.42+.4*smoothstep(4.,11.,hit),.7*power*share*(.5+.35*r)))continue;
   bool veil=(id&31)==3,clot=!veil&&(id&7)<5;
   // The crown leaves as fast as the body strikes; a thick one throws it further.
   // What lies between a falling flank and the sea is shot out far faster than the flank falls.
   float drop=smoothstep(2.5,8.,-v.z-1.5)*smoothstep(1.2,2.6,r),slam=smoothstep(4.,11.,hit)*smoothstep(1.2,2.6,r),head=sqrt(19.6*(.10+clamp(s.x,0.,2.2)+.012*min(pace,20.)*h3)),reach=mix(h3*h3*(.4+.6*h3),h3,max(.55*slam,.8*drop)),crown=hit*(.45+.10*min(r,8.)+.55*slam+.95*drop)*(.16+.84*reach);
   float up=(head*(.55+.75*h3*h3)+crown)*(.60+.50*h0);up/=sqrt(1.+up*up/(120.+18.*r+150.*slam+130.*drop));
   float2 out=s.zw*(.45+.35*h1)+v.xy*min(1.,14./max(pace,1.))*(.16+.20*h3)+way*((head*(.10+.30*h2)+crown*(.30+.75*h2*h2)))+float2(h1-.5,h2-.5)*1.4;
   b.at=float4(float3(at.x,0,at.y)+float3(h0-.5,0,h1-.5)*(.4+.25*r),0.);b.at.y=surfaceHeight(seen86At(b.at.xz,g),lead,dis,sea)+.02;
   b.fly=float4(out.x,up*(veil?.75:1.),out.y,veil?.8+.8*h2:1.4+.16*up);
   float grain=.6+.35*min(r,6.)*saturate(crown/9.)+.7*drop;
   b.kind=float4(veil?.30+.28*min(r,2.5)*h1:grain*(clot?.16+.34*h2*h2:.018+.035*h4*h4),h0,veil?1.:clot?2.:0.,saturate(.55+.6*power)*(veil?.55:1.));
   break;
  }
  pool[id]=b;return;
 }
