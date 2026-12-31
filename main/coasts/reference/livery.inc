// Pigment pairs are applied in ship space, before the reflection pass.
// Shipyard colours are restricted to the timber and trim.
constant float3 lacquer[]={
 { .105,.237,.394 },{ .051,.354,.352 },{ .561,.213,.104 },
 { .458,.071,.107 },{ .071,.132,.224 }
};
constant float3 silk[]={
 { .674,.142,.103 },{ .068,.379,.347 },{ .758,.352,.072 },
 { .575,.068,.101 },{ .142,.192,.37 }
};
float3 paint(uint kind,uint color,float3 base,uint rig){

 if(color==0x163954 || color==0x194654)return lacquer[rig];
 if(color==0x932e22)return silk[rig]*float3(.94,.84,.75);
 return base;
}
// Rough gold varies with exposure. Inlaid glass, worn lacquer and the
// ribs of the lantern have different reflection and diffuse responses.
float3 gilded(float3 base,float3 P,float3 N,float3 V,float3 L,
              float3 sky,float3 solar,Lighting E,float beam,float3 patina,float shelter){
 float up=saturate(.5+.5*N.y);
 float rim=1.-saturate(dot(N,V));
 float3 H=normalize(V+L);
 float3 ray=reflect(-V,N);
 float facing=saturate(dot(N,L));
 float glint=saturate(dot(N,H));
 float open=clamp(1.14-.52*shelter,.76,1.);
 float age=smoothstep(.21,.79,patina.x*.68+patina.y*.32);
 float3 c=base*(.68+.18*up+.09*E.ambient)*sqrt(.74+.26*E.ambient+.83*beam*facing);
 if(base.r>.99 && base.g>.71){
    // The muted amber is behind the brass ribs, not on the lamp housing.
    c=base*float3(1.,.925,.67)*(.69+.24*up+.22*beam)+.11*sky*rim;
 }else if(base.r>.63 && base.g>.41){
    float fine=smoothstep(.47,.72,patina.g+.14*(patina.b-.5));
    float recess=saturate(.67*shelter+.23*(1.-up)+.18*(1.-age));
    float wear=smoothstep(.35,.78,recess+.26*fine-.12);
    float3 gold=mix(base*float3(.89,.84,.79),float3(1.,.843,.515),.25*age+.16*fine);
    float3 bronze=mix(float3(.365,.218,.103),float3(.129,.312,.283),smoothstep(.50,.88,recess)*fine);
    float3 alloy=mix(gold,bronze,wear*.65);
    float skyBand=smoothstep(-.4,.58,ray.y+.15*(patina.g-.5));
    float3 indirect=mix(float3(.47,.55,.62),sky,skyBand);
    float rough=mix(47.,10.,wear);
    float3 spec=solar*beam*(.23*powr(glint,7.)+.58*powr(glint,rough))*(1.-.68*wear);
    c=alloy*(.39+.245*up+.21*E.ambient+.34*beam*facing);
    c+=gold*(.255*indirect+.145*rim+spec);
    c*=open*(.921+.108*age);
 }else if(distance(base,float3(.129,.278,.325))<.009){
    float skyline=smoothstep(-.4,.53,ray.y+.16*(patina.r-.5));
    c=mix(float3(.057,.104,.136),sky*.59,skyline)*(.73+.23*up);
    c+=float3(.45,.268,.096)*(.23+.51*age)*smoothstep(.19,.91,1.-E.sun);
    c+=solar*powr(glint,31.f)*beam*.54;
 }else{
    c=c*(.83+.19*patina.r)*open+sky*(.061*rim+.018*up)+.16*beam*powr(glint,16.f);
 }
 return c;
}
// A woven stepped border. Screen-space filtering leaves the main stripe
// intact while suppressing the narrow keyline in the fleet camera.
float3 selvedge(float3 cloth,float2 v){
 float edge=min(min(v.x,1.-v.x),1.-v.y);
 float width=max(.001f,fwidth(edge)*.58);
 float bias=1.-smoothstep(.016,.042,width);
 float piping=1.-smoothstep(.006-width,.006+width,abs(edge-.026));
 float narrow=1.-smoothstep(.0025-width,.0025+width,abs(edge-.042));
 float2 c=float2(min(v.x,1.-v.x),1.-v.y);
 float corner=1.-smoothstep(.023-width,.023+width,abs(c.x-.055)+abs(c.y-.055));
 cloth=mix(cloth,float3(.44,.351,.245),bias*max(.52*piping,.62*corner)*smoothstep(.03,.10,v.y));
 cloth=mix(cloth,float3(.72,.627,.475),bias*narrow*.66);
 return cloth;
}
