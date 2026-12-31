// Body axes +x bow, +z starboard. The same signed panel load bends the
// cloth, loads the rig and accelerates the hull. No drive from wind speed
// alone, or from last frame's belly when the sail passes through the eye.
// Dimensionless controls in the common 35-unit hull basis. The two
// caravels do not share the galleon's added water mass or helm response.
struct ShipHandling {
 float inertia, helm, swayTime, sheetRate;
};
static ShipHandling handling(unsigned hull,float armor,int holds){
 if(hull>=18){
    auto& s=Chart::ship(hull);
    return {s.inertia+.115f*armor,s.helm,s.slip,s.pace};
 }
 if(hull==17)return {1.55f+.12f*armor,.331f,.545f,.89f};
 if(hull==16)return {1.96f+.125f*armor,.254f,.62f,.76f};
 if(hull==15)return {1.43f+.11f*armor,.345f,.475f,.88f};
 if(hull==14)return {.78f+.105f*armor,.532f,.25f,1.12f};
 if(hull==13)return {2.27f+.14f*armor,.244f,.61f,.646f};
 if(hull==11)return {.72f+.103f*armor,.548f,.245f,1.23f};
 if(hull==12)return {1.73f+.117f*armor,.288f,.548f,.79f};
 if(hull==10)return {1.05f+.11f*armor,.405f,.32f,.95f};
 if(hull==9)return {1.65f+.09f*armor,.32f,.625f,.757f};
 if(hull==7)return {1.26f+.09f*armor,.38f,.47f,.91f};
 if(hull==8)return {.94f+.08f*armor,.469f,.35f,1.06f};
 if(hull==5)return {1.21f+.095f*armor,.398f,.435f,.908f};
 if(hull==6)return {1.61f+.10f*armor,.309f,.63f,.736f};
 if(hull==3)return {1.09f+.08f*armor,.423f,.36f,.95f};
 if(hull==4)return {1.38f+.09f*armor,.34f,.51f,.82f};
 if(hull==2)return {1.f+.08f*armor,.45f,.31f,1.f};
 if(hull==1)return {1.12f,.41f,.385f,.93f};
 float laden=clamp(.34f*armor+.09f*holds,0.f,1.f);
 return {1.29f+.37f*laden,.355f-.056f*laden,.50f+.18f*laden,.87f-.14f*laden};
}
// The helmsman eases opposite ends of the long hull in opposite directions.
static simd_float3 galleassTrim(float trim,float helm){
 return {clamp(1.02f*trim+.035f*helm,-1.03f,1.03f),
         clamp(1.085f*trim+.167f*helm,-1.03f,1.03f),
         clamp(.886f*trim-.214f*helm,-1.03f,1.03f)};
}
static float sekiBrace(float square,float helm){
 return clamp(square-.13f*helm,-.91f,.91f);
}
float leewaySpeed=0;
struct Resultant {float ahead,side,moment,area;};
static Resultant forces(const Params &s,float along,float cross){
 float sum=0,heel=0,moment=0,area=0;
 auto add=[&](float w,float span,float pressure,float nx,float nz,float arm){
    float now=along*nx+cross*nz;
    // When the new wind backs a still-inflated panel it first collapses.
    // Never credit lift pointing the wrong way during this reversal.
    float usable=pressure*now>=0?pressure:0.f;
    float exposed=clamp((span-.03f)/.97f,0.f,1.f);
    float force=w*exposed*usable;
    sum+=force*nx;heel+=force*nz;moment+=force*nz*arm;area+=w*exposed;
 };
 float main=s.reef.x,upper=s.reef.y;
 if(s.hull>=18||s.rigFit){
   const auto& rig=Chart::ship(s.hull);
   for(int j=0;j<rig.masts;j++){
     float a=s.brace[j];bool square=athwart(s,j);
     // Standalone preview: keep the calibrated stock thrust at full
     // canvas. Reef the upper courses separately; a stay also catches crosswind.
     float w=rig.area[j];
     if(s.rigFit){
       int f=Yard::mast(s.rigFit,j);
       auto areaAt=[&](int cell){
          return .69f*main+((cell&4)?.22f*upper:0.f)+((cell&8)?.09f*upper:0.f);
       };
       float span=areaAt(f);
       if(j==0)span+=.065f*upper*(int(bool(s.rigFit&0x1000))-int(bool(Yard::stock(s.hull)&0x1000)));
       if(j==2)span+=.085f*upper*int(bool(s.rigFit&0x2000));
       add(w,span,s.pressure[j],square?cosf(a):-sinf(a),square?-sinf(a):cosf(a),rig.x[j]/17.f);
       continue;
     }
     add(rig.area[j],main,s.pressure[j],square?cosf(a):-sinf(a),
         square?-sinf(a):cosf(a),rig.x[j]/17.f);
   }
 }else if(s.hull==17){
   add(.53f,main,s.pressure.x,cosf(s.brace.x),-sinf(s.brace.x),.42f);
   add(.47f,.76f*upper+.24f*main,s.pressure.y,-sinf(s.brace.y),cosf(s.brace.y),-.40f);
 }else if(s.hull>=14){
   add(1.f,main,s.pressure.x,cosf(s.brace.x),-sinf(s.brace.x),.11f);
 }else if(s.hull==13){
   add(.51f,main,s.pressure.x,-sinf(s.brace.x),cosf(s.brace.x),.051f);
   add(.28f,upper,s.pressure.y,-sinf(s.brace.y),cosf(s.brace.y),.546f);
   add(.21f,.56f*upper+.44f*main,s.pressure.z,-sinf(s.brace.z),cosf(s.brace.z),-.547f);
 }else if(s.hull==12){
   add(.68f,main,s.pressure.x,-sinf(s.brace.x),cosf(s.brace.x),.393f);
   add(.32f,upper,s.pressure.y,-sinf(s.brace.y),cosf(s.brace.y),-.417f);
 }else if(s.hull==10||s.hull==11){
   add(1.f,main,s.pressure.x,-sinf(s.brace.x),cosf(s.brace.x),.136f);
 }else if(s.hull==9){
   add(.54f,main,s.pressure.x,-sinf(s.brace.x),cosf(s.brace.x),-.05f);
   add(.30f,.76f*upper+.24f*main,s.pressure.y,-sinf(s.brace.y),cosf(s.brace.y),.67f);
   add(.16f,.56f*upper+.44f*main,s.pressure.z,-sinf(s.brace.z),cosf(s.brace.z),-.72f);
 }else if(s.hull>=7){
   bool one=s.hull==8;
   add(one?1.f:.70f,main,s.pressure.x,-sinf(s.brace.x),cosf(s.brace.x),one?.03f:-.18f);
   if(!one)add(.30f,.76f*upper+.24f*main,s.pressure.y,-sinf(s.brace.y),cosf(s.brace.y),.65f);
 }else if(s.hull>=5){
   bool broad=s.hull==6;
   float a=s.brace.x,b=.8f*s.brace.y,m=s.brace.z;
   add(broad?.30f:.37f,broad?main:.77f*main+.23f*upper,s.pressure.x,cosf(a),-sinf(a),.66f);
   add(broad?.54f:.47f,.79f*main+.21f*upper,s.pressure.z,cosf(m),-sinf(m),-.08f);
   add(.16f,.76f*upper+.24f*main,s.pressure.y,-sinf(b),cosf(b),-.78f);
 }else if(s.hull>=3){
   bool topsail=s.hull==4;
   float a=s.brace.x,b=.8f*s.brace.y;
   add(topsail?.60f:.76f,main,s.pressure.x,cosf(a),-sinf(a),.29f);
   if(topsail)add(.18f,upper,s.pressure.z,cosf(a),-sinf(a),.29f);
   add(topsail?.22f:.24f,.76f*upper+.24f*main,s.pressure.y,-sinf(b),cosf(b),-.78f);
 }else if(s.hull){
   bool twin=s.hull==2;
   for(int i=0;i<(twin?2:3);i++){
    float a=clamp(s.brace[i],-.95f,.95f)*(i==1?.8f:.72f);
    float w=twin?(i==0?.77f:.23f):(i==0?.33f:i==1?.49f:.18f);
    float span=(i==(twin?0:1))?main:upper+(main-upper)*(!twin&&i==0?.62f:.24f);
    add(w,span,s.pressure[i],-sinf(a),cosf(a),twin?(i?-.78f:.22f):(i==0?.68f:i==1?-.08f:-.84f));
   }
 }else{
   // Fore and main courses, topsails and spritsail. The mizzen is lateen.
   for(int i=0;i<2;i++){
     float a=s.brace[i];
     add(i?.49f:.36f,.73f*main+.27f*upper,s.pressure[i],cosf(a),-sinf(a),i?-.17f:.41f);
   }
   float miz=-.62f*s.brace.z;
   add(.1f,main,s.trianglePressure.x,-sinf(miz),cosf(miz),-.8f);
   float sprit=.74f*s.brace.x;
   add(.05f,upper,s.pressure.w,cosf(sprit),-sinf(sprit),1.f);
 }
 return {sum,heel,moment,area};
}
