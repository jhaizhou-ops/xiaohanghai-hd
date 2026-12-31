// Bundled reeds and staggered mat seams. Frequencies are in material
// coordinates; fade the fine work before it becomes sub-pixel shimmer.
float reedBand(float coordinate,float edge,float aa){
 float w=max(.0001f,aa);
 return (1.-smoothstep(max(0.f,edge-w),edge+w,abs(fract(coordinate+.5)-.5)))*
   (1.-smoothstep(.19,.55,w));
}
float3 reedFace(float3 tint,float2 uv,float2 mat, float grain,float wear,float light,float exposure,float wet){
 float strip=mat.x;
 float2 span=float2(strip,mat.y);
 float2 aa=fwidth(span);
 float joint=reedBand(span.x+.017*sin(5.*mat.y),.014,aa.x);
 float binding=reedBand(mat.y,.022,aa.y);
 float weft=mat.y*14.+.17*sin(span.x*3.+mat.y);
 float warp=mat.x*5.+.34;
 float reeds=reedBand(weft,.095,fwidth(weft));
 float lashing=reedBand(warp,.058,fwidth(warp));
 float tuck=sin(3.14159265*(floor(warp)+.5))*sin(3.14159265*weft);
 float shade=(1.-smoothstep(.05,.42,aa.y*14.))*tuck;
 // The lightest abrasion is at the mouth and tips of the spars.
 float edge=min(uv.x,1.-uv.x);
 float rim=1.-smoothstep(.012,.028,edge);
 float tied=1.-smoothstep(.018,.122,abs(fract(mat.y+.5)-.5));
 float bleach=saturate((.28+.45*wear)*(.51+.49*grain)+.21*uv.y+.17*tied+.12*exposure);
 float patch=fract(sin(29.718*floor(mat.x)+3.61*floor(mat.y))*52.934);
 float3 fibre=mix(tint,float3(.92,.685,.426),.27*bleach);
 fibre*=1.+.103*(patch-.5)+.067*shade-.125*reeds-.073*lashing;
 fibre*=1.-.20*joint-.19*binding-.21*rim-.08*tied;
 fibre+=float3(.12,.074,.043)*tied*joint*(.48+.52*light);
 return fibre*mix(float3(1.),float3(.79,.73,.69),wet*(1.-.38*uv.y));
}
