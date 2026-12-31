#pragma once
#define HULL_52 1
#include "hull52.h"
inline float3 section52(float3 point,int piece,constant Params& p){
  return section52(point,piece,p.fracture52,p.damage51);
}
