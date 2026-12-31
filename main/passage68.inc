// Coasts' run15 acceleration, damping, lag and discharge, evaluated in the
// open-water clock. There is no world chart in this scene. Compress the
// passage to 1.72x at most so a crest isn't skipped in a 30 Hz update.
// Neither route time nor the pitch animation can supply aerodynamic thrust.
struct Passage68 {
    bool trial=getenv("RUN68")!=nullptr,manual=false,fast=false;
    bool trace=getenv("LOG_SURGE68")!=nullptr;
    float ramp=0,level=0,lag=0,foam=0,brake=0;
    static float step(float a,float b,float x){return SailPlan::ease((x-a)/(b-a));}
    float tick(Params& p,float t,float dt,float speed,bool reset,bool enabled){
        p.surge=p.run15=simd_float4{};
        if(reset||!enabled)ramp=level=lag=foam=brake=0;
        if(!enabled)return 1.f;
        float load=step(1.6f,8.3f,speed);
        if(manual)ramp=approach(ramp,fast?1.f:0.f,dt,1.24f);
        else if(trial)ramp=step(3,10,t)*(1-step(17,23,t));
        float passage=1.f+.72f*ramp*load;
        float transport=speed*passage;
        float target=step(10.1f,19.25f,transport)*load;
        if(reset)level=lag=foam=target;
        level=approach(level,target,dt,.18f);
        lag=approach(lag,level,dt,.82f);
        float pulse=clamp((level-lag)*5.6f,-1.f,1.f);
        foam=approach(foam,level,dt,level>foam?.24f:1.12f);
        brake=approach(brake,max(0.f,-pulse)*(1.f-step(0,.43f,level))*load,dt,.33f);
        float cruise=step(2.1f,12.8f,speed);
        float pitch=.073f*level+.026f*max(pulse,0.f)-.016f*brake+.012f*cruise*(1-level);
        p.run15={pitch,level,brake,1.f};
        float force=clamp(.74f*level+.26f*foam+.21f*max(0.f,pulse)+.64f*brake,0.f,1.f);
        float charge=.37f*cruise+(1-.37f*cruise)*force;
        p.surge={charge*step(.2f,2.6f,speed),level*.70f,level,0};
        if(trace && t>=0)fprintf(stderr,"RUN68 %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",t,speed,transport,pitch,level,brake,p.surge.x);
        return passage;
    }
} passage68;
