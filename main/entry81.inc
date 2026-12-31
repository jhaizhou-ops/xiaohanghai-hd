// Only the combat renderer owns this buffer. The first records belong to
// projectiles, twelve for every ship to loose timber. Whatever is still part of a ship cuts the
// water in touch88.
CS entryStep81,packPS81; PS entryDraw81; Buf entryPool81,packed81;
static constexpr int capacity81=Duel::Fight::rounds81+12*seats97;
void prepareEntry81(){
 packPS81=compute(@"packEntries81");
 packed81=[dev newBufferWithLength:32+capacity81*4 options:MTLResourceStorageModePrivate];
 entryStep81=compute(@"waterEntry81");
 entryDraw81=render(@"impactV81",@"impactF81");
 for(auto &f:feed97)f=[dev newBufferWithLength:sizeof(Feed97) options:MTLResourceStorageModeShared];
 entryPool81=[dev newBufferWithLength:capacity81*64 options:MTLResourceStorageModePrivate];
}
#include "sounding82.inc"
#include "sink85.inc"
#include "touch88.inc"
#include "surf86.inc"
// Runs after stepSink85 has listed who is going down.
void bindTears81(id<MTLComputeCommandEncoder> e){
 using namespace Duel;
 auto& g=*fight;auto &feed=page();
 // Muzzle blast flattens the water outside each open port.
 int n=0;
 for(auto &e:g.press84){
    float age=g.clock-e.born;
    if(age<0||age>1.1f||e.power<=0||n==guns97)continue;
    feed.guns[2+n++]={e.at.x-track.x,e.at.y-track.y,age,e.power};
 }
 for(int i=0;i<fated97;i++){
   auto &fate=feed.fates[i];const int k=int(fate.size.y);
   Q gaps[30]{};
   sound82(k,gaps);
   auto& w=g.wreck[k];
   auto f=w.fracture(g.gone[k]);
   for(int i=0;i<2;i++){
      float dir=i?1.f:-1.f;
      if(!failed52(f,dir))continue;
      float t=separation52(f,dir);
      if(t<=0)continue;
      float x=station52(f,dir);
      auto a=g.place51(k,P{x,1.3f,0});
      auto b=g.place51(k,P{x+.18f*dir,1.3f,0});
      auto center=.5f*(a+b);
      V rel=center.xz-track;
      float wet=1-ease51(2.5f,6.5f,fabsf(center.y)/g.b[k].scale);
      gaps[i]={rel.x,rel.y,wet*ease51(0,.55f,t),g.b[k].scale};
   }
   static_assert(offsetof(Fate97,ends)-offsetof(Fate97,joint)==23*16);
   memcpy(fate.joint,gaps,23*16);
 }
 // Everything a fight whitens lies inside one box; the rest of the sea need not ask.
 simd_float2 lo={1e9f,1e9f},hi=-lo;
 auto reach=[&](simd_float2 at,float r){lo=simd_min(lo,at-r);hi=simd_max(hi,at+r);};
 for(int i=0;i<n;i++)reach(feed.guns[2+i].xy,11.5f);
 for(int k=0;k<=count;k++){
   if(auto &v=p.ventWake54[k];v.z>0&&v.w>=.025f&&v.w<=1.58f)reach(v.xy,20);
   if(auto &v=p.impactWake53[k];v.z>0&&v.w<=1.32f)reach(v.xy,14);
 }
 auto basin=[&](const Pool85 &b){reach(swing116(b.corner.xy+.5f*b.corner.z*simd_float2{poolX85,poolZ85},lean116),.5f*b.corner.z*poolX85);};
 if(p.beast[0].w>0)reach(p.beast[0].xy,max(24.f,.8f*p.beast[0].z));
 for(int k=0;k<g.n;k++)if(cuts88[k].at.fate.z>0)basin(cuts88[k].at);
 for(int i=0;i<fated97;i++){
   const auto &f=feed.fates[i];reach(f.ship.xy,45*f.size.x);
   if(f.box.z>0)reach(f.box.xy,f.box.w+4);
 }
 feed.guns[0]={float(n),0,0,0};feed.guns[1]={lo.x,lo.y,hi.x,hi.y};
}
void updateEntry81(id<MTLComputeCommandEncoder> e){
 using namespace Duel;
 auto& g=*fight;
 auto &feed=page();
 static_assert(sizeof(feed.shots)==sizeof(g.shots81));
 memcpy(feed.shots,g.shots81,sizeof(feed.shots));memset(feed.edges,0,sizeof(feed.edges));
 for(int k=0;k<g.n;k++)for(unsigned j=0;j<wrecks97[k].made;j++){
    auto& b=wrecks97[k].pieces[j];
    feed.edges[12*k+j]={{b.at.x,b.height,b.at.y,b.age},{b.velocity.x,b.vertical,b.velocity.y,b.wet>0?-b.size:b.size}};
 }
 static_assert(sizeof(feed.edges[0])==32,"entry stride");
 [e setComputePipelineState:entryStep81];
 [e setBytes:&p length:sizeof(p) atIndex:0];
 [e setBuffer:feed97[page97%16] offset:offsetof(Feed97,shots) atIndex:1];
 [e setBuffer:feed97[page97%16] offset:offsetof(Feed97,edges) atIndex:3];
 [e setBuffer:entryPool81 offset:0 atIndex:4];
 [e setTexture:dis atIndex:0];[e setTexture:seen86 atIndex:1];
 [e dispatchThreads:MTLSizeMake(capacity81,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
}
void packEntry81(id<MTLComputeCommandEncoder> e){
 [e setComputePipelineState:packPS81];
 [e setBytes:&p length:sizeof(p) atIndex:0];
 [e setBuffer:entryPool81 offset:0 atIndex:1];
 [e setBuffer:packed81 offset:0 atIndex:2];
 unsigned group=packPS81.threadExecutionWidth;
 [e dispatchThreads:MTLSizeMake(group,1,1) threadsPerThreadgroup:MTLSizeMake(group,1,1)];
}
void drawEntry81(id<MTLRenderCommandEncoder> r){
 [r setDepthStencilState:zread];[r setRenderPipelineState:entryDraw81];
 [r setVertexBytes:&p length:sizeof(p) atIndex:0];
 [r setVertexBuffer:entryPool81 offset:0 atIndex:1];
 [r setVertexBuffer:packed81 offset:32 atIndex:2];
 [r setVertexTexture:dis atIndex:0];[r setVertexTexture:seen86 atIndex:1];
 [r setVertexTexture:light atIndex:2];[r setFragmentTexture:noise atIndex:0];
 // Two surface bands and three folds of a lifted crown. The strips close at spoke 24.
 [r setVertexBytes:wrecks97[0].rebound length:sizeof(wrecks97[0].rebound) atIndex:3];
 [r drawPrimitives:MTLPrimitiveTypeTriangleStrip indirectBuffer:packed81 indirectBufferOffset:0];
 [r drawPrimitives:MTLPrimitiveTypeTriangleStrip indirectBuffer:packed81 indirectBufferOffset:16];
 for(int k=0;k<fight->n;k++){
   auto &w=wrecks97[k];if(!w.rising||!fight->sinking(k))continue;
   auto &b=fight->b[k];w.rebound[7]={cosf(b.yaw),sinf(b.yaw),b.scale,0};
   [r setVertexBytes:w.rebound length:sizeof(w.rebound) atIndex:3];
   [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:54 vertexCount:4 instanceCount:w.rising*48];
 }
}
