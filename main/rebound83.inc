// Each station spends its original 48 quads on a low folded lip,
// wind-sheared spindrift and a few distinct, faster drops.
float4 event=boil83[j/48];
uint part=j%48;
uint2 cell=uint2(round((base116(event.xy,p)+2048.)*8.));
float h=hash(uint3(part,cell)),r=hash(uint3(part+85,cell)),z=hash(uint3(part+31,cell));
bool sheet=part<16;
bool fine=part>=32;
float t=event.z-.31*h;
float speed=2.08+event.w*(1.27+3.44*r);
float phase=t*(5.6/speed);
if(phase<=0.||phase>=1.)return v;
float size=boil83[7].z;
float2 axis=boil83[7].xy;
float2 across=float2(-axis.y,axis.x)*((part&1)?1.:-1.);
float2 corner=float2((k-54)&1,(k-54)>>1)*2.-1.;
float tip=sheet?.5+.5*corner.y:1.;
float span=sheet?((float(part>>1)+z)*.56-2.24+(.72+.31*tip)*corner.x):((z-.5)*4.46);
float run=.18+t*(1.06+2.87*h)*(.41+.59*tip);
float2 pt=event.xy+size*(axis*span+across*run)+.022*(p.windSea.xy-p.windSea.zw)*t*t*tip;
float2 xz=p.focus+pt*p.scale;
float lift=mix(-.18,t*(speed-5.6*t),tip)*size;
float3 P=float3(xz.x,sea77(pt,p,waves,grid)-p.eye+lift*p.scale,xz.y);
if(P.z<9.99)return v;
float alpha=(.33+.52*event.w)*smoothstep(.0,.16,phase)*(1.-smoothstep(.44,1.,phase));
float shade=.82+.18*r;
if(sheet){
   v.uv=corner;
   v.st=float2(.27*span+r,.36*tip-.36*t);
   v.mode=6;
   alpha*=1.04;
   shade*=.81+.19*tip;
}else{
   float width=(fine?.094+.065*z:.37+.58*z)*size*p.scale;
   P.xy+=corner*width*float2(1.,.75+.35*r);
   v.uv=corner;v.st=corner*.19+float2(z+.07*t,r-.31*t);
   v.mode=fine?3:6;
}
v.position=projectHull(P,p);
Lighting light83=incidentAt(light,P,p);
v.tint=half4(half3(sceneLight(whiteWater(light83,.91,.86),p))*half(shade),half(alpha));
return v;
