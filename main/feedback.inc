// Included in Sea. Keep a small circular queue of completed wave measurements.
// Never wait on the current GPU step, including in interactive mode.
Buf loadSamples[7];
Cmd issued[6];
// Three ticks back. A battle waits for that reading, sailing takes what has arrived.
static constexpr unsigned loadLag85(){return 3;}
unsigned tick=0, misses=0;
simd_float4 seaLoad47[crowd97-1]{};
simd_float4 crossLoad68[crowd97-1]{};
simd_float4 impact{}, flex{}, flexRate{}, spill{};
float resistance=0;
bool noDrag=getenv("NO_WAVE_DRAG")!=nullptr;
void receive(unsigned frame,float dt){
 if(!frame){
   tick=misses=0;
   for(auto& h:seaLoad47)h=0;
   for(auto& h:crossLoad68)h=0;
   // A newly selected oared hull must not consume the previous boat’s
   // completed load samples during its first two GPU integration steps.
   for(auto& prior:issued)prior=nil;
   impact=flex=flexRate=spill=simd_float4{0,0,0,0};
   resistance=0;
 }
 if(dt<=0 || tick<(rows(0)?loadLag85():48u))return; // first 45 frames are simulation pre-roll
 unsigned index=tick%loadLag85();
 if(duel)[issued[index] waitUntilCompleted];
 if(issued[index].status==MTLCommandBufferStatusCompleted){
    simd_float4 data[20];memcpy(data,loadSamples[index].contents,sizeof data);spoil120("load",data,20);if(duel)rawLine120(3,"浪力",data,20);
    // 正常不过 2 上下。不是数的、大得没边的当没打着：混进去一个，船位也成了非数，船就再不会动
    for(auto &q:data)if(!(simd_reduce_max(simd_abs(q))<20)){static int told=0;if(told++<3)fprintf(stderr,"[浪] 显卡读回的浪力不对，当没有：%g %g %g %g\n",q.x,q.y,q.z,q.w);q=0;}
    if(tick>=48){
      impact=data[0];
      for(int j=0;j<min(count,mates97);++j)seaLoad47[j]=data[11+j];
      for(int j=0;j<min(count,mates97);++j)
         crossLoad68[j]=rows(j+1)?simd_float4{}:data[2+j];
    }
    if(rows(0)){
       bladeLoad[0]=data[1];
       for(int i=0;i<min(count,mates97);i++)if(rows(i+1))bladeLoad[i+1]=data[i+2];
    }
 }else{
    // A late sample must not sustain the last impact indefinitely.
    impact*=expf(-dt*10.f);
    for(auto& h:seaLoad47)h*=expf(-dt*10.f);
    for(auto& h:crossLoad68)h*=expf(-dt*10.f);
    if(rows(0))for(auto &v:bladeLoad)v*=expf(-dt*8.f);
    ++misses;
 }
}
Buf load104; // where this tick leaves what the hulls felt
void bindSample(id<MTLComputeCommandEncoder> e,Cmd cmd,float dt){
 unsigned slot=dt>0?tick%loadLag85():6;
 load104=loadSamples[slot];[e setBuffer:load104 offset:0 atIndex:6];
 if(dt>0){issued[slot]=cmd;++tick;}
}
void rigResponse(float dt,float mass,float speed,float windSide){
 if(dt<=0)return;
 float run=clamp(speed/12.f,0.f,1.15f);
 float load=clamp(impact.x,0.f,1.f);
 float pulse=load*run;
 float impulse=pulse*(1.f-.19f*mass);
 if(spin||inspect)impulse=0;
 // Cantilever modes in ship space. Fore and main recoil at different
 // frequencies. Force is derived from the actual entry, never the clock.
 float target[4]={.72f*impulse,.67f*impulse,.41f*impulse,
                  (.31f*windSide-.84f*impact.w)*impulse};
 float freq[4]={11.7f,8.8f,10.2f,7.6f};
 for(int i=0;i<4;i++){
    float w=freq[i],h=w*dt;
    flexRate[i]=(flexRate[i]+dt*w*w*(target[i]-flex[i]))/(1+.59f*h+h*h);
    flex[i]+=dt*flexRate[i];
    if(i<3){
       float loose=clamp(impulse*(i==0?.81f:i==1?.61f:.40f)
                      +max(0.f,flexRate[i])*.079f,0.f,.75f);
       float rate=loose>spill[i]?11.f-i*1.4f:3.18f+i*.46f;
       spill[i]+=(loose-spill[i])*(1-expf(-dt*rate));
    }
 }
 p.flex=flex;
 p.spill=spill;
}
