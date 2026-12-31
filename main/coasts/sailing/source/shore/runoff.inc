// Each texel is fixed on the chart, including when the camera crosses a
// shadow tile. R tracks the current swash height, G the retreating film.
// There is no screen-space history and no dependence on the render target.
kernel void tideMemory(constant Params& p [[buffer(0)]],
    texture2d_array<half> disp [[texture(0)]],texture2d<half> chart [[texture(1)]],
    texture2d<half,access::read> previous [[texture(2)]],
    texture2d<half,access::write> next [[texture(3)]],
    constant uint& clear [[buffer(1)]],uint2 i [[thread_position_in_grid]]){
    float2 q=float2(i)+float2(-511.5,96.5);
    float2 st=(q+float2(512.25,.25))/float2(1024,512);
    float d=float(chart.sample(lin,st,level(0)).x);
    if(d>17. || d< -15.){next.write(half4(0),i);return;}
    float2 relative=(q-p.chart.xy)*p.chart.z;
    float2 uv=relative+p.cam;
    float3 swell=0;
    for(int j=0;j<3;j++){
        swell+=float3(disp.sample(tile,uv/sizes[j],j,level(0)).xyz);
    }
    // Correct for horizontal displacement when querying the fixed rock.
    float2 source=uv-swell.xz;
    float height=0;
    for(int j=0;j<3;j++)
        height+=float(disp.sample(tile,source/sizes[j],j,level(0)).y);
    height+=breakerRise(relative,.72*p.chart.z,p,chart);
    float wave=height/p.chart.z;
    float slope=smoothstep(.02,.95,sin(breakerPhase(1.23,q,p.t)+.58));
    float strike=(.37+1.13*p.rough)*slope*(.62+.38*saturate(.5+wave));
    float crest=clamp(wave+.17+strike,-1.6f,5.2f);
    float2 prior=clear?float2(crest,max(0.f,crest)):float2(previous.read(i).xy);
    float now=mix(prior.x,crest,1.-exp(-p.dt*18.));
    // Accumulate the peak on impact and reduce it monotonically in air.
    float fall=prior.y*exp(-p.dt*(.49-.24*p.climate.y))-.056*p.dt;
    float film=max(max(0.f,now),fall);
    next.write(half4(now,film,0.,0.),i);
}
