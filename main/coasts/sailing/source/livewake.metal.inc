// Traffic keeps natural time on the chart, whatever the route clock does. It
// does not share the flagship's water. One hull is run in that solver as a
// voyage opens and her wake printed, in her own units, stern to the left.
// Every other vessel lays that print along the line she really sailed.
struct Track87 {float4 box,node[12];}; // bounds | place, way sailed since in her units, strength; the first lies 24 ahead and holds her size
constant float4 print87=float4(-84.,-36.,108.,72.); // corner and size of the print
kernel void print87At(constant Surf86* g [[buffer(0)]],texture2d<half> skin [[texture(0)]],texture2d<half> sheet [[texture(1)]],
 texture2d<half,access::write> out [[texture(2)]],uint2 c [[thread_position_in_grid]]){
 float2 size=float2(out.get_width(),out.get_height()),a=g[0].place.zw;float4 sum=0.;
 for(int i=0;i<16;i++){
   float2 own=print87.xy+(float2(c)+(float2(i%4,i/4)+.5)/4.)/size*print87.zw,at=own.x*a+own.y*float2(-a.y,a.x);
   float2 st=(at-g[0].sheet.xy)/(g[0].sheet.z*768.);
   sum+=float4(skinAt86(at,g,skin).x,float2(sheet.sample(flow86s,st,level(0)).xy),0.);
 }
 // Nothing may end on an edge.
 float2 q=(float2(c)+.5)/size;
 out.write(half4(sum/16.*smoothstep(0.,.22,q.x)*smoothstep(0.,.10,min(q.y,1.-q.y))),c);
}
void traffic87(thread float4& w,float2 at,float cell,constant Track87* t,texture2d<half> print){
 constexpr sampler s(coord::normalized,address::clamp_to_zero,filter::linear,mip_filter::linear);
 for(int j=0;j<4;j++){
   float size=t[j].node[0].z;
   if(size<=0.||any(at<t[j].box.xy)||any(at>t[j].box.zw))continue;
   float best=1e9;float3 found=0.;
   for(int i=1;i<12;i++){
     float4 a=t[j].node[i-1],b=t[j].node[i]-a;if(i==1){a.z=-24.;b.z=24.;}
     float l=dot(b.xy,b.xy);if(l<1e-6)continue;
     float u=dot(at-a.xy,b.xy)/l;
     u=saturate(u);
     float2 off=at-a.xy-u*b.xy;float d=dot(off,off);
     if(d<best){best=d;found=float3(-a.z-u*b.z,(b.x*off.y-b.y*off.x)*rsqrt(l)/size,a.w+saturate(u)*b.w);}
   }
   if(best>1e8||found.z<=0.)continue;
   float3 v=float3(print.sample(s,(float2(found.x,-found.y)-print87.xy)/print87.zw,level(log2(max(1.,cell/size*float(print.get_width())/print87.z)))).xyz);
   w.x+=v.x*size*found.z;
   w.zw=max(w.zw,v.yz*smoothstep(.08,.55,found.z));
 }
}
// The near sheet ends some way off the flagship. The froth of the same lines
// goes into a wide sheet too, so a vessel keeps her wake wherever she is seen.
kernel void lanes87At(constant Track87* t [[buffer(5)]],texture2d<half> print [[texture(6)]],
 texture2d<half,access::write> out [[texture(0)]],uint2 c [[thread_position_in_grid]]){
 float4 w=0.;traffic87(w,float2(c)+.5-256.,1.,t,print);
 out.write(half4(half2(w.zw),0.h,0.h),c);
}
