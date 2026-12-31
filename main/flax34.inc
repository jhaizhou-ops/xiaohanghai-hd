// Separate head and foot tapes; small overlaps, salt and repairs deform
// with the existing live cloth and disappear naturally as it reefs.
if(yard34(p.hull)){
 bool gal=galley34(p.hull);
 bool early=p.hull<=6u||p.hull==21u;
 bool north=p.hull==22u||p.hull==23u;
 float2 st=v;
 float a=max(.00072f,fwidth(st.x)+fwidth(st.y));
 float nearEdge=1.-smoothstep(.0,.077+a,rim);
 float corner=1.-smoothstep(.066,.102+a,min(st.x,1.-st.x)+min(st.y,1.-st.y)*.839);
 float rope=1.-smoothstep(.007,.014+a,rim);
 float band=1.-smoothstep(.002,.005+a,abs(rim-(gal?.048:.033)));
 float soil34=grit15(material*float2(3.1,1.579)+.141*piece,noise);
 float3 linen=gal?float3(.975,.85,.684):early?float3(.986,.841,.636):north?float3(.947,.858,.68):float3(.919,.893,.813);
 float3 seam=gal?(p.hull==11?float3(.13,.342,.265):float3(.575,.163,.103)):early?float3(.511,.26,.15):north?float3(.211,.339,.286):float3(.255,.256,.245);
 base=mix(base,linen,.329)*(.99+.118*panel*seen+.069*(soil34-.42));
 base=mix(base,base*float3(.64,.51,.38),(.13*nearEdge+.31*corner+.125*soil34+.066*v.y));
 float fade=1.-smoothstep(.013,.066,a);
 base=mix(base,seam,saturate(.427*rope+.305*corner+(gal?.739:.407)*band)*fade);
 if(gal && p.hull!=11u){
    float val=1.-smoothstep(.006,.011+a,abs(rim-.073));
    base=mix(base,seam,(p.hull==12u?.76:.39)*val*fade);
 }
 float holes=(1.-smoothstep(.056,.17,abs(fract(st.y*61.+.134*panel)-.5)))*stitch;
 base*=1.-.163*stitch-.248*holes*fade;
 thickness+=.251*rope+.286*corner+.144*stitch;
 slope.x+=.056*seen*sin(cut*6.28318);
}
