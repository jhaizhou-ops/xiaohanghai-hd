// European yard finishes. All measurements live on the cloth or on the
// hull, so neither turning nor taking in a reef slides a mark over a seam.
// 06 standard, fast, trader, battle and plated outfits, then 01..05.
// Dye and wear are design choices; the flag and sail devices are separate.
struct YardFinish {
 float3 linen,oak,edge;
 float freight,navy,bright;
};
constant YardFinish yardFinishes[]={
 {{1.035,1.018,.98},{.81,.71,.68},{.162,.25,.342},.20,.76,1.266},
 {{1.04,1.06,1.09},{.86,.83,.75},{.09,.35,.31},.19,.49,1.10},
 {{.97,.89,.77},{1.06,.89,.77},{.47,.26,.10},.94,.04,.90},
 {{1.01,.99,.96},{.75,.62,.59},{.43,.078,.092},.03,.96,1.14},
 {{.94,.94,.97},{.63,.58,.59},{.115,.21,.31},.01,1.,1.12},
 {{1.04,.983,.859},{1.02,.86,.72},{.52,.22,.105},.39,.02,.94},
 {{1.01,1.025,.995},{.93,.94,.89},{.115,.37,.37},.37,.06,.96},
 {{.968,.851,.703},{.99,.91,.79},{.52,.246,.104},1.,.02,.83},
 {{1.035,.95,.849},{1.07,.78,.60},{.59,.115,.073},.68,.18,1.12},
 {{.963,1.023,1.128},{.69,.69,.73},{.067,.233,.349},.06,.96,1.18}
};
uint yardIndex(constant Params &p){
 return p.hull==0?min(p.outfit,4u):(p.hull==6?8u:p.hull==5?9u:min(9u,p.hull+3u));
}
// The triangle's two long edges converge on the clew. Measure distance
// in flattened cloth rather than along an increasingly narrow UV row.
float yardCanvas(thread float3 &base,constant Params &p,float2 uv,float2 material,
                 uint m,uint piece,bool course,float wear,float seen,float panel,float yarn,float grain){
 uint index=yardIndex(p);
 constant YardFinish &ink=yardFinishes[index];
 float2 rim=float2(min(uv.x,1.-uv.x),1.-uv.y);
 float edge=m==5?min(rim.x*rim.y,uv.y):min(rim.x,rim.y);
 float fold=smoothstep(.56,.95,uv.y);
 float weather=wear*(.24+.76*fold);
 float faded=ink.freight*(.31+.55*weather);
 base*=ink.linen*(1.+faded*panel*.224);
 base=mix(base,float3(.51,.357,.216),ink.freight*.26*weather);
 if(!course)return 0.;
 // A dyed tabling wraps both edges of a course. Bleached load patches
 // at each clew interrupt the band. Broad hems survive the normal zoom.
 float aa=max(.001,.59*fwidth(edge));
 float coverage=1.-smoothstep(.017,.068,aa);
 float tape=bandAA(edge-.025,.014,aa);
 float inner=bandAA(edge-.053,.0035,aa);
 float rolled=1.-smoothstep(.02,.102,edge);
 float dye=index==5?.15:index==6?.66:index==7?.25:.84;
 float3 tint=ink.edge*(.94+.22*grain+.23*yarn);
 float corner=(m==5?smoothstep(.765,.958,uv.y):1.-smoothstep(.096,.16,rim.x+rim.y));
 float strength=dye*coverage*(1.-.31*wear);
 base=mix(base,tint,strength*tape);
 base=mix(base,tint,strength*inner*.84);
 base*=1.-corner*(.10+.19*ink.freight);
 // Castle trim is echoed by stepped lozenges along the foot. The
 // contrast of these small shapes is reduced before subsampling.
 if(index==8 || index==0 || index==3 || index==4){
   float u=m==5?material.x:uv.x;
   float v=m==5?uv.y:rim.y;
   float tooth=abs(fract(10.*u+.50)-.50)*.062+abs(v-.044);
   float ribbon=(1.-smoothstep(.020-aa,.021+aa,tooth))*seen*coverage;
   base=mix(base,ink.edge*.90,.84*ribbon);
   base=mix(base,float3(1.,.79,.37),.93*seen*coverage*(1.-smoothstep(.005,.014+aa,tooth)));
 }
 float patch=0;
 if(index>=5 && p.scale>.37 && ((index==5 && !piece) || (m==4 && index<8) || (m==5 && index==8))){
   // Only the lower outer bays are repaired; leave the device clear.
   float2 spot=m==5?float2(.86,.16):index==6?float2(.159,.786):float2(.799,.765);
   patch=canvasPatch(base,uv-spot,float2(.068,.049),-.096,yarn,grain);
 }
 return saturate(.5*rolled+.8*patch+.58*corner);
}
float3 yardCarving(float3 carved,float3 src,float3 patina,constant Params& p){
 constant YardFinish& ink=yardFinishes[yardIndex(p)];
 if(src.r>.62 && src.g>.39 && src.r<.985){
   carved*=ink.bright*mix(float3(1.,.98,.91),float3(.91,.82,.714),ink.freight*patina.y);
 }else if(src.r>.22 && src.r>src.g*1.66){
   carved*=float3(1.17,.91,.84);
 }else if(src.b>src.r*1.78 && src.g>src.r*1.35 && src.r<.10){
   carved*=float3(.75,1.18,1.25);
 }
 return carved;
}
void yardPlanks(thread float3 &base,float3 P,bool deck,float wear,float grain,float patch,
                 float rubbed,float above,constant Params& p){
 uint j=yardIndex(p);
 constant YardFinish& ink=yardFinishes[j];
 float station=j==8?min(abs(P.x+4.16),abs(P.x-4.58)):
               j==7?min(abs(P.x+3.41),abs(P.x-6.67)):
               j==2?min(abs(P.x+4.3),abs(P.x-4.65)):
               min(abs(P.x+4.46),abs(P.x-7.19));
 float scuff=1.-smoothstep(.49,2.16,station+.47*(patch-.53));
 const float worn=shellOf(p)>4u?0.:1.;                          // 船厂卖的新船自己有涂装，这几型旧船留在船舷上的蓝漆、擦痕不要
 float work=ink.freight*scuff*worn;
 if(deck){
   // Ground-in tar near the winch and the two cargo paths. The outer
   // scuff crosses planks where cargo gear is dragged over the wale.
   float lane=1.-smoothstep(.68,1.51,abs(abs(P.z)-1.47));
   base*=1.-.24*work*lane*(.48+.75*wear);
   base+=ink.navy*float3(.026,.041,.051)*rubbed;
 }else{
   // Frequently tended warships retain a dark strip beneath the rail.
   // On merchant hulls that height takes the brunt of the rope chafe.
   float freeboard=p.hull?caravelDeck(P.x,p.hull):deckLevel(P.x);
   float waist=freeboard-P.y;
   float wale=smoothstep(.56,.67,waist)*(1.-smoothstep(.97,1.08,waist));
   float keel=smoothstep(-1.4,.12,P.y);
   base*=mix(float3(1.),ink.oak,keel);
   float scoured=work*wale*(.13+.48*wear);
   base=mix(base,ink.edge*(.74+.45*grain),.74*worn*ink.navy*wale*(1.-.41*patch));
   base+=float3(.22,.19,.129)*scoured;
   float rub=work*above*smoothstep(.20,.72,grain)*(.31+.61*patch);
   base=mix(base,float3(.757,.59,.39),.31*rub);
   // On the light galleon, smoke and runoff start under active ports.
   if(p.hull==5 && p.batteries){
     uint bank=P.x>0.?(P.x>5.57?0u:2u):(P.x< -5.57?3u:1u);
     float station=(bank==0||bank==3)?7.42857:3.71429;
     float x=abs(P.x)-station;
     float streak=abs(x-1.23*clamp(round(x/1.23),-1.f,1.f));
     float carbon=(1.-smoothstep(.09,.53,streak))*(1.-smoothstep(.34,1.71,abs(P.y-2.58)));
     if(p.batteries&(1u<<bank))base*=1.-.38*carbon*(.42+.58*patch);
   }
 }
}
