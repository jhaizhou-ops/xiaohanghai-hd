// A compact motion record is evaluated once per visible silhouette.
struct Citizen {float4 root,action,skin,coat,belt,hat,hair;};
struct Garment {float4 localPos;half4 normal;half4 dye;};
struct PoseTown {float4 place,turn,gesture;};
kernel void poseTown(constant Params& p [[buffer(0)]],device const Citizen* roster [[buffer(1)]],
    device PoseTown* out [[buffer(2)]],constant uint* ids [[buffer(3)]],uint row [[thread_position_in_grid]]){
    uint id=ids[row];Citizen a=roster[id];
    bool walk=a.action.z==2.;
    float theta=p.t*(.216+.034*sin(a.root.z))+a.action.w;
    float run=walk?2.48*sin(theta):0.;
    float turn=cos(theta);
    float2 facing=walk?normalize(float2(turn,.082)):float2(cos(a.action.x),sin(a.action.x));
    float swing=sin(9.16*run)*smoothstep(0.,.23,abs(turn));
    float phase=p.t*(1.15+.28*a.hat.w)+a.action.w;
    float reach=smoothstep(-.72,.87,sin(phase-(a.action.z==4.?.59:0.)));
    float lift=walk?cos(9.16*run)*smoothstep(.0,.23,abs(turn)):0.;
    out[row]={float4(a.root.x+run,a.root.y+run*a.action.y,a.root.z,float(id)),
              float4(facing,swing,lift),float4(reach,cos(.52*phase),0,0)};
}
struct CrewTown {float4 pos [[position]];float3 world;half3 normal,tint;};
vertex CrewTown townV(uint index [[vertex_id]],uint row [[instance_id]],constant Params& p [[buffer(0)]],
    device const Garment* model [[buffer(1)]],device const Citizen* roster [[buffer(2)]],
    device const PoseTown* poses [[buffer(3)]]){
    PoseTown pose=poses[row];Citizen a=roster[uint(pose.place.w)];Garment v=model[index];
    float3 l=v.localPos.xyz;
    int part=int(v.localPos.w);
    float swing=pose.turn.z,reach=pose.gesture.x;
    bool dress=a.skin.w==1.,porter=a.skin.w==2.,trader=a.action.z>=3.;
    if(part==0){
        float hem=1.-smoothstep(.36,.79,l.y);
        if(dress){l.y-=hem*.31;l.xz*=1.+hem*.34;}
        else if(a.skin.w==3.)l.y-=.096*hem;
    }else if(part==3||part==4){
        float side=part==3?-1.:1.;
        float joint=1.-smoothstep(.0,.451,l.y);
        l.x+=side*swing*.143*joint;
        l.y+=max(0.f,side*pose.turn.w)*.094*joint;
    }else if(part==5||part==6){
        float palm=1.-smoothstep(.39,.734,l.y);
        l.x+=palm*(trader?.254+.101*reach:porter?.154:(part==5?1.:-1.)*.12*swing);
        l.y+=palm*(trader?.29-.081*reach:porter?.29:.0);
    }else if(part==7 && !porter)l=float3(0,.62,0);
    l.x+=smoothstep(.47,.91,l.y)*(trader?.067+.096*reach:porter?.104:.031*pose.gesture.y);
    l.y+=.023*swing*swing*smoothstep(.05,.489,l.y);
    float2 axis=pose.turn.xy;
    float3 n=float3(v.normal.xyz);
    l.xz=float2(dot(l.xz,float2(axis.x,-axis.y)),dot(l.xz,axis.yx));
    n.xz=float2(dot(n.xz,float2(axis.x,-axis.y)),dot(n.xz,axis.yx));
    float3 P=pose.place.xyz+l*a.root.w;
    P.y=lowerEdge(P,p);
    float2 rel=(P.xz-p.chart.xy)*p.chart.z;
    float3 eye=float3(rel.x,P.y*p.chart.z-p.eye,rel.y);
    int slot=int(v.normal.w);
    float3 dye=slot==0?a.skin.xyz:slot==1?a.coat.xyz*a.coat.w:slot==2?a.belt.xyz*a.belt.w:slot==3?a.hat.xyz:slot==4?a.hair.xyz:slot==5?a.hair.xyz*1.32:float3(.715,.474,.22);
    if(dress&&part==0)dye=mix(a.belt.xyz,dye,smoothstep(.41,.62,l.y));
    dye*=float3(v.dye.xyz)*(.706+.294*smoothstep(0.,.273,P.y-a.root.y));
    return {projectHull(eye,p),P,half3(n),half3(dye)};
}
fragment half4 townF(CrewTown a [[stage_in]],constant Params& p [[buffer(0)]],
                     texture2d<half> light [[texture(0)]],depth2d<float> shadow [[texture(7)]]){
    float3 N=normalize(float3(a.normal));
    float2 rel=a.world.xz-p.chart.xy;
    float3 L=shoreSun(p);
    Lighting E=incident(light,p.cam+rel*p.chart.z,p);
    float vis=p.overcast<.998?sunVisibility(a.world+.12*N,p.shadowSun.xyz,shadow,.16,p.chart.x):1.;
    float3 sky=float3(.384,.431,.52)*(.78+.24*N.y)*E.ambient;
    float direct=(.11+.883*saturate(.14+.86*dot(N,L)))*(.27+.73*E.sun)*(.16+.84*vis)*(1.-p.overcast);
    float3 col=float3(a.tint)*(sky+sunlightColor(p)*direct+float3(.121,.082,.044)*(.51-.46*N.y));
    float haze=1.-exp(-max(0.f,length(rel)*airThin(p)-41.)*(.0022+.009*p.climate.z));
    return half4(half3(shoulder(mix(sceneLight(col,p),mist(p),haze))),1);
}
struct Footprint {float4 position [[position]];half2 uv;half energy;};
vertex Footprint townShadeV(uint corner [[vertex_id]], uint row [[instance_id]],
    constant Params &p [[buffer(0)]],device const Citizen *roster [[buffer(2)]],
    device const PoseTown *poses [[buffer(3)]]) {
    float4 place=poses[row].place;Citizen a=roster[uint(place.w)];
    float2 centre=place.xz;
    float2 uv=float2(corner&1,corner>>1)*2.-1.;
    float3 s=shoreSun(p);
    float2 shade=-s.xz/max(.45f,s.y);
    float len=length(shade);
    float2 axis=shade/max(.0001f,len);
    float2 drift=axis*uv.x*(.462+.278*len)+float2(axis.y,-axis.x)*uv.y*.362;
    float2 spot=centre+a.root.w*(drift+.193*shade);
    float ground=a.root.y+a.action.y*(spot.x-a.root.x)+.029;
    float2 rel=(spot-p.chart.xy)*p.chart.z;
    float4 clip=projectHull(float3(rel.x,lowerEdge(float3(spot.x,ground,spot.y),p)*p.chart.z-p.eye,rel.y),p);
    return {clip,half2(uv),half(.304+.267*(1.-p.overcast)*p.skyTime.y)};
}
fragment half4 townShadeF(Footprint in [[stage_in]]){
    half t=saturate(1.h-dot(in.uv,in.uv));
    return half4(.025h,.021h,.019h,t*t*in.energy);
}
