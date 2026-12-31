// The seam, cringle patches and tarred bolt rope deform with the live sail.
// Gulf settees use different luff tapes from the Mediterranean antenna.
if(arabHull(p.hull)){
 float2 st=v;
 float a=max(.0008,fwidth(st.x)+fwidth(st.y));
 float corner=1.-smoothstep(.093,.109+a,min(st.x,1.-st.x)+min(st.y,1.-st.y)*.87);
 float leech=1.-smoothstep(.015,.022+a,rim);
 float stripeWidth=p.hull==20u?.064:.038;
 float tape=1.-smoothstep(.0,.002+a,abs(rim-stripeWidth)-.0063);
 float dust=grit15(material*float2(2.75,1.53)+.3*float(piece),noise);
 float patch=smoothstep(.52,.91,dust)*(.23+.32*v.y);
 float3 flax=p.hull==18u?float3(.99,.88,.694):p.hull==19u?float3(.973,.823,.62):float3(.94,.89,.758);
 float3 band=p.hull==18u?float3(.217,.376,.384):p.hull==19u?float3(.534,.235,.132):float3(.425,.107,.077);
 base=mix(base,flax,.38)*(.987+.12*panel*seen+.045*yarnLuma);
 base=mix(base,float3(.53,.367,.194),saturate(.18*hem+.33*patch+.046*v.y+.2*corner));
 base=mix(base,band,saturate(.39*leech+.68*tape+.27*corner)*(1.-smoothstep(.012,.065,a)));
 if(p.hull==20u){
   // Long, alternating dyed head cloths; leave the central device legible.
   float ribbon=1.-smoothstep(.011,.015+a,abs(st.y-.104));
   float border=1.-smoothstep(.002,.007+a,abs(st.y-.137));
   base=mix(base,band,(.77*ribbon+.63*border)*(1.-smoothstep(.025,.073,a)));
 }
 float trace=fract(st.y*53.+.23*panel);
 float holes=(1.-smoothstep(.0,.12,abs(trace-.5)))*stitch;
 base*=1.-.16*stitch-.25*holes*(1.-smoothstep(.002,.016,a));
 thickness+=.224*leech+.21*corner+.086*stitch;
 slope.x+=.047*seen*sin(cut*6.28318);
}
