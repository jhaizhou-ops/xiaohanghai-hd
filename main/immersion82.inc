// The sinking ship and the timbers she sheds share one filtered colour and
// height map. Never read the picture itself here: a colour input makes the
// GPU shade every covered sample, four times over the whole sea.
float age82=0.,weight82=0.;
for(uint m=p.lost97;m;m&=m-1){
 uint k=ctz(m);
 float2 rel82=k?(hullUV-p.escorts[k-1].xy)/p.vesselSize[k-1]:hullUV;
 float near82=1.-smoothstep(19.,34.,length(rel82));
 if(near82>weight82){weight82=near82;age82=p.wake51[k].x;}
}
// A beast below the surface shows through it in the same way.
if(p.beast[0].w>0.){
 float near82=p.beast[0].w*(1.-smoothstep(p.beast[0].z,1.5*p.beast[0].z,length(hullUV-p.beast[0].xy)));
 if(near82>weight82){weight82=near82;age82=1.;}
}
if(weight82>0.){
 float covered82=0.;
 float froth82=disturbance.z,air82=disturbance.w;
 #include "transmission83.inc"
 // Trapped air looks turquoise at depth. The aerated film at the
 // interface is brighter and separates into islands in the shear.
 float dense82=weight82*smoothstep(.38,.94,air82)*smoothstep(.3,.92,froth82);
 if(dense82>.002){
    float2 flow82=base116(hullUV,p)+.67*localGrad+.34*b.xy;
    float2 coarse82=float2(noise.sample(tile,flow82*.09+float2(.018,-.029)*p.t,level(1.4)).xy)-.5;
    float2 fine82=float2(noise.sample(tile,flow82*.31+.16*coarse82+.022*p.t,level(1.)).yz)-.5;
    float gas82=coarse82.x+.68*coarse82.y+.62*fine82.y+.34*fine82.x;
    float white82=smoothstep(-.16,.22,gas82+.22*disturbance.x+.079*disturbance.y);
    float3 curd82=shoulder(sceneLight(whiteWater(E,.82,.96),p));
    display=mix(display,curd82,dense82*(1.-.55*covered82)*(.068+.77*white82));
 }
}
// Blood: a cloud from where the beast bleeds to where it bled a while ago. It
// lies in the water, so froth stays above it and the swell folds it.
if(p.beast[3].w>.02){
 float2 a88=p.beast[3].xy,b88=p.beast[4].xy-a88;
 float t88=saturate(dot(hullUV-a88,b88)/max(.01,dot(b88,b88)));
 float2 arm88=hullUV-a88-t88*b88;float r88=mix(p.beast[3].z,p.beast[4].z,t88),d88=dot(arm88,arm88)/(r88*r88);
 if(d88<2.2){
   float2 at88=base116(hullUV,p)-.8*warp86;
   float2 n88=float2(noise.sample(tile,at88*.021+float2(.004,-.003)*p.t,level(1.)).xy);
   float2 m88=float2(noise.sample(tile,at88*.083+.10*n88,level(1.)).xz);
   float thick88=mix(p.beast[3].w,p.beast[4].w,t88)*smoothstep(.22,1.05,1.10*exp(-1.5*d88)+1.05*(n88.x-.5)+.80*(m88.x-.5));
   float3 red88=shoulder(sceneLight(whiteWater(E,.5,.5)*float3(.46,.050,.040),p));
   display=mix(display,red88,.62*thick88*(1.-.70*saturate(1.3*disturbance.z)));
 }
}
