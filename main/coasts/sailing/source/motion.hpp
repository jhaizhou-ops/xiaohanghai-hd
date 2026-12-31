#pragma once
#include <array>
#include <algorithm>

// Render-time deltas, independent of the raw presentation telemetry. One
// delayed callback must not send 24x autopilot, sails and camera forward in
// one step. Distribute each interval over ten samples, preserving its sum
// after the short tail. Never repay intentional pauses or hidden-window time.
struct FrameMotion {
    static constexpr double normal=1./60.;
    std::array<double,10> history{};
    unsigned cursor=0;
    double previous=0,sum=0;
    double advance(double target,double wall,bool reset){
        if(reset || !previous || !(target>previous)){
            history.fill(normal);
            cursor=0;sum=normal*history.size();
        }
        double step=reset?normal:std::clamp(previous && target>previous?target-previous:wall,0.,.06);
        previous=target;
        sum+=step-history[cursor];
        history[cursor]=step;
        cursor=(cursor+1)%history.size();
        return sum/history.size();
    }
};
