// Host side of the burning ships. Runs once per picture, only while something
// burns, and never writes anything that the battle reads back.
struct Fire85 {simd_float4 origin,axis,wind,frame,slip;};
struct Blaze85 {
 Tex vel,gas,press,coarse;Buf seats;                              // 每条船只留要带到下一拍的这几样
 Fire85 g{};simd_float3 seat{};float rest=99,y=0,cell=0,owed=0;bool live=false;
} blaze85[seats97];
// 一拍里算完就没用的草稿，全场共用，不各留一份。一套不到一兆，同时推几团火就备几套
struct Spare85{Tex vel,gas,press,div,block;} spare85[6];
bool anyFire97()const{for(auto &b:blaze85)if(b.live)return true;return false;}
CS seatsPS85,burnPS85,swellPS85,settlePS85,releasePS85,blockPS85,sparsePS85;PS firePS85;
static constexpr MTLSize cells85={48,24,24};      // 着色器里也有一份（fire85.metal.inc）
void prepareFire85(){
 seatsPS85=compute(@"seats85K");burnPS85=compute(@"burn85");swellPS85=compute(@"swell85");
 settlePS85=compute(@"settle85");releasePS85=compute(@"release85");blockPS85=compute(@"block85");sparsePS85=compute(@"sparse85");
 firePS85=joiner84(@"fireF85",0);
}
// The air round one ship, from her first flame to the last.
void air109(Blaze85 &b){
   auto box=[&](MTLPixelFormat f,int k=1){return make(cells85.width/k,cells85.height/k,f,1,cells85.depth/k);};
   b.vel=box(MTLPixelFormatRGBA16Float);b.gas=box(MTLPixelFormatRGBA16Float);b.press=box(MTLPixelFormatR16Float);b.coarse=box(MTLPixelFormatR16Float,2);
   b.seats=[dev newBufferWithLength:36*48 options:MTLResourceStorageModePrivate];
}
void draft85(Spare85 &s){
   if(s.vel)return;auto box=[&](MTLPixelFormat f,int k=1){return make(cells85.width/k,cells85.height/k,f,1,cells85.depth/k);};
   for(__strong Tex *t:{&s.vel,&s.gas})*t=box(MTLPixelFormatRGBA16Float);s.press=box(MTLPixelFormatR16Float);s.div=box(MTLPixelFormatRG16Float);s.block=box(MTLPixelFormatR16Float,2);
}
// Whether a ship's flames are out of the picture, or too small in it to tell.
bool afar110(int k){MTLScissorRect box;return blaze85[k].live&&(tiny110(k)||!box85(k,1920,1080,1,box));}
void stepFire85(Cmd cb,float dt){
 using namespace Duel;
 auto &g=*fight;
 int due108[seats97],burning=0;
 // Near ships first. The far ones then fill the pictures those leave free.
 bool far110[seats97];int near110=0,order[seats97];
 for(int k=0;k<g.n;k++)near110+=!(far110[k]=afar110(k));
 for(int k=0,a=0,b=near110;k<g.n;k++)order[far110[k]?b++:a++]=k;
 // As many a picture as keeps them all going, and no more unless one is late.
 int lit110=0;for(int k=0;k<g.n;k++)if(blaze85[k].live)lit110+=far110[k]?1:2;
 const int share110=(lit110+3)/4;
 // 一张最多算几团火，欠得久的先算。画得慢的时候每团都到点，不封顶就每张全算，越慢越重
 const int most120=clamp(share110,2,6);bool turn120[seats97]{};{int due[seats97],n=0;
   for(int k=0;k<g.n;k++)if(blaze85[k].live)due[n++]=k;
   std::sort(due,due+n,[&](int a,int b){return blaze85[a].owed>blaze85[b].owed||(blaze85[a].owed==blaze85[b].owed&&a<b);});
   for(int i=0;i<n&&i<most120;i++)turn120[due[i]]=true;}
 for(int i=0;i<g.n;i++){const int k=order[i];
   auto &f=blaze85[k];auto &a=g.b[k];auto &v=view97(k);
   bool fuel=v.draft53.w>.018f;
   f.rest=fuel?0:f.rest+dt;
   if(f.rest>2.6f){if(f.live)f={};continue;}
   if(dt<=0)continue;
   bool fresh=!f.live;
   if(fresh){if(burning==6)continue;air109(f);f.live=true;}        // 草稿只备六套，挤不下的下一张再点着
   // A hull that comes apart needs a longer box than one that burns whole.
   bool apart=v.fracture52.y>0;
   f.cell=fresh?.80f:f.cell+((apart?1.20f:.80f)-f.cell)*(1-expf(-dt*1.6f));
   float h=f.cell*a.scale,deck=g.place51(k,{0,g.ship(k).deck,0}).y-2.4f*a.scale;
   deck=max(deck,-.8f);
   float was=f.y;f.y=fresh?deck:f.y+(deck-f.y)*(1-expf(-dt*5.f));
   V fwd=a.f(),side={-fwd.y,fwd.x};
   // The flames lean downwind, so that is where the spare room belongs.
   float lean=clamp(dot((p.windSea.xy-p.windSea.zw)*.36f-a.vel,fwd)*.35f,-2.f,2.f)*a.scale;
   P mid=lift(a.at+fwd*lean,f.y)-lift(fwd*(24*h)+side*(12*h),0);
   V air=(p.windSea.xy-p.windSea.zw)*.36f-a.vel;
   f.g.origin={mid.x,mid.y,mid.z,h};
   // The box rides with the hull every picture. The air in it moves thirty
   // times a second; the grain laid over it moves with every picture.
   f.owed=fresh?dt:f.owed+dt;
   bool due=fresh||burning<6&&turn120[k]&&f.owed>(!far110[k]?.028f:burning<share110?.021f:.030f);
   float step=min(f.owed,1.f/30);if(due)f.owed=0;
   f.g.axis={fwd.x,fwd.y,step,g.clock};
   f.g.wind={dot(air,fwd),fresh?0.f:-(f.y-was)/dt,dot(air,side),fresh?1.f:0.f};
   f.g.frame={track.x,track.y,a.scale,0};
   if(!due)continue;
   // The box may have grown or slid along the hull since the air last moved.
   // Tell the flow where each cell was, or the fire would be dragged along.
   simd_float3 seat={lean-24*h,-12*h,h};
   if(fresh)f.seat=seat;
   f.g.slip={h/f.seat.z,(seat.x-f.seat.x)/f.seat.z,(seat.y-f.seat.y)/f.seat.z,0};f.seat=seat;
   due108[burning++]=k;
 }
 if(!burning){if(!anyFire97())for(auto &s:spare85)s={};return;}
 for(int i=0;i<burning;i++)draft85(spare85[i]);
 // All fires together: a step is given out for every one at once, and only the next step waits.
 auto e=[cb computeCommandEncoderWithDispatchType:MTLDispatchTypeConcurrent];
 auto run=[&](CS s,int k85=1){[e setComputePipelineState:s];[e dispatchThreads:MTLSizeMake(cells85.width/k85,cells85.height/k85,cells85.depth/k85) threadsPerThreadgroup:MTLSizeMake(8,8,4)];};
 auto bind=[&](std::initializer_list<Tex> l){int i=0;for(Tex t:l)[e setTexture:t atIndex:i++];};
 auto settle=[&]{[e memoryBarrierWithScope:MTLBarrierScopeBuffers|MTLBarrierScopeTextures];};
 auto each=[&](auto step){for(int i=0;i<burning;i++)step(blaze85[due108[i]],spare85[i],due108[i]);settle();};
 each([&](Blaze85 &f,Spare85 &s,int k){
   [e setBytes:&p length:sizeof(p) atIndex:0];[e setBytes:&view97(k) length:sizeof(Params) atIndex:1];[e setBuffer:body97(k) offset:0 atIndex:2];
   [e setBytes:&f.g length:sizeof(f.g) atIndex:3];[e setBuffer:f.seats offset:0 atIndex:4];
   bind({dis,seen86});[e setComputePipelineState:seatsPS85];
   [e setThreadgroupMemoryLength:36*48 atIndex:0];
   [e dispatchThreads:MTLSizeMake(36,1,1) threadsPerThreadgroup:MTLSizeMake(36,1,1)];
 });
 [e setBytes:&p length:sizeof(p) atIndex:2];
 each([&](Blaze85 &f,Spare85 &s,int k){
   [e setBytes:&f.g length:sizeof(f.g) atIndex:0];[e setBuffer:f.seats offset:0 atIndex:1];[e setBytes:&view97(k) length:sizeof(Params) atIndex:3];[e setBuffer:body97(k) offset:0 atIndex:4];
   bind({f.vel,f.gas,s.vel,s.gas,volume});run(burnPS85);
 });
 each([&](Blaze85 &f,Spare85 &s,int){[e setBytes:&f.g length:sizeof(f.g) atIndex:0];bind({s.vel,s.gas,s.div});run(swellPS85);});
 // No stale pressure from an earlier fire.
 each([&](Blaze85 &f,Spare85 &s,int){if(f.g.wind.w>.5f){bind({s.div,s.div,f.press});run(settlePS85);}});
 // 压力接着上一回的往下算，两遍就够：放大三倍看，火占多大、跳得多快都和八遍一样。要双数，最后一遍得落回自己那份
 for(int i=0;i<2;i++)each([&](Blaze85 &f,Spare85 &s,int){bind({i&1?s.press:f.press,s.div,i&1?f.press:s.press});run(settlePS85);});
 each([&](Blaze85 &f,Spare85 &s,int){[e setBytes:&f.g length:sizeof(f.g) atIndex:0];bind({s.vel,s.gas,f.press,f.vel});run(releasePS85);std::swap(f.gas,s.gas);});      // 风算回自己那份，火和草稿对换
 each([&](Blaze85 &f,Spare85 &s,int){bind({f.vel,f.gas,s.block});run(blockPS85,2);});
 each([&](Blaze85 &f,Spare85 &s,int){bind({s.block,f.coarse});run(sparsePS85,2);});
 [e endEncoding];
}
// The part of a w by h picture that a burning ship's box covers.
bool box85(int k,int w,int h,double mag,MTLScissorRect& out){
 using namespace Duel;
 auto &f=blaze85[k];if(!f.live)return false;
 float x0=1,x1=0,y0=1,y1=0;bool all=mag!=1.;
 V fwd=f.g.axis.xy,side={-fwd.y,fwd.x};
 for(int i=0;i<8&&!all;i++){
   float c=f.g.origin.w;
   V at=f.g.origin.xz+fwd*(i&1?48*c:0)+side*(i&2?24*c:0);
   V xz=p.focus+(at-track)*p.scale;float y=(f.g.origin.y+(i&4?24*c:0))*p.scale-p.eye;
   if(xz.y<10.f){all=true;break;}
   const auto glass=onGlass(xz,y);float u=glass.x,q=glass.y;
   x0=min(x0,u);x1=max(x1,u);y0=min(y0,q);y1=max(y1,q);
 }
 if(all){x0=y0=0;x1=y1=1;}
 if(x1<=0||y1<=0||x0>=1||y0>=1)return false;
 int L=clamp(int(x0*w)-2,0,w-1),t=clamp(int(y0*h)-2,0,h-1),R=clamp(int(x1*w)+3,L+1,w),B=clamp(int(y1*h)+3,t+1,h);
 out={NSUInteger(L),NSUInteger(t),NSUInteger(R-L),NSUInteger(B-t)};return true;
}
// 所有烧着的船合起来占的那一块。合成一个框一次盖上去，不然叠着的地方会盖两遍
bool boxes85(int w,int h,double mag,MTLScissorRect &a){
 bool any=false;MTLScissorRect b;
 for(int k=0;k<fight->n;k++){
   if(!box85(k,w,h,mag,b))continue;
   if(!any){any=true;a=b;continue;}
   NSUInteger R=max(a.x+a.width,b.x+b.width),B=max(a.y+a.height,b.y+b.height);
   a.x=min(a.x,b.x);a.y=min(a.y,b.y);a.width=R-a.x;a.height=B-a.y;
 }
 return any;
}
// Marches the flames over the smoke in its small picture, far ship first.
void glow85(id<MTLRenderCommandEncoder> r,const Haze84 &haze,int w,int h,int step,double mag){
 using namespace Duel;
 [r setRenderPipelineState:firePS85];
 [r setFragmentBytes:&p length:sizeof(p) atIndex:1];[r setFragmentBytes:&haze length:sizeof(haze) atIndex:2];
 [r setFragmentTexture:depth84 atIndex:0];[r setFragmentTexture:volume atIndex:4];[r setFragmentTexture:smoke84 atIndex:5];[r setFragmentTexture:light atIndex:6];
 int order[seats97],all=fight->n;for(int k=0;k<all;k++)order[k]=k;
 std::stable_sort(order,order+all,[&](int a,int b){return fight->b[a].at.y>fight->b[b].at.y;});
 for(int i=0;i<all;i++){const int k=order[i];
   auto &f=blaze85[k];f.g.frame.w=step;MTLScissorRect box;
   if(!box85(k,w,h,mag,box))continue;
   [r setScissorRect:box];
   [r setFragmentBytes:&f.g length:sizeof(f.g) atIndex:0];
   [r setFragmentTexture:f.vel atIndex:1];[r setFragmentTexture:f.gas atIndex:2];[r setFragmentTexture:f.coarse atIndex:3];
   [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
 }
}
