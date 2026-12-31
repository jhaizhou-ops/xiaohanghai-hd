// UV from camera-space position also works with a cropped review viewport.
if(age82<23. && weight82>.001){
 constexpr sampler wetFilter83(coord::normalized,address::clamp_to_zero,filter::linear,mip_filter::linear);
 float2 ratio=float2(p.height/p.width,-1.)*focal;
 float2 screen=float2(.5,skyline(p))+ratio*v.pos3.xy/dist;
 float4 hint=float4(sub83.sample(wetFilter83,screen,level(1.6)));
 if(hint.a>.001){
    float dz=max(.0f,height+14.-20.*hint.b/hint.a);
    float3 normal=normalize(float3(-slope.x,1.,-slope.y));
    float3 ray=refract(-V,normal,.7502f);
    float path=min(6.f,(dz+.065)/max(.47f,-ray.y));
    float3 back=v.pos3+ray*path;
    float2 delta=ratio*(back.xy/max(1.f,back.z)-v.pos3.xy/dist);
    // A single height layer cannot expose the back of the sail. Bound the
    // footprint and preserve contact by taking the offset to zero there.
    delta*=.74/(1.+length(delta)*23.);
    float2 crossFlow=capillary+.65*criss;
    delta+=ratio*crossFlow*min(.68f,dz*.35)/dist;
    float blur=clamp(.32+.62*agitation+.37*path+.53*length(slope),.18f,3.65f);
    float4 hit=float4(sub83.sample(wetFilter83,screen+delta,level(blur)));
    if(hit.a>.004){
       float3 layer=hit.rgb/hit.a;
       float immersion=max(.0f,height+14.-20.*layer.b);
       float optical=immersion/max(.42f,-ray.y);
       float veil=saturate(.59*froth82+.32*foam+.23*air82);
       float fade=exp(-.206*optical)*(1.-smoothstep(6.,12.,optical));
       float gloss=1.-smoothstep(.42,.84,dot(display,float3(.24,.56,.20)));
       float visibility=hit.a*fade*(.29+.71*gloss)*(1.-.73*veil);
       visibility*=smoothstep(.0,.43,age82)*(1.-smoothstep(21.,23.,age82))*weight82;
       // The map keeps red and green only. Timber has a little less blue than green;
       // a pale hide has nearly as much, a red one far less.
       float3 stain=float3(layer.r,layer.g,layer.g*(p.beast[0].w>0.&&age82==1.?min(1.,layer.g/max(.01,layer.r)):.88));
       float3 image=stain*exp(-float3(.92,.33,.23)*optical)+
          (.28+.67*E.ambient)*float3(.009,.17,.22)*(1.-exp(-.87*optical));
       // Sunken timber is lit by the same sky as the sea above it.
       image=sceneLight(image,p);
       covered82=visibility;
       display=mix(display,image,.83*visibility*smoothstep(.06,.42,V.y));
    }
 }
}
