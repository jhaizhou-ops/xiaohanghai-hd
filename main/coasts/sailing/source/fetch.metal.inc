// Incoming wind in chart coordinates. Measure the clear water upwind so
// the far side of a point is sheltered even during the same squall.
float2 chartWind(constant Params& p){
    float2 v=p.windSea.xy-p.windSea.zw;
    float2 dir=v*rsqrt(max(.04f,dot(v,v)));
    return float2(dot(dir,p.world.zw),dir.x*p.world.w-dir.y*p.world.z);
}
float fetchAt(float2 at,constant Params& p,texture2d<half> chart){
    float2 w=chartWind(p);
    float2 uv=(at/96.+.5)/float2(2500,1250);
    float2 step=w/float2(2500,1250);
    float near=float(chart.sample(tile,uv-step*.58,level(0)).x);
    float mid=float(chart.sample(tile,uv-step*1.69,level(0)).x);
    float far=float(chart.sample(tile,uv-step*3.77,level(0)).x);
    float clear=smoothstep(-.22,.55,near)*(.44+.32*smoothstep(-.15,.66,mid)+.24*smoothstep(.02,.97,far));
    return .22+.78*clear;
}
float shoreEnergy(constant Params& p){
    float wind=smoothstep(.24,1.42,p.breeze.z);
    float swell=smoothstep(.1,.98,p.rough);
    return saturate(.14+.47*wind+.42*swell);
}
// Keep each wave train fixed in the chart. Rotating a phase vector by
// even a tiny gust against a six-digit chart position skips whole crests.
// waveOffset.zw already integrates wind over water in east/north axes.
// The chart points south, independent of the current camera bearing.
inline float2 shorePhases(float2 at,constant Params& p){
    float2 drift=float2(p.waveOffset.z,-p.waveOffset.w);
    // Integer cycles over 25 chart cells keep phases small and agree
    // at both tile edges and the 240000-unit longitude seam.
    float2 local=at-2400.f*floor(at/2400.f);
    constexpr float k=6.28318530718f/2400.f;
    float swell=dot(local-.26*drift,float2(53.,-71.)*k)-1.84*p.t;
    float bend=dot(local-.22*drift,float2(41.,-34.)*k)-.40*p.t;
    float group=dot(local-.35*drift,float2(19.,13.)*k)-.62*p.t;
    return float2(swell+.82*sin(bend),group);
}
float breakerPulse(float2 at,constant Params& p){
    float2 phase=shorePhases(at,p);
    float packet=.5+.5*sin(phase.y);
    float wave=sin(phase.x);
    return smoothstep(-.24,.95,wave)*(.42+.58*packet);
}
