    // RUN15_START is only used by the repeatable film and timing harness.
    bool running=getenv("RUN15")!=nullptr;
    float start=getenv("RUN15_START")?atof(getenv("RUN15_START")):-1.f;
    float from=1,to=1,clock=0,duration=0,command=1;
    float level=0,lag=0,foam=0,brake=0,lens=0;
    float eyeMix=0,lead=0;
    void takeOver(){
        if(start>=0){start=-1;from=to=command;duration=clock=0;}
    }
    double request(float t,float dt,int zoom,bool automatic){
        if(!running)return -1.;
        if(!automatic){takeOver();command=to=1;duration=0;return -1.;}
        if(start>=0){
            float u=t-start;
            float in=1.f-ramp(-7.f,-3.f,u);
            float run=ramp(3.f,10.f,u)*(1.f-ramp(17.f,23.f,u));
            return command=1.f+23.f*(in+run);
        }
        if(zoom!=to){
            from=command;to=zoom;clock=0;
            duration=1.f+fabsf(from-to)*(to>from?.25f:.20f);
        }
        clock+=dt;
        return command=duration>0?from+(to-from)*ramp(0,duration,clock):to;
    }
    void response(Params& p,float speed,float transport,float dt,unsigned tier){
        // Compress only chart time. The sail solver still receives physical
        // headway. Use measured advance after turns, collision and harbour caps.
        auto filter=[&](float& state,float aim,float tau){
            state+=(aim-state)*(1.f-expf(-dt/tau));
        };
        float load=ramp(1.6f,8.3f,speed);
        float target=std::clamp((transport-13.f)/232.f,0.f,1.f)*load;
        filter(level,target,.18f);
        filter(lag,level,.82f);
        float pulse=std::clamp((level-lag)*5.6f,-1.f,1.f);
        filter(lens,level,.54f);
        filter(foam,level,level>foam?.24f:1.12f);
        // As the bow settles back through the water the second splash is
        // strongest near the end of the slowdown. Do not launch when stopped.
        filter(brake,std::max(0.f,-pulse)*(1.f-ramp(.0f,.43f,level))*load,.33f);
        float pitch=.073f*level+.026f*std::max(pulse,0.f)-.016f*brake;
        p.run15={pitch,level,brake,1.f};
        float force=std::clamp(.74f*level+.26f*foam+.21f*std::max(pulse,0.f)+.64f*brake,0.f,1.f);
        // A sub-pixel stroke is rejected in windowF. Avoid the entire
        // full-screen pass when even a conservative upper bound is invisible.
        float exposure=level*(.43f+.27f*gain);
        if(exposure*transport<.70f)exposure=0;
        if(force<.025f && level<.002f)force=0;
        p.surge={gain*force,exposure,level,float(tier)};
    }
