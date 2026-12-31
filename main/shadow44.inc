// Extra short-path daylight on dry fibres and timber. Let the existing
// twilight, moon, storm and dry-dock lighting take over at their limits.
float clearDay59(constant Params& p){
 return p.drydock ? 0.f : p.skyTime.y*(1.-p.skyTime.z)
      *(1.-smoothstep(.02,.63,p.overcast))*(1.-p.climate.y);
}

// Orthographic light pass. Split pigment UVs from material UVs so that
// a readable crest on the reverse still casts the corresponding shadow.
struct LayerV44 {
 float4 screen [[position]];
 float2 uv, pigment, plane;
 half3 rgb, bundle;
 uint kind [[flat]];
};
LayerV44 projectLayer44(HullV v,constant Params& p,device const Pose& q){
 float3 clip=lightSpace(v.rel,sunDir(p));
  return {float4(clip,1.),v.uv,frontPigment(v.uv,v.kind&15u,p,q),clip.xy*float2(30,31),half3(v.rgb),v.soft,v.kind};
}
vertex LayerV44 layerV(INPUT){
 return projectLayer44(HULL,p,q);
}
vertex LayerV44 benchLayerV(INPUT){
 return projectLayer44(rowObject(h[id],p,q,crew),p,q);
}

inline bool canvas44(uint kind){const uint m=kind&63u;return m>=4u&&m<=6u;}
#define KEEP44 return prev;
#if defined(SIM_GPU)
// 模拟器读不回正在画的那张，只记最近的一层帆布，靠“取小”混合（sea.h render）。真机和电脑走下面那条
struct DepthLayers44 {half4 sheet [[color(0)]];};
fragment DepthLayers44 layerF(LayerV44 in [[stage_in]],
                              constant Params& p [[buffer(0)]],texture2d<half> lion [[texture(8)]]){
 DepthLayers44 prev={half4(96,1,96,1)};
#elif defined(PLAIN_GPU)
// Intel、AMD 显卡也读不回正在画的那张。同样两层，分两遍剥：头一遍比着深度留最近的，第二遍照头一遍的结果跳过它、留第二近的（sea.h 的 peel44）
struct DepthLayers44 {half4 sheet [[color(0)]];};
fragment DepthLayers44 layerF(LayerV44 in [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> lion [[texture(8)]],texture2d<half> front [[texture(9)]]){
 DepthLayers44 prev;
#undef KEEP44
#define KEEP44 {discard_fragment();return prev;}
#else
struct DepthLayers44 {
 half4 sheet [[color(0),raster_order_group(0)]];
};
fragment DepthLayers44 layerF(LayerV44 in [[stage_in]], DepthLayers44 prev,
                              constant Params& p [[buffer(0)]],texture2d<half> lion [[texture(8)]]){
#endif
 // Use ship units centred on the rig to preserve half precision near it.
#if defined(DUEL_DAMAGE)
 if(void51(in.uv,in.kind,p))KEEP44
#endif
 float depth=(in.screen.z-.5)*170.;
 uint kind=in.kind&127u;
 bool course=kind>=64u;
 uint m=kind&63u;
 if(!canvas44(in.kind))KEEP44
 float3 cloth=float3(in.rgb);
 if(crested(in.kind))cloth=crestPaint(cloth,cloth,in.uv,in.kind,p,lion);
 else if(course)cloth=sailInsignia(cloth,in.pigment,p.identity,m,p.hull,(in.kind>>7)&7u,p.rigFit?!(p.rigFit&32u):p.liftStock>.5,command46(p),lion);
 float2 edge=min(in.uv,1.-in.uv);
 if(m==5u)edge.x*=1.-in.uv.y;
 float hem=1.-smoothstep(.004,.026,min(edge.x,edge.y));
 bool reed=(p.hull>=7 && p.hull<=9)||(p.hull==17&&!course);
 float3 bundle=float3(in.bundle);
 float winding=reed?0.:bundle.y>=-.0005?1.:
               smoothstep(.032,.56,abs(bundle.z))*(1.-smoothstep(.012,.14,-bundle.y));
 // A light-space depth gradient gives the ray length through the cloth.
 // Account for the unequal horizontal and vertical ortho extents.
 float2 pitch=abs(float2(dfdx(in.plane.x),dfdy(in.plane.y)));
 float2 slope=float2(dfdx(depth),dfdy(depth))/max(pitch,float2(.00001));
 float cosine=rsqrt(1.+dot(slope,slope));
 float dye=saturate(1.14-1.24*dot(cloth,float3(.25,.62,.13)));
 float opticalDepth=(reed?2.37:m==6u?.96:1.12)+1.82*dye+.77*hem+4.*winding;
 half2 entry=half2(depth,exp(-opticalDepth/(.41+.59*cosine)));
 // Coincident front/back faces and thin folded seams occupy one slot.
 // Keep the opaque depth independent even behind two sheets.
#if defined(PLAIN_GPU)
 const half4 first=front.read(uint2(in.screen.xy)%uint2(front.get_width(),front.get_height()));      // 头一遍绑的是一格 -999
 if(entry.x-first.x<.042h)KEEP44
 prev.sheet=first.x<-900.h?half4(entry,96.h,0.h):half4(first.xy,entry);
#else
 half4 s=prev.sheet;
 if(abs(entry.x-s.x)<.042h)s.xy=min(entry,s.xy);
 else if(entry.x<s.x)s=half4(entry,s.xy);
 else if(abs(entry.x-s.z)<.042h)s.zw=min(entry,s.zw);
 else if(entry.x<s.z)s.zw=entry;
 prev.sheet=s;
#endif
#undef KEEP44
 return prev;
}

// 船壳、桅杆、缆绳只要最近的一个：交给深度比较，被挡住的不用算。它们只写 color(1)，帆布只读写 color(0)，两路互不相干，谁先画都一样
struct HardLayer44 {half solid [[color(1)]];};
fragment HardLayer44 hardF(LayerV44 in [[stage_in]]){return {half((in.screen.z-.5)*170.)};}
// 混着帆布的零件：这一路跳过帆布，layerF 那一路跳过实物
fragment HardLayer44 hardMixedF(LayerV44 in [[stage_in]]){
 if(canvas44(in.kind))discard_fragment();
 return {half((in.screen.z-.5)*170.)};
}

struct SailShade44 {float light;float through;float layers;};
// Per ray, test opaque blockers before multiplying transmission. Filtering
// depths or transmission beforehand would brighten a mast behind a sail.
float4 sailTap44(texture2d<half> sheets,texture2d<half> solids,int2 xy,
                 float2 at,float z,float2 dz,float bias,float own,int width){
 int2 texel=clamp(xy,int2(0),int2(width-1));
 float receiver=z+dot(float2(texel)-at,dz)-bias;
 float solid=float(solids.read(uint2(texel)).x);
 float4 s=float4(sheets.read(uint2(texel)));
 bool first=s.x<receiver-own;
 bool second=s.z<receiver-own;
 bool blocked=solid<receiver;
 float nearest=min(solid,s.x);
 float separation=clamp(receiver-nearest,0.f,14.f);
 return float4(float(!blocked&&!first),(!blocked&&first)?s.y*(second?s.w:1.):0.,
               float(first)+float(second),separation);
}
SailShade44 sailShade44(texture2d<half> sheets,texture2d<half> solids,
                        float3 rel,float3 L,float veil,bool canvas,float ease){
 float3 clip=lightSpace(rel,L);
 int width=int(sheets.get_width());
 float2 at=(.5+clip.xy*float2(.5,-.5))*float(width)-.5;
 float z=(clip.z-.5)*170.;
 // Extrapolate the actual receiver plane to each texel centre. A single
 // constant depth bias would turn a grazing sail into its own shadow.
 float2 dx=dfdx(at),dy=dfdy(at);
 float det=dx.x*dy.y-dx.y*dy.x;
 float2 dz=(dfdx(z)*float2(dy.y,-dy.x)+dfdy(z)*float2(-dx.y,dx.x))
           *(sign(det)/max(1.e-8f,abs(det)));
 float texel=61./float(width);
 float slope=length(dz);
 dz*=min(1.f,texel*8./max(slope,.00001f));
 float bias=(canvas?.042:.024)+texel*(canvas?.34:.24)+min(.18f,.16*slope)+ease;
 // 影子图隔一张才重画，图里自己那层布还在上一张的地方。帆一晃一倒就超过 bias，把旧的自己当成前面另一层布，
 // 整片帆一格亮一格暗地跳。离自己这么近的布一律算自己；桅杆横桁照旧
 const float own=canvas?1.6:0.;
 if(any(abs(clip.xy)>1.)||clip.z<=0.||clip.z>=1.)return {1.,0.,0.};
 int2 base=int2(floor(at));
 float2 f=at-float2(base);
 float4 nearSum=0.;
 float3 wideSum=0.;
 float weight=0.;
 // The four central comparisons are also a continuous blocker search.
 for(int y=0;y<2;y++)for(int x=0;x<2;x++){
    int2 d=int2(x,y);
    float4 ray=sailTap44(sheets,solids,base+d,at,z,dz,bias,own,width);
    float2 a=abs(float2(d)-f);
    nearSum+=ray*((1.-a.x)*(1.-a.y));
    float2 w=1.-.25*a*a;
    float k=w.x*w.y;
    wideSum+=ray.xyz*(k*k);
    weight+=k*k;
 }
 float3 result=nearSum.xyz;
 if(canvas){
    // The footprint expands with blocker distance and cloud diffusion.
    // Fixed texel centres prevent the kernel swimming as the yards turn.
    for(int y=-1;y<=2;y++)for(int x=-1;x<=2;x++){
       if((x==0||x==1)&&(y==0||y==1))continue;
       int2 d=int2(x,y);
       float2 a=float2(d)-f;
       float2 w=1.-.25*a*a;
       float k=w.x*w.y;
       wideSum+=sailTap44(sheets,solids,base+d,at,z,dz,bias,own,width).xyz*(k*k);
       weight+=k*k;
    }
    float spread=saturate(.46+.40*veil+nearSum.w*(.006+.004*veil)/texel);
    result=mix(result,wideSum/weight,spread);
 }
 return {result.x,result.y,result.z};
}
