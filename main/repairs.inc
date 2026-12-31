// Repairs live in plank or canvas coordinates. The UV derivatives of the
// underlying surface control visibility as thread and nail heads recede.
float fieldBox(float2 p,float2 halfSize){
 float2 d=abs(p)-halfSize;
 return min(max(d.x,d.y),0.f)+length(max(d,0.f));
}
float bandAA(float dist,float r,float blur){
 return 1.-smoothstep(r-blur,r+blur,abs(dist));
}
float canvasPatch(thread float3& base,float2 q,float2 span,float skew,float yarn,float surface){
 float2 a=float2(q.x+q.y*skew,q.y-q.x*skew);
 float blur=clamp(.6*length(fwidth(a)),.00038f,.015f);
 a+=.0016*float2(sin(a.y*144.),cos(a.x*127.))+.0015*yarn;
 float edge=fieldBox(a,span);
 float mask=1.-smoothstep(-blur,blur,edge);
 float overlap=bandAA(edge+.004,.0037,blur);
 float coordinate=abs(a.x)-span.x>abs(a.y)-span.y?a.y:a.x;
 float threadPitch=abs(fract(coordinate*89.+edge*31.)-.5);
 float visibility=1.-smoothstep(.003,.010,blur);
 float threadMask=bandAA(edge+.005,.0028,blur)*(1.-smoothstep(.185,.375,threadPitch));
 float3 cloth=float3(.831,.762,.634)*(.97+.12*surface+.31*yarn);
 base=mix(base,cloth,mask*.66);
 base*=1.-.073*overlap-.16*threadMask*visibility-.105*bandAA(edge-.002,.001,blur)*visibility;
 base+=float3(.10,.086,.06)*bandAA(edge+.010,.001,blur)*visibility;
 return mask;
}
float stitchRepairs(thread float3& base,float2 uv,uint sheet,float yarn,float surface){
 float thick=0;
 if(sheet==6){
   thick+=canvasPatch(base,uv-float2(.226,.745),float2(.060,.038),.15,yarn,surface);
   thick+=canvasPatch(base,uv-float2(.843,.270),float2(.032,.048),-.095,yarn,surface);
 }else if(sheet==4){
   thick+=canvasPatch(base,uv-float2(.764,.817),float2(.055,.037),-.17,yarn,surface);
   thick+=canvasPatch(base,uv-float2(.151,.406),float2(.026,.057),.07,yarn,surface);
 }
 return saturate(thick);
}
template<class Craft> void plankInlay(thread float3& base,thread float& wear,Craft craft,
                float2 metres,float zone,float span,float seed,float offset,float aa,bool deck,bool own){      // own：补板跟着船身的木色，深色船上不会像贴了张浅纸
 // A short scarfed-in insert with two bevels and four dark treenails.
 float2 p=float2((fract(zone)-.5)*span,(fract(metres.y/.305)-.5)*.305);
 if(deck)p.y=(fract(metres.y*3.47)-.5)/3.47;
 p.x+=(seed-.5)*.58;
 float w=.34+.54*offset;
 float d=fieldBox(float2(p.x+.48*p.y,p.y),float2(w,.126));
 float selectBoard=smoothstep(.805,.91,seed)*(1.-smoothstep(.037,.105,aa));
 float inside=(1.-smoothstep(-aa,aa,d))*selectBoard;
 float4 fresh=float4(craft.sample(aniso,metres*float2(-.19,.46)+.51,0,gradient2d(dfdx(metres)*float2(-.19,.46),dfdy(metres)*float2(-.19,.46))));
 float3 insert=(deck?float3(.66,.483,.293):float3(.521,.337,.203))*(.61+.79*fresh.x);
 if(own&&!deck)insert=base*(1.02+.34*fresh.x);
 float nail=length(float2(abs(p.x+.48*p.y)-(w-.09),abs(p.y)-.067));
 float seam=bandAA(d,.009,aa);
 float peg=1.-smoothstep(.013-aa,.022+aa,nail);
 base=mix(base,insert,.68*inside);
 base*=1.-selectBoard*(.42*seam+.42*peg);
 base+=(own?base*.16:float3(.11,.08,.042))*selectBoard*bandAA(d+.019,.006,aa);
 wear*=1.-.76*inside;
 // Fine split follows the local grain, tapering away from the end.
 float end=abs(fract(zone+.5)-.5)*span;
 float split=abs(p.y-(offset-.5)*.137-.012*sin(14.*end+seed*22.)-.005*sin(36.*end));
 float hair=bandAA(split,.006,aa)*(1.-smoothstep(.035,.58,end))*smoothstep(.38,.57,offset);
 base*=1.-.61*hair*(1.-smoothstep(.018,.063,aa));
}
