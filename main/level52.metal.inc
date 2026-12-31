// 船边那片水面此刻多高
float level52(float2 q,constant Params& p,texture2d_array<half> ocean,texture2d<half> trail){
 float2 st=q+p.cam;
 st-=seaBasis(float2(ocean.sample(tile,spectralUV(st,0,p),0,level(0)).xz),p.world.zw);
 float h=float(ocean.sample(tile,spectralUV(st,0,p),0,level(0)).y);
 h+=float(ocean.sample(tile,spectralUV(st,1,p),1,level(0)).y);
 float2 at=onSheet((q-p.focus)/p.scale,p);
 h+=sampleTrail(trail,at).x*p.scale*sheetEdge(at);
 return h;
}
