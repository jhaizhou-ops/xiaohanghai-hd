// Only the sinking ship contributes. Use the same camera, damaged
// topology, mast hinge, sail deployment, and torn edges as the main pass.
vertex HullV submergedV83(INPUT){
 HullV v=HULL;
 v.screen=projectHull(q.o+p.scale*v.rel,p);
 return v;
}
fragment half4 submergedF83(HullV in [[stage_in]],constant Params& p [[buffer(0)]],
 device const Pose& q [[buffer(1)]],texture2d_array<half> waves [[texture(3)]],
 texture2d<half> trail [[texture(6)]]){
 float3 pos=q.o+p.scale*in.rel;
 float y=pos.y+p.eye;
 if(y>5.9||y< -14. || void51(in.uv,in.kind,p))discard_fragment();
 float2 uv=pos.xz+p.cam;
 uv-=seaBasis(float2(waves.sample(tile,spectralUV(uv,0,p),0,level(0)).xz),p.world.zw);
 float water=float(waves.sample(tile,spectralUV(uv,0,p),0,level(0)).y)+
             float(waves.sample(tile,spectralUV(uv,1,p),1,level(0)).y)+
             p.scale*localTrail(trail,(pos.xz-p.focus)/p.scale,p).x;
 float cover=1.-smoothstep(.0,.24,y-water);
 if(cover<=0.)discard_fragment();
 uint m=in.kind&63u;
 float cloth=m>=4&&m<=8?1.:0.;
 // Keep two colour channels. At this optical depth blue is reconstructed
 // from green and the water tint. Encode height and coverage separately
 // so filtered samples never pick up a black or opaque border.
 float2 dye=in.rgb.rg*(.66+.18*cloth);
 return half4(half2(saturate(dye)),half((y+14.)/20.),1.h)*half(cover);
}
