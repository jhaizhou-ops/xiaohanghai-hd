// Everything the sinking ship still carries, timber, spars and cloth alike,
// cuts the surface somewhere. Her real mesh is drawn from above, slightly
// askew so that an upright sheet leaves a line and not nothing, and only the
// part next to the surface counts. Where that cut sweeps over water it has not
// touched before, water has to get out of the way. No ship and no way of
// going down needs a rule of its own.
struct Touch88 {float4 pos [[position]];float2 uv;uint kind [[flat]];float high,cuts;};
inline __attribute__((always_inline)) Touch88 touched88(HullV v,float3 rest,constant Params& p,device const Pose& q,constant Params& lead,constant Pool85& g,texture2d_array<half> dis){
 float3 at=q.o+p.scale*v.rel;
 float2 unit=(at.xz-lead.focus)/lead.scale;
 float swell=seaSample(lead,unit*lead.scale+lead.cam+lead.focus,dis)/lead.scale;
 float high=((at.y+lead.eye)/lead.scale-swell)/g.fate.y;
 unit+=normalize(q.a.xz+q.c.xz)*(.8*high*g.fate.y);
 float2 st=(inPool116(unit,g)-g.corner.xy)/(g.corner.z*float2(poolCells85));
 Touch88 o;o.pos=float4(st.x*2.-1.,1.-st.y*2.,.5,1.);
 o.uv=v.uv;o.kind=v.kind;o.high=high;
 // A ship still under way makes her own waves with her hull. Of her only what
 // stood above the deck, and has come down, counts here.
 uint m=v.kind&63u;
 o.cuts=g.fate.x>0.||(m>=4u&&m<=8u)||rest.y>plankAt(p,clamp(rest.x,-16.f,16.f)).x+2.2?1.:0.;
 return o;
}
vertex Touch88 touchV88(INPUT,constant Params& lead [[buffer(10)]],constant Pool85& g [[buffer(11)]],texture2d_array<half> dis [[texture(0)]]){return touched88(HULL,h[id].pos,p,q,lead,g,dis);}
fragment float2 touchF88(Touch88 in [[stage_in]],constant Params& p [[buffer(0)]]){
 float near=1.-abs(in.high)/.55;
 float steep=length(float2(dfdx(in.high),dfdy(in.high)))/.15;
 if(near<=0.||in.cuts<.5||void51(in.uv,in.kind,p))discard_fragment();
 uint m=in.kind&63u;
 // A deck going under flat is the basin's business, not a cut.
 near=saturate(1.6*near)*mix(.12,1.,smoothstep(.12,.7,steep));
 return m>=4u&&m<=8u?float2(0.,near):float2(near,0.);
}
// x: how much stands in the surface here, y: how hard it was struck just now,
// zw: which way the cut is running.
kernel void stir88(constant Pool85& g [[buffer(0)]],constant float4& step [[buffer(1)]],
 texture2d<float> now [[texture(0)]],texture2d<float> before [[texture(1)]],texture2d<half> old [[texture(2)]],
 texture2d<half,access::write> out [[texture(3)]],uint2 c [[thread_position_in_grid]]){
 float2 size=float2(out.get_width(),out.get_height()),st=(float2(c)+.5)/size,back=st+step.xy/size;
 float a=0.,b=0.;float2 lean=0.;
 // 五乘五的钟形，两格两格地一起取：九次顶二十五次
 for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
   float2 d=1.26*float2(x,y),n=now.sample(pool85,st+d/size,level(0)).xy,o=before.sample(pool85,back+d/size,level(0)).xy;
   // Cloth holds water, a bare pole only parts it.
   float w=(x?.952:1.)*(y?.952:1.)*.24,u=max(n.x,1.25*n.y),v=max(o.x,1.25*o.y);
   a+=w*u;b+=w*v;lean+=d*1.19*(x?2.:1.)*(y?2.:1.)*(v-u);
 }
 bool fresh=g.corner.w>.5||step.w>.5;
 float4 s=fresh||any(back<0.)||any(back>1.)?float4(0.):float4(old.sample(pool85,back,level(0)));
 float rate=fresh?0.:max(0.,a-1.06*b)/max(step.z,.004);
 float hit=saturate(.30*rate)*smoothstep(.02,.18,a);
 float keep=exp(-step.z*6.5);
 float2 run=lean*rsqrt(dot(lean,lean)+.02);
 out.write(half4(half(mix(s.x,a,1.-exp(-step.z*14.))),half(max(hit,s.y*keep)),half2(hit>s.y*keep?-run:s.zw*keep)),c);
}
