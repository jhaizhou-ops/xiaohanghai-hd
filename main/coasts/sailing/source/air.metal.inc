// One optical path for quays, roofs, stone, ridges and canopy. Input
// distance is measured horizontally from the eye, in the same units.
struct Haze{half3 veil,horizon;half clear,edge;};
// 颜色和权重用半精度，远近、屏幕上的位置用全精度
half3 shoulder(half3 rgb){const half v=max(rgb.r,max(rgb.g,rgb.b)),m=max(v-.79h,0.h);return rgb*((min(v,.79h)+.21h*(1.h-exp(-m/.21h)))/max(.0001h,v));}
half3 sceneLight(half3 c,constant Params& p){return c*half3(sceneLight(float3(1.),p));}
Haze coastHaze(float range,float height,float2 screen,constant Params& p,texture2d<half> sky){
    range*=airThin(p);
    const half rise=half(min(height,300.f)),low=1.h-smoothstep(4.h,48.h,rise);
    const float d=max(0.f,range-42.f),band=max(0.f,range-173.f);
    const float fair=p.skyTime.y*(1.-p.overcast)*(1.-p.climate.z);
    float depth=d*(.00192-.00052*fair+.00026*float(low)+.00127*p.overcast+.0104*p.climate.z+.0002*p.climate.y)+band*band*.0000024;
    // The mountain breaks the inversion before its base. Scale extinction
    // by altitude instead of washing the entire silhouette to sky colour.
    const half summit=smoothstep(3.h,63.h,rise);
    // Keep foreground separation without flattening the first two ridges.
    depth*=1.-.25*(1.-smoothstep(242.,720.,range))*(1.-p.climate.z)*(1.-p.overcast);
    depth*=1.-.55*float(summit)*smoothstep(234.,634.,range);
    // Blue only as long as the air itself is clear. Rain and fog lie grey over
    // the land exactly as they do over the water in front of it.
    const float murk=saturate(1.15*p.climate.z+.85*p.overcast+p.climate.y);
    half3 veil=half3(mist(p)*mix(float3(.662,.783,.898),float3(.93,.955,.975),murk));
    const float3 ray=normalize(skyRay(screen/float2(p.width,p.height),p));
    half gl=half(saturate(dot(ray,sunDir(p))));gl*=gl;gl*=gl;gl*=gl;
    veil+=gl*half3(float3(.196,.122,.052)*p.skyTime.z*(1.-p.overcast));
    const float weather=clamp(.84*p.climate.z+.09*p.overcast+.6*p.climate.y,0.,1.);      // 雨里远山也化进背后的天，不然一片亮灰盖在黑云前头
    float edge=smoothstep(mix(465.+131.*float(summit),174.+71.*float(summit),weather),
                          mix(1013.+474.*float(summit),470.+296.*float(summit),weather),range);
    edge=max(edge,smoothstep(.3,.97,p.climate.z)*smoothstep(120.,495.,range));
    half3 horizon=0.h;
    if(edge>.0001){
        horizon=sky.sample(skyRound,skyLook(ray,p),level(0)).rgb;
        // The low shore fades into the water side of the horizon.
        // Use the same daylight and weather factors as the sky veil.
        const float depression=(screen.y/p.height-skyline(p))*42./max(15.f,p.eye*p.loft.x);
        const float below=smoothstep(.002,.068,depression)*(1.-.76*weather);
        // Out where the fog owns the sea there is no darker side to fade into:
        // a coast kept dark there hangs over the water with a torn lower edge.
        // On a clear day that water keeps a little of its own blue to the last.
        const half3 last=half3(mix(float3(.975,.975,.99),float3(.70,.82,.90),fair));
        horizon*=mix(half3(1.h),mix(half3(.54h,.63h,.66h),last,half(smoothstep(380.,980.,range))),half(below));
        horizon=mix(horizon,veil,half(p.climate.y*smoothstep(-.012,.01,depression)));      // 雨里海平线往下的海是浅的，岸脚也跟着浅，不然远岸底下撕出一条黑边
    }
    return {veil,horizon,half(exp(-depth)),half(edge)};
}
half3 seenThrough(half3 lit,Haze a){return mix(shoulder(mix(a.veil,lit,a.clear)),a.horizon,a.edge);}
half3 coastAir(half3 lit,float range,float height,float2 screen,constant Params& p,texture2d<half> sky){
    return seenThrough(lit,coastHaze(range,height,screen,p,sky));
}
float3 coastAir(float3 lit,float range,float height,float2 screen,constant Params& p,texture2d<half> sky){
    return float3(coastAir(half3(lit),range,height,screen,p,sky));
}
float2 cityEye(float2 v,constant Params& p){
    return float2(v.x*p.portTurn.x-v.y*p.portTurn.y,dot(v,p.portTurn.yx));
}

// The sun in a detailed city's own axes, where its normals and its shadow map live.
float3 shoreSun(constant Params& p){float3 L=sunDir(p);return float3(dot(L.xz,p.portTurn),L.y,L.z*p.portTurn.x-L.x*p.portTurn.y);}
constant float BOUNCE=.42;
// Walls with their backs to a high sun are not dark: the lit ground, the quay and
// the water throw light up at them, the more the higher it stands.
float3 thrownBack(float3 n,float3 L,constant Params& p){
    float away=saturate(.3-dot(n.xz,L.xz)/max(.2f,length(L.xz)))/1.3;
    return sunlightColor(p)*(1.-p.overcast)*(BOUNCE*saturate(L.y)*away*(1.-n.y*n.y));
}
