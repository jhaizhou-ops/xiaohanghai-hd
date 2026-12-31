// A continuous sheet across the forecastle plus a short apron on each
// side. The height field is the same drained film used by the oak shader.
struct BoreVertex{
 float4 screen [[position]];
 float3 world;
 float4 lanes;
 float4 wet;
 float3 spill;
};
vertex BoreVertex boreV(uint i [[vertex_id]],constant Params& p [[buffer(0)]],
 device const Pose& q [[buffer(2)]],device const float4* marks [[buffer(7)]],device const float4* ribsNow [[buffer(5)]],
 texture2d<half> noise [[texture(2)]]){
 // 40 sections, 32 deck channels, 6 outward samples on each rail.
 float x=10.71+7.19*float(i/45)/40.;
 float u=float(int(i%45)-22)/16.;
 float signZ=u<0.?-1.:1.;
 float width=deckWidth(x,p.hull);
 float edge=(1.-abs(u))*width;
 float outside=saturate((abs(u)-1.)*2.666667);
 float2 at=float2(x,signZ*(min(1.f,abs(u))*width+1.58*outside));
 float4 wet=contactLine(marks,x,signZ);
 float4 film=deckSample(marks,float2(x,signZ*clamp(abs(at.y),0.f,max(.001f,width-.26))),p.frame);
 float force=p.orbit.w*overtop(wet,q,p,x);
 float4 rib=ribAt(ribsNow+(p.frame&1)*2*ribs,bowStation(x,q.keel,p.hull),signZ);
 float heightOfLip=wet.x+.78*rib.x;
 float crest=force*exp(-2.16*max(0.f,edge));
 float apron=force*smoothstep(deckLevel(x)-1.6,deckLevel(x)+.5,heightOfLip);
 // The water clinging to the rail draws out into narrow threads as
 // the wave falls away. Use the actual downward rail speed and remaining
 // water depth so the falling sheet does not track the rising crest.
 float release=smoothstep(.06,1.6,-wet.y)*(1.-smoothstep(.02,.72,force));
 float trail=release*smoothstep(.04,.41,film.x);
 float2 phase=float2(x+3.8*p.t,abs(at.y)+2.9*p.t+1.5*at.y/(1.+abs(at.y)));
 float noiseY=float(noise.sample(tile,phase*.31,level(2)).x)-.5;
 float thickness=.38+.67*noiseY+.14*sin(5.2*x+10.*p.t);
 float level=deckLevel(x);
 // A raised aerated nose runs along the leading depth contour;
 // its height falls away as velocity decays on the drying deck.
 float kinetic=saturate(length(film.zw)*.32);
 float tongue=kinetic*film.x*(1.-film.x);
 float height=level+.052+.265*film.x+thickness*crest+(.35+.32*noiseY)*tongue;
 float rim=min(heightOfLip-.28,level)-.64;
 // Cap the exposed fall; the overside mesh stops near the upper wale.
 height=mix(height,max(level-2.9,rim),smoothstep(.02,.88,outside));
 height+=sin(3.141593*outside)*apron*(.81+1.21*noiseY);
 at.y-=signZ*outside*(.52+.18*noiseY)*(1.-apron);
 float3 world=q.o+(q.a*x+q.b*height+q.c*at.y)*p.scale;
 float overlap=smoothstep(.0,.54,outside);
 float contact=mix(max(.83*crest,film.x),max(apron,.46*trail),overlap);
 float opacity=smoothstep(.01,.33,p.orbit.w)*smoothstep(.045,.36,contact)*(1.-smoothstep(.47,1.,outside));
 opacity*=1.-.45*smoothstep(.0,.33,outside);
 opacity*=smoothstep(10.71,11.14,x)*(1.-smoothstep(17.27,17.9,x));
 // Two overlapping characteristics advect fragments with the local
 // film. Keeping each path short bounds UV stretch on reversals.
 float seconds=p.t/.82;
 float2 age=(fract(seconds*1.85+float2(0,.5))-.5)/1.85;
 float2 speed=clamp(film.zw,-3.7f,3.7f);
 float skirt=smoothstep(.0,.62,outside);
 speed.y=mix(speed.y,signZ*clamp(-wet.y,-4.f,4.f),skirt);
 float2 coord=at+float2(.17*noiseY,clamp(at.y*2.,-1.f,1.f)*(level-height)*.52);
 float4 lanes=coord.xyxy-speed.xyxy*age.xxyy;
 return {projectHull(world,p),world,lanes,float4(opacity,contact,force,film.x),float3(outside,trail,tongue)};
}
fragment half4 boreF(BoreVertex in [[stage_in]],texture2d<half> noise [[texture(0)]],
 texture2d<half> light [[texture(1)]],constant Params& p [[buffer(0)]]){
 float3 D=cross(dfdx(in.world),dfdy(in.world));
 float3 normal=D*rsqrt(max(1.e-14f,dot(D,D)));
 float blend=smoothstep(.0,1.,abs(2.*fract(p.t/.82*1.85)-1.));
 float4 lanes=in.lanes;
 float3 a=float3(noise.sample(tile,lanes.xy*float2(.18,.27)).xyz);
 float3 b=float3(noise.sample(tile,lanes.zw*float2(.18,.27)).xyz);
 float3 coarse=mix(a,b,blend);
 float3 fine=mix(float3(noise.sample(tile,lanes.xy*.69+.21*a.xy).xyz),
                 float3(noise.sample(tile,lanes.zw*.69+.21*b.xy).xyz),blend);
 float lace=1.-smoothstep(.02,.18,fine.z);
 float foam=smoothstep(.21,.84,coarse.r+.58*(fine.y-.5)+.27*in.wet.z+.12*in.wet.w);
 // Aeration peaks at the advancing front. The thinning tail breaks
 // into filaments before exposing the specular wet-plank shading.
 float tail=1.-smoothstep(.08,.47,in.wet.w);
 float breakup=saturate(.32*tail+.53*in.spill.x+.25*in.spill.y);
 float field=.48*coarse.r+.37*fine.g+.15*lace;
 float gap=field-(.23+.35*breakup);
 float aa=clamp(fwidth(gap),.045f,.16f);
 float skin=smoothstep(-aa,aa,gap);
 float lip=1.-smoothstep(.02,.09+aa,abs(gap));
 float mass=saturate(in.wet.y+.94*(coarse.g-.5)+.65*(fine.r-.5));
 float alpha=in.wet.x*saturate(mass+in.spill.z*.65)*(.27+.61*skin)*(.63+.27*foam+.1*lace);
 alpha*=1.-breakup*(1.-skin);
 if(alpha<.018)discard_fragment();
 float3 L=sunDir(p);
 Lighting E=incident(light,p.cam+in.world.xz-L.xz*(in.world.y+p.eye)/L.y,p);
 float face=abs(dot(normal,L));
 float3 body=mix(float3(.041,.255,.322),float3(.204,.569,.612),coarse.y)*(.62+.44*E.ambient);
 float3 water=mix(body,whiteWater(E,face,.93),saturate(.09+.56*foam+.29*lace+.32*lip+.46*in.spill.z));
 return half4(half3(shoulder(sceneLight(water,p))),half(alpha));
}
