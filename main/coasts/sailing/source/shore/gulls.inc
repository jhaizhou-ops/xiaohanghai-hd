// Wings have separate upper arms and flexible primaries. The local axes
// are starboard, up, forward. Banking follows the curvature of the path.
struct Gull { float4 pos [[position]];half3 color; };
constant ushort gullIndex[60]={
   0,1,2, 0,2,3, 3,2,4, 3,4,5, 5,4,6,
   7,8,9, 7,9,10, 10,9,11, 10,11,12, 12,11,13,
   14,15,16,14,16,17,14,17,18,14,18,15,
   19,16,15,19,17,16,19,18,17,19,15,18,18,17,20,18,20,21
};
vertex Gull gullV(uint k [[vertex_id]],uint i [[instance_id]],constant Params& p [[buffer(0)]]){
    float phase=hash(uint3(i,6,81)),seed=hash(uint3(i,57,7));
    float t=p.t;
    bool bay=i>=7;
    float speed=.143+.056*seed;
    float turn=t*speed+phase*1.83+(bay?2.06:1.45);
    float2 forward=normalize(float2(-sin(turn),.76*cos(turn)));
    float2 right=float2(forward.y,-forward.x);
    float radius=24.+17.*seed;
    float2 path=(i>=12?(i>=17?float2(200.,182.):float2(284.,126.)):(bay?float2(-225.,172.):float2(-135.,122.)))+float2(cos(turn),.76*sin(turn))*radius;
    float altitude=(i>=12?(i>=17?12.:39.):(bay?12.:33.))+phase*13.+sin(turn*1.8)*4.1+sin(t*.64+seed*6.);
    float3 center=float3(path.x,altitude,path.y);
    ushort id=gullIndex[k];
    float3 a;
    if(id<14){
        float side=id<7?-1.:1.;
        float beat=t*(11.3+seed*3.1)+phase*23.;
        float active=smoothstep(.12,.85,sin(t*1.14+seed*12.));
        float upper=.195+.56*sin(beat)*active;
        float outer=upper*.48-.246+.54*sin(beat-.69)*active;
        float2 elbow=.474*float2(cos(upper),sin(upper));
        float2 wing=float2(cos(outer),sin(outer));
        float2 pt;
        float z;
        switch(id%7){
            case 0:pt=float2(.019,0);z=.147;break;
            case 1:pt=float2(.019,0);z=-.176;break;
            case 2:pt=elbow;z=-.074;break;
            case 3:pt=elbow;z=.17;break;
            case 4:pt=elbow+.42*wing;z=-.191;break;
            case 5:pt=elbow+.42*wing;z=-.04;break;
            default:pt=elbow+.657*wing;z=-.326;
        }
        a=float3(pt.x*side,pt.y,z);
    }else{
        const float3 body[]={float3(0,.05,.49),float3(.084,0,.03),float3(0,.102,0),float3(-.084,0,.03),float3(0,-.102,0),float3(0,.005,-.493),float3(-.139,0,-.56),float3(.139,0,-.56)};
        a=body[id-14];
    }
    float bank=-.19+.18*cos(1.94*turn);
    a.xy=float2(a.x*cos(bank)-a.y*sin(bank),a.y*cos(bank)+a.x*sin(bank));
    a*=.78+.25*seed;
    center.xz+=a.x*right+a.z*forward;
    center.y+=a.y;
    float2 rel=(center.xz-p.chart.xy)*p.chart.z;
    float3 eye=float3(rel.x,center.y*p.chart.z-p.eye,rel.y);
    float shade=(id<14 && id%7>=5)?.245:.87+.12*dot(shoreSun(p).xz,forward);
    float3 col=sceneLight(float3(1.04,1.03,.99)*shade,p);
    float haze=1.-exp(-length(rel)*airThin(p)*(.0014+.008*p.climate.z)/p.chart.z);
    float show=p.skyTime.y*(1.-smoothstep(.12,.71,p.climate.y));
    if(rel.y<17. || show<.003)return {float4(0,0,-1,1),0};
    eye=mix(float3((path.x-p.chart.x)*p.chart.z,altitude*p.chart.z-p.eye,(path.y-p.chart.y)*p.chart.z),eye,show*smoothstep(17.,49.,rel.y));
    return {projectHull(eye,p),half3(shoulder(mix(col,mist(p),haze)))};
}
fragment half4 gullF(Gull x [[stage_in]]){return half4(x.color,1.h);}
