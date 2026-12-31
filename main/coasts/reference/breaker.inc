kernel void rollStep(constant Params& p [[buffer(0)]],device const Pose& q [[buffer(1)]],
 device const float4* wet [[buffer(2)]],device float4* states [[buffer(4)]],
 texture2d<half> noise [[texture(2)]],uint i [[thread_position_in_grid]]){
 float x=stationX(i%ribs),side=i<ribs?-1.:1.;
 float t=p.t/.82,dt=min(.067f,p.dt/.82);
 float along=bowAbscissa(x,q.keel,p.hull);
 // Project the wet line on each side into the heeled hull frame. The
 // shared keel probe alone cannot pin a breaking lip to the weather bow.
 float4 contact=contactLine(wet,along,side);
 float localY=clamp(contact.x,-2.88f,4.42f);
 float tip=hullRange(localY,p.hull).y;
 along=min(along,tip+.04);
 float width=sectionWidth(along,localY,p.hull);
 float2 root=q.a.xz*along+q.b.xz*localY+q.c.xz*(side*width);
 float flare=clamp((sectionWidth(along-.56,localY,p.hull)-width)*1.78,0.f,1.3f);
 float speed=saturate(p.speed/15.5);
 float wetFraction=smoothstep(-2.46,-.48,localY);
 // Inward normal speed also depends on the flare and the rate of
 // rotation about the buoyancy centre. The windward and leeward sides
 // can shed their crests at quite different times.
 float advance=saturate(speed+side*(q.rate.z*.13-p.rudder*.23)*speed);
 float splitting=wetFraction*advance*(.58+.74*flare+.14*max(0.f,contact.y));
 states[(12+2*(p.frame&1))*ribs+i]=float4(root,localY,splitting);
 float2 at=p.track+root;
 float2 n=float2(noise.sample(tile,at/10.+float2(.062,-.033)*t,level(1.5)).rg)-.5;
 float slam=saturate(.56*contact.w+.39*q.slam+.12*max(0.f,contact.y));
 float entry=smoothstep(-1.57,.08,contact.x);
 float weight=powr(smoothstep(7.86,15.6,x),.68f)*(1.-smoothstep(16.98,18.28,x));
 float impulse=(.34*speed+1.02*speed*speed)*(.70+.31*entry+.43*slam);
 impulse+=.64*slam*smoothstep(.28,1.,p.rough)*entry;
 impulse*=(1.-.55*side*p.rudder)*(.66+.72*flare)*(.14+.86*wetFraction);
 impulse+=.32*splitting*(.62+.38*speed);
 float impactRate=saturate((contact.y-.28)*.31)*smoothstep(-.4,1.27,contact.x);
 float piled=saturate((p.load-.6)*2.63);
 impulse*=1.+(.24+.26*piled)*impactRate+.15*piled*speed;
 impulse*=1.-.47*smoothstep(1.0,4.3,-contact.y)*(1.-entry);
 // Water piling up along the flared forefoot spreads aft with the
 // pressure front. A raised stem sheds its remaining sheet.
 float crash=smoothstep(.04,.85,q.encounter.x)*entry;
 impulse*=mix(.56,1.,entry)+.41*crash;
 float pulse=sin(4.47*t+.69*x+side*.4+1.43*n.x)*sin(2.91*t+.28*x+side*.68);
 float stem=smoothstep(14.9,17.2,x)*(1.-smoothstep(17.73,18.28,x));
 float wedge=stem*smoothstep(.28,1.92,contact.x)*(.47*speed+.64*crash);
 float drive=(impulse*weight+wedge)*clamp(.96+.75*n.x+.56*n.y+.18*pulse,.26f,1.48f);
 drive*=1.-.63*smoothstep(17.53,18.27,x);
 device float4* old=states+(1-(p.frame&1))*2*ribs;
 float4 a=p.frame?ribAt(old,x+dt*(.58*p.speed+.48),side):float4(drive,0,0,0);
 // Carry the encounter past the shoulder even after the stem clears
 // the crest. Two independent banks prevent cross-talk when heeled.
 float section=18.-float(i%ribs)/3.;
 float4 history=p.frame?rushAt(states+(8+2*(1-(p.frame&1)))*ribs,section+dt*(.87*p.speed+1.35),side):float4(0);
 if(!p.frame || section>17.8 || p.speed<.04)history=0;
 float load=smoothstep(.55,.98,p.load)*smoothstep(.23,.67,p.rough)*smoothstep(2.,12.,p.speed);
 float strike=load*q.encounter.x*exp(-.85*(section-foreWater(p.hull)+1.)*(section-foreWater(p.hull)+1.));
 strike*=clamp(.86+.26*entry+.23*slam-.22*side*p.rudder,.22,1.38);
 float rush=mix(history.x*exp(-dt*.58),strike,1.-exp(-dt*17.*smoothstep(foreWater(p.hull)-2.3,foreWater(p.hull)-.81,section)));
 float bubbles=mix(history.y*exp(-dt*.43),rush,1.-exp(-dt*4.8));
 // A heavy stem sends a short packet of water aft. Use the remaining
 // channels in the existing pressure bank. Positive relative immersion
 // pumps the sheet, then its drain feeds a second, wider return splash.
 // A ship losing speed in the wave still has vertical entry momentum.
 float lift=0.,collapse=0.;
 if((!p.hull||p.hull>=5) && p.orbit.w>.002){
   float4 rail=contactLine(wet,section,side);
   float bury=smoothstep(-.28,1.62,rail.x);
   float up=smoothstep(.18,4.6,rail.y);
   float active=p.orbit.w*(.67+.33*piled)*smoothstep(.45,4.5,p.speed);
   float end=foreWater(p.hull);
   // Sample the shoulder on this hull, at its actual waterline. A blunt
   // stem splits a broader mass of water on entry than a fine run.
   if(p.hull>=5)active*=clamp(.51+.19*halfBeam(end-3.6,p.hull),.72f,1.18f);
   float stemBand=smoothstep(end-6.44,end-1.34,section)*(1.-smoothstep(end-.4,end+.45,section));
   float influx=active*stemBand*bury*saturate(.83*up+.43*q.slam+.29*q.encounter.x);
   float swept=history.z*exp(-dt*(1.26+1.61*smoothstep(.8,4.,-rail.y)));
   lift=mix(swept,max(influx,swept),1.-exp(-dt*13.));
   collapse=mix(history.w*exp(-dt*.62),lift,1.-exp(-dt*(lift>history.w?3.1:.37)));
 }
 states[(8+2*(p.frame&1))*ribs+i]=float4(rush,bubbles,lift,collapse);
 drive+=1.12*load*crash*weight*(.72+.38*slam);
 // An implicit damped spring follows the encounter. A crest tips when
 // loading outruns its foot, then falls into a delayed plunge.
 float v=(a.y+dt*268.*(drive-a.x))/(1.+dt*19.+dt*dt*268.);
 float h=clamp(a.x+dt*v,0.f,4.85f);
 float overturn=smoothstep(.18,1.23,h+.054*max(0.f,v)+.22*slam+.31*n.y);
 float air=mix(a.z,overturn,1.-exp(-dt*13.));
 float impact=mix(a.w,air*saturate(.48*h+.22*max(0.f,-v)+.32*slam),1.-exp(-dt*7.5));
 states[(p.frame&1)*2*ribs+i]=float4(h,v,air,impact);
 // A second bank stores material thickness loss, holes, ligament release
 // and lingering entrained air. Never advect a hole across the cutwater.
 device float4* film=states+4*ribs;
 float4 prev=p.frame?ribAt(film+(1-(p.frame&1))*2*ribs,x+dt*(.72*p.speed+.41),side):float4(0);
 float shear=p.frame?abs(ribAt(old,x-.32,side).x-ribAt(old,x+.32,side).x):0.;
 float strain=saturate(shear*.78+abs(v)*.097+.36*air+.31*impact);
 float stretch=mix(prev.x,strain,1.-exp(-dt*10.));
 float drain=smoothstep(.25,.82,stretch+.48*n.y+.22*n.x)*air;
 float holes=mix(prev.y,drain,1.-exp(-dt*(drain>prev.y?13.:4.)));
 float burst=saturate(1.75*max(0.f,drain-prev.y)+.6*holes*impact+.67*crash);
 float fog=mix(prev.w,burst,1.-exp(-dt*4.6));
 film[(p.frame&1)*2*ribs+i]=float4(stretch,holes,burst,fog);
}
// Shared by the mesh and the emitter to keep spindrift attached to the lip.
float3 sectionBase(device const Pose& q,float4 root,float x,float side,float outward){
 float2 f=normalize(q.a.xz),r=float2(-f.y,f.x);
 // A thin forward jet peels off along the two sides of the cutwater.
 float angle=.37*smoothstep(12.6,17.8,x)*saturate(root.w);
 float2 at=root.xy+(side*r+angle*f)*outward;
 return float3(at.x,0,at.y);
}
float surfaceHeight(float2 pos,constant Params& p,texture2d_array<half> d,texture2d<half> wake){
 float2 world=pos*p.scale+p.cam+p.focus;
 float2 u=world-float2(d.sample(tile,world/sizes[0],0,level(0)).xz);
 float3 a=float3(d.sample(tile,u/sizes[0],0,level(0)).xyz);
 float3 b=float3(d.sample(tile,u/sizes[1],1,level(0)).xyz);
 return (a.y+b.y+float(d.sample(tile,(u-b.xz)/sizes[2],2,level(0)).y))/p.scale+sampleTrail(wake,pos).x;
}
// Each side is a continuous sheet with an overhanging throat. The folded underside
// returns toward the hull before the bore fans out along the sea surface.
// (outward reach, elevation, foam, cavity shadow)
constant float4 profile[]={
 {-.24,-.28,0,0},{-.06,.24,.14,0},{.12,.58,.18,0},{.30,.84,.24,0},
 {.46,.97,.39,0},{.62,1.,.54,0},{.78,.97,.78,0},{.91,.90,.98,0},
 {1.,.77,1.,0},{1.035,.62,.94,.1},{1.015,.51,.83,.3},{.94,.49,.60,.53},
 {.84,.56,.24,.78},{.73,.61,.10,.85},{.64,.52,.06,.79},{.63,.36,.10,.51},
 {.71,.21,.15,.29},{.86,.13,.24,.13},{1.04,.10,.51,0},{1.22,.09,.47,0},
 {1.42,.035,.25,0},{1.63,-.07,.11,0},{1.87,-.29,0,0}
};
struct RollV{float4 position [[position]];float3 point;float2 coord;float4 shade;float band;float2 sheet;float2 membrane;float3 surge;};
vertex RollV rollerV(uint id [[vertex_id]],uint instance [[instance_id]],constant Params& p [[buffer(0)]],
 device const Pose& q [[buffer(2)]],device const float4* states [[buffer(5)]],
 texture2d_array<half> d [[texture(0)]],texture2d<half> noise [[texture(2)]],texture2d<half> wake [[texture(4)]]){
 int j=id/23,k=id%23;
 float side=instance?1.:-1.,x=stationX(j);
 float4 root=states[(12+2*(p.frame&1)+instance)*ribs+j];
 device const float4* row=states+((p.frame&1)*2+instance)*ribs;
 // Low pass only the geometry. Very short crests are better represented
 // by droplet release than by stretching a triangle across the stem.
 float4 a=.44*row[j]+.18*(row[max(j-1,0)]+row[min(j+1,ribs-1)])
          +.10*(row[max(j-3,0)]+row[min(j+3,ribs-1)]);
 float4 c=profile[k];
 float4 film=states[(4+(p.frame&1)*2+instance)*ribs+j];
 float2 surge=rushAt(states+(8+2*(p.frame&1))*ribs,bowAbscissa(x,q.keel,p.hull),side).zw;
 surge*=smoothstep(7.87,10.4,x)*(1.-smoothstep(17.6,18.26,x));
 float thrust=surge.x,draining=surge.y;
 float h=a.x- .46*max(0.f,a.x-2.3);
 float fall=saturate(.14*a.z+.93*a.w-.136*a.y);
 h+=thrust*(1.12-.19*h);
 fall*=1.-.48*thrust;
 float2 at=p.track+root.xy;
 float2 grain=float2(noise.sample(tile,at/6.1+float2(.103,-.073)*p.t,level(2.65)).xy)-.5;
 float fringe=smoothstep(4.,8.,float(k))*(1.-smoothstep(10.,15.,float(k)));
 float fold=sin(3.95*x+1.88*p.distanceRun+2.3*grain.y);
 float shred=sin(6.75*x+2.35*p.distanceRun+3.4*grain.x)+.57*fold;
 float tornEdge=smoothstep(1.,5.,float(k))*(1.-smoothstep(9.,14.,float(k)));
 h*=1.+thrust*tornEdge*(.086*shred+.21*grain.y);
 float tip=fringe*(.18*grain.x+.128*grain.y+.032*fold);
 float torn=saturate(.64*fall+.45*film.y+.26*fold+.45*grain.x);
 float ratio=mix(float(k)/16.-.15,c.x,smoothstep(.08,.85,h)*(.88+.12*a.z))+.63*tip;
 ratio+=fringe*(.15*torn+.21*film.z);
 ratio+=.12*film.y*fringe*fold;
 ratio+=smoothstep(.08,.82,h)*(.19*grain.x+.12*grain.y+.026*fold)*smoothstep(0.,6.,float(k));
 // The attached face stays compact while rising. Its crest tips
 // outward, folds down and sweeps back as the pressure is released.
 float spread=.73+.31*saturate(root.w)+.23*a.w+.16*thrust+.31*draining;
 float3 point=sectionBase(q,root,x,side,ratio*reachOf(a)*spread);
 // At the cutwater the lip fans forward as well as outboard.
 point.xz+=q.a.xz*(smoothstep(15.2,17.7,x)*fringe*.45*min(1.8f,h));

 float rise=(c.y*(.97-.27*fall)+tip-fringe*torn*.15)*h;
 // Sweep the top of each breaker back down its own shoulder and let
 // the leading lip fall away in front of the roller.
 float aft=smoothstep(.52,1.62,c.x)*fall;
 point.xz-=q.a.xz*(.34*fringe+.49*aft)*min(h,2.1)*saturate(p.speed/13.);
 rise-=.14*h*aft;
 float lip=smoothstep(3.,9.,float(k))*(1.-smoothstep(14.,20.,float(k)));
 point.xz-=q.a.xz*lip*(.29*thrust+.92*draining);
 rise-=lip*draining*min(1.1f,.39*h);
 // Recess the first edge in the water, run a film up the timber and
 // blend into the displaced sea on the outer edge. Suppress dry bow foam.
 float run=surfaceHeight(point.xz,p,d,wake);
 float waterline=root.z*q.b.y+q.a.y*dot(root.xy,normalize(q.a.xz))+q.c.y*dot(root.xy,normalize(q.c.xz))+(q.o.y+p.eye)/p.scale;
 float rootBand=1.-smoothstep(.0,4.5,float(k));
 point.y=mix(run,clamp(waterline,run-.26,run+.24),rootBand)+rise-.041;
 point.y+=.076*root.w*rootBand;
 if(k==0)point.y=min(point.y,run-.11);
 float3 wp=float3(p.focus.x,-p.eye,p.focus.y)+p.scale*point;
 float2 fluid=point.xz+p.track;
 return {projectHull(wp,p),wp,fluid,
         float4(c.z,c.w,h,torn),float(k),
   float2((x+p.distanceRun*.34)*1.3, .151*k-p.t*2.31+side*31.),film.xy,float3(surge,point.y-run)};
}
fragment half4 rollerF(RollV in [[stage_in]],constant Params& p [[buffer(0)]],
 texture2d<half> noise [[texture(0)]],texture2d<half> light [[texture(1)]]){
 float k=in.band;
 float2 st=in.sheet;
 float3 bulk=float3(noise.sample(tile,in.coord*.34+st*.08).xyz);
 float3 fizz=float3(noise.sample(tile,(st+.88*bulk.xy)*.62).xyz);
 float3 fine=float3(noise.sample(tile,(st+.63*fizz.xy+.12*bulk.xy)*1.95).xyz);
 float3 V=normalize(-in.point);
 float3 grad=cross(dfdx(in.point),dfdy(in.point));
 float3 N=grad*rsqrt(max(dot(grad,grad),1e-18f));
 if(dot(N,V)<0)N=-N;
 N=normalize(N+.4*(bulk-.5)+.37*(fizz-.5));
 Lighting E=incident(light,in.point.xz+p.cam,p);
 float facing=saturate(.36+.59*dot(N,sunDir(p)));
 float fresnel=powr(1.-saturate(dot(V,N)),3.f);
 float glitter=powr(saturate(dot(N,normalize(V+sunDir(p)))),38.f)*E.sun;
 float air=in.shade.x,shadow=in.shade.y,fall=in.shade.w;
 float lace=1.-smoothstep(.055,.23,fizz.z+.2*(fine.y-.5));
 float rip=.96*(bulk.x-.5)+.79*(fizz.y-.5)+.48*(fine.y-.5);
 float froth=smoothstep(.09,.96,.53*air+.096*fall+.23*lace+rip+.35*(fine.x-.5));
 float fringe=smoothstep(3.,8.,k)*(1.-smoothstep(9.,13.,k));
 float veil=smoothstep(-.39,.06,rip+.16-.21*fringe);
 // Holes open where the stretched sheet is thin. Transport the breakup
 // coordinates with the ship's travelled distance and down the face.
 float2 membrane=in.membrane;
 float mass=saturate(1.19*in.surge.x+.57*in.surge.y);
 float aperture=smoothstep(4.4,9.,k)*membrane.y*(1.-mass*.41);
 float field=.39*fizz.y+.28*bulk.x+.33*fine.x;
 float gap=field-(.20+.41*aperture+.065*membrane.x);
 float aa=clamp(.55*fwidth(gap),.035f,.16f);
 float open=smoothstep(-aa,aa,gap);
 float laceEdge=1.-smoothstep(aa*.54,aa+.065,abs(gap));
 froth=mix(froth,1.,laceEdge*fringe*membrane.x);
 float fit=smoothstep(.07,3.7,k)*(1.-smoothstep(9.,15.5,k));
 float tear=smoothstep(-.29,.04,rip+.25-.44*fall+.14*(fine.x-.5));
 fit*=mix(1.,open,saturate(1.86*aperture));
 fit*=mix(1.,tear,.68*fringe)*(1.-.62*smoothstep(7.8,10.5,k));
 fit*=smoothstep(.023,.31,in.shade.z)*(.28+.72*veil);
 // A translucent green pressure face stays solid under the torn edge.
 // Keep the flyaway layer porous so the ship silhouette reads through.
 float body=smoothstep(.15,2.15,k)*(1.-smoothstep(4.,9.,k));
 fit=max(fit,mass*body*(.58+.42*veil));
 froth=mix(froth,saturate(.29*froth+.26*lace+.73*fringe+.66*rip),mass*body);
 float breakup=.64*rip+.46*(fine.y-.5)+.32*(bulk.z-.5);
 float cusp=smoothstep(1.6,4.7,k)*(1.-smoothstep(5.9,8.,k));
 float shallow=smoothstep(.03,.72,in.surge.z+.47*breakup);
 float fray=smoothstep(-.31,.12,breakup+.04);
 fit*=mix(1.,(.15+.85*shallow)*(.29+.71*fray),mass);
 fit*=1.-mass*cusp*(1.-fray)*.78;
 froth+=mass*cusp*(1.-froth)*smoothstep(-.045,.32,breakup);
 if(fit<.015)discard_fragment();
 float3 deep=mix(float3(.034,.262,.355),float3(.095,.214,.266),E.veil);
 float3 green=mix(float3(.088,.47,.53),float3(.171,.347,.40),E.veil);
 float3 water=mix(deep,green,saturate(.12+facing*.51+.43*air))*(.52+.51*E.ambient);
 water+=float3(.48,.79,.93)*(.38*fresnel+.27*glitter);
 float lobe=forwardScatter(-V,sunDir(p))*E.sun;
 float translucent=air*(1.-shadow)*(1.-froth);
 water+=float3(.19,.54,.52)*lobe*translucent;
 float3 col=mix(water,whiteWater(E,facing,.55+.45*air)+sunlightColor(p)*lobe*.22,froth);
 col*=1.-shadow*.45;
 float opacity=fit*saturate(.47+air*.35+shadow*.19+.26*rip+.28*body*mass);
 return half4(half3(shoulder(sceneLight(col,p))),half(opacity));
}
