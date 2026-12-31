#if defined(DUEL_DAMAGE)
// Every point of a rig as the picture places it, for the reach of her spars to
// be taken from. w: the joint it turns with, and what it is made of.
kernel void spars107(constant Params& p [[buffer(0)]],device const HullPoint* mesh [[buffer(1)]],
 device const Pose& q [[buffer(2)]],device const float4* marks [[buffer(3)]],
 device float4* out [[buffer(4)]],uint i [[thread_position_in_grid]]){
 HullPoint h=mesh[i];
 out[i]=(h.shade>>28)<13?float4(caravelObject(h,p,q,marks,texture2d_array<half>()).local,h.shade>>24):float4(0.);
}
#endif
