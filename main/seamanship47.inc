// A handling profile modifies the existing force and rudder solver, never the
// measured position. Ship codes here are catalogue numbers, not mesh slots.
struct Handling47 {
 float yaw,entry,braking,trim,turnLoss,seaLoss;
};
static Handling47 profile47(unsigned hull,float cargo,float burden){
 unsigned c=Muster::catalogue[hull];
 if(c==15)return {.86f,1.17f,.86f,.94f,.31f,.20f};
 if(c==13||c==14||c==5||c==26)return {1.11f,.85f,1.14f,1.09f,.19f,.14f};
 if(c==0||c==3||c==4||c==7||c==8||c==28||c==29||c==32){
   float laden=clamp(.74f*cargo+.65f*(burden-.66f),0.f,1.f);
   return {1.f-.21f*laden,1.f+.32f*laden,1.f-.29f*laden,1.f-.12f*laden,.32f+.11f*laden,.23f};
 }
 if(Chart::oared(hull))return {1.f,.97f,1.12f,1.f,.27f,.28f};
 return {1.f,1.f,1.f,1.f,.26f,.18f};
}
static void fitProfile47(ShipHandling& t,const Handling47& h,float rough){
 t.inertia*=h.entry;
 t.helm*=h.yaw*(1.f-.16f*rough);
 t.sheetRate*=h.trim;
}
float weatherRisk47=0,room47=0,lag47=0,wait47=0;
void seaRoom47(unsigned frame,float dt,float windRatio){
 float wind=SailPlan::ease((windRatio-1.07f)/.38f);
 float sea=SailPlan::ease((p.rough-.48f)/.48f);
 float risk=clamp(.58f*sea+.20f*p.climate.y+.22f*wind+.07f*impact.x*sea,0.f,1.f);
 if(!frame){weatherRisk47=risk;room47=risk;wait47=lag47=0;}
 // Start opening as the front arrives. Recover after the swell, not the
 // first break in the rain. A stopped fleet cannot change its geometry.
 weatherRisk47=approach(weatherRisk47,risk,dt,risk>weatherRisk47?.67f:2.1f);
 float travel=frame?clamp(velocity/5.f,0.f,1.f):0.f;
 room47=approach(room47,weatherRisk47,dt*travel,weatherRisk47>room47?1.85f:2.7f);
 if(room47<.0001f)room47=0;
}
