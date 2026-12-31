// The shadow raster stores chart heights projected to sea level. Keep its
// projection independent of the continuous sky and the ship's lighting.
float maxCaster=1.f;
bool measureShadow=getenv("MEASURE_SHADOW")!=nullptr;
void setShadowProjection(){
    p.shadowSun=p.orbit;
    if(!lisbon || !p.chart.w || p.overcast>=.998f || newSky)return;
    float anchor=64.f*floorf((p.chart.x+32.f)/64.f);
    if(anchor!=cachedX || cachedSun.y<=0)return;
    auto ray=[](simd_float3 l){return simd_float2{l.x,l.z}/max(.102f,l.y);};
    auto delta=ray(cachedSun)-ray(p.orbit.xyz);
    // Raster pitch = 512 / 2048. A cached projection may move the edge
    // of the highest caster by at most half a texel (including grazing sun).
    float error2=simd_length_squared(delta)*maxCaster*maxCaster;
    if(error2<=.125f*.125f) p.shadowSun.xyz=cachedSun;
    if(measureShadow)fprintf(stderr,"SHADOW %u %d %.7f\n",p.frame,error2<=.125f*.125f,sqrtf(error2)*4);
}
