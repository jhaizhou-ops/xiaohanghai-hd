// The occlusion map is the transmission on y=0 along the sun or moon ray.
// Resolve the beam locally and let a wider patch of sky fill the shadow.
constexpr sampler cloudLight43(coord::normalized,address::repeat,
                              filter::linear,mip_filter::linear);
Lighting incident(texture2d<half> light,float2 pt,constant Params& p){
 float2 rel=pt-p.cam;
 const float2 st=lightCell(pt,p);const float fade=lightEdge(pt,p);
 float blur=smoothstep(125.,700.,rel.y);
 float narrow=float(light.sample(cloudLight43,st,level(max(0.,2.62*blur+.3*FAST-.135))).r);
 float wide=float(light.sample(cloudLight43,st,level(3.485)).r);
 // Under way at many times the pace a shadow would come and go like a blink: only its mean is kept.
 narrow=mix(narrow,wide,.11*FAST);
 float T=mix(narrow,.56,fade);
 float sky=mix(wide,.56,fade);
 float open=1.-p.overcast;
 float flux=mix(.63*p.skyTime.w,1.,p.skyTime.y);
 // A broad shadow cools the surrounding fill. Inside it a thinner cloud
 // or gap can still light the wave crests and sails. The same two mip
 // reads serve both scales; no extra taps on hull or water fragments.
 float daylight67=fairDay67(p);
 // Soften only partial coverage. A fully blocked ray stays dark.
 float penumbra=T+.72*daylight67*T*(1.-T)*(sky-T);
 float aperture=mix(penumbra,smoothstep(.035,.965,penumbra),.43);
 float beam=open*open*flux*(1.-.51*p.climate.z)*aperture;
 float occlusion=1.-mix(sky,T,(.28+.21*daylight67)*open);
 float veil=p.overcast+(.72+.13*daylight67)*occlusion*open;
 float diffuse=mix(1.-(.255+.092*daylight67)*occlusion,.46+.08*sky,p.overcast);
 return {beam,diffuse,veil};
}
// Camera-relative coordinates, including the displaced wave height.
Lighting incidentAt(texture2d<half> light,float3 pos,constant Params& p){
 float3 L=sunDir(p);
 return incident(light,pos.xz+p.cam-L.xz*((pos.y+p.eye)/L.y),p);
}
