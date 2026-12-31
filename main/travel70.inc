// A full-resolution intermediate is allocated before the first voyage,
// never lazily when a ship first accelerates. Reuse the existing target
// at a lower resolution. No copy, previous frame, or CPU readback.
Tex nearWater70=nil;
PS integrate70=nil;
bool disable70=getenv("NO_EXPOSURE70")!=nullptr;
bool trace70=getenv("TRACE_PASS70")!=nullptr;
simd_float4 shutter70{};
bool sweeps70()const{return !duel&&!atSea()&&!disable70;}      // 只有单船试航飞快时用；航行和海战不走这一道，别给它开画布
void prepare70(){
   if(!sweeps70())return;
   integrate70=render(@"skyV",@"passageF70");
}
void shutterStep70(){
   float gate=0.f;
   if(integrate70 && p.run15.w>.5f && p.hull==30 && !p.drydock && !count &&
      (shot==0 || shot==3 || shot==5 || shot==15) && p.dt>0.f){
      gate=smoothRamp(.18f,.96f,p.run15.y)*smoothRamp(10.8f,17.5f,p.travel/p.scale);
   }
   if(gate<.012f)gate=0;
   p.surge.y=gate;
   if(gate){
      // Actual water-relative movement includes leeway. Project the
      // same velocity onto the water plane at each fragment's depth.
      auto v=p.move*(.82f*p.scale/p.dt);
      float exposure=.0185f*gate/max(.35f,p.eye);
      shutter70={v.x*exposure*p.height/p.width,v.y*exposure/focal(),horizonLine(),gate};
   }
   if(trace70 && p.frame>=45)fprintf(stderr,"EXPOSURE70 %u %.6f %.6f %.6f %.6f\n",p.frame,gate,p.travel,p.eye,p.horizon);
}
