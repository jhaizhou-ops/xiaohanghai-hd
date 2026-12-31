#pragma once
#include "pilot.hpp"

namespace passage {
// Map coordinates run east/south. FFT axes run east/north. The projection
// flips north and rotates it into the eye. Keep both transformations here.
inline V seaEye(V q,double view){
    auto c=cos(view),s=sin(view);
    return {q.x*c+q.y*s,q.x*s-q.y*c};
}
struct SeaBand {
    double u,v,east,north;
    SeaBand(V anchor,double size){
        // An integral number of cycles at the longitude seam. Reduce phase
        // in double precision before sending local offsets to Metal.
        east=round(period/size)/period;north=1./size;
        u=remainder(anchor.x*east,1.);
        v=remainder(-anchor.y*north,1.);
    }
};
}
