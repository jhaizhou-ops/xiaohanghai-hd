// Three wind-blown tufts per visible stone reuse the filtered indirect
// instance count. A plume rises, stretches downwind and falls away.
struct MistPuff{float4 position [[position]];float2 v;float2 sampleAt;half4 color;};
vertex MistPuff rockPuffV(uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],
        device const Shingle* stones [[buffer(1)]],texture2d<half> chart [[texture(0)]]){
    Shingle s=stones[id];
    MistPuff none={float4(2,2,-1,1),float2(0.),float2(0.),half4(0.)};
    float2 delta=s.at.xy-p.world.xy;
    float range=length(delta);
    if(s.at.z>1.45||s.form.x<.55||range>195.||s.at.z+s.form.y<.16)return none;
    float drive=shoreEnergy(p)*fetchAt(s.at.xy,p,chart);
    if(drive<.234)return none;
    float energy=smoothstep(.234,.84,drive);
    // Launch from the same passing lip that lifts the water at this rock.
    float cycle=fract((2.39-shorePhases(s.at.xy,p).x)*.15915494+.105*s.form.w);
    float lobef=float(v/6);
    float age=cycle*2.5-lobef*.114;
    if(age<0.||age>1.)return none;
    float2 q=cardCorner(v)*2.-1.;
    float2 w=chartWind(p);
    float2 side=float2(w.y,-w.x);
    float fan=(lobef-1.)*.62;
    float factor=saturate(.41*s.form.x);
    float scale=(.42+energy*1.69)*(.52+.73*factor);
    float2 base=delta-w*s.form.x*(.66+.21*s.form.z)+side*s.form.x*fan;
    base+=(w*1.87*age*age+side*fan*age)*scale;
    float height=.22+scale*4.*age*(1.-age)*(.89+s.form.w*.63-.39*abs(fan));
    float2 xy=toEye(base,p)*p.chart.z+p.focus;
    float span=scale*(.33+.64*age);
    float3 point=float3(xy.x+q.x*span*p.chart.z,(height+q.y*span*.91)*p.chart.z-p.eye,xy.y);
    float opacity=energy*.73*smoothstep(.0,.18,age)*(1.-smoothstep(.26,1.,age))*(1.-smoothstep(114.,194.,range));
    float3 tint=shoulder(sceneLight(float3(.814,.914,.963)*(.97-.32*p.overcast),p));
    return {projectHull(point,p),q,float2(s.form.zw)+.12*age+lobef*.21,half4(half3(tint),half(opacity))};
}
fragment half4 rockPuffF(MistPuff a [[stage_in]],texture2d<half> noise [[texture(0)]]){
    float3 tex=float3(noise.sample(tile,a.sampleAt+a.v*.092).rgb);
    float edge=saturate(1.-dot(a.v,a.v)+.53*(tex.y-.5));
    float lace=smoothstep(.21,.69,tex.x+.47*(tex.g-.46)+.18*(.4-tex.z));
    return half4(a.color.xyz,half(edge*lace)*a.color.w);
}
