// 船厂船台上的船：和海上同一套船壳、帆、炮、装甲、船首像和影子，没有海和天，底子透明。
// 船厂页和改造页在内核的线程上叫（app/link.h 的 SlipYard），一次画一张，画完把点交过去。
#include "sea.h"
#include "model/slipway.h"
#include "app/link.h"
#include "model/crest_size.h"
#include <memory>
#include <malloc/malloc.h>
// 视平线放在画面偏下：桅接高、挂上加的上帆以后，上头要多看得见一截；下头够放墩木和影子就行
constexpr float SLIP_SKY=.69f;
// 这条船在船台上的尺寸：旧船查表，玩家捏的照图纸现量
static int lookOf(int flags){const int f=shellOf(flags);return ownShell(f)&&forge_lost()?0:f;}      // 画不了捏的船就照底船
static Slipway slipwayOf(int type,int flags){
   const int f=lookOf(flags);if(!ownShell(f))return slipway[type];const auto own=forge::own(f);const auto &b=*own->near;const auto &v=b.form;const float m=1/b.metre;
   Slipway y{};y.metre=b.metre;y.keel=v[4];y.deck=v[88+18];y.stern=v[8];y.bow=v[9];y.half=max(v[124+18]+.2f*m,v[14]);y.heel=v[8]+v[13]*.8f;y.toe=v[0]+(v[1]-v[0])*.86f;
   if(!v[14])for(int i=0;i<6;i++){const float x=-12.f+4.8f*i,h=max(v[4]*.42f,-3.9f);const float *q=b.rows.data()+99*clamp(int((h+4)*4),0,36),u=(x-q[0])/(q[1]-q[0]);if(u<.05f||u>.95f)continue;auto &p=y.prop[y.props++];p.x=x;p.y=h;p.z=q[2+int(u*96)];}
   return y;
}
struct SlipBeam {simd_float4 a,b,wide;};
void Sea::slipMake(){
   showLines=true;hour=13.7f;loadCraft();
   if(!(noise=shelf_find(@"noise"))){
      noise=make(512,512,MTLPixelFormatRGBA8Unorm,1,1,true);noise2=compute(@"noise2");Cmd cb=[queue commandBuffer];auto e=[cb computeCommandEncoder];[e setComputePipelineState:noise2];[e setTexture:noise atIndex:0];[e dispatchThreads:MTLSizeMake(512,512,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[e endEncoding];
      auto b=[cb blitCommandEncoder];[b generateMipmapsForTexture:noise];[b endEncoding];[cb commit];
   }
   Cmd cb=[queue commandBuffer];auto b=[cb blitCommandEncoder];[b generateMipmapsForTexture:marco];
   auto room=[&](size_t n){Buf q=[dev newBufferWithLength:n options:MTLResourceStorageModePrivate];[b fillBuffer:q range:NSMakeRange(0,n) value:0];return q;};
   rowers=room(32*28*64);crew=room(8*20*64);marks=room((512+2*140*40+60+512*6+2*11*160+2*512)*16);fabric=room((16*17*13+34*13)*32);motion=room(384);
   [b endEncoding];[cb commit];
   for(auto &q:loadSamples)q=[dev newBufferWithLength:20*16 options:MTLResourceStorageModeShared];
   clothPS=compute(@"clothStep");linePS=compute(@"haulLines");pose=compute(@"solvePose");strokePS=compute(@"strokeStep");oarPower=compute(@"oarMeasure");slipPS=compute(@"slipOut");
   bench=render(@"benchV",@"shipF");benchShadow=render(@"benchShadowV",@"castF");benchLayer=render(@"benchLayerV",@"hardF");
   cast=shipPass(@"castV",@"castF");vessel=shipPass(@"shipV",@"shipF");opaqueVessel=shipPass(@"shipV",@"opaqueF");layerPS=shipPass(@"layerV",@"hardF");sheetPS=shipPass(@"layerV",@"layerF");mixedPS=shipPass(@"layerV",@"hardMixedF");beamPS=render(@"slipBeamV",@"slipBeamF");aimPS=render(@"shipV",@"slipAimF");floorPS=render(@"slipFloorV",@"slipFloorF");
   initAccounts();fill_n(pickedGun,Chart::Count,-1);targets();
   auto ds=[MTLDepthStencilDescriptor new];ds.depthCompareFunction=MTLCompareFunctionLessEqual;ds.depthWriteEnabled=YES;ztest=[dev newDepthStencilStateWithDescriptor:ds];ds.depthWriteEnabled=NO;zread=[dev newDepthStencilStateWithDescriptor:ds];ds.depthCompareFunction=MTLCompareFunctionAlways;zfree=[dev newDepthStencilStateWithDescriptor:ds];
   // 天上云影那张图：船台上一片云也没有，整张是亮的
   auto clear=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:8 height:8 mipmapped:NO];clear.storageMode=MTLStorageModeShared;clear.usage=MTLTextureUsageShaderRead;light=[dev newTextureWithDescriptor:clear];
   unsigned char bright[64];memset(bright,255,64);[light replaceRegion:MTLRegionMake2D(0,0,8,8) mipmapLevel:0 withBytes:bright bytesPerRow:8];
   dis=make(N,N,MTLPixelFormatRGBA16Float,3,1,true);p.width=W;p.height=H;p.nx=p.ny=16;
   slipRoom();slipBytes=[dev newBufferWithLength:size_t(W)*H*4 options:MTLResourceStorageModeShared];
}
// 画一张要用、画完就没用的：深度、影子、底稿，约 25 MB
void Sea::slipRoom(){
   if(slipPage)return;clothDepth=makeLayer(768,MTLPixelFormatRGBA16Float);solidDepth=makeLayer(768,MTLPixelFormatR16Float);castMap=make(1448,1448,MTLPixelFormatDepth16Unorm);slipPage=make(W,H,MTLPixelFormatBGRA8Unorm);
}
// 镜头：先照整条船摆好，at 是龙骨墩落地处在画上的位置；凑近只是把那一块放大，透视不变
Cmd Sea::slip(const Slip &q){
   slipRoom();slipFrame={q.at.x,q.at.y,q.zoom};
   const Slipway &y=*static_cast<const Slipway*>(q.way);const float ground=y.keel-1.25f/y.metre;
   if(ownStale())dropOwn(),short104=true;                     // 改过的船：旧的丢了，叫 advance 这一步就装新的。不说这一声它看不出少了，船台上只剩空架子
   caravel=Chart::slot[q.code];fits103[0]=q.fit;fitOut103(0,caravel);count=0;
   {const int ends=q.fit.ends()|(q.fit.ram()?4:0);activeEnds()=ends==6||ends==7?5:ends>=4?4:ends;}
   if(slipFull.on){p.pressure=slipFull.square;p.trianglePressure=slipFull.triangle;slipFull.on=false;}      // 上一张瘪着画的，风压先还回去，再往下算
   static_cast<void>(climateStep(0,q.time,q.dt,45));p.t=.82f*q.time;p.dt=.82f*q.dt;p.frame=45;p.scene=0;advance(q.time,q.dt,45);
   if(q.reef>0||q.top>0)p.reef.x*=1-q.reef,p.reef.y*=1-q.top;if(q.slack>0){slipFull={p.pressure,p.trianglePressure,true};p.pressure*=1-q.slack;p.trianglePressure*=1-q.slack;}      // 收着的、瘪着的
   const auto lamp=simd_normalize(simd_float3{-.55f,.62f,-.56f});p.orbit={lamp.x,lamp.y,lamp.z,p.orbit.w};p.shadowSun=p.orbit;                    // 日头从左前上方来，船转它不转
   for(int j=0;j<3;j++)p.brace[j]=athwart(p,j)&&!((caravel>=7&&caravel<=9||caravel==17&&j==1)&&!Sails::swapped(unsigned(q.code),p.sails34,j))?-.5f:-.2f;   // 横帆往看的人这边转，别只看见一条边；顺着船的帆贴着中线
   p.yaw=q.turn;p.drydock=1;p.scale=1;p.distance=q.distance;p.eye=q.eye;p.horizon=SLIP_SKY;p.focus={0,q.distance};p.duty=0;p.width=W*q.zoom;p.height=H*q.zoom;
   Cmd cb=[queue commandBuffer];auto e=[cb computeCommandEncoder];[e setBytes:&p length:sizeof(p) atIndex:0];
   if(!caravel){[e setComputePipelineState:clothPS];[e setBuffer:fabric offset:0 atIndex:1];[e dispatchThreadgroups:MTLSizeMake(16,1,1) threadsPerThreadgroup:MTLSizeMake(221,1,1)];[e setComputePipelineState:linePS];[e dispatchThreadgroups:MTLSizeMake(34,1,1) threadsPerThreadgroup:MTLSizeMake(13,1,1)];}
   bindSample(e,cb,q.dt);[e setComputePipelineState:crafted(0)?ownRun(pose,@"solvePose"):pose];[e setTexture:dis atIndex:0];[e setBuffer:motion offset:0 atIndex:1];[e dispatchThreads:MTLSizeMake(32,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
   if(rows(0))rowStep(e,motion,rowers,0);
   [e endEncoding];if(q.dt>0){[cb commit];return cb;}                  // 还在走步，先不画
   auto layer=[MTLRenderPassDescriptor renderPassDescriptor];for(int i=0;i<2;i++){auto a=layer.colorAttachments[i];a.texture=i?solidDepth:clothDepth;a.loadAction=MTLLoadActionClear;a.storeAction=MTLStoreActionStore;a.clearColor=MTLClearColorMake(96,0,96,0);}layerPass(cb,layer);id<MTLRenderCommandEncoder> r;
   auto shade=[MTLRenderPassDescriptor renderPassDescriptor];shade.depthAttachment.texture=castMap;shade.depthAttachment.loadAction=MTLLoadActionClear;shade.depthAttachment.storeAction=MTLStoreActionStore;
   r=[cb renderCommandEncoderWithDescriptor:shade];boat(r,cast);[r endEncoding];
   auto pass=[MTLRenderPassDescriptor renderPassDescriptor];auto c=pass.colorAttachments[0];c.loadAction=MTLLoadActionClear;c.clearColor=MTLClearColorMake(0,0,0,0);
   if(samples>1){c.texture=msColor;c.resolveTexture=slipPage;c.storeAction=MTLStoreActionMultisampleResolve;}else{c.texture=slipPage;c.storeAction=MTLStoreActionStore;}
   pass.depthAttachment.texture=depth;pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.storeAction=MTLStoreActionDontCare;
   r=[cb renderCommandEncoderWithDescriptor:pass];[r setViewport:{q.at.x,q.at.y,W*q.zoom,H*q.zoom,0,1}];
   // 地上的影子，两条地龙、枕木和龙骨墩，左右成对的撑木
   if(!q.afloat){
   const float m=1/y.metre,rise=1.25f*m;const simd_float4 hull={(y.stern+y.bow)/2,(y.bow-y.stern)/2,y.half,ground};
   [r setRenderPipelineState:floorPS];[r setDepthStencilState:zread];[r setVertexBytes:&p length:sizeof p atIndex:0];[r setVertexBytes:&hull length:16 atIndex:1];[r setVertexBuffer:motion offset:0 atIndex:2];[r setFragmentBytes:&p length:sizeof p atIndex:0];[r setFragmentBytes:&hull length:16 atIndex:1];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6];
   SlipBeam beam[80];int n=0;auto put=[&](float ax,float ay,float az,float bx,float by,float bz,float s,float w,float tone){const simd_float3 a={ax,ay,az},b={bx,by,bz};if(n<80){beam[n].a=simd_make_float4(a,0);beam[n].b=simd_make_float4(b,0);beam[n++].wide={s,w,tone*(.93f+.14f*float((n*37)%11)/11),0};}};
   const float keelMid=(y.heel+y.toe)/2,keelHalf=(y.toe-y.heel)*.51f;
   for(int s=-1;s<2;s+=2)put(keelMid-keelHalf,ground+.16f*m,s*1.75f*m,keelMid+keelHalf,ground+.16f*m,s*1.75f*m,.32f*m,.62f*m,1);
   const float from=y.heel+.5f,to=y.toe-.9f*m;const int rows=max(6,int((y.toe-y.heel)/(2.3f*m)));
   for(int i=0;i<rows;i++){const float x=from+(to-from)*i/(rows-1);put(x,ground+.42f*m,-2.6f*m,x,ground+.42f*m,2.6f*m,.82f*m,.3f*m,.92f);put(x,ground+.57f*m,0,x,ground+rise,0,.7f*m,1.25f*m,1.06f);}
   for(int i=0;i<y.props;i++)for(int s=-1;s<2;s+=2){auto &t=y.prop[i];const float z=t.z+3.4f*m;put(t.x,ground,s*z,t.x,t.y,s*t.z,.36f*m,.36f*m,1);put(t.x-.5f*m,ground+.1f*m,s*z,t.x+.5f*m,ground+.1f*m,s*z,.2f*m,.8f*m,.95f);}
   const simd_float3 sun=simd_normalize(simd_float3{p.orbit.x,p.orbit.y,p.orbit.z});
   [r setRenderPipelineState:beamPS];[r setDepthStencilState:ztest];[r setVertexBytes:beam length:n*sizeof *beam atIndex:1];[r setFragmentBytes:&sun length:16 atIndex:1];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:36 instanceCount:n];
   }
   boat(r,vessel);[r endEncoding];
   e=[cb computeCommandEncoder];const simd_uint4 size={unsigned(W),unsigned(H),unsigned(W),0};[e setComputePipelineState:slipPS];[e setTexture:slipPage atIndex:0];[e setBuffer:slipBytes offset:0 atIndex:0];[e setBytes:&size length:16 atIndex:1];[e dispatchThreads:MTLSizeMake(W,H,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[e endEncoding];
   [cb commit];return cb;
}
// 纹章在画上哪儿：把整条船再画一遍，每一点写着自己是哪张帆、离圆心多远。每张帆各自解出圆心和两个方向的半径，再挑最大、又没被挡住的那张
bool Sea::slipAim(float at[4]){
   slipRoom();Buf back=[dev newBufferWithLength:size_t(W)*H*4 options:MTLResourceStorageModeShared];
   const auto keep=p.crest;p.crest={1u|(keep.x&142u),0,0,0};Cmd cb=[queue commandBuffer];auto pass=[MTLRenderPassDescriptor renderPassDescriptor];auto c=pass.colorAttachments[0];c.loadAction=MTLLoadActionClear;c.clearColor=MTLClearColorMake(0,0,0,0);
   if(samples>1){c.texture=msColor;c.resolveTexture=slipPage;c.storeAction=MTLStoreActionMultisampleResolve;}else{c.texture=slipPage;c.storeAction=MTLStoreActionStore;}
   pass.depthAttachment.texture=depth;pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.storeAction=MTLStoreActionDontCare;
   auto r=[cb renderCommandEncoderWithDescriptor:pass];[r setViewport:{slipFrame.x,slipFrame.y,W*slipFrame.z,H*slipFrame.z,0,1}];boat(r,aimPS);[r endEncoding];p.crest=keep;
   auto b=[cb blitCommandEncoder];[b copyFromTexture:slipPage sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(W,H,1) toBuffer:back destinationOffset:0 destinationBytesPerRow:W*4 destinationBytesPerImage:size_t(W)*H*4];[b endEncoding];[cb commit];[cb waitUntilCompleted];
   // 画上的点 = 圆心 + 两个方向 + 弯曲（帆是鼓的），六个未知数的最小二乘。边上几样混在一起的点不要：左右上下得是同一张帆
   struct Sum {double a[6][8];int n;};vector<Sum> all(43,Sum{});const auto *px=static_cast<const unsigned char*>(back.contents);const size_t row=size_t(W)*4;
   for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){const auto *q=px+y*row+x*4;const int id=q[0];if(!id||id>42||q[3]<255||q[-4]!=id||q[4]!=id||*(q-row)!=id||*(q+row)!=id)continue;
      const double u=q[2]/127.5-1,v=q[1]/127.5-1,t[8]={1,u,v,u*u,u*v,v*v,x+.5,y+.5};auto &s=all[id];for(int i=0;i<6;i++)for(int j=0;j<8;j++)s.a[i][j]+=t[i]*t[j];s.n++;}
   float best=0;
   for(int id=1;id<=42;id++){
      auto &A=all[id].a;bool good=all[id].n>=60;
      for(int i=0;good&&i<6;i++){int k=i;for(int j=i+1;j<6;j++)if(fabs(A[j][i])>fabs(A[k][i]))k=j;if(k!=i)for(int m=0;m<8;m++)swap(A[i][m],A[k][m]);if(fabs(A[i][i])<1e-9){good=false;break;}for(int j=0;j<6;j++)if(j!=i){const double f=A[j][i]/A[i][i];for(int m=i;m<8;m++)A[j][m]-=f*A[i][m];}}
      if(!good)continue;auto got=[&](int i,int j){return float(A[i][j]/A[i][i]);};
      const float wide=hypotf(got(1,6),got(1,7)),high=hypotf(got(2,6),got(2,7)),seen=min(1.f,all[id].n/max(1.f,float(M_PI)*wide*high)),size=crestSize[p.hull][id-1];
      if(wide>high*1.25f||wide<high*.45f)continue;               // 帆快侧成一条线了，横着的半径解不准，不拿来用
      const float score=fmodf(size,100)*(seen>.7f?1:.6f*seen)*(size>50?10:1);if(score>best)best=score,at[0]=got(0,6),at[1]=got(0,7),at[2]=wide,at[3]=high;      // 横帆优先；挡住三成以上的往后排
   }
   return best>0;
}
static std::unique_ptr<Sea> slipSea;static int slipLast=-1;           // 船台上现在是哪一型、哪副船壳
static void slipClear(){if(!slipSea)return;slipSea.reset();slipLast=-1;malloc_zone_pressure_relief(nullptr,0);}      // 装船模时零零碎碎用过的也当场还给系统
static int slipBadge(float at[4]){@autoreleasepool{return slipSea&&slipSea->slipAim(at);}}
static void slipRest(){if(slipSea)slipSea->slipPage=slipSea->castMap=slipSea->clothDepth=slipSea->solidDepth=nil;}
// 船上一处在船身坐标里的位置。炮和帆桁照船模上那几件的外框量
static bool slipBox(Sea &s,int type,bool (*want)(const Sea::Part&,int),int which,simd_float3 &mid){
   const int lod=s.meshOf(s.p);simd_float3 lo={1e9f,1e9f,0},hi=-lo;auto *points=static_cast<const float*>(s.hullMesh[lod].contents);auto *corner=static_cast<const unsigned*>(s.hullIndex[lod].contents);if(!points||!corner)return false;
   for(auto &part:s.parts[lod])if(want(part,which))for(int i=part.start;i<part.start+part.n;i++){const auto *v=points+size_t(corner[i])*6;lo=simd_min(lo,simd_float3{v[0],v[1],0});hi=simd_max(hi,simd_float3{v[0],v[1],0});}
   mid=(lo+hi)*.5f;return lo.x<hi.x;
}
static simd_float3 slipLook(Sea &s,const SlipAsk &q){
   const Slipway y=slipwayOf(q.type,q.flags);if(ownShell(lookOf(q.flags)))return {q.look==SLIP_STERN?y.stern+1.5f:q.look==SLIP_BOW||q.look==SLIP_FIGURE?y.bow-.5f:(y.stern+y.bow)/2,y.deck+(q.look>=SLIP_MAST?9.f:.6f),0};
   switch(q.look){
      case SLIP_BOW:return {y.bow-.5f,y.deck+1.f,0};
      case SLIP_STERN:return {y.stern+1.5f,y.deck+1.5f,0};
      case SLIP_SIDE:return {(y.stern+y.bow)/2,y.deck*.35f,y.half};
      case SLIP_GUNS:{simd_float3 at;return slipBox(s,q.type,[](const Sea::Part &p,int){return p.battery==8;},0,at)?simd_float3{at.x,at.y,y.half}:simd_float3{(y.stern+y.bow)/2,y.deck*.35f,y.half};}
      case SLIP_FIGURE:{const auto &m=carvedMounts[4][q.type];return {m.x+.2f*m.size,m.y+.5f*m.size,0};}          // 照龙像装的地方看，换别的像时镜头不动
   }
   const int mast=q.look-SLIP_MAST;simd_float3 at;return slipBox(s,q.type,[](const Sea::Part &p,int m){return p.fitPart>=0&&p.fitPart<24&&(m<4?p.fitPart/8==m:p.fitPart%8<6&&sailRules[m/4-1][p.fitPart].mast==m%4);},sailSet[q.type]?q.type*4+4+mast:mast,at)?at:simd_float3{.6f*(1-mast)*y.bow,y.deck+9.f,0};
}
static const void *slipPaint(const SlipAsk *q,int w,int h){@autoreleasepool{
   if(q->type<0||q->type>33||w<16||h<16)return nullptr;
   // 画一张超过四分之一秒，日志里写一行分账；SLIP_LOG=1 每换一条都写
   const double began=CACurrentMediaTime();const bool raised=!slipSea||slipSea->W!=w||slipSea->H!=h;
   if(!slipSea||slipSea->W!=w||slipSea->H!=h){slipClear();Sea::Build105 one;slipSea.reset(new Sea(w,h,true));}
   const double stood=CACurrentMediaTime();
   Sea &s=*slipSea;Sea::Slip a;a.code=q->type;a.turn=q->turn;a.fit.gun=q->gun;a.fit.banks=q->banks;a.fit.flags=q->flags;a.fit.figure=q->figure;s.unmarked=!q->crest;a.afloat=q->afloat;a.reef=q->reef;a.top=q->top;a.slack=q->slack;
copy_n(q->mast,3,a.fit.mast);
   if(q->mast[0]<0){const YardRecord &k=yardRecords[q->type];a.fit.flags=k.flags|(k.ram?256:0)|(q->flags>0?q->flags&~0xffff:0);copy_n(k.mast,3,a.fit.mast);}
   const Slipway y=slipwayOf(q->type,q->flags);a.way=&y;const int craft=lookOf(q->flags);const float narrow=min(1.f,float(w)/h*.5625f),focal=1.015f*narrow*h,sky=.5f+(SLIP_SKY-.5f)*narrow;     // 一个单位远处的一个单位有多少点高
   auto on=[&](simd_float3 v){const float c=cosf(a.turn),t=sinf(a.turn),far=t*v.x+c*v.z+a.distance;return simd_float2{w*.5f+focal*(c*v.x-t*v.z)/far,h*sky-focal*(v.y-a.eye)/far};};
   // 大船大、小船小，差距收着些，小船也看得清
   float whole=1.015f*1080/62*.92f*powf(y.metre/1.55f,.26f)*q->unit*a.distance/focal;
   if(q->room>0){float tall=0;if(ownShell(craft))tall=focal*((forge::own(craft)->near->height-a.eye)/(a.distance-8)+(a.eye-(y.keel-1.25f/y.metre))/a.distance);else for(int j=0;j<4;j++){const auto &k=rigTops[q->type][j];if(k.y>0&&(!j||a.fit.mast[sailRules[q->type][j*8-7].mast]&4))tall=max(tall,focal*((k.y-a.eye)/(a.distance-fabsf(k.x))+(a.eye-(y.keel-1.25f/y.metre))/a.distance));}      // 转到哪个角度都够，船转着大小不变
   whole=min(whole,q->room/max(1.f,tall));}
   const simd_float2 foot=simd_float2{q->x,q->y}-whole*simd_float2{w*.5f,h*sky+focal*(a.eye-(y.keel-1.25f/y.metre))/a.distance};
   a.zoom=whole;a.at=foot;
   if(q->close>0&&q->look){const auto v=on(slipLook(s,*q));const simd_float2 was=foot+whole*v,to=was+(simd_float2{q->lookX,q->lookY}-was)*q->close;a.zoom=whole*powf(q->near,q->close);a.at=to-a.zoom*v;}
   // 帆和缆绳要几步才稳下来，换了船先走几步；以后停在那一刻，换件、转身时只有该变的变
   const int hull=int((q->type|lookOf(q->flags)<<8)^q->craft*7919u),steps=slipLast==hull?1:9;slipLast=hull;Cmd c;for(int i=0;i<steps;i++){a.time=min(i+10-steps,8)/30.f;a.dt=i<8&&steps>1?1/30.f:0;c=s.slip(a);}
   static float ran;if(q->time>0){a.time=9/30.f+q->time;a.dt=steps>1||q->time<=ran?1/60.f:min(q->time-ran,.05f);s.slip(a);a.dt=0;c=s.slip(a);}ran=q->time;      // 先走一步，再画
   const double told=CACurrentMediaTime();[c waitUntilCompleted];static const bool all=getenv("SLIP_LOG");if(all?raised||steps>1:CACurrentMediaTime()-began>.25)fprintf(stderr,"[船台] 船型 %d：搭台 %.0f，换船 %.0f，等显卡 %.0f 毫秒\n",q->type,1e3*(stood-began),1e3*(told-stood),1e3*(CACurrentMediaTime()-told));auto *out=static_cast<unsigned char*>(s.slipBytes.contents);
   if(q->afloat){                                            // 沿水线裁：船身在水面上那一圈，靠近看的人那一侧
      vector<int> cut(w,-1);simd_float2 was{};const float mid=(y.stern+y.bow)/2,half=(y.bow-y.stern)/2;
      for(int i=0;i<=48;i++){const float t=cosf(float(M_PI)*i/48),x=mid+half*t,z=y.half*sqrtf(max(0.f,1-t*t));const auto l=on(simd_float3{x,0.f,z}),r=on(simd_float3{x,0.f,-z}),v=foot+whole*(l.y>r.y?l:r);
         if(i)for(int c=max(0,int(min(was.x,v.x)));c<=min(w-1,int(max(was.x,v.x)));c++){const float k=fabsf(v.x-was.x)<.01f?0:clamp((c-was.x)/(v.x-was.x),0.f,1.f);cut[c]=max(cut[c],int(lroundf(was.y+(v.y-was.y)*k)));}was=v;}
      int first=0,last=w-1;while(first<w&&cut[first]<0)first++;while(last>0&&cut[last]<0)last--;
      if(first<=last)for(int c=0;c<w;c++)for(int row=max(0,cut[c<first?first:c>last?last:c]);row<h;row++)memset(out+(size_t(row)*w+c)*4,0,4);
   }
   return out;
}}
int slipOnce(){SlipAsk q{};q.type=14;q.mast[0]=-1;q.unit=.6f;q.x=640;q.y=650;q.turn=3.7f;float at[4];const bool ok=slipPaint(&q,1280,720)&&slipBadge(at);slipClear();return ok?0:1;}
__attribute__((constructor)) static void slipOpen(){core_slipway({slipPaint,slipClear,slipRest,slipBadge});}
