// Where the near sheet lies and who sails on it; see surf86.
struct Surf86 {
 float4 corner;   // lower corner of the wave sheet from the flagship, cell, 1 on a fresh start
 float4 shift;    // whole cells it moved, seconds in this step, seconds still to come
 float4 ship;     // velocity over ground, scale, weight in the picture
 float4 sheet;    // corner of the froth sheet, its cell, seconds in this step
 float4 moved;    // whole cells the froth sheet moved, clock, number of ships
 float4 place;    // where she lies, from the flagship, and her heading
 float4 view;     // cos and sin from water axes to the picture, way since the drops last moved
 float4 tune;     // hull, seconds for drops, phase of the grain
};
constant int side86=512;
// The host keeps one pose every 256 bytes.
static_assert(256%sizeof(Pose)==0,"poses must divide their slot");
// The sheets lie in axes that never turn. Sea, hulls and picture may turn
// against them when the camera swings on a voyage.
float2 seen86At(float2 v,constant Surf86* g){float2 c=g[0].view.xy;return float2(c.x*v.x-c.y*v.y,c.y*v.x+c.x*v.y);}
float2 laid86At(float2 v,constant Surf86* g){float2 c=g[0].view.xy;return float2(c.x*v.x+c.y*v.y,c.x*v.y-c.y*v.x);}
// R: surface aeration, G: submerged bubbles, BA: drift in water axes.
// Recenter in whole cells. Camera rotation and forward travel never
// resample old foam. Only local eddies and transported bubbles do.
inline float2 oceanAxis74(float2 p0,constant Params& p){
#ifdef VOYAGE97
    return seaInverse(p0,p.world.zw);
#else
    return p0;
#endif
}
inline float2 viewAxis74(float2 p0,constant Params& p){
#ifdef VOYAGE97
    return seaBasis(p0,p.world.zw);
#else
    return p0;
#endif
}
kernel void carry74(KIN_INPUT constant Params& p [[buffer(0)]],texture2d<half> old [[texture(0)]],
 texture2d<half> surface [[texture(1)]],texture2d<half,access::write> dest [[texture(2)]],texture2d<half> grain [[texture(3)]],
 constant Surf86* g [[buffer(9)]],uint2 gid [[thread_position_in_grid]]){
    constexpr sampler blank(coord::pixel,address::clamp_to_zero,filter::linear);
    float dt=clamp(p.dt/.82f,0.f,.12f);
    float2 pixel=float2(gid)+.5;
    float2 current=pixel-192.;
    float2 pos=viewAxis74((current-p.far74.xy)*2.,p);
    float2 uv=pixel+p.far74.zw;
    if(p.frame==0 || p.drydock || p.dt>.205f){dest.write(half4(0),gid);return;}
    float4 q=float4(old.sample(blank,uv,level(0)));
    if(max(q.x,q.y)>.001f)
        q=float4(old.sample(blank,uv-.5*dt*q.zw,level(0)));
    // The road spreads as it ages, so its two banks lose their edge.
    float4 round=0.;
    for(int i=0;i<4;i++)round+=.25*float4(old.sample(blank,uv+float2(i&1?1.5:-1.5,i&2?1.5:-1.5),level(0)));
    q.xy=mix(q.xy,round.xy,1.-exp(-.55*dt));
    // A field locked to the water breaks the two shoulders at different
    // rates. Spend the noise lookup only where old bubbles survive.
    float2 churn=0.;
    if(max(q.x,q.y)>.004){
#ifdef VOYAGE97
        float2 water=wakePoint(pos,p);
#else
        float2 water=pos+p.track;
#endif
        churn=float2(grain.sample(tile,water*.0062+p.t*float2(.008,-.006),level(1.65)).xy)-.5;
        q.zw+=churn.yx*dt*2.65;
    }
    float storm=saturate(.6*p.climate.y+.45*p.rough);
    // Entrained air lingers after the exposed film has torn away.
    q.xy*=exp(-dt*float2(.16+.10*storm+.26*churn.x,.13+.06*storm+.18*churn.y));
    q.zw*=1.-.26*dt;
    // Take over the froth of the near sheet before it leaves it. No synthetic
    // extension along the current heading.
    float2 near=onSheet(pos,p);
    float radius=max(abs(near.x),abs(near.y));
    if(radius<95.)q.xy=max(q.xy,(1.-smoothstep(88.,95.,radius))*float2(sampleTrail(surface,near).zw));
    // A ship too far off for the near sheet whitens this one herself.
    for(int j=0;j<int(g[0].moved.w);j++){
        float2 away=pos-seen86At(g[j].place.xy,g),there=onSheet(pos-away,p);
        float size=g[j].ship.z,out=smoothstep(80.,90.,max(abs(there.x),abs(there.y)));
        if(out<=0.||g[j].ship.w<=0.||dot(away,away)>900.*size*size)continue;
        float2 along=seen86At(g[j].place.zw,g);Keel hull=KEEL_OF(uint(g[j].tune.x),j);
        float x=dot(away,along)/size,z=abs(dot(away,float2(-along.y,along.x)))/size;
        float way=saturate(length(g[j].ship.xy)/(size*13.)),astern=sternWater(hull)-x,beam=halfBeam(2.,hull);
        float road=exp(-.10*(astern-2.)*(astern-2.))*exp(-.8*z*z/(beam*beam));
        float side=z-halfBeam(clamp(x,-10.f,14.f),hull)-.6;
        float bank=exp(-.7*side*side)*smoothstep(-15.,-11.,x)*(1.-smoothstep(12.,16.,x));
        q.xy=max(q.xy,out*way*g[j].ship.w*float2(.80*road+.42*bank,.85*road+.35*bank));
    }
    if(max(q.x,q.y)<.001)q=0.;
    dest.write(half4(q),gid);
}
inline float2 farFroth74(float2 uv,constant Params& p,texture2d<half> old){
    float2 cell=oceanAxis74(uv,p)*.5+p.far74.xy;
    float bound=max(abs(cell.x),abs(cell.y));
    if(bound>=190.)return 0.;
    return float2(old.sample(lin,.5+cell/384.,level(0)).xy)*(1.-smoothstep(110.,187.,bound));
}
