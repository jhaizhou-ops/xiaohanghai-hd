// The hull, cargo, rig and reflected image all consume one body transform.
// Port pieces are baked in world space. Only whole hulls use these records.
struct BerthPose {float4 origin;float4 X,Y,Z;};
float berthLevel(float2 at,constant Params& p,texture2d_array<half> waves,texture2d<half> tide){
    float gap=float(tide.sample(lin,(at+float2(512.25,.25))/float2(1024,512),level(0)).r);
    float weight=.098+.902*smoothstep(7.,26.,gap);
    float2 uv=p.cam+(at-p.chart.xy)*p.chart.z;
    // Invert the horizontal displacement once to sample the surface beneath
    // a fixed mooring, rather than following a passing crest.
    float2 drift=float2(waves.sample(tile,uv/sizes[0],0,level(0)).xz)
                +float2(waves.sample(tile,uv/sizes[1],1,level(0)).xz);
    uv-=weight*drift;
    float h=float(waves.sample(tile,uv/sizes[0],0,level(0)).y)+float(waves.sample(tile,uv/sizes[1],1,level(0)).y);
    return h*weight/p.chart.z;
}
kernel void settleHarbour(constant Params& p [[buffer(0)]],device const float4* seats [[buffer(1)]],
                          device BerthPose* poses [[buffer(2)]],texture2d_array<half> waves [[texture(0)]],
                          texture2d<half> tide [[texture(1)]],uint i [[thread_position_in_grid]]){
    float4 seat=seats[i];
    float2 axis=float2(cos(seat.w),sin(seat.w)),beam=float2(-axis.y,axis.x);
    float2 along=seat.z*.339*axis,across=seat.z*.134*beam;
    float a=berthLevel(seat.xy-along,p,waves,tide);
    float b=berthLevel(seat.xy+along,p,waves,tide);
    float l=berthLevel(seat.xy-across,p,waves,tide);
    float r=berthLevel(seat.xy+across,p,waves,tide);
    float centre=berthLevel(seat.xy,p,waves,tide);
    float h=(a+b)*.19+(l+r)*.155+.31*centre;
    float pitch=clamp(.79*(b-a)/(.678*seat.z),-.125f,.125f);
    float heel=clamp(.58*(r-l)/(.268*seat.z),-.15f,.15f);
    float2 slope=axis*pitch+beam*heel;
    float3 Y=normalize(float3(-slope.x,1.,-slope.y));
    float3 X=normalize(float3(1.,slope.x,0.));
    float3 Z=cross(X,Y);
    poses[i]={float4(seat.x,clamp(h,-3.64f,3.64f),seat.y,seat.z),float4(X,0.),float4(Y,0.),float4(Z,0.)};
}
inline Cape boatInPort(PortPoint v,constant Params& p,device const BerthPose* poses,float side){
    uint code=uint(v.tintKind.w);
    BerthPose pose=poses[(code>>6)-1];
    float3x3 R=float3x3(pose.X.xyz,pose.Y.xyz,pose.Z.xyz);
    float3 P=pose.origin.xyz+R*(float3(v.pos)-float3(pose.origin.x,0.,pose.origin.z));
    float2 xz=(P.xz-p.chart.xy)*p.chart.z;
    float3 eye=float3(xz.x,side*P.y*p.chart.z-p.eye,xz.y);
    return {projectHull(eye,p),P,R*float3(v.normal),v.tintKind.xyz,float(code&63)};
}
