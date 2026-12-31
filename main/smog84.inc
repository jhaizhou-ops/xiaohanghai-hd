// Host side of the battle smoke and of the single-sample effects pass.
// The ships and the sea keep their multisampled target. Everything soft
// is joined afterwards on the resolved picture, against resolved depth.
struct Lump84 {simd_float4 at,mix;};
struct Haze84 {
 simd_float4 origin,extent,drift,shape;
 simd_float4 lane;
 simd_float4 lay,turn;
 simd_uint4 cells;
 simd_float4 lamp[32];
};
static constexpr int gridX84=160,gridY84=36,gridZ84=144;
CS scatterPS84,gatherPS84,illumePS84,sparsePS108;
PS marchPS84,joinPS84;
Buf bank84,lumps84[4];Cmd lumpUse84[4];unsigned lumpCursor84=0;
Tex smoke84,lit84,sparse84,low84,range84;
std::vector<Tex> depths84;
Haze84 air84{};
float spread116=0,leant116=0;int lumps116=0;                         // 烟格子上回几时撒的；撒了几团
simd_float3 swept84{};Duel::V slick84{};
Tex depthFor84(int w,int h){
 for(Tex t:depths84)if(int(t.width)==w&&int(t.height)==h)return t;
 auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float width:w height:h mipmapped:NO];
 d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
 depths84.push_back([dev newTextureWithDescriptor:d]);
 return depths84.back();
}
// Lays a small picture over the scene (into is -1), or fills one of the two
// small one, colour in 0 and depth in 1: smoke (1), then flames blended over it (0).
PS joiner84(NSString *fs,int into=-1){
 NSError *err=nil;auto d=[MTLRenderPipelineDescriptor new];
 d.vertexFunction=made108(lib,@"marchV84");d.fragmentFunction=made108(lib,fs);
 if(into>=0)for(int i=0;i<2;i++){
   auto c=d.colorAttachments[i];c.pixelFormat=i&1?MTLPixelFormatR32Float:MTLPixelFormatRGBA16Float;
   if(!into&&i)c.writeMask=MTLColorWriteMaskNone;      // 远近照烟那道记的
 }
 if(into<=0){
   auto c=d.colorAttachments[0];if(into)c.pixelFormat=MTLPixelFormatBGRA8Unorm;
   c.blendingEnabled=YES;
   c.sourceRGBBlendFactor=MTLBlendFactorOne;c.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
   c.sourceAlphaBlendFactor=into?MTLBlendFactorZero:MTLBlendFactorOne;c.destinationAlphaBlendFactor=into?MTLBlendFactorOne:MTLBlendFactorOneMinusSourceAlpha;
 }
 auto s=[dev newRenderPipelineStateWithDescriptor:d error:&err];
 if(!s){NSLog(@"%@ %@",fs,err);abort();}return s;
}
void prepareSmog84(){
 scatterPS84=compute(@"scatter84");gatherPS84=compute(@"gather84");illumePS84=compute(@"illume84");sparsePS108=compute(@"sparse108");
 marchPS84=joiner84(@"marchF84",1);joinPS84=joiner84(@"joinF84");
 for(auto &b:lumps84)b=[dev newBufferWithLength:sizeof(Lump84)*Duel::Fight::puffLimit84 options:MTLResourceStorageModeShared];
}
// 烟的格子：每一格都从烟团重新撒一遍，格子里不留东西，随时可以放掉再要。
// 只开烟用得着的那么大，烟漫开了再换大的，封顶 160×36×144：白刃战的背景只用到四分之一，一上来就开满是白占
simd_uint3 room122{};
bool roomSmog84(simd_uint3 want){
 const simd_uint3 top={gridX84,gridY84,gridZ84},step={32,16,32};
 if(bank84&&simd_all(want<=room122))return false;
 if(!bank84)room122={};
 want=simd_min(top,(simd_max(want,room122)+step-1)/step*step);room122=want;
 const int x=want.x,y=want.y,z=want.z;air84.cells.w=want.x|want.y<<10|want.z<<20;
 bank84=[dev newBufferWithLength:size_t(x)*y*z*8 options:MTLResourceStorageModePrivate];
 smoke84=make(x,y,MTLPixelFormatRGBA16Float,1,z);
 lit84=make(x/2,y/2,MTLPixelFormatRGBA16Float,1,z/2);
 sparse84=make(x/4,y/4,MTLPixelFormatR16Float,1,z/4);
 auto cb=[queue commandBuffer];auto bl=[cb blitCommandEncoder];
 [bl fillBuffer:bank84 range:NSMakeRange(0,bank84.length) value:0];[bl endEncoding];[cb commit];
 return true;
}
// Fit the grid to the live smoke. An empty sky costs nothing at all.
bool gatherSmog84(Cmd cb){
 using namespace Duel;
 auto &g=*fight;auto &a=air84;
 const bool before116=a.shape.w>0;a.shape.w=0;
 V air=p.windSea.xy-p.windSea.zw;
 const V still=swing116(air,-lean116);swept84+=lift(still*.36f,.55f)*(.82f*span85);slick84+=still*(.94f*.82f*span85);a.lane.zw=slick84;
 // 烟团飘得慢，两回重撒之间隔够二十分之一秒（每秒 60 张时三张一撒），上头的花纹照样每张都走。原来画得慢就张张都撒、炮口一闪也撒，正好越卡越卡
 if(before116&&g.clock-spread116>=0&&g.clock-spread116<.045f&&smoke84&&g.haze84){a.shape.w=float(lumps116);a.drift.x=swept84.x;a.drift.y=swept84.y;a.drift.z=swept84.z;a.extent.w=g.clock;
   // 格子还是上回撒的，镜头这一拍又转了：看的时候转回撒的那一刻去查，不然转镜头时烟隔张落后船一步，来回跳
   const float by=leant116-lean116;const V put=a.lay.zw-swing116(off116,by);a.turn={cosf(by),sinf(by),put.x,put.y};return true;}
 spread116=g.clock;leant116=lean116;a.lay={cosf(lean116),sinf(lean116),off116.x,off116.y};a.turn={1,0,0,0};a.lane.xy=simd_normalize(air+V{1e-3f,0});
 // 最大的烟团半径 6.3，一格 1.81 正好让每团都装进八格见方的模子。再细也看不出：烟边的丝缕是画的时候拿花纹剔出来的
 const float cell=1.81f;
 P lo={1e6f,1e6f,1e6f},hi=-lo;
 unsigned slot=lumpCursor84++%4;
 if(lumpUse84[slot]&&lumpUse84[slot].status<MTLCommandBufferStatusCompleted)
   lumps84[slot]=[dev newBufferWithLength:lumps84[slot].length options:MTLResourceStorageModeShared];
 lumpUse84[slot]=cb;
 auto list=(Lump84*)lumps84[slot].contents;int n=0;
 for(int i=0;i<g.haze84;i++){
   auto &e=g.puffs84[i];
   float r=min(6.3f,Fight::radius84(e)),m=Fight::body84(e);
   if(m<.012f)continue;
   list[n++]={{e.pos.x,e.pos.y,e.pos.z,r},{m,e.seed,float(e.kind),e.age/e.span}};
   lo=simd_min(lo,e.pos-r);hi=simd_max(hi,e.pos+r);
 }
 if(!n){if(!bank84&&anyFire97())roomSmog84({8,8,8});return false;}             // 光有火也要一小块垫着；多半两样都没有
 // Leave room down-sun so the shadow of a low bank lands on the sea.
 lo.y=-1.8f;lo.xz-=2.f*cell;hi+=2.f*cell;
 P full={gridX84*cell,gridY84*cell,gridZ84*cell},mid=lift(.5f*(g.b[0].at+g.b[g.foe[0]].at),0);
 for(int c:{0,2})if(hi[c]-lo[c]>full[c]){
   float low=lo[c],top=hi[c];
   lo[c]=max(lo[c],min(mid[c]-.5f*full[c],hi[c]-full[c]));hi[c]=lo[c]+full[c];
   // Only a side that really cuts the trail thins it, well before the wall.
   for(int i=0;i<n;i++){
     auto &e=list[i];float at=e.at[c],r=e.at.w;
     if(low<lo[c]-.1f)e.mix.x*=Duel::ease51(0.f,22.f,at-r-lo[c]);
     if(top>hi[c]+.1f)e.mix.x*=Duel::ease51(0.f,22.f,hi[c]-r-at);
   }
 }
 P corner={floorf(lo.x/(2*cell))*2*cell,lo.y,floorf(lo.z/(2*cell))*2*cell};
 auto cells=[&](float a,float b,int cap){return unsigned(clamp(2*int(ceilf((b-a)/(2*cell))),8,cap));};
 a.cells={cells(corner.x,hi.x,gridX84),cells(corner.y,hi.y,gridY84),cells(corner.z,hi.z,gridZ84),a.cells.w};
 if(roomSmog84(a.cells.xyz)&&getenv("ROOM122"))fprintf(stderr,"ROOM122 船%d 开到 %u %u %u，%.1f MB\n",g.n,room122.x,room122.y,room122.z,room122.x*room122.y*room122.z*17.27/1048576);
 a.origin={corner.x,corner.y,corner.z,cell};
 a.extent={a.cells.x*cell,a.cells.y*cell,a.cells.z*cell,g.clock};
 int lamps=0;
 auto lamp=[&](P at,float power){if(power>.02f&&lamps<32)a.lamp[lamps++]={at.x,at.y,at.z,power};};
 for(auto &f:g.flares84){float t=g.clock-f.born;if(t>=0&&t<.6f)lamp(f.pos,9.f*f.power*expf(-f.decay*t));}
 for(int k=0;k<g.n;k++){
   float flash=view97(k).blastInfo54.y;
   if(flash>.01f)lamp(g.place51(k,g.blast54[k].local)+P{0,2.4f,0},22.f*flash);
   for(int j=0;j<6;j++){
     auto f=g.burn53[6*k+j];if(f.y<.04f)continue;
     auto root=g.wet53[6*k+j];
     lamp(g.place51(k,root.xyz)+P{0,1.4f+2.4f*f.y,0},f.y*(1.7f+.40f*sinf(13.f*g.clock+5.1f*j)+.4f*sinf(23.f*g.clock+j)));
   }
 }
 a.drift={swept84.x,swept84.y,swept84.z,float(lamps)};
 a.shape.w=n;lumps116=n;
 auto e=[cb computeCommandEncoder];
 [e setBytes:&a length:sizeof(a) atIndex:0];[e setBytes:&p length:sizeof(p) atIndex:1];[e setBuffer:bank84 offset:0 atIndex:2];
 [e setComputePipelineState:scatterPS84];
 [e setBuffer:lumps84[slot] offset:0 atIndex:1];[e setTexture:volume atIndex:0];
 [e dispatchThreads:MTLSizeMake(8,8,8*n) threadsPerThreadgroup:MTLSizeMake(8,8,4)];
 [e setBytes:&p length:sizeof(p) atIndex:1];
 [e setComputePipelineState:gatherPS84];[e setTexture:smoke84 atIndex:1];
 {const simd_uint3 to=simd_min(a.cells.xyz+1,room122);[e dispatchThreads:MTLSizeMake(to.x,to.y,to.z) threadsPerThreadgroup:MTLSizeMake(8,8,4)];}      // 多写一圈，见 gather84
 [e setComputePipelineState:sparsePS108];[e setTexture:smoke84 atIndex:0];[e setTexture:sparse84 atIndex:1];
 [e dispatchThreads:MTLSizeMake((a.cells.x+3)/4,(a.cells.y+3)/4,(a.cells.z+3)/4) threadsPerThreadgroup:MTLSizeMake(4,2,4)];
 [e setComputePipelineState:illumePS84];[e setTexture:lit84 atIndex:1];[e setTexture:sparse84 atIndex:2];
 {const simd_uint3 to=simd_min(a.cells.xyz/2+1,room122/2);[e dispatchThreads:MTLSizeMake(to.x,to.y,to.z) threadsPerThreadgroup:MTLSizeMake(4,4,4)];}
 [e endEncoding];
 return true;
}
#include "fire85.inc"
// Remember where the scene goes and keep its depth. The world build swaps
// the scene pass for its own, so nothing here may lean on its locals.
Tex target84,depth84;bool smoky84=false;
void beginEffects84(Cmd cb,MTLRenderPassDescriptor *pass,Tex target){
 stepFire85(cb,span85);
 smoky84=gatherSmog84(cb);target84=target;
 auto d=pass.depthAttachment;
 if(d.texture.sampleCount>1){
   d.resolveTexture=depthFor84(int(d.texture.width),int(d.texture.height));
   d.storeAction=MTLStoreActionMultisampleResolve;depth84=d.resolveTexture;
 }else{d.storeAction=MTLStoreActionStore;depth84=d.texture;}
}
// Smoke in, then flames, sparks, jets and labels at one sample per pixel.
void effects84(Cmd cb){
 Tex target=target84;bool smoky=smoky84;
 int w=target.width,h=target.height;
 const double mag=getenv("CLOSE_C")?(getenv("GLASS_C")?atof(getenv("GLASS_C")):(fight->clock<4?4.3:6.4)):1.;
 auto lens=[&](id<MTLRenderCommandEncoder> r,double k){
   if(mag!=1.)[r setViewport:MTLViewport{w*k*(1-mag)*.5,h*k*(1-mag)*.5,w*k*mag,h*k*mag,0,1}];
   else [r setViewport:MTLViewport{0,0,w*k,h*k,0,1}];
 };
 auto &a=air84;
 // The grid is far coarser than a pixel, so only every few pixels march.
 int step=shrunk123?3:h>800?4:1;      // 整张 1080P 画四分之一细；画小了的那张取三分之一，点数一样多，不然画面一小烟反倒画得更细更贵
 a.shape.x=step;a.shape.y=(w+step-1)/step;a.shape.z=(h+step-1)/step;
 const bool flames=anyFire97();
 // 每一趟都只开到盖得着的右下角为止，外头的块显卡不碰
 auto until=[](MTLRenderPassDescriptor *d,int R,int B){d.renderTargetWidth=NSUInteger(R);d.renderTargetHeight=NSUInteger(B);};
 auto sheet=[&](__strong Tex &colour,__strong Tex &far,int sw,int sh){
   if(int(colour.width)==sw&&int(colour.height)==sh)return;
   auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:sw height:sh mipmapped:NO];
   d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
   colour=[dev newTextureWithDescriptor:d];d.pixelFormat=MTLPixelFormatR32Float;far=[dev newTextureWithDescriptor:d];
 };
 auto paint=[&](Tex colour,Tex far){
   auto d=[MTLRenderPassDescriptor renderPassDescriptor];Tex into[]={colour,far};
   for(int i=0;i<2;i++){auto c=d.colorAttachments[i];c.texture=into[i];c.loadAction=MTLLoadActionDontCare;c.storeAction=MTLStoreActionStore;}
   return d;
 };
 // 火和烟画在同一张小画里，一次盖回去：先烟，再一条条火船盖上
 MTLScissorRect bank{};const bool burning=flames&&boxes85(w,h,mag,bank);
 if(smoky||burning){
   Haze84 haze=a;if(!smoky)haze.extent.xyz=0;
   if(smoky){
     // Only the part of the picture that the smoke box covers is touched.
     float x0=1,x1=0,y0=1,y1=0;bool behind=false;
     for(int i=0;i<8;i++){
       Duel::P q={a.origin.x+(i&1?a.extent.x:0),a.origin.y+(i&2?a.extent.y:0),a.origin.z+(i&4?a.extent.z:0)};
       const Duel::V d=q.xz-a.turn.zw,at={a.turn.x*d.x+a.turn.y*d.y,a.turn.x*d.y-a.turn.y*d.x};      // 格子 → 画面
       Duel::V xz=p.focus+(at-track)*p.scale;float y=q.y*p.scale-p.eye;
       if(xz.y<10.f){behind=true;break;}
       const auto glass=onGlass(xz,y);float u=glass.x,v=glass.y;
       x0=min(x0,u);x1=max(x1,u);y0=min(y0,v);y1=max(y1,v);
     }
     if(behind||mag!=1.){x0=y0=0;x1=y1=1;}
     int l=clamp(int(x0*w)-3,0,w-1),t=clamp(int(y0*h)-3,0,h-1),R=clamp(int(x1*w)+4,l+1,w),B=clamp(int(y1*h)+4,t+1,h);
     if(burning){l=min(l,int(bank.x));t=min(t,int(bank.y));R=max(R,int(bank.x+bank.width));B=max(B,int(bank.y+bank.height));}
     bank={NSUInteger(l),NSUInteger(t),NSUInteger(R-l),NSUInteger(B-t)};
   }
   const int sw=int(a.shape.y),sh=int(a.shape.z);sheet(low84,range84,sw,sh);
   const int l=max(0,int(bank.x)/step-2),t=max(0,int(bank.y)/step-2),R=min(sw,int(bank.x+bank.width)/step+3),B=min(sh,int(bank.y+bank.height)/step+3);
   auto d=paint(low84,range84);until(d,R,B);
   auto r=[cb renderCommandEncoderWithDescriptor:d];
   lens(r,1./step);[r setScissorRect:MTLScissorRect{NSUInteger(l),NSUInteger(t),NSUInteger(R-l),NSUInteger(B-t)}];
   [r setRenderPipelineState:marchPS84];
   [r setFragmentBytes:&haze length:sizeof(haze) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:1];
   [r setFragmentTexture:depth84 atIndex:0];[r setFragmentTexture:smoke84 atIndex:1];[r setFragmentTexture:lit84 atIndex:2];
   [r setFragmentTexture:volume atIndex:3];[r setFragmentTexture:light atIndex:4];[r setFragmentTexture:sparse84 atIndex:5];
   [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
   if(burning)glow85(r,haze,sw,sh,step,mag);
   [r endEncoding];
   auto join=[MTLRenderPassDescriptor renderPassDescriptor];
   join.colorAttachments[0].texture=target;join.colorAttachments[0].loadAction=MTLLoadActionLoad;join.colorAttachments[0].storeAction=MTLStoreActionStore;
   until(join,int(bank.x+bank.width),int(bank.y+bank.height));
   auto j=[cb renderCommandEncoderWithDescriptor:join];
   lens(j,1.);[j setScissorRect:bank];
   [j setRenderPipelineState:joinPS84];
   [j setFragmentBytes:&haze length:sizeof(haze) atIndex:0];[j setFragmentBytes:&p length:sizeof(p) atIndex:1];
   [j setFragmentTexture:depth84 atIndex:0];[j setFragmentTexture:low84 atIndex:1];[j setFragmentTexture:range84 atIndex:2];
   [j drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
   [j endEncoding];
 }
 auto top=[MTLRenderPassDescriptor renderPassDescriptor];
 top.colorAttachments[0].texture=target;top.colorAttachments[0].loadAction=MTLLoadActionLoad;top.colorAttachments[0].storeAction=MTLStoreActionStore;
 top.depthAttachment.texture=depth84;top.depthAttachment.loadAction=MTLLoadActionLoad;top.depthAttachment.storeAction=MTLStoreActionDontCare;
 bool keep=frameNow89(target);
#ifdef VOYAGE97
 keep=keep||(target.pixelFormat==MTLPixelFormatBGRA8Unorm&&frameFort104());
#endif
 if(keep){                     // for the frame on the wall
   top.depthAttachment.storeAction=MTLStoreActionStore;
   auto r=[cb renderCommandEncoderWithDescriptor:top];lens(r,1.);[r setVertexBytes:&a length:sizeof(a) atIndex:12];[r setVertexTexture:smoke84 atIndex:12];drawVolley50(r,cb);[r endEncoding];
#ifdef VOYAGE97
   frame89(cb,shrunk123?enlarge(cb,target):target);        // 画小了就先放回原大再拍，墙上的照片不糊
#else
   frame89(cb,target);
#endif
   top.depthAttachment.storeAction=MTLStoreActionDontCare;
 }
 auto r=[cb renderCommandEncoderWithDescriptor:top];
 lens(r,1.);
 [r setVertexBytes:&a length:sizeof(a) atIndex:12];[r setVertexTexture:smoke84 atIndex:12];
 drawEntry81(r);
 drawVolley50(r,cb);
 if(!shrunk123)drawTally115(r);
 [r endEncoding];
}
