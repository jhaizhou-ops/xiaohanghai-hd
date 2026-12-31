// The local coordinate used for projection is never the sampling origin.
inline float2 seaBasis(float2 v,float2 cs){
    return float2(cs.x*v.x-cs.y*v.y,cs.y*v.x+cs.x*v.y);
}
inline float2 seaInverse(float2 v,float2 cs){return seaBasis(v,float2(cs.x,-cs.y));}
inline float2 seaOffset(float2 uv,constant Params& p){
    return seaInverse(uv-(p.cam+p.focus),p.world.zw)/p.chart.z;
}
inline float2 spectralUV(float2 uv,uint j,constant Params& p){
    float4 b=p.waveBase[j];
    return b.xy+seaOffset(uv,p)*b.zw;
}
inline float2 seaPoint(float2 uv,constant Params& p){
    return float2(p.world.x,-p.world.y)+seaOffset(uv,p);
}
inline float2 wakePoint(float2 pos,constant Params& p){
    return float2(p.world.x,-p.world.y)/.699+seaInverse(pos,p.world.zw);
}
inline float3 seaVector(float3 v,constant Params& p){
    v.xz=seaBasis(v.xz,p.world.zw);
    return v;
}
inline float2 previousWake(float2 at,constant Params& p){
    return seaInverse(at+p.travelStep.xy,p.travelStep.zw);
}
// 海战的镜头会转：显卡里要留到下一拍的位置、认位置的花纹，都用从不转的那套坐标，见 turn116.inc。at 从旗舰量起
inline float2 base116(float2 at,constant Params& p){return seaInverse(at,p.base116.xy)+p.base116.zw;}
inline float2 eye116(float2 at,constant Params& p){return seaBasis(at-p.base116.zw,p.base116.xy);}
// The previous camera centre was offset by the physical step. Restore
// that offset before applying the actual chart displacement, including turns.
inline float2 carrySpray(float2 x, constant Params& p){
    float2 c=p.cam+p.focus;
    return c+seaBasis(x-c+p.scale*p.move,p.travelStep.zw)-p.scale*p.travelStep.xy;
}
// The sky keeps to the compass as the sea does: a place in the picture, seen
// from the ship along east and north. The ship's own way is already taken off
// p.airOffset, so nothing here jumps when a scene is handed over.
inline float2 airPoint(float2 at,constant Params& p){return seaInverse(at-p.pivot,p.world.zw);}
inline float2 airRay(float2 way,constant Params& p){return seaInverse(way,p.world.zw);}
inline float2 airDrift(float2 air,constant Params& p){return -air;}
