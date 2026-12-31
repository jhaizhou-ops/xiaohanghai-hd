// Current frame only. The resolved alpha is the fraction protected from
// exposure. Partial MSAA coverage and spray both reduce the filter weight.
fragment half4 passageF70(SkyV a [[stage_in]],texture2d<half> frame [[texture(0)]],
                          constant float4& movement [[buffer(0)]]){
    half4 c=frame.sample(lin,a.uv);
    float open=1.-float(c.a);
    if(open<.02)return half4(c.rgb,1.h);
    float depth=max(0.f,a.uv.y-movement.z);
    float2 ray=float2(a.uv.x-.5,depth);
    float2 span=(float2(movement.x,0.)-ray*movement.y)*depth;
    // Shutter duration is in seconds. Neither more samples per second
    // nor a jump to a different display cadence stretches the sea.
    float px=length(span*float2(frame.get_width(),frame.get_height()));
    span*=min(1.f,16.f/max(.001f,px));
    if(px<.42)return half4(c.rgb,1.h);
    half3 sum=c.rgb;
    half gain=1.h;
    for(int k=0;k<2;k++){
       float2 offset=span*(k?.392f:.153f);
       half4 lo=frame.sample(lin,a.uv-offset);
       half4 hi=frame.sample(lin,a.uv+offset);
       // Samples lying beyond a silhouette must not borrow hull colour.
       half2 w=saturate((1.h-half2(lo.a,hi.a))*1.8h)*(k?.53h:.91h);
       sum+=lo.rgb*w.x+hi.rgb*w.y;
       gain+=w.x+w.y;
    }
    half mixWeight=half(open*smoothstep(.42,2.6,px));
    return half4(mix(c.rgb,sum/gain,mixWeight),1.h);
}
