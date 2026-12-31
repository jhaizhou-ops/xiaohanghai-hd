// Keep the paint film continuous over coamings and door leaves. Diffuse
// daylight on painted oak is weaker than the amber reflection of gilt.
inline float3 strakeD(float3 color, float3 pigment, float3 grain, float dist,
                      float sun, float sky, float occ, float broad){
 float horizon=smoothstep(.05,.81,broad);
 float filling=(.015+.315*sky)*(.63+.37*sun)*(.7+.3*occ);
 float speck=.63*grain.x+.37*grain.y;
 float3 value=color+pigment*float3(1.05,.91,.71)*horizon*filling;
 float3 chalk=float3(.487,.349,.206)*(.6+.40*sun);
 return mix(value,chalk,.23*dist*horizon+.07*speck*horizon);
}
// Bolt reinforcements and short reef ties, painted in cloth space. Because
// v follows the physical roll, the details disappear inside the wound canvas.
inline float3 linenD(float3 color,float2 uv,float wear,float phase,bool main,bool square){
 float key=clamp(fwidth(uv.x)*.65,.00038,.036);
 float dist=min(uv.x,1.-uv.x);
 float hem=min(dist,min(uv.y,1.-uv.y));
 float edge=1.-smoothstep(.017,.079,hem);
 float corner=1.-smoothstep(.09,.152,dist+min(uv.y,1.-uv.y));
 float narrow=1.-smoothstep(.009,.025,key);
 float r=uv.x*(main?16.:12.);
 float id=floor(r);
 float rand=fract(sin(id*63.178+phase)*342.76);
 float band=uv.y-(main?.398:.585)-.027*sin(3.14159*uv.x);
 float seam=1.-smoothstep(.006,.013+key,abs(band));
 float loop=abs(fract(r+.5)-.5+.031*sin(45.*band+6.*rand));
 float tie=(1.-smoothstep(.012,.045+key*9.,loop))*(1.-smoothstep(.013,.049+.012*rand,abs(band-.021)));
 tie*=smoothstep(.045,.083,dist);
 float corners=abs(dist+min(uv.y,1.-uv.y)-.124);
 float repair=(1.-smoothstep(.001,.004+key,corners))*narrow;
 color*=1.-.083*edge-.108*corner-.18*repair-(square?.085*seam+.41*tie*narrow:0.);
 color=mix(color,color*float3(.95,.914,.856),.26*wear+.24*edge);
 return color;
}
