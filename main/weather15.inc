// Fields are tied to the oak and the fasteners in local ship coordinates.
// Planking and paint have a common seam convention, including the lids.
float2 nearestGalleon(float2 q,uint h){
  if(h==5){
     float x=abs(q.x);
     float u=x<1.86?1.23*round(x/1.23):x<5.57?3.714286+1.23*clamp(round((x-3.714286)/1.23),-1.f,1.f):
           x<9.39?7.428571+1.23*clamp(round((x-7.428571)/1.23),-1.f,1.f):min(13.04f,10.12f+1.46f*round((x-10.12)/1.46));
     return float2(x-u,q.y-2.65);
  }
  uint j=q.y<2.55?0:28;
  float2 d=float2(100);
  for(uint i=0;i<28;i+=2){
    float2 k=q-galleonOpenMount[j+i].xy;
    if(abs(k.x)<abs(d.x))d=k;
  }
  return d;
}
float2 nearest14(float2 p){
 float x=abs(p.x),u;
 if(x<1.8675)u=1.235*round(x/1.235);
 else if(x<5.4)u=3.6+1.1*clamp(round((x-3.6)/1.1),-1.f,1.f);
 else if(x<9.015)u=7.2+1.1*clamp(round((x-7.2)/1.1),-1.f,1.f);
 else u=9.73+1.51*clamp(round((x-9.73)/1.51),0.f,2.f);
 return float2(x-u,p.y-2.48);
}
float2 nearest15(float2 p){
 float y=p.y<2.565?1.51:3.62;
 float x=abs(p.x);
 float u;
 if(x<4.)u=y<2.?min(3.21,1.60*round(x/1.60)):x<1.99?1.:2.98;
 else if(x<7.9)u=6.+1.24*clamp(round((x-6.)/1.24),-1.f,1.f);
 else if(y<2.)u=8.81+1.43*clamp(round((x-8.81)/1.43),0.f,3.f);
 else u=x<9.03?8.48:x<10.25?9.58:x<11.72?10.93:12.52;
 return float2(x-u,p.y-y);
}
template<class Grain> float grit15(float2 uv,Grain noise){
 float3 t=float3(noise.sample(tile,uv).rgb);
 return saturate(.50+1.72*(t.x-.50)+.58*(t.y-.50));
}
template<class Grain,class Craft> float3 gild15(float3 color,float3 base,float3 P,float3 n,float3 worldN,float3 V,
 float3 L,float beam,float3 sky,float cover,Grain noise,Craft craft){
 float2 a=float2(P.x+.82*P.z,P.y+.23*P.z);
 float4 oak=float4(craft.sample(aniso,a*float2(.29,.62),0));
 float fine=grit15(a*1.49,noise);
 float clouds=grit15(a*.204,noise);
 float age=saturate(.76*cover+.43*clouds+.45*fine+.14*(1.-n.y)-.185);
 float lip=saturate(1.-abs(dot(worldN,V)));
 if(distance(base,float3(.129,.278,.325))<.012){
    // Slightly uneven panes, with a different sky reflection behind each sash.
    float2 uv=P.x< -18.20?P.zy:P.xy;
    float cell=boardSeed(floor(uv.x*2.3),floor(uv.y*2.61));
    float3 R=reflect(-V,normalize(worldN+float3(.06*(cell-.5),.088*(clouds-.5),0.)));
    float skyLine=smoothstep(-.12,.32,R.y+.18*(cell-.5));
    float flash=powr(saturate(dot(R,L)),42.)*beam;
    float brine=.85+.13*cell+.072*(oak.g-.4);
    float3 blue=mix(float3(.027,.086,.10),float3(.196,.305,.328),skyLine);
    return color*(.55+.24*cell)+blue*sky*brine*(.31+.40*lip)+sky*(.02+.08*lip)+.39*flash;
 }
 if(base.r>.99 && base.g>.71 && base.b<.51 && P.x< -15.)return color;
 bool gold=base.r>.58 && base.g>.33 && base.b<base.g*.89;
 if(gold){
    float patina=smoothstep(.67,1.03,age+.24*(oak.g-.5));
    float3 worn=mix(float3(.39,.225,.091),float3(.152,.246,.178),smoothstep(.78,.96,clouds)*cover);
    color=mix(color*float3(.98,.90,.803),worn*(.43+.51*dot(sky,float3(.32))),patina*.7);
    float4 spots=float4(craft.sample(aniso,a*float2(.183,.315),2));
    color*=.83+.18*fine+.24*(oak.r-.5)+.21*(spots.r-.48);
    color=mix(color,color*float3(.44,.51,.52),smoothstep(.71,.97,spots.g+.33*age)*.52);
    color+=float3(.14,.096,.042)*lip*(1.-patina)*(.52+beam);
 }else{
    float loss=smoothstep(.66,.97,age+.44*(oak.g-.5));
    float join=abs(fract((P.y-.14)/.305+.5)-.5);
    float groove=(1.-smoothstep(.012,.045+fwidth(join),join))*(1.-smoothstep(.08,.34,fwidth(join)));
    color=mix(color*float3(.86,.92,.94),float3(.294,.177,.092)*(.53+.4*beam),loss*.42);
    color*=.90+.53*(oak.r-.50)+.16*clouds-.25*groove;
 }
 return color*clamp(1.05-.79*cover,.47,1.);
}
