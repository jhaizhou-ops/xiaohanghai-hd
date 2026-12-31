// Keep the drawable dimensions fixed so WindowServer never drops a
// pending presentation when supersampling is disabled or restored.
struct WindowVertex {float4 pos [[position]];float2 uv;};
vertex WindowVertex windowV(uint i [[vertex_id]]){
    float2 uv=float2(i==1?2.:0.,i==2?2.:0.);
    return {float4(uv.x*2.-1.,1.-uv.y*2.,0.,1.),uv};
}
// 画小了放大上屏，一趟画完：五次双线性取图拼成双三次，再按四邻的明暗差收一点锐，收完不许超出四邻，斜绳和屋脊才不起锯齿、不描白边。
// 2026-12-25 替掉苹果的 MetalFX（三趟，还要一张原大的中间图），样子是作者看着三张并排点头的，软硬别动
inline half3 spread(texture2d<half> t,float2 uv){
    constexpr sampler s(coord::normalized,address::clamp_to_edge,filter::linear);
    const float2 z=float2(t.get_width(),t.get_height()),at=uv*z,c=floor(at-.5)+.5,x=at-c;
    const float2 w0=x*(-.5+x*(1.-.5*x)),w1=1.+x*x*(-2.5+1.5*x),w2=x*(.5+x*(2.-1.5*x)),w3=x*x*(-.5+.5*x),m=w1+w2,a=(c-1.)/z,b=(c+w2/m)/z,d=(c+2.)/z;
    const half3 n=t.sample(s,float2(b.x,a.y)).rgb,l=t.sample(s,float2(a.x,b.y)).rgb,o=t.sample(s,b).rgb,r=t.sample(s,float2(d.x,b.y)).rgb,e=t.sample(s,float2(b.x,d.y)).rgb;
    const float wn=m.x*w0.y,wl=w0.x*m.y,wo=m.x*m.y,wr=w3.x*m.y,we=m.x*w3.y;
    half3 q=(n*half(wn)+l*half(wl)+o*half(wo)+r*half(wr)+e*half(we))/half(wn+wl+wo+wr+we);
    const half3 lo=min(min(min(n,l),min(r,e)),o),hi=max(max(max(n,l),max(r,e)),o),blur=(n+l+r+e)*.25h;
    q+=(q-blur)*1.5h*(1.h-saturate((hi-lo)*1.6h));
    return clamp(q,lo,hi);
}
fragment half4 windowF(WindowVertex a [[stage_in]], texture2d<half> frame [[texture(0)]],constant float4& flow [[buffer(0)]],constant float4& art [[buffer(1)]]){
    constexpr sampler linearClamp(coord::normalized,address::clamp_to_edge,filter::linear);
    // 飞快赶路时画面本来就带着拖影，直接拉大；一样大的不用收锐
    if(art.y<.003 && abs(dfdx(a.uv.x))*frame.get_width()<.999)return half4(spread(frame,a.uv),1.h);
    half4 centre=frame.sample(linearClamp,a.uv);
    if(art.y<.003 || centre.a>.985h || a.uv.y<flow.z+.02)return half4(centre.rgb,1.h);
    // Project screen motion of the near plane. Reject ship, sky, port
    // and strong spray samples when integrating across a silhouette.
    float v=a.uv.y-flow.z;
    float shape=float(frame.get_height())/float(frame.get_width()),lens=1.015*min(1.,.5625/shape);
    float2 motion=float2(shape*lens*flow.x-(a.uv.x-.5)*flow.y,-v*flow.y)*v/max(.1f,flow.w*lens);
    float2 span=motion*.011f*(1.-float(centre.a));
    float mag=length(span*float2(1./shape,1.));
    span*=min(1.f,.022/max(.0001f,mag));
    if(mag<.00075)return half4(centre.rgb,1.h);
    half3 acc=centre.rgb;
    half total=1.h;
    // Use a single symmetric pair at high pixel density or under load.
    int steps=frame.get_width()>=3000||art.w>1.5?1:art.w>.5?2:3;
    if(steps==1)span*=.72;
    for(int k=1;k<=steps;k++){
        float frac=float(k)/float(steps);
        float2 stepUV=.5f*frac*span;
        half4 lo=frame.sample(linearClamp,a.uv-stepUV);
        half4 hi=frame.sample(linearClamp,a.uv+stepUV);
        half2 weights=saturate((1.h-half2(lo.a,hi.a))*3.h)*half(1.-.47*frac);
        acc+=lo.rgb*weights.x+hi.rgb*weights.y;
        total+=weights.x+weights.y;
    }
    return half4(acc/total,1.h);
}
