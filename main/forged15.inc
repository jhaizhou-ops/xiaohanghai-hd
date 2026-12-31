// Iron sheet carries the same finish on both gun decks. UV.y is the
// installation stage or the hinged face, never the height on the vessel.
{
 bool bed=v.y<30.;
 bool shutter=v.y>34.5;
 bool outer=v.y>33.5 && !shutter;
 float plate=boardSeed(floor(v.x+.5),outer?117.:shutter?67.:9.);
 float2 plane=float2(P.x+.24*P.z,P.y);
 float hammer=grit15(plane*float2(.60,.83),noise);
 float mill=grit15(plane*float2(.73,3.85),noise);
 float runs=grit15(plane*float2(3.2,.21),noise);
 float pit=smoothstep(.51,.84,.36*hammer+.44*forge.g+.20*grit.b);
 bool junkIron=eastBattery(p.hull);
#ifdef FORGE_SHIP
 float2 fromPort=float2(9.);
#else
 float2 fromPort=isGalleon(p.hull)?nearestGalleon(P.xy,p.hull):p.hull==29?nearest14(P.xy):nearest15(P.xy);
#endif
 if(yard34(p.hull)){
    fromPort=float2(20.);
    for(uint i=0;i<sideSeats(p.hull)/6u;i++)if((p.batteries&(1u<<i))!=0u){
       float2 offset=P.xy-bank34[p.hull][i];
       float pitch=p.hull==6u?1.23:galley34(p.hull)?1.06:1.1;
       offset.x-=pitch*clamp(round(offset.x/pitch),-1.f,1.f);
       if(dot(offset,offset)<dot(fromPort,fromPort))fromPort=offset;
    }
 }else if(arabHull(p.hull)){
    fromPort=float2(20.);
    for(uint i=0;i<(p.hull==18u?2u:4u);i++)if((p.batteries&(1u<<i))!=0u){
       float2 delta=P.xy-bank34[p.hull][i];
       delta.x-=1.1*clamp(round(delta.x/1.1),-1.f,1.f);
       if(dot(delta,delta)<dot(fromPort,fromPort))fromPort=delta;
    }
 }else if(wasenGun(p.hull)){
    fromPort=float2(20.);
    if((p.batteries&(P.x>0.?1u:2u))!=0u){
       float spacing=p.hull==14u?1.065f:1.12f;
       float dx=abs(P.x)-(p.hull==14u?11.96f:12.56f);
       fromPort=float2(dx-spacing*clamp(round(dx/spacing),-1.f,1.f),P.y-(p.hull==14u?2.554f:3.098f));
    }
 }else if(p.hull==7u||p.hull==8u){
    fromPort=float2(20.);
    for(uint j=0;j<(p.hull==8u?2u:4u);j++){
       if((p.batteries&(1u<<j))==0u)continue;
       float2 delta=P.xy-bank34[p.hull][j];
       delta.x-=1.23*clamp(round(delta.x/1.23),-1.f,1.f);
       if(dot(delta,delta)<dot(fromPort,fromPort))fromPort=delta;
    }
 }else if(p.hull==9u){
    float pitch=abs(P.x)-7.428571;
    bool top=P.y>2.65;
    fromPort=float2(pitch-1.23*clamp(round(pitch/1.23),-1.f,1.f),P.y-(top?3.65:1.65));
    uint index=(top?0u:2u)+(P.x<0?1u:0u);
    if((p.batteries&(1u<<index))==0u)fromPort=float2(20.);
 }
 float2 corners=abs(fromPort)-float2(.443,.387);
 float throat=(shutter?0.:exp2(-9.*length(max(corners,0.))))*smoothstep(1.45,2.44,abs(P.z));
 float rustTrail=smoothstep(.53,.77,runs)*exp2(-1.78*abs(fromPort.y+.45));
 float saltLine=exp2(-5.2*abs(P.y-.52+.15*(grit.r-.5)+.11*(salt.b-.48)));
 float tideAge=1.-smoothstep(.03,1.07,P.y+.17*(grit.b-.5));
 float corrosion=saturate(.07+.42*pit+.16*rustTrail+.10*tideAge+.16*throat);
 float shade=(.93+.18*(plate-.5)+.12*(hammer-.52)+.14*(forge.r-.49));
 float3 iron=float3(.39,.411,.427)*shade;
 if(junkIron){
    // Blackened broad plates under lacquered uprights. Narrow runnels
    // of brown scale collect below the iron bands and at the chine.
    iron*=float3(.925,.938,.926);
    corrosion=saturate(corrosion+.028*tideAge);
 }
 if(p.hull==5u)iron*=float3(1.014,.966,.917);
 if(p.hull==0u){iron*=float3(.959,.913,.867);corrosion+=.035*tideAge;}
 if(p.hull==29u)iron*=float3(.91,.957,1.025);
 if(p.hull==8u)iron*=float3(1.03,.988,.91);
 if(p.hull!=9u && p.hull!=30u){
   if(outer)iron*=float3(.81,.847,.868);
   if(shutter && base.r<.210f)iron*=.48f;
 }
 if(wasenGun(p.hull)){
   float scale=smoothstep(.36,.73,pit);
   iron*=p.hull==16?float3(.74,.756,.763):p.hull==17?float3(.89,.84,.76):float3(.85,.87,.885);
   corrosion+=.07*scale+.031*tideAge;
   iron*=.97+.046*mill;
 }
 if(arabHull(p.hull)){
    iron*=p.hull==18?float3(.966,.939,.888):p.hull==19?float3(.914,.902,.835):float3(.837,.864,.891);
    corrosion+=.045*tideAge+.027*pit;
 }
 if(yard34(p.hull)){
   iron*=galley34(p.hull)?float3(.927,.899,.826):p.hull>=24u?float3(.884,.917,.967):float3(.954,.934,.91);
   corrosion+=.04*tideAge+.026*pit;
 }
 float3 oxide=mix(float3(.191,.162,.131),float3(.395,.205,.094),saturate(pit+rustTrail));
 base=bed?float3(.047,.043,.039):mix(iron,oxide,corrosion);
 base*=1.-.32*throat;
 base+=saltLine*float3(.087,.084,.077)*(.42+.62*grit.g);
 stain=bed?1.:corrosion;
 wear=pit;
 gloss=.49;hardness=64.;
 // A broad undulation per hammer pass and rolled micro-scratches. The
 // tangent frame follows the vessel, so the glint moves when she turns.
 float3 tx=normalize(q.a-dot(q.a,N)*N+.00001*q.b);
 float3 ty=normalize(cross(N,tx));
 float bend=(hammer-.51)*.188+(plate-.51)*.064;
 if(wasenGun(p.hull))bend+=.104*(plate-.5)+.037*(runs-.53);
 if(junkIron)bend+=(plate-.5)*.076+.039*(runs-.51);
 float fine=1.-smoothstep(.018,.091,length(fwidth(plane)));
 finishN=normalize(N+tx*(bend+(forge.b-.5)*.121)+ty*((mill-.49)*.082*fine+(forge.a-.5)*.132));
}
