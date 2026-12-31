#pragma once
// Art-directed basins in game cells. Sample once per frame, independent
// of destination, steering mode, time scale and port streaming slots.
namespace passage {
struct WaterTone {double red,green,blue;};
inline WaterTone waterTone(V at,double gap){
    double x=at.x/cell,y=at.y/cell;
    auto band=[](double v,double a,double b,double c,double d){
        return smooth(a,b,v)*(1.-smooth(c,d,v));
    };
    double north=1.-smooth(197.,337.,y),south=smooth(860.,1060.,y);
    double cold=max(north,south);
    double med=band(x,1200,1236,1500,1545)*band(y,273,333,399,431);
    double green=band(x,1940,2040,2160,2235)*band(y,340,380,465,518);
    double tropic=band(y,430,530,705,831);
    double offshore=smooth(170.,1220.,gap);
    double shallow=1.-offshore;
    double silt=green*shallow;
    return {1.-.12*cold+.45*silt-.12*offshore+.11*tropic,
            1.-.17*cold+.115*tropic+.084*silt-.138*offshore-.075*med,
            1.-.19*cold+.095*med-.195*silt+.043*tropic-.052*offshore};
}
}
