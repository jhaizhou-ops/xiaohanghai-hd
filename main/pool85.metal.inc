// The sea around a foundering ship, solved as shallow water. The top of the
// hull is ground that sinks. Water stands against her side, spills over the
// lowest rail, races across the planks, meets and heaps up over the place
// where she went down. Nobody draws those shapes: weight and volume do.
struct Pool85 {
 float4 corner;   // lower corner relative to the flagship, cell, 1 on a fresh start
 float4 shift;    // whole cells the box moved, seconds stepped, clock
 float4 fate;     // seconds since defeat, hull scale, blend, unused
 float4 lay;      // 格子的横竖不跟镜头转：画面上转过去多少（cos、sin），见 turn116.inc。corner、gulp 都在格子的方向上量
 float4 gulp[6];  // air breaking the surface: place, age, strength
};
constant int2 poolCells85=int2(256,192);
inline float2 lay116(float2 v,float2 a){return float2(a.x*v.x-a.y*v.y,a.y*v.x+a.x*v.y);}
inline float2 inPool116(float2 at,constant Pool85& g){return lay116(at,float2(g.lay.x,-g.lay.y));}     // 画面 → 格子
inline float2 outPool116(float2 at,constant Pool85& g){return lay116(at,g.lay.xy);}                     // 格子 → 画面
constexpr sampler pool85(coord::normalized,address::clamp_to_edge,filter::linear);
// Everything the water has to know about one ship that is going down.
constant int seats97=10;
struct Fate97 {
 float4 wake;     // seconds since defeat, sides she falls to, drop of the deck
 float4 ship;     // place from the flagship, heading
 float4 size;     // scale, seat, unused, how many of these there are
 float4 joint[2]; // where she breaks: place, strength, scale
 float4 box;      // what is afloat round her: centre, 1, reach
 float4 vent[7];  // air leaving her stations: place, age, strength
 float4 timbers;  // number of loose timbers
 float4 timber[12];
 float4 ends[3];  // the parts still at the surface: place, strength, scale
 Pool85 pool;
};
