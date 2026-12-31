// The maximum screen derivative becomes very large along the view ray
// but the projected length of a crest can still span dozens of pixels.
// b.z contains breaking coverage integrated BEFORE mip filtering. Use it
// for unresolved crests instead of thresholding an already flat normal.
 float band69=smoothstep(48.,115.,dist)*(1.-smoothstep(330.,890.,dist));
 if(band69>.001 && p.breeze.z>.03){
   float long69=dot(a.xy,float2(.71,-.89));
   float grain69=float(v.banks69.x);
   float pinch69=a.w+.62*float(v.banks69.y);
   float exposure80=smoothstep(.03,.86,p.breeze.z);
   float wind69=saturate(.64+.47*gust+.62*crossSea-.46*slick);
   float falloff=1.-smoothstep(4.,22.,px);
   float scatter=band69*(1.-agitation)*falloff*exposure80;
   float scatterLight=saturate(.65*E.ambient+.38*direct);
   float faces=clamp((grain69+long69*.57)*2.45+.23*pinch69,-.59f,.57f);
   col+=float3(.177,.21,.229)*faces*scatter*scatterLight*(1.-.66*swell);
   float folded=smoothstep(.025,.22,pinch69+.44*b.w);
   // A secondary long crest suppresses the periodicity of the short
   // field. Only a small fraction breaks brightly on its leading edge.
   float ledge=smoothstep(.025,.20,a.w+.47*float(v.banks69.y)+.18*b.w+.29*grain69);
   // The medium swell repeats every 63.7 m. Cut its lip into packets
   // in a second, oblique water frame. Integrated drift keeps the field
   // continuous through a wind shift. Filter before modulating coverage.
   float2 drift80=uv-.31*p.waveOffset.zw+2.4*a.xy+1.1*float2(crossSea,broadWind);
   float2 cut80=float2(.0191*drift80.x+.0117*drift80.y,
                      .0153*drift80.y-.0094*drift80.x);
   float2 tear80=float2(noise.sample(tile,cut80,level(log2(max(1.f,11.5*px)))).xy)-.5;
   float face80=clamp(-dot(b.xy,p.breeze.xy),-.25f,.25f);
   float gap80=dot(tear80,float2(.88,-.63))+.44*face80;
   float front=smoothstep(.39,.96,b.z+.24*folded+.51*grain69+.51*a.w+gap80*folded);
   float broken=saturate((.28*b.z+.72*front)*(.16+.87*ledge)*wind69
                         *clamp(1.+2.73*gap80,.12f,1.48f));
   float sunShards=smoothstep(.117,.36,grain69+.34*a.w+.41*b.w);
   float line69=broken+.16*sunShards*direct*(1.-swell);
   col=mix(col,whiteWater(E,.83,.86),saturate(line69*caps97*scatter*(.77-.37*swell)));
 }
