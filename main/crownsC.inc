// Evaluate the *indexed vertices* of the lip and breech using the same
// deformation function as shipV. Coordinates here are in current view space.
struct CrownC {float4 lip,axis,local,bore;};
#if defined(DUEL_DAMAGE)
// One group works out one gun, a thread to each point of its two rings. They
// are summed in the order of the ring, for shots are laid by the last bit.
kernel void crownC(constant Params& p [[buffer(0)]],device const HullPoint* mesh [[buffer(1)]],
 device const Pose& pose [[buffer(2)]],device const float4* marks [[buffer(3)]],
 device const uint* rings [[buffer(4)]],device CrownC* out [[buffer(5)]],constant uchar* list [[buffer(6)]],uint nth [[threadgroup_position_in_grid]],
 uint lane [[thread_index_in_threadgroup]],threadgroup float3* rel [[threadgroup(0)]],threadgroup float3* own [[threadgroup(1)]]){
 float3 mine=-9.;                                            // 头一路自己算的那个点，不经过共用内存
 uint i=list[nth],slot=i+60u*(uint(p.battery50.w+.5)-1u);
 device const uint* ring=rings+slot*50+(lane/24)*25;
#ifdef FORGE_SHIP
 if(forged(p)){                                              // 捏的船：炮口在哪儿照图纸，朝哪儿照瞄准；mesh 递进来的是每门炮一个点
   if(lane)return;const float3 at=mesh[i].pos,bore=forgeAim(p,i).xyz;const float4 door=marks[portBase+i];const float3 r=at.x*pose.a+at.y*pose.b+at.z*pose.c;if(mesh[i].uv.x<.5){out[slot]={float4(1.),float4(0.),float4(0.),float4(0.)};return;}
   out[slot]={float4(pose.o+r*p.scale,door.x),float4(bore.x*pose.a+bore.y*pose.b+bore.z*pose.c,door.y),float4(at,door.w-door.z),float4(bore,0.)};return;
 }
#endif
 if(rings[slot*50]&&lane%24<ring[0]){
   HullV point=caravelObject(mesh[ring[lane%24+1]],p,pose,marks,texture2d_array<half>());
   rel[lane]=point.rel;own[lane]=point.local;if(!lane)mine=point.local;
 }
 threadgroup_barrier(mem_flags::mem_threadgroup);
 if(lane)return;
 if(!rings[slot*50]){out[slot]={float4(1.),float4(0.),float4(0.),float4(0.)};return;}
 float3 centres[2],raw=0.;
 for(uint k=0;k<2;k++){
   uint n=rings[slot*50+k*25];float3 avg=0.;
   for(uint j=0;j<n;j++){avg+=rel[k*24+j];if(!k)raw+=own[j];}
   centres[k]=avg/float(n);
   if(!k)raw/=float(n);
 }
 float4 door=marks[portBase+i];
 // 两圈的平均落在一处：没算出来。把编号表和头一路自己算的点交回去，处理器照样认得出是坏的，日志里看得出坏在哪一步
 if(all(centres[0]==centres[1])){out[slot]={float4(pose.o+centres[0]*p.scale,door.x),float4(mine,door.y),float4(raw,door.w-door.z),float4(ring[0],ring[1],rel[0].x,0.)};return;}
 float3 bore=normalize(centres[0]-centres[1]);
 out[slot]={float4(pose.o+centres[0]*p.scale,door.x),float4(bore,door.y),
            float4(raw,door.w-door.z),float4(dot(bore,pose.a),dot(bore,pose.b),dot(bore,pose.c),0.)};
}
#endif
#if defined(DUEL_DAMAGE)
// Submit the watertight displacement surface to depth only, AFTER the
// structural timbers have drawn. Waves can cover a sill from the outside
// but the free ocean plane no longer slices through the inboard space.
vertex float4 waterStopC(uint i [[vertex_id]],constant Params& p [[buffer(0)]],
  device const HullPoint* mesh [[buffer(1)]],device const Pose& q [[buffer(2)]]){
 float3 pt=mesh[i].pos;
 buckle55(pt,p);
 return projectHull(q.o+(pt.x*q.a+pt.y*q.b+pt.z*q.c)*p.scale,p);
}
fragment void depthC(){}
#endif
