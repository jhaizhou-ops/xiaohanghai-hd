// Filter the individual pebble cells down to aggregate colouring at range.
float2 toEye(float2 v,constant Params& p);
constexpr sampler shingle103(coord::normalized,address::repeat,filter::linear,mip_filter::linear,max_anisotropy(4));
float3 sediment(float3 land,float2 st,float d,float height,float slope,float pixel,
                float4 kind,float4 region,float3 g,float3 t,constant Params& p,texture2d<half> noise,texture2d_array<half> minerals){
    float soft=softShore(kind);
    if(soft<.025||d< -64.||d>14.||height>10.)return land;
    float inside=max(0.,-d);
    float width=dot(kind.xyz,float3(27.,19.,39.))/max(.01,soft);
    float edge=width+9.5*g.x+5.1*t.y;
    float band=soft*(1.-smoothstep(edge*.57,edge+6.,inside))*(1.-smoothstep(3.3,8.,height));
    if(band<.004)return land;
    float2 windST=float2(.864*st.x+.504*st.y,.864*st.y-.504*st.x);
    float lod=clamp(log2(max(.012,pixel)*29.),0.,6.);
    float3 grit=float3(noise.sample(tile,windST/17.8,level(lod)).xyz)-.46;
    float tide=intertidal(st,p.t);
    float ripple=sin(inside*2.11+.38*windST.y+4.61*g.x+3.76*t.x);
    float swash=.074*sin(1.62*p.t+.092*windST.y+2.7*g.x);
    float wet=1.-smoothstep(.13,1.21,height-.44*tide-swash+.46*t.y+.021*ripple);
    float3 sand=float3(.802,.65,.437);
    sand=mix(sand,float3(.881,.752,.533),region.y);
    sand=mix(sand,float3(.579,.433,.261),region.z);
    sand=mix(sand,float3(.924,.855,.661),region.w);
    sand=mix(sand,float3(.539,.476,.381),region.x);
    sand*=1.+.225*g.x+.14*t.x+.12*grit.y+.008*ripple;
    float bank=abs(height-.96-.22*g.x-.126*t.x);
    sand*=1.-.23*(1.-smoothstep(.0,.105,bank))*smoothstep(-.24,.14,grit.x+t.y);
    float3 stone=mix(float3(.151,.165,.153),float3(.521,.502,.468),smoothstep(-.23,.24,t.x+grit.y*.67));
    float detail=1.-smoothstep(.21,.86,pixel);
    if(kind.y>.03 && detail>.01){
        // A bank of cobbles, thrown up coarser in some places than in others.
        float4 bed=float4(minerals.sample(shingle103,(windST+g.xy*.81)/float2(27.,19.),4));
        float lie=dot(toEye(bed.xy*2.-1.,p),normalize(sunDir(p).xz));
        stone*=mix(1.,(.42+1.22*bed.z)*(1.+.42*lie)*(.80+.40*bed.w),detail);
        stone*=1.+.16*grit.x;
    }
    stone*=mix(float3(1.),float3(.72,.826,.891),region.x);
    float3 silt=mix(float3(.345,.303,.244),float3(.602,.495,.307),smoothstep(-.24,.26,g.x+.6*t.y));
    float runnel=1.-smoothstep(.07,.41,abs(sin(.096*windST.y+.174*inside+5.4*g.y+.46*t.y)));
    float pool=wet*smoothstep(.09,.77,runnel+.36*grit.r);
    silt*=.88+.46*t.y+.16*grit.x+.021*ripple;
    silt=mix(silt,float3(.218,.454,.48)*(.94+.12*ripple),pool*.96);
    float brine=1.-smoothstep(.08,.64,height-.29*tide+.22*grit.x);
    float weeds=smoothstep(.04,.36,g.x+.69*t.y+.33*grit.x);
    float saltmarsh=smoothstep(.63,1.45,height)*weeds*(1.-smoothstep(1.8,3.8,height));
    silt=mix(silt,float3(.204,.247,.081)*(.76+.93*grit.x+.42*t.y),.81*saltmarsh);
    silt=mix(silt,float3(.104,.242,.229)*(.83+.27*grit.y+.19*ripple),brine*.58);
    // Colonisation follows the high margins of the creeks, keeping
    // runnels and the wet face visibly open at the whole-ship distance.
    float wrack=smoothstep(.03,.37,grit.y+.61*t.x+.68*g.y);
    float marsh=smoothstep(.11,.82,height)*(1.-smoothstep(1.47,3.11,height));
    marsh*=smoothstep(.13,.64,.53+t.y+g.x-.31*grit.z)*(1.-.84*runnel);
    silt=mix(silt,float3(.144,.211,.069)*(.81+.36*grit.y+.46*wrack),marsh*.74);
    sand=mix(sand,float3(.406,.35,.169),.48*wrack*smoothstep(.81,2.22,height));
    float3 col=(kind.x*sand+kind.y*stone+kind.z*silt)/max(.01,soft);
    float strand=1.-smoothstep(.06,.43,abs(height-.66+t.y*.44));
    float debris=(1.-smoothstep(.09,.42,abs(height-1.36+.51*t.y+.37*g.x)))*
                 smoothstep(-.021,.19,grit.r+.44*t.y);
    col*=1.-debris*float3(.273,.319,.28);
    col*=1.-wet*float3(.42,.358,.21);
    col*=1.-strand*.17*smoothstep(-.24,.22,g.x+grit.y);
    col+=float3(.078,.112,.124)*wet*(.56+.11*ripple+.41*grit.r);
    return mix(land,col,saturate(band*(1.-smoothstep(.31,.86,slope))));
}
