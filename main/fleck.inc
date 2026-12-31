// Each oar keeps the original 32 quad slots: 10 at catch, 12 at release,
// 5 short torn threads of water and 5 droplets pulled from the blade.
vertex PuffV fleckV(uint v [[vertex_id]],uint slot [[instance_id]],constant Params& p [[buffer(0)]],device const Bone* b [[buffer(8)]]){
 uint lane=slot%32;
 device const Bone* blade=b+(slot/32)*16;
 bool entry=lane<10,film=lane>=22&&lane<27,drip=lane>=27;
 Bone seed=blade[entry?13:10];
 float t=p.t/.82,age=t-seed.y.x;
 float end=entry?.38:film?.153:drip?.58:.49;
 if(age<0.||age>end||seed.y.y<=.002)return {float4(-2,-2,0,1),float2(0),float2(0),0.,half3(0)};
 uint key=slot+997u*uint(abs(seed.y.x)*173.);
 float3 r=float3(hash(uint3(key,20,2)),hash(uint3(key,4,6)),hash(uint3(key,9,2)));
 float2 uv=float2(v&1,v>>1)*2.-1.;
 float2 axis=seed.z.xz;
 float2 along=float2(axis.y,-axis.x)*seed.y.z;
 float2 wind=p.windSea.xy-p.windSea.zw;
 // Events and the last attached bead are stored in water coordinates.
 // Rebase both before adding small offsets so the camera cannot drag a
 // whole line of spray ahead of the blades as the vessel advances.
 float3 origin=seed.x;
 origin.xz=eye116(origin.xz,p);
 float3 pos=origin;
 if(film||drip){
    pos=blade[12].o;
    pos.xz=eye116(pos.xz,p);
 }
 float2 extent;
 float gain=seed.y.y;
 float alpha=gain*(1.-smoothstep(.56*end,end,age));
 if(film){
    float3 d=pos-origin;
    float hang=min(.42f,max(0.f,d.y)*(.49+.48*r.x));
    pos.xz+=along*(.31*(float(lane-22)*.25-.5));
    pos.xz-=d.xz*(.11+.22*r.z);
    pos.y-=hang*.5;
    extent=float2(.052+.023*r.z,hang*.68);
    alpha*=smoothstep(.002,.037,age)*.85;
 }else{
    float dt=drip?max(0.f,age-.105):age;
    if(drip){
       alpha*=smoothstep(.086,.121,age);
    }
    float2 kick=(entry?.12:drip?.62:.31)*seed.o.xz;
    kick+=(entry?1.9:drip?.49:1.38)*(along*(2.*r.x-1.)+axis*(1.58*r.y-.48));
    float lift=drip?.52*r.x:entry?1.22+1.8*r.z:1.23+1.33*r.z+.095*max(0.f,seed.o.y);
    pos.xz+=along*(.31*(r.x-.5))+dt*kick+wind*(.209*dt*dt);
    pos.y+=dt*(lift-5.55*dt);
    float size=(.046+.061*r.y)*(drip?.66:1.);
    extent=float2(size,size*(1.+.19*abs(lift-11.1*dt)));
 }
 pos=pos*p.scale+float3(p.focus.x,-p.eye,p.focus.y);
 pos.xy+=uv*extent*p.scale;
 float3 tint=sceneLight(float3(.86,.955,1.)*(1.-.34*p.overcast),p);
 return {projectHull(pos,p),uv,r.xy,alpha,half3(tint)};
}
