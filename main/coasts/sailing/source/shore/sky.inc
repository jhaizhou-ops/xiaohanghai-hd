// High ice veil stretched across the wind, distinct from the rain layer.
float cirrus(float3 ray,texture3d<half> volume,constant Params& p){
    // A sheet high overhead, laid along the compass, drawn together towards the horizon.
    float2 plane=airRay(ray.xz,p)/(ray.y+.16);
    float2 drift=airDrift(p.airOffset.zw,p)*.00021;
    float3 uv=float3(dot(plane,float2(.139,.053))+drift.x,dot(plane,float2(-.094,.248))+drift.y,1.71);
    float2 curl=float2(volume.sample(tile,uv,level(0)).rg)-.5;
    uv.y+=curl.x*.16;
    float2 strands=float2(volume.sample(tile,uv*float3(2.1,5.3,1.),level(0)).rg)-.5;
    return smoothstep(-.07,.31,curl.x+.33*curl.y+.37*strands.x+.19*strands.y)*smoothstep(.082,.29,ray.y);
}
// A fork appears only within the existing paired discharge. Analytic
// angular width and a wider halo keep the return stroke subpixel-stable.
float forkLight(float2 q,float offset,float top,float dir){
    float h=q.y-top;
    float dx=q.x-offset+dir*h+.012*sin(h*69.)+.005*sin(h*183.)+.0027*sin(h*507.)+.0012*sin(h*1103.);
    float d=abs(dx);
    float edge=smoothstep(-.004,.023,q.y)*(1.-smoothstep(-.043,0.,h));
    return edge*(exp(-d*986.)+.19*exp(-d*141.)+.05*exp(-d*26.));
}
float3 lightning(float3 ray,constant Params& p){
    if(p.climate.w<.012)return 0.;
    float2 q=ray.xy/max(.25f,ray.z);
    float second=step(6.,fmod(max(0.f,p.t)/.82,13.9));
    float at=mix(.478,-.344,second);
    float stroke=forkLight(q,at,.226,.193);
    stroke+=.44*forkLight(q-float2(0,.035),at+.012,.111,-.26);
    float glow=exp(-16.*length(q-float2(at,.18)));
    return float3(.656,.797,1.01)*p.climate.w*(1.72*stroke+.69*glow);
}
