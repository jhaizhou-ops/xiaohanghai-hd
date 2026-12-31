struct VolleyItem50 {simd_float4 at,shape,color,uv;};
PS volleyPS;
Buf volleyBuffers[4];Cmd volleyCommands[4];
unsigned volleyCursor=0;
static constexpr int items97=6400;
void prepVolley50(){
 if(!duel)return;
 volleyPS=render(@"volleyV50",@"volleyF50");
 for(auto &buf:volleyBuffers)buf=[dev newBufferWithLength:sizeof(VolleyItem50)*items97 options:MTLResourceStorageModeShared];
}
void drawVolley50(id<MTLRenderCommandEncoder> r,Cmd cb){
 using namespace Duel;
 auto &g=*fight;
 unsigned slot=volleyCursor++%4;
 auto &buffer=volleyBuffers[slot];
 if(volleyCommands[slot]&&volleyCommands[slot].status<MTLCommandBufferStatusCompleted)
    buffer=[dev newBufferWithLength:buffer.length options:MTLResourceStorageModeShared];
 volleyCommands[slot]=cb;
 VolleyItem50 *list=(VolleyItem50*)buffer.contents;
 int n=0;
 auto push=[&](P at,int k,float w,float h,float angle,Q color,Q uv=Q{}){
    if(n<items97)list[n++]={{at.x,at.y,at.z,float(k)},{w,h,cosf(angle),sinf(angle)},color,uv};
 };
 auto view=[&](P pos){
    V xy=p.focus+(pos.xz-track)*p.scale;
    return lift(xy,pos.y*p.scale-p.eye);
 };
 auto direction=[&](P pos,P v){
    return atan2f(-v.y+v.z*pos.y/pos.z,v.x-v.z*pos.x/pos.z);
 };
 float s=p.scale;
 for(int i=0;i<g.live;++i){
    auto &a=g.particles[i];
    P pos=view(a.pos);
    if(pos.z<11.f)continue;
    float age=a.age/a.span,z=a.size*s,alpha=1.f-age;
    Q uv={age,a.seed,0,0};
    switch(a.kind){
    case Steam:{
       float radius=z*(.23f+1.15f*sqrtf(age));
       Q shade={.84f,.95f,1,.66f*alpha*(.62f+.38f*alpha)};
       if(shade.w<.013f)continue;
       shade.xyz*=1.f-.23f*p.overcast;
       push(pos,Steam,radius,radius*.86f,(a.seed-.5f)*.84f,shade,uv);
       break;}
    case SailScrap54:{
       float turn=6.28f*a.seed+a.age*(4.2f+5.6f*a.seed);
       float width=z*(.12f+.52f*fabsf(sinf(turn*1.37f)));
       push(pos,SailScrap54,z,width,turn,Q{.22f,.125f,.051f,1.f-Duel::ease51(.67f,1,age)},uv);
       break;}
    case Plank:case Chip:{
       // The long axis spins in world space until the wood lands.
       float yaw=a.seed*29.f+(a.kind==Chip?a.age*(4.f+5*a.seed):.22f*a.age);
       float pitch=a.kind==Chip?a.age*7.2f:0.f;
       push(pos,a.kind,z*(.89f+.85f*a.seed),z*.296f,yaw,Q{.30f+.17f*a.seed,.194f+.126f*a.seed,.107f,1.f-Duel::ease51(.67f,1,age)},Q{pitch,a.seed,0,0});
       break;}
    case Glow:push(pos,Glow,z,z*.78f,0,Q{1,.4f,.09f,.44f*alpha*alpha},uv);break;
    case Jet:push(pos,Jet,z*(1.21f+age*.67f),z*(.52f+age*.42f),direction(pos,a.v),Q{1,.82f,.31f,sqrtf(alpha)},uv);break;
    case Flash:push(pos,Flash,z*(.66f+.61f*age),z*(.75f+.54f*age),a.seed*4.f,Q{1,.82f,.4f,1-age*age},uv);break;
    case Flame:{
       float tilt=clamp(a.v.x-a.v.z*pos.x/pos.z,-12.f,12.f)*.053f;
       push(pos,Flame,z,z*(1.24f+a.seed*.42f),tilt+.33f*(a.seed-.5f),Q{1,.52f,.13f,sqrtf(alpha)},uv);
       break;}
    case Ember:{
       float streak=min(5.6f,1.4f+.21f*simd_length(a.v));
       push(pos,Ember,z*streak,z,direction(pos,a.v),Q{1,.8f,.38f,alpha},uv);
       break;}
    case Gore:push(pos,Water,z*(.8f+.05f*simd_length(a.v)),z*(.5f+.3f*a.seed),direction(pos,a.v),Q{.36f,.085f,.075f,.85f*sqrtf(alpha)},uv);break;
    case Water:{
       // The small splashes from spars and scattered chips share the
       // same camera as the main jet. Do not draw a second spray of rods.
       // Torn water: drawn out while it flies, a soft clot as it falls apart.
       // Big clots shred into mist at once, so no drop reads as a flat petal.
       float big=min(1.f,.42f/max(.05f,a.size));
       float radius=z*(.50f+.72f*age)*(.55f+.45f*big),pull=min(1.f,.055f*simd_length(a.v))*(1.f-.6f*age);
       push(pos,Steam,radius*(1.f+1.1f*pull),radius*(1.f-.30f*pull),direction(pos,a.v),Q{.80f,.92f,.98f,.60f*alpha*(.35f+.65f*big)},uv);
       // Heavy drops outrun the clot and draw short bright threads.
       if(a.seed>.35f)push(pos,Water,z*(.34f+.030f*simd_length(a.v)),z*(.10f+.10f*a.seed),direction(pos,a.v),Q{.86f,.95f,1.f,.95f*sqrtf(alpha)},uv);
       break;}
    default:{
       float w=z*4.3f;
       Q color=a.kind==Ember?Q{1,.75f,.24f,1}:a.kind==Wood?Q{.34f,.183f,.076f,1}:Q{.78f,.923f,1,.91f};
       color.w*=sqrtf(alpha);
       push(pos,a.kind,w,z,direction(pos,a.v)+(a.kind==Wood?age*7:0),color,uv);
       break;}
    }
 }
 // The nozzle begins at the moving ring, even during recoil. Each gun
 // keeps its own timestamp, including the other side of the same station.
 for(int k=0;k<g.n;k++)for(int i=0;i<60;i++){
    float when=g.stampC[k][i],age=g.clock-when;
    if(when<=0||age<0||age>.124f)continue;
    int slot=60*k+i;
    float size=view97(k).scale;
    float life=age/.124f;
    float length=min(age*49.f+.012f,2.24f+age*5.f)*(1.-.57f*Duel::ease51(.055f,.124f,age));
    for(int layer=0;layer<2;layer++){
       push(P{0,0,12},16+layer,size*length,size,0,Q{1,1,1,1},Q{life,float(slot),float(layer),float((i*17)%23)*.181f});
    }
 }
 std::stable_sort(list,list+n,[](auto &a,auto &b){return a.at.z>b.at.z;});
 for(int i=0;i<g.count;++i){
    auto &shot=g.balls[i];auto pos=view(shot.pos);
    float radius=(g.side[shot.from]?.067f:.076f)*s;
    // Streak over one exposure, then the thin wake of disturbed air.
    for(int pass=0;pass<2;pass++){
       float past=min(pass?.026f:.115f,shot.life);
       if(past<.002f)continue;
       P back=view(shot.pos-shot.vel*past);
       if(pos.z<11.f||back.z<11.f)continue;
       P mid=.5f*(pos+back);
       float dx=(pos.x/pos.z-back.x/back.z)*mid.z,dy=(pos.y/pos.z-back.y/back.z)*mid.z;
       float half_=.62f*hypotf(dx,dy)+radius,ink=.93f-.30f*p.overcast;
       push(mid,8,half_,radius*(pass?1.25f:1.9f),atan2f(-dy,dx),
            pass?Q{.075f,.066f,.060f,.80f}:Q{ink,ink,ink,.21f},Q{0,.5f,0,0});
    }
    push(pos,9,radius,radius,0,Q{.082f,.069f,.062f,1});
 }
 if(!n)return;
 [r setRenderPipelineState:volleyPS];[r setDepthStencilState:zread];
 [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:buffer offset:0 atIndex:1];
 [r setVertexBuffer:crowns offset:0 atIndex:2];
 [r setVertexTexture:dis atIndex:0];
 [r setFragmentTexture:noise atIndex:1];
 [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:n];
}
