// Normal slopes RG, mineral value with occlusion B, perceptual roughness A.
// Layer 0 chalk, 1 sandstone, 2 basalt, 3 wave-worn breccia.
struct RockSurface {float rough,film,hard;};
float breakerPhase(float d,float2 q,float t);
RockSurface mineralSurface(float kind,float3 P,thread float3& N,thread float3& paint,
                            float3 grain,float3 fleck,constant Params& p,texture2d_array<half> stone,texture2d<half> tideLine){
    float3 base=N;
    // Steepen the lithified joints by blending the face gradient
    // back into the field normals only on resolved, near faces.
    float3 edgeX=dfdx(P),edgeY=dfdy(P);
    float3 geometric=cross(edgeX,edgeY);
    geometric*=rsqrt(max(dot(geometric,geometric),1.e-12f));
    geometric*=select(-1.f,1.f,dot(geometric,N)>0.);
    float weight=1.-smoothstep(.12,.56,max(length(edgeX),length(edgeY)));
    // Use the resolved hard plane as the tangent frame. Do not discard
    // the blended normal when applying small-scale relief.
    float alignment=saturate(dot(N,geometric));
    float crease=1.-smoothstep(.57,.996,alignment);
    base=normalize(mix(N,geometric,(kind==10.?.37:kind==13.?.49:kind==11.?.19:.22)*weight*(.35+.65*crease)));
    float wallness=1.-smoothstep(.4,.95,base.y);
    bool chalk=kind==11. || kind==12.;
    bool bedrock=kind==1.;
    uint type=chalk?0u:kind==13.?2u:kind==14.?3u:1u;
    float scale=type==0?14.2:type==1?16.8:type==2?8.3:3.73;
    if(kind==8.)scale*=.64;
    float dip=chalk?.082:.182;
    float bed=P.y+P.x*dip-P.z*(chalk?.041:.117)+.084*sin(.136*P.x+.34*P.z);
    float3 uv=float3(P.x-.14*P.y,bed+grain.x*.14,P.z+.11*P.y)/scale;
    float3 wt=base*base;
    wt*=wt;wt/=max(.001f,wt.x+wt.y+wt.z);
    float4 front=float4(stone.sample(aniso,uv.xy,type));
    float4 side=float4(stone.sample(aniso,uv.zy,type));
    float4 cap=float4(stone.sample(tile,uv.xz,type));
    float4 field=front*wt.z+side*wt.x+cap*wt.y;
    float3 dp=float3(front.r-.5,front.g-.5,0)*wt.z+
              float3(0,side.g-.5,side.r-.5)*wt.x+float3(cap.r-.5,0,cap.g-.5)*wt.y;
    float3 local=float3(P.x+.34*P.z,P.y+.61*P.z,.0);
    float4 micro=float4(stone.sample(tile,(local.xy+.09*grain.xy)/3.27,type));
    dp+=float3(micro.x-.5,micro.y-.5,.61*(micro.y-.5))*.47;
    float hard=bedrock?smoothstep(.075,.71,wallness+grain.y*.25):1.;
    // Fine granular relief complements the wider fracture planes.
    float3 fracture=float3(grain.z*.17,grain.x*.28,fleck.z*.16);
    dp+=fracture-base*dot(fracture,base);
    float pert=type==0?3.04:type==1?3.36:3.15;
    N=normalize(base+(dp-base*dot(dp,base))*pert*(.4+.6*hard));
    float mineral=field.b*(.58+.48*micro.b+.22*grain.y+.32*fleck.x);
    float patina=micro.b-.75+.33*fleck.y-.18*grain.x;
    mineral*=clamp(1.+patina*.47,.68,1.16);
    float weather=saturate(.53+1.5*grain.x+.82*grain.y+.31*fleck.y);
    float porous=saturate(1.03-.61*micro.b+.42*fleck.y);
    float3 tone;
    if(chalk){
        // Washed faces, soft friable beds, ochre seepage from the grass
        // margin. Dark flint lenses end before reaching the next joint.
        float rill=float(stone.sample(tile,float2(P.x+.6*P.z-.12*P.y,bed*.086)/11.,0).b);
        float oxide=smoothstep(.0,.161,.76-rill+grain.y*.29+fleck.x*.16);
        float bedding=abs(fract(bed*.182+.096*grain.y+.025*fleck.z)-.5);
        float horizon=1.-smoothstep(.003,.042,bedding);
        mineral*=1.-horizon*(.123+.15*porous);
        float lenses=smoothstep(.946,.998,sin(.85*bed+.12*fleck.y))*smoothstep(.047,.21,grain.x+fleck.y);
        tone=mix(float3(.935,.969,.991),float3(.916,.786,.625),oxide*.89);
        float spall=smoothstep(.125,.42,weather*.51+porous*.37-.245);
        tone*=.944-.164*spall+.086*weather;
        float stain=smoothstep(.09,.46,grain.y+.83*fleck.x+.33*porous);
        tone*=mix(float3(1.),float3(.816,.75,.69),stain*.56);
        tone*=1.215*mineral*(1.-.39*lenses);
        if(kind==11.)tone=mix(tone,float3(.45,.561,.222),smoothstep(.55,.94,base.y)*.67);
    }else if(type==1){
        float iron=smoothstep(-.19,.24,.41*grain.x+.24*fleck.z+.153*sin(.79*bed+.38*grain.y));
        tone=mix(float3(.756,.882,1.014),float3(1.127,.996,.891),iron)*mineral*1.39;
        float ledge=bed+.37*grain.y+.26*micro.y+.23*field.b;
        float vein=1.-smoothstep(.006,.066,abs(fract(.446*ledge)-.52));
        float layers=.976+.121*sin(1.285*ledge+.32*cos(ledge*.37))-.108*vein;
        float striation=ledge*.684+.14*micro.b+.073*grain.x+.241*sin(.63*ledge+.83*grain.y)+.47*field.b;
        float seam=abs(fract(striation)-.5);
        float crack=1.-smoothstep(.0,.079,seam);
        float lips=1.-smoothstep(.029,.141,abs(fract(striation-.12)-.5));
        float strata=smoothstep(-.078,.22,field.a-.716+.42*grain.y+.53*patina+.21*fleck.x);
        N=normalize(N+float3(.046,.31,-.042)*strata*weight*(lips-crack));
        layers*=1.+weight*strata*(.056*lips-.148*crack);
        tone*=layers*(.86+.25*weather);
    }else if(type==2){
        float split=P.x+.23*P.z+.128*P.y+.156*grain.y+.056*fleck.x;
        float joints=abs(fract(split*.612+.174*sin(split*.82))-.5);
        float ridge=(1.-smoothstep(.006,.076,joints))*weight*smoothstep(-.09,.17,.83*grain.y+.73*fleck.x+.12);
        mineral*=1.-.37*ridge;
        N=normalize(N+ridge*float3(.32,.067,-.082));
        float glaze=smoothstep(.69,.88,micro.a+.43*grain.x);
        tone=mix(float3(.889,.963,1.012),float3(1.32,1.118,.897),glaze)*mineral*1.72;
        float seam=smoothstep(.87,.999,sin(bed*2.34+grain.x*.81+field.b*2.1));
        float inclusion=smoothstep(.46,.94,field.a*1.1-fleck.y*.49);
        tone*=.856+.25*weather-.19*seam;
        tone*=mix(float3(1.17,1.04,.929),float3(.843,.948,1.),inclusion);
    }else{
        tone=mix(float3(.854,.934,1.055),float3(1.147,1.022,.903),smoothstep(-.16,.19,grain.y))*mineral*1.43;
    }
    if(kind==10.){
        // Differential erosion along the dipping beds. The exposed
        // upper lip catches the sky while the lower lip stays recessed.
        float h=P.y+.142*(P.x+141.)-.076*(P.z-142.)+.24*grain.x+.118*patina;
        float q=h*.43+.137*sin(h*1.79+.084*P.x)+.1*field.g;
        float opening=abs(fract(q)-.5);
        float fault=1.-smoothstep(.004,.092,opening);
        float rib=smoothstep(.066,.125,opening)*(1.-smoothstep(.13,.21,opening));
        float mask=smoothstep(.16,.68,.87*weather+.097+grain.y);
        tone*=1.+(.11*tanh(11.*(fract(q)-.5))*rib-.276*fault)*mask;
        N=normalize(N+float3(.012,.167,-.026)*(rib-fault)*weight*mask);
        float oxide=smoothstep(.02,.47,grain.x+.63*patina+.21*sin(.61*bed));
        tone*=mix(float3(.949,.991,1.011),float3(1.046,.899,.758),oxide);
    }
    float3 soil=paint*float3(.93,1.,.86)*(.98+.27*grain.y+.17*fleck.y+.44*(micro.b-.71));
    paint=mix(soil,paint*tone,hard);
    float high=smoothstep(3.,10.,P.y);
    float lichen=smoothstep(.16,.45,.42*base.y+.44*grain.y+.36*fleck.x-.071);
    float grass=high*hard*lichen;
    paint=mix(paint,paint*float3(.65,.695,.379),grass*(kind==11.?.76:.52));
    float rough=clamp(.84*field.a+.16*micro.a+.061*fleck.y,.26,.97);
    if(hard<.036 || (P.y>5.4 && p.climate.y<.002))return {rough,0.,hard};
    float2 uvShore=(P.xz+float2(512.,-96.))/float2(1024,256);
    float2 trace=float2(tideLine.sample(lin,uvShore,level(0)).xy);
    float bias=.158*grain.x+.111*fleck.y+.14*(field.a-.62);
    float level=P.y+bias+.13*fleck.x-.18*patina;
    float impact=trace.x;
    float reach=trace.y;
    float retreat=max(0.f,reach-impact);
    float slope=saturate(1.-abs(base.y));
    float drag=smoothstep(.49,.93,field.a);
    float runoff=sin(2.87*P.y+p.t*(1.48+1.91*slope)+7.3*grain.x+2.4*patina);
    float drip=(.14*runoff+.31*grain.y+.081*fleck.x)*saturate(retreat*1.5);
    float wet=(1.-smoothstep(-.086,.172,level-reach-drip))*hard;
    float soak=(1.-smoothstep(.79,2.22+1.26*p.rough,level))*hard;
    // Exposed ledges catch rain as well as spray. Rainwater drains off
    // steep facets and collects preferentially in recesses.
    wet=max(wet,p.climate.y*hard*(.25+.75*saturate(.24+base.y))*(1.-.41*drag));
    float splash=smoothstep(.31,.79,level)*(1.-smoothstep(1.7,2.35,level));
    float algae=splash*saturate(2.43*(grain.x+.21)+1.56*fleck.y-.1)*hard;
    paint=mix(paint,paint*float3(.384,.482,.214),algae*.74);
    float shells=smoothstep(.77,.94,micro.b+.36*fleck.y)*smoothstep(.03,.28,grain.y+fleck.x)*splash;
    float rim=smoothstep(.31,.9,level)*(1.-smoothstep(1.34,1.9,level));
    paint*=1.-.27*rim*porous;
    paint=mix(paint,float3(.799,.747,.596),shells*hard*.66);
    paint*=mix(float3(1.),float3(.422,.471,.524),soak);
    paint*=1.-.139*wet;
    // The very shallow concavities in the upper face of a flat boulder
    // retain sky-reflecting water even between two incoming sets.
    float pools=smoothstep(.77,.966,base.y)*smoothstep(.16,.41,.79-field.b+.31*grain.x);
    float facing=saturate(.45+.55*N.y);
    float film=saturate(wet*(.85+.15*facing)+pools*(1.-smoothstep(2.1,4.2,P.y)));
    N=normalize(mix(N,float3(0,1,0),pools*film*.85));
    float fizz=smoothstep(.24,1.21,impact)*(1.-smoothstep(.0,.31,abs(level-impact+.11*fleck.y)));
    paint=mix(paint,float3(.658,.759,.742),.42*fizz*hard);
    return {mix(rough,.119+.137*rough,film),film,hard};
}
float3 stoneSpecular(RockSurface s,float3 eye,float3 normal,float3 sun,
                     float visibility,Lighting E,constant Params& p,texture2d<half> sky){
    // GGX lobe with Schlick Fresnel and height-correlated Smith masking.
    float3 V=normalize(eye),H=normalize(V+sun);
    float nv=max(.02f,dot(normal,V)),nl=saturate(dot(normal,sun));
    float nh=saturate(dot(normal,H)),vh=saturate(dot(V,H));
    float a=max(.062f,s.rough*s.rough),a2=a*a;
    float den=(nh*nh*(a2-1.)+1.);
    float D=a2/(3.14159265*den*den+.00001);
    float G=.5/max(.03f,nl*sqrt(nv*nv*(1.-a2)+a2)+nv*sqrt(nl*nl*(1.-a2)+a2));
    float F=.038+.962*powr(1.-vh,5.f);
    float beam=saturate(E.sun)*visibility*(1.-p.overcast);
    float radiance=D*F*G*nl;
    float3 direct=sunlightColor(p)*(radiance/(1.+.91*radiance))*beam*s.hard;
    float3 R=reflect(-V,normal);
    float3 vault=mix(float3(.72,.813,.826),float3(.24,.48,.71),saturate(R.y*1.9));
    if(s.film>.006 && R.z>.12 && R.y>0.){
        float2 uv=float2(.5+focal*p.height/p.width*R.x/R.z,1.-focal*R.y/(skyline(p)*R.z));
        float mask=smoothstep(.0,.136,min(min(uv.x,1.-uv.x),min(uv.y,1.-uv.y)));
        vault=mix(vault,float3(sky.sample(skyRound,skyLook(R,p),level(0)).rgb),mask*.81);
    }
    float rim=.143+.64*powr(1.-nv,3.6f);
    float3 env=vault*s.film*rim*E.ambient*smoothstep(-.27,.18,R.y);
    return direct+env;
}
