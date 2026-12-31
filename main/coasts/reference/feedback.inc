// Included in Sea. Keep a small circular queue of completed wave measurements.
// Never wait on the current GPU step, including in interactive mode.
Buf loadSamples[4];
Cmd issued[3];
unsigned tick=0, misses=0;
simd_float4 impact{}, flex{}, flexRate{}, spill{};
float resistance=0;
bool noDrag=getenv("NO_WAVE_DRAG")!=nullptr;
bool noFlex=getenv("NO_RIG_SHOCK")!=nullptr;
void receive(unsigned frame,float dt){
 if(!frame){
   tick=misses=0;
   impact=flex=flexRate=spill=simd_float4{0,0,0,0};
   resistance=0;
 }
 if(dt<=0 || tick<48)return; // first 45 frames are simulation pre-roll
 unsigned index=tick%3;
 if(issued[index].status==MTLCommandBufferStatusCompleted){
    impact=*(const simd_float4*)loadSamples[index].contents;
 }else{
    // A late sample must not sustain the last impact indefinitely.
    impact*=expf(-dt*10.f);
    ++misses;
 }
}
void bindSample(id<MTLComputeCommandEncoder> e,Cmd cmd,float dt){
 unsigned slot=dt>0?tick%3:3;
 [e setBuffer:loadSamples[slot] offset:0 atIndex:6];
 if(dt>0){issued[slot]=cmd;++tick;}
}
void rigResponse(float dt,float mass,float speed,float windSide){
 if(dt<=0)return;
 float run=clamp(speed/12.f,0.f,1.15f);
 float load=clamp(impact.x,0.f,1.f);
 float pulse=load*run;
 float impulse=pulse*(1.f-.19f*mass);
 if(noFlex||spin||inspect)impulse=0;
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
