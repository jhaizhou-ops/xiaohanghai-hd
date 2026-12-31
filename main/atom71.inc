// A strand breaks into a few drops in the moving fluid frame. Coordinates
// are fixed at birth. The projected velocity in the vertex stage sets
// the direction of the streak. Integrate the smallest detail at distance.
inline half4 beads71(PuffV p,texture2d<half> tex){
    float2 uv=p.uv;
    float2 st=uv*float2(.079,.145)+p.offset;
    float blur=saturate(1.5*fwidth(uv.y));
    float4 n=float4(tex.sample(tile,st,level(.67)));
    float2 field=float2(uv.x+.83*(n.r-.48),uv.y);
    float rad=saturate(1.-dot(uv,uv));
    float w=.086+.142*fract(p.offset.y);
    float shaft=1.-smoothstep(.015,w+.35*blur,abs(field.x+.18*field.y*field.y));
    float spray=smoothstep(.53-.095*blur,.725-.018*blur,
                        .64*n.g+.36*n.r+.29*(n.a-.48)+.17*(.25-n.b));
    float split=smoothstep(.36,.64,n.g+.32*(n.a-.5)+.18*(n.r-.5));
    float core=shaft*(.16+.84*split)*(.67+.33*uv.y);
    float flake=saturate((.28+n.b)*1.46*spray);
    float opacity=max(core,flake)*rad*(1.50-.50*rad);
    return half4(p.tint,half(saturate(opacity*p.alpha)));
}
