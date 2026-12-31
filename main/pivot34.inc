// Display slots, never catalogue IDs.
#include "model/hinge0.inc"
#include "model/hinge1.inc"
#include "model/hinge2.inc"
#include "model/hinge3.inc"
#include "model/hinge4.inc"
#include "model/hinge7.inc"
#include "model/hinge8.inc"
#include "model/hinge9.inc"
#include "model/hinge10.inc"
#include "model/hinge11.inc"
#include "model/hinge12.inc"
#include "model/hinge13.inc"
#include "model/hinge16.inc"
#include "model/hinge17.inc"
#include "model/hinge18.inc"
#include "model/hinge19.inc"
#include "model/hinge20.inc"
#include "model/hinge21.inc"
#include "model/hinge22.inc"
#include "model/hinge23.inc"
#include "model/latinaPorts.inc"
#include "model/redondaPorts.inc"
#include "model/naoPorts.inc"
inline bool yard34(uint h){return (h>=2u&&h<=4u)||h==6u||(h>=10u&&h<=13u)||(h>=21u&&h<=28u)||(h>=31u&&h<=34u);}
inline bool galley34(uint h){return h>=10u&&h<=13u;}
inline float3 pivot34(uint h,uint i){
 switch(h){
  case 21:return hinge0[i];
  case 2:return hinge1[i];
  case 3:return hinge2[i];
  case 4:return hinge3[i];
  case 6:return hinge4[i];
  case 22:return hinge7[i];
  case 23:return hinge8[i];
  case 24:return hinge9[i];
  case 25:return hinge10[i];
  case 26:return hinge11[i];
  case 27:return hinge12[i];
  case 28:return hinge13[i];
  case 31:return hinge16[i];
  case 32:return hinge17[i];
  case 33:return hinge18[i];
  case 34:return hinge19[i];
  case 11:return hinge20[i];
  case 10:return hinge21[i];
  case 12:return hinge22[i];
  case 13:return hinge23[i];
  default:return float3(0.);
 }
}
