// Rebound from rock faces. Phase is shared with the foam front, sampled
// at takeoff so a particle follows one trajectory over its whole life.
vertex PuffV surfV(uint k [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],
 device const float4 *sites [[buffer(1)]],texture2d<half> light [[texture(1)]],texture2d<half> noise [[texture(2)]]){
    float4 site=sites[id/9];
    float2 rel=site.xy-p.chart.xy;
    PuffV o={float4(0,0,-1,1),0,0,0,0};
    if(rel.y<10.||abs(rel.x)>rel.y*.94+6.||rel.y>495.)return o;
    float age=fract(p.t*.73+hash(uint3(id,50,17)));
    float t=age*1.37;
    float epoch=floor(p.t*.73+hash(uint3(id,50,17)))+4096.;
    float2 r=float2(hash(uint3(id,epoch,71)),hash(uint3(id,epoch,812)));
    float phase=breakerPhase(1.23,site.xy,p.t-t);
    float pulse=smoothstep(.18,.96,sin(phase+.6));
    if(pulse<.01)return o;
    float speed=(3.74+6.12*p.rough)*(.52+.56*r.x)*(.7+.3*pulse);
    float y=.04+t*(speed-4.905*t);
    if(y<-.5)return o;
    float2 blown=t*(site.zw*(.52+1.64*r.y)+p.breeze.xy*p.breeze.z*t*1.83);
    float3 pos=float3(rel.x+blown.x,y,rel.y+blown.y)*p.chart.z;
    float2 uv=float2(k&1,k>>1)*2.-1.;
    float size=(.144+.714*age)*p.chart.z*(.74+r.y);
    pos.xy+=uv*size*float2(1.4,1.);
    pos.y-=p.eye;
    float fog=exp(-rel.y*(.0014+.007*p.climate.z));
    float alpha=pulse*smoothstep(.0,.095,t)*(1.-smoothstep(.39,1.,age))*fog;
    Lighting e=incident(light,p.cam+rel*p.chart.z,p);
    return {projectHull(pos,p),uv,r+age*.027,alpha*.43,half3(sceneLight(whiteWater(e,.82,.96),p))};
}
