// Opaque conductor shading, in the same lighting space as the ocean.
// shade44, bank, seaReturn and waterLight come from the live shadow map,
// sky radiance and wave-slope samples, not a screen-aligned highlight.
if(v.y>=30.){
 float key=boardSeed(floor(v.x+.5),v.y>34.5?67.:v.y>33.5?117.:9.);
 float rough=clamp(.317+.149*(key-.5)+.36*stain+.067*wear-.11*w,.208,.70);
 if(eastBattery(p.hull))rough=clamp(.286f+.15f*(key-.5f)+.34f*stain+.087f*wear-.11f*w,.24f,.68f);
 float3 R=reflect(-V,finishN);
 float nv=max(.025f,saturate(dot(finishN,V)));
 float nl=saturate(dot(finishN,L));
 float nh=saturate(dot(finishN,halfVec));
 float vh=saturate(dot(V,halfVec));
 float a=rough*rough,a2=a*a;
 float dggx=1.+nh*nh*(a2-1.);
 float D=a2/(3.14159265*dggx*dggx);
 float g1=nl*sqrt(nv*nv*(1.-a2)+a2),g2=nv*sqrt(nl*nl*(1.-a2)+a2);
 float vis=.5/max(.0001f,g1+g2);
 float3 f0=mix(float3(.537,.552,.566),float3(.096,.069,.048),stain);
 float3 F=f0+(1.-f0)*powr(1.-vh,5.f);
 float3 Fe=f0+(max(float3(1.-rough),f0)-f0)*powr(1.-nv,5.f);
 float shade=saturate(.12+.88*light);
 float3 specSun=solar*F*(D*vis*nl)*beam;
 float spread=.066+.41*rough*rough;
 float fromSky=smoothstep(-spread,spread,R.y);
 float3 highSky=mix(float3(.49,.65,.82),float3(.145,.275,.467),saturate(R.y*1.55));
 float3 air=mix(highSky,bank,.34)*E.ambient;
 float3 deep=mix(float3(.038,.092,.128)*E.ambient,seaReturn,.47);
 float horizonGlow=exp2(-abs(R.y)*(.96/(.035+rough*.09)));
 float bright=powr(saturate(dot(R,L)),mix(30.f,5.f,rough));
 float3 env=mix(deep,air,fromSky)+horizonGlow*float3(.38,.382,.357)*E.ambient;
 env+=solar*(.11+.36*bright)*bright*shade*direct;
 if(eastBattery(p.hull)||wasenGun(p.hull)||arabHull(p.hull)||yard34(p.hull)){
    // The Fujian shell flares toward the deck and sees much more water
    // than sky. Integrate the sun's sea reflection over an anisotropic
    // footprint. Angular spread follows roughness, wave slope and scale.
    float3 mirroredSun=float3(L.x,-L.y,L.z);
    float planar=dot(R.xz,L.xz)*rsqrt(max(.0001f,dot(R.xz,R.xz)*dot(L.xz,L.xz)));
    float footprint=.14+.39*rough+.09*p.rough;
    float focus=exp2((planar-1.)*(.96/(footprint*footprint)));
    float back=saturate(dot(finishN,mirroredSun));
    float down=smoothstep(.03,.39,-R.y);
    float cone=exp2(-abs(R.y+L.y)*1.78);
    float glimmer=powr(saturate(dot(R,mirroredSun)),mix(36.f,8.f,rough));
    float shimmer=saturate(.47+.63*dot(waterLight,float3(.65,.83,.81))+.27*w+.17*glimmer);
    float saltHaze=exp2(-3.9*abs(R.y));
    env+=float3(.275,.348,.384)*saltHaze*E.ambient;
    float radiance=(.91+.43*down)*back*direct*(.38+.62*shade)*shimmer;
    env+=solar*float3(.92,.99,1.08)*radiance*(1.28*focus*cone+.74*glimmer);
 }
 if(wasenGun(p.hull)){
    // Vertical tate see the bright sky band and reflected swell under
    // their overhanging caps. Separate the broad sky and sharp sun lobes.
    float fresnel=powr(1.-nv,2.4f);
    float skyLine=exp2(-1.81f*abs(R.y));
    float streak=saturate(.57f+.43f*dot(R.xz,L.xz));
    env+=float3(.27f,.315f,.356f)*skyLine*(.37f+.68f*streak)*E.ambient;
    env+=.17f*seaReturn*(1.+fresnel);
 }
 float3 broad=env*Fe*ao*(.88-.45*rough)*(.66+.34*shade);
 float3 oxidised=beforeReflection*mix(.20,.78,stain);
 float3 brine=waterLight*ao*(.18+.51*w)+pool*(.05+.22*grazing)*w;
 float3 glints=specSun*(.74/(1.+1.37*max(specSun.r,max(specSun.g,specSun.b))));
 col=oxidised+broad+glints+brine;
 col+=base*ao*(.067+.065*direct)+float3(.04,.038,.033)*wear*stain;
}
