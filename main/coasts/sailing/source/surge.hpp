#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <stdexcept>
// These points on the art curve are not thrust multipliers. An ordinary
// voyage without a requested comparison retains its original renderer.
struct Surge {
    int preset=0;
    float gain=0;
    #include "run15.inc"
    Surge(){
        const char* text=getenv("SURGE");
        if(running&&!text)text="375";
        if(!text)return;
        for(int n:{125,250,375})if(std::to_string(n)==text)preset=n;
        if(!preset)throw std::invalid_argument("SURGE expects 125, 250 or 375");
        gain=(preset-125)/250.f;
    }
    void cycle(){preset=preset==375?125:preset+125;}
    static float ramp(float a,float b,float x){
        float k=std::clamp((x-a)/(b-a),0.f,1.f);
        return k*k*(3.f-2.f*k);
    }
    void sample(Params& p,float speed,float transport,float dt,unsigned tier){
        p.run15={0,0,0,0};
        if(!preset || p.hull!=30 || p.drydock){p.surge={0,0,0,0};return;}
        float cruise=ramp(22,142,transport)*ramp(3.4f,8.9f,speed);
        gain+=((preset-125)/250.f-gain)*(1.f-expf(-4.f*dt));
        if(running){response(p,speed,transport,dt,tier);return;}
        float x=cruise*gain;
        p.surge={x,cruise*(.33f+.67f*gain),cruise,float(tier)};
    }
};
