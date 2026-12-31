// Intersect the pre-baked half sections in physical ship coordinates.
#include "model/sections.inc"
float sternX(float y,uint hull){return max(-17.f,postLine[hull].x-postLine[hull].y*y);}
float2 hullRange(float y,uint hull){
 float cell=clamp(y*4.+16.,0.f,35.999f);
 int k=int(cell);
 constant float* a=shellRows[hull][k];
 constant float* b=shellRows[hull][k+1];
 return mix(float2(a[0],a[1]),float2(b[0],b[1]),fract(cell));
}
float rowWidth(float x,constant float* row){
 float t=clamp((x-row[0])*96./(row[1]-row[0]),0.f,95.99999f);
 int i=int(t);
 return mix(row[2+i],row[3+i],fract(t));
}
float halfBeam(float x,uint hull){return rowWidth(x,shellRows[hull][16]);}
float sectionWidth(float x,float y,uint hull){
 float cell=clamp(y*4.+16.,0.f,35.999f);
 int i=int(cell);
 return mix(rowWidth(x,shellRows[hull][i]),rowWidth(x,shellRows[hull][i+1]),fract(cell));
}
float deckWidth(float x,uint hull){
 return rowWidth(x,deckRows[hull]);
}
float foreWater(uint hull){return shellRows[hull][16][1];}
// Preserve crest history in normalized station space. The rendered root
// and spray move with the actual intersection of the raked stem and sea.
float bowAbscissa(float station,float level,uint hull){
 return 7.72+(station-7.72)*(hullRange(clamp(level,-2.9f,4.35f),hull).y+.17-7.72)/10.56;
}
float bowStation(float x,float level,uint hull){
 return 7.72+(x-7.72)*10.56/(hullRange(clamp(level,-2.9f,4.35f),hull).y+.17-7.72);
}
#include "steering.inc"
