// The shadow raster stores chart heights projected to sea level. Keep its
// projection independent of the continuous sky and the ship's lighting.
float maxCaster=1.f;
bool measureShadow=getenv("MEASURE_SHADOW")!=nullptr;
void setShadowProjection(){
    const float u=p.portTurn.x,v=p.portTurn.y;                  // the city's own axes, see shoreSun
    p.shadowSun={p.orbit.x*u+p.orbit.z*v,p.orbit.y,p.orbit.z*u-p.orbit.x*v,p.orbit.w};
    if(!lisbon || !p.chart.w || p.overcast>=.998f || newSky)return;
    float anchor=64.f*floorf((p.chart.x+32.f)/64.f);
    if(anchor!=cachedX || cachedSun.y<=0)return;
    auto ray=[](simd_float3 l){return simd_float2{l.x,l.z}/max(.102f,l.y);};
    auto delta=ray(cachedSun)-ray(p.shadowSun.xyz);
    // Raster pitch = 512 / 2048. A cached projection may move the edge
    // of the highest caster by at most half a texel (including grazing sun).
    float error2=simd_length_squared(delta)*maxCaster*maxCaster;
    const float slack=dayLength>0?1.2f:.125f;              // 天自己走的时候放宽：只有最高的崖顶影子才差到这么多，低处按高矮打折。不放宽一秒要重画四十回，放宽后五回上下
    if(error2<=slack*slack) p.shadowSun.xyz=cachedSun;
    if(measureShadow)fprintf(stderr,"SHADOW %u %d %.7f\n",p.frame,error2<=slack*slack,sqrtf(error2)*4);
}
