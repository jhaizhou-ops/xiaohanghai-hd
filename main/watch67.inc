// One damped rig per hull. No work or steering order in still water.
// Feed the existing completed load ring, never wait for the GPU.
struct Response67 {
   float weight=0.f,bow=0.f,after=0.f,room=0.f;
   float wash=0.f,check=0.f;
   simd_float4 bend{},rate{};
   void advance(simd_float4 hit,float rough,float speed,float inertia,float dt,bool reset,bool enabled,
                simd_float4 passing={}){
      if(reset || !enabled){*this={};return;}
      if(dt<=0.f)return;
      weight=SailPlan::ease((rough-.43f)/.27f)*SailPlan::ease(speed/5.f);
      float load=clamp(.45f*hit.x+.31f*hit.y+.39f*hit.z,0.f,1.f);
      float push=weight*SailPlan::ease((load-.14f)/.63f);
      float mass=clamp(inertia,.68f,1.8f);
      // An oblique wake can turn the forebody before it reaches the
      // rudder. Ease, hold briefly and countersteer against its moment.
      float loadSide=SailPlan::ease((passing.x+.10f*fabsf(passing.w)-.006f)/.175f);
      float pressure=weight*loadSide;
      wash=approach(wash,pressure,dt,(pressure>wash?.16f:.72f)*mass);
      float helm=clamp(1.26f*passing.z+.85f*passing.y,-1.f,1.f);
      check=approach(check,weight*helm,dt,.33f*mass);
      push+=(1.f-push)*.42f*pressure;
      bow=approach(bow,push,dt,(push>bow?.095f:.64f)*mass);
      after=approach(after,bow,dt,.39f*mass);
      room=approach(room,max(bow,after),dt,room<bow?.55f:1.82f*mass);
      simd_float4 goal={.73f*bow,.59f*after,.38f*after,-.85f*clamp(hit.w,-.5f,.5f)*bow-.13f*check};
      for(int j=0;j<4;j++){
         float w=(11.4f-1.26f*j)/sqrtf(mass);
         float h=w*dt;
         rate[j]=(rate[j]+w*h*(goal[j]-bend[j]))/(1.f+.87f*h+h*h);
         bend[j]+=dt*rate[j];
      }
   }
   void spillInto(Params& v,bool escort)const{
      if(escort)v.flex=bend;
      // Spill pressure from the forecourse first. Keep the tack
      // and the signed apparent-wind solver as the only drive source.
      simd_float4 loss={.43f*bow,.32f*after,.17f*after,.17f*bow};
      v.spill+=(1.f-v.spill)*loss*(escort?1.f:.48f);
   }
};
Response67 watch67[crowd97];
bool logWave67=getenv("LOG_SWELL67")!=nullptr;
