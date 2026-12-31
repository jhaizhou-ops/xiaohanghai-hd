// Intersect the pre-baked half sections in physical ship coordinates.
#include "model/sections.inc"
float sternX(float y,uint hull){return max(-17.f,postLine[hull].x-postLine[hull].y*y);}
float2 hullRange(float y,uint hull){
 float cell=clamp(y*4.+16.,0.f,35.999f);
 int k=int(cell);
 return mix(rowEnds[hull][k],rowEnds[hull][k+1],fract(cell));
}
float rowWidth(float x,constant float* row){
 float t=clamp((x-row[0])*96./(row[1]-row[0]),0.f,95.99999f);
 int i=int(t);
 return mix(row[2+i],row[3+i],fract(t));
}
// 只问水线和船头船尾的，别去碰整张 shellRows：编译器会把五十万字节整份抄进那个着色器
float halfBeam(float x,uint hull){return rowWidth(x,waterRows[hull]);}
typedef float HullRow[99];
// rows 是一条船的 37 行。水面着色器只问旗舰，由程序开场交一份（sea_draw.mm 的 flagRows），不背整张表
float widthOf(float x,float y,constant HullRow *rows){
 float cell=clamp(y*4.+16.,0.f,35.999f);
 int i=int(cell);
 return mix(rowWidth(x,rows[i]),rowWidth(x,rows[i+1]),fract(cell));
}
float sectionWidth(float x,float y,uint hull){return widthOf(x,y,shellRows[hull]);}
float foreWater(uint hull){return waterRows[hull][1];}
float sternWater(uint hull){return postLine[hull].x;}
#ifdef FORGE_SHIP
#include "forge/own.metal.inc"
#else
// 问这条船的船形：普通船照船型查表；玩家捏的船各有各的，见 forge/own.metal.inc（编成单独一份着色器，没有捏的船就用不着）
inline float2 hullRange(float y,constant Params& p){return hullRange(y,p.hull);}
inline float halfBeam(float x,constant Params& p){return halfBeam(x,p.hull);}
inline float sectionWidth(float x,float y,constant Params& p){return sectionWidth(x,y,p.hull);}
inline float foreWater(constant Params& p){return foreWater(p.hull);}
inline float sternWater(constant Params& p){return sternWater(p.hull);}
typedef uint Keel;                                          // 水面上要认好几条船时，认的是它
#define KEEL_OF(hull,seat) (hull)
#define KIN_INPUT
#define KIN_PARAM
#define KIN_ARG
#endif
#include "steering.inc"
