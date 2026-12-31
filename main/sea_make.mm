// 造一片海：管线、贴图、船和岸
#include "sea.h"
#include <sys/mman.h>
// 单独试海战的那份程序不带城里这一半：纹章一律当没画过，画图的队列只有仪表自己这一条；游戏里用的是 play/crest/crest.m 和 ui/logbook/pages.m
extern "C" __attribute__((weak)) int kit_dye(void){return 0;}
// 每张帆的号码（和 crest.inc 的 crestMark 同一条规矩，加一）藏进它自己颜色的最低两位，红绿蓝各两位，差不到百分之一。一张帆上的三角颜色都一样（238 张网、两百万个三角查过），像素段认得准。
// 只给骁龙 8 至尊、8s 四代：那两款的船顶点多算一步就整条编错（内测 某位玩家），号码不能在顶点上算。像素段见 plainship.inc 的 sailTag
void tagSails(void *mesh,size_t n,unsigned hull){
 struct Point{float x,y,z;uint32_t shade;float u,v;};static_assert(sizeof(Point)==24);auto h=(Point*)mesh;
 for(size_t i=0;i<n;i++){const unsigned mat=h[i].shade>>24&15u,joint=h[i].shade>>28;if(mat<4||mat>6)continue;unsigned id=0;
  if(mat==5&&joint>0&&(joint<4||joint==9||joint==10)){const bool added=hull<18&&h[i].v>50,atlas=hull>=18||hull==5||!hull;const unsigned row=joint<4?joint-1:joint-6,k=added||atlas?unsigned(floorf((h[i].v-(added?64.f:0.f)+2.5f)/8)):0u;id=row*7+k+(added?21:0);id=id>41?0:id+1;}
  h[i].shade=(h[i].shade&~0x030303u)|(id>>4&3)<<16|(id>>2&3)<<8|(id&3);}}
extern "C" int kit_crack(void){return int(offsetof(Params,fracture52)/4)+1;}      // 船断没断在参数里排第几个数，安卓的 gpu/seat.inc 用
extern "C" __attribute__((weak)) void crest_look(CrestLook *to){*to={};}
extern "C" __attribute__((weak)) id<MTLTexture> crest_texture(id<MTLDevice>){return nil;}
extern "C" __attribute__((weak)) dispatch_queue_t core_brush(const char *name){return dispatch_queue_create(name,DISPATCH_QUEUE_SERIAL);}
void Sea::crestCheck(){
   if(!crestAsked){crestAsked=true;crest_texture(dev);}                 // 那边等有人来要、知道是哪块显卡才动笔
   CrestLook a,b;crest_look(&a);if(a.seq==crest.seq)return;
   for(;;){Tex t=a.seq?crest_texture(dev):nil;crest_look(&b);if(a.seq==b.seq){crest=a;crestInk=t;return;}a=b;}      // 取图的当口又换了就重取，样子和图要是同一枚
}
simd_uint4 Sea::crestFor(int seat)const{
   if(!crest.seq||!crestInk||unmarked||stranger97(seat)||(duel&&seat==1))return {};
   auto ink=[](const float *c){unsigned v=255u<<24;for(int i=0;i<3;i++)v|=unsigned(lround(clamp(c[i],0.f,1.f)*255))<<(8*i);return v;};
   return {1u|unsigned(clamp(crest.hem,0,2))<<1|unsigned(crest.lay!=0)<<3|unsigned(lround(clamp(crest.reach,0.f,1.98f)*128))<<8,ink(crest.sail),ink(crest.edge),ink(crest.flag)};
}
void Sea::loadCraft(){                                                 // 船身的材质、帆上的徽记、各型出厂的装配
   if(!(craft=shelf_find(@"craft"))){
      craft=pack_layers(dev,"model/craft.pack");
      if(craft.arrayLength!=4)goods_lost("model/craft.pack"),craft=nil;else shelf_put(@"craft",craft);
   }
   auto maskDesc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:256 height:256 mipmapped:YES];
   maskDesc.storageMode=MTLStorageModeShared;
   maskDesc.usage=MTLTextureUsageShaderRead;
   marco=[dev newTextureWithDescriptor:maskDesc];
   NSData *maskData=plain34("model/marco.r8",256*256);
   if(maskData.length!=256*256)goods_lost("model/marco.r8"),maskData=[NSMutableData dataWithLength:256*256];
   [marco replaceRegion:MTLRegionMake2D(0,0,256,256) mipmapLevel:0 withBytes:maskData.bytes bytesPerRow:256];
   NSDictionary* conf=[NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:@"model/rig.json"] options:0 error:nil];
   for(int l=0;l<5;l++){
      NSDictionary* setup=conf[@"presets"][l];defaults[l]=[setup[@"gun"] intValue];plating[l]=[setup[@"armor"] intValue];cargo[l]=[setup[@"holds"] intValue];
      berths[l]=[setup[@"marines"] intValue];extraHands[l]=[setup[@"extraHands"] intValue];
      guns[l]=0;for(NSNumber* x in setup[@"battery"])guns[l]|=1<<x.intValue;
   }
}
Sea::Sea(int w,int h,bool yard):W(w),H(h){
   dev=MTLCreateSystemDefaultDevice();
   forge_trial();
   // The dedicated native 4K storm launch uses two coverage samples
   // per pixel. No upscale, sample count changes or pipeline rebuilds
   // during a camera handoff. Keep 4x for all other launches and films.
   bool storm79=w==3840 && h==2160 && getenv("NATIVE_4K") && getenv("STORM_PASS") &&
       !duel && !getenv("MSAA4") && !getenv("SAIL_LOCK_60");
   samples=([dev supportsTextureSampleCount:4]&&!getenv("NO_MSAA"))?4:1;
   if(storm79 && samples==4 && [dev supportsTextureSampleCount:2])samples=2;
   if(!yard)surfaces();
   if(getenv("MEASURE48"))fprintf(stderr,"TARGET79 %d %d MSAA %d native %d\n",w,h,samples,int(getenv("NATIVE_4K")!=nullptr));
   // 几片海共用一条队列：显卡给每条队列各留一份暂存顶点的地方，一片海一两百兆，各开各的就各占一份。一次能排的比默认的多，走 45 格时别把画面那头堵住
   if(!(queue=shelf_find(@"queue")))shelf_put(@"queue",queue=[dev newCommandQueueWithMaxCommandBufferCount:256]);
   NSError* err=nil;
   lib=[dev newLibraryWithURL:[NSURL fileURLWithPath:(duel?@"bin/duel.metallib":@"bin/ocean.metallib")] error:&err];if(!lib){NSLog(@"%@",err);abort();}lib.label=duel?@"duel":@"ocean";
#ifdef VOYAGE97
   if(yard){slipMake();return;}
#endif
   prepare70();
#ifdef VOYAGE97
   initWorld();initWindowScale();
   if(getenv("STREAM_LOG")||getenv("NAV_LOG"))fprintf(stderr,"FLEET code=%s slot=%u source=main params=%zu\n",getenv("SHIP_CODE")?:"default",caravel,sizeof(Params));
#endif
   prepVolley50();
   if(duel){prepareEntry81();prepareSmog84();prepareFire85();prepareSink85();prepareTouch88();}
   if(duel){canvasPS34=shipPass(@"shipV",@"canvasF34");wholePS34=shipPass(@"shipV",@"canvasWholeF");farWholePS126=shipPass(@"shipV",@"farSailWholeF");pitPS124=shipPass(@"shipV",@"pitF");farPS126=shipPass(@"shipV",@"farF");tinyPS126=shipPass(@"shipV",@"tinyF");farSailPS126=shipPass(@"shipV",@"farSailF");}
   if(!duel)farPS126=shipPass(@"shipV",@"farF");
#ifdef VOYAGE97
   if(duel){ribPS52=render(@"ribV52",@"ribF52");ribWetPS83=render(@"ribV52",@"ribWetF83");prepareBeast();}else prepareOmen();
#else
   if(duel){ribPS52=render(@"ribV52",@"ribF52");ribWetPS83=render(@"ribV52",@"ribWetF83");prepareBeast();}
#endif
   reset=compute(@"resetArgs");launch=compute(@"launch");shadows=compute(@"occlusion");shafts=compute(@"mistLight");breaks=compute(@"breakers");fft=compute(@"fourier");
   lantern=render(@"lanternV",@"lanternF");
   rain=render(@"rainV",@"rainF");
   drainPS=compute(@"drainDeck");
   loadCraft();
   strokePS=compute(@"strokeStep");oarWake=compute(@"oarTrail");oarPower=compute(@"oarMeasure");
   flecks=render(@"fleckV",@"sprayF");
   bench=render(@"benchV",duel?@"opaqueF":@"shipF");benchMirror=render(@"benchReflectionV",@"mirrorF");benchShadow=render(@"benchShadowV",@"castF");
   rowers=[dev newBufferWithLength:32*28*64 options:MTLResourceStorageModePrivate];
   crewPS=compute(@"watchStep");
   crew=[dev newBufferWithLength:8*20*64 options:MTLResourceStorageModePrivate];
   escortPS=compute(@"escortPose");
   portPS=compute(@"portWatch");
   washPS=compute(@"paintWash");marks=[dev newBufferWithLength:(512+2*140*40+60+512*6+2*11*160+2*512)*16 options:MTLResourceStorageModePrivate];
   clothPS=compute(@"clothStep");
   linePS=compute(@"haulLines");
   fabric=[dev newBufferWithLength:(16*17*13+34*13)*32 options:MTLResourceStorageModePrivate];
   pose=compute(@"solvePose");
   motion=[dev newBufferWithLength:384 options:getenv("LENS_LOG")?MTLResourceStorageModeShared:MTLResourceStorageModePrivate];
   for(auto &buf:loadSamples)buf=[dev newBufferWithLength:20*16 options:MTLResourceStorageModeShared];
   if(const char *s=getenv("SHIP_FIGURE"))bareFigure=atoi(s);
   initAccounts();
   fill_n(pickedGun,Chart::Count,-1);
   for(int h=18;h<Chart::Count;++h){
      hullEnds[h-5]=twinEnds;
   }
   if(!alone)@autoreleasepool{for(int lod:{2,5,24,25,44,45})loadMesh(lod);}
   cutPS=render(@"timberV",@"timberF");
   cast=duel?shipPass(@"castV51",@"castF51"):shipPass(@"castV",@"castF");vessel=duel?canvasPS34:shipPass(@"shipV",@"shipF");opaqueVessel=shipPass(@"shipV",@"opaqueF");mirror=shipPass(@"mirrorV",@"mirrorF");
   if(duel)transmit83=shipPass(@"submergedV83",@"submergedF83");
   layerPS=shipPass(@"layerV",@"hardF");sheetPS=shipPass(@"layerV",@"layerF");mixedPS=shipPass(@"layerV",@"hardMixedF");if(duel)shadePS=shipPass(@"castV",@"castF");benchLayer=render(@"benchLayerV",@"hardF");
#ifdef VOYAGE97
   auto transientDepth=[&](int w,int h){
       auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float width:w height:h mipmapped:NO];
       d.storageMode=MTLStorageModeMemoryless;d.usage=MTLTextureUsageRenderTarget;
       return [dev newTextureWithDescriptor:d];
   };
   shoreZ=transientDepth(512,288);
#endif
grad=compute(@"gradient");noise2=compute(@"noise2");noise3=compute(@"noise3");cloud=compute(@"atmosphere");
#ifdef VOYAGE97
#endif

   spray=render(@"sprayV",@"crestSprayF");sky=render(@"skyV",@"skyF");water=render(@"washV",@"waterF");dayWater=render(@"washV",@"daylightF");
   squallWater=render(@"washV",@"squallF");seatPS=render(@"waterV",@"seatF");pastePS=render(@"waterV",@"pasteF");pasteNotePS=render(@"waterV",@"pasteNoteF");meshPS=compute(@"waterMesh");
#ifdef VOYAGE97
   kin108[(__bridge void*)water]={render(@"washV",@"waterF",nil,3),render(@"washV",@"waterF",nil,4),render(@"washV",@"waterF",nil,5),render(@"washV",@"waterF",nil,6)};
   kin108[(__bridge void*)dayWater]={render(@"washV",@"daylightF",nil,3),render(@"washV",@"daylightF",nil,4),render(@"washV",@"daylightF",nil,5),render(@"washV",@"daylightF",nil,6)};
   kin108[(__bridge void*)squallWater]={render(@"washV",@"squallF",nil,3),render(@"washV",@"squallF",nil,4),render(@"washV",@"squallF",nil,5),render(@"washV",@"squallF",nil,6)};
#endif
#if defined(VOYAGE97)&&!defined(PORT_GAME)
   if(!duel)shoreBack9=render(@"skyV",@"shoreBackF");
#endif
   carry74=compute(@"carry74");
   prepareSurf86();
#ifdef VOYAGE97
   prepareTraffic87();
#endif
   auto ds=[MTLDepthStencilDescriptor new];ds.depthCompareFunction=MTLCompareFunctionLessEqual;ds.depthWriteEnabled=YES;ztest=[dev newDepthStencilStateWithDescriptor:ds];ds.depthWriteEnabled=NO;zread=[dev newDepthStencilStateWithDescriptor:ds];ds.depthCompareFunction=MTLCompareFunctionAlways;zfree=[dev newDepthStencilStateWithDescriptor:ds];ds.depthCompareFunction=MTLCompareFunctionLessEqual;
   for(int i=0;i<4;i++)spectrum(i);
   drawArgs=[dev newBufferWithLength:16 options:MTLResourceStorageModePrivate];
   volume=shelf_find(@"volume");noise=shelf_find(@"noise");const bool newNoise=!volume||!noise;if(newNoise){volume=make(128,128,MTLPixelFormatRGBA8Unorm,1,128,true);noise=make(512,512,MTLPixelFormatRGBA8Unorm,1,1,true);}
   p.nx=736; p.ny=480; p.width=w;p.height=h;
   // 1080P 的画照 4K 的密度铺，一个三角形才两个像素，抗锯齿时同一个像素要着色三四遍。现在每像素只上一次色，网格只管浪的起伏，一格六个像素
   if(w<2560){p.nx=max(24u,unsigned(w/6/12)*12);p.ny=max(16u,(p.nx*2/3+15)/16*16);}
   // The battle camera stands high and its water detail lives in the normal
   // maps. Cells of five to eight pixels look the same and pays for the smoke.
   if(duel){p.nx=w>=2560?480:360;p.ny=w>=2560?320:240;}
   if(const char *g=getenv("GRID"))sscanf(g,"%ux%u",&p.nx,&p.ny);      // 量耗时用：格数
   // 还有两张疏的：浪不大时一格十个像素也看不出，浪一大（白沫的边会变肥）就换回密的，见 sea_draw.mm
   const simd_uint2 loose[3]={{p.nx,p.ny},{288,192},{240,160}};
   for(int k=0;k<3;k++){
   auto &net=nets120[k];net={};if(k&&((!duel&&!atSea())||w>=2560||p.nx<=loose[k].x))continue;net.nx=loose[k].x;net.ny=loose[k].y;
   // Blocks of twelve by sixteen cells: the machine still remembers the row
   // above and works out a point once, where a strip as wide as the sea asks
   // for every point twice. Bands follow each other, so the foot can be cut.
   vector<unsigned> ids;ids.reserve(6*net.nx*net.ny);
   for(unsigned band=0;band<net.ny;band+=16)for(unsigned side=0;side<net.nx;side+=12)
      for(unsigned y=band;y<min(band+16u,net.ny);y++)for(unsigned x=side;x<min(side+12u,net.nx);x++){
         unsigned i=y*(net.nx+1)+x,j=i+net.nx+1;
         for(unsigned k:{i,j,i+1,i+1,j,j+1})ids.push_back(k);
      }
   net.indices=shelf_bytes(dev,ids.data(),4*ids.size());
   }
   net120=0;
   Cmd cb=[queue commandBuffer];
   if(newNoise){auto e=[cb computeCommandEncoder];
   [e setComputePipelineState:noise3];[e setTexture:volume atIndex:0];[e dispatchThreads:MTLSizeMake(128,128,128) threadsPerThreadgroup:MTLSizeMake(8,8,4)];
   [e setComputePipelineState:noise2];[e setTexture:noise atIndex:0];[e dispatchThreads:MTLSizeMake(512,512,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[e endEncoding];}
   auto bl=[cb blitCommandEncoder];
   if(newNoise){[bl generateMipmapsForTexture:noise];[bl generateMipmapsForTexture:volume];}[bl generateMipmapsForTexture:marco];[bl endEncoding];[cb commit];[cb waitUntilCompleted];
   if(newNoise){shelf_put(@"volume",volume);shelf_put(@"noise",noise);}
 }
// 每格从头画的：放掉再开，下一格画出来一样
void Sea::pictures(){
   targets();if(sweeps70())nearWater70=make(W,H,MTLPixelFormatBGRA8Unorm);
   shadowRoom();
   reflection=make(768,432,MTLPixelFormatBGRA8Unorm,1,1,true);mirrorDepth=make(768,432,MTLPixelFormatDepth32Float);
   if(duel)under83=make(768,432,MTLPixelFormatBGRA8Unorm,1,1,true);
#ifdef VOYAGE97
   shoreMirror=make(512,288,MTLPixelFormatBGRA8Unorm,1,1,true);
#endif
   active=[dev newBufferWithLength:640*400*4 options:MTLResourceStorageModePrivate];
   scratch=[dev newBufferWithLength:N*N*3*sizeof(Wave) options:MTLResourceStorageModePrivate];
   light=make(lightSide,lightSide,MTLPixelFormatR8Unorm,1,1,true);air=make(640,320,MTLPixelFormatR8Unorm);
   dome();
}
// 照窗口的高矮比备云图。折叠屏翻开、窗口拉高了要重来：天露得更高，旧图不够，天顶会拖出竖条
void Sea::dome(){
   // 云图管一整圈，横竖一样密，画面当中一个单位宽摆多少格照旧：整幅 800：云本来就软，跟 1280 比放大两倍也分不出，星星另画在上屏那道（SKYWIDE 可以改回来比）。圈长要能被 4、3 整除，错开的花纹首尾才接得上。这会儿 p.width 还没填，slope() 用不了
   {const double wide=double(W)/H*.5625,tall=min(1.,wide),dense=min(getenv("SKYWIDE")?atoi(getenv("SKYWIDE")):800,W)*1.015*tall*H/W;domeSpan=.75/tall;      // 4:3 的屏幕上下看得更开
    skytex=make(int(round(dense*2*M_PI/96))*96,int(ceil(dense*domeSpan/8))*8,MTLPixelFormatRGBA8Unorm);}
   domeShape=double(W)/H;domeHi=domeLo-1;newSky=true;cloudHistory=nil;
}
// 上面那些，加上接着上一格往下算的：水面的起伏、痕迹、泡沫、浪尖的飞沫
void Sea::surfaces(){
   if(rehearse120){auto d=[MTLHeapDescriptor new];d.size=24<<20;d.storageMode=MTLStorageModePrivate;d.hazardTrackingMode=MTLHazardTrackingModeTracked;sham120=[dev newHeapWithDescriptor:d];}      // 装得下里头最大的一张就行，装不下的照常开
   pictures();poolSurf86();
   drops=[dev newBufferWithLength:640*400*32 options:MTLResourceStorageModePrivate];busy=[dev newBufferWithLength:640*400*2 options:MTLResourceStorageModePrivate];
#ifdef VOYAGE97
   sunDepth=make(2048,1280,MTLPixelFormatDepth16Unorm);
   lanes87=make(512,512,MTLPixelFormatRG16Float);
#endif
   for(auto &a:wakes74)a=make(384,384,MTLPixelFormatRGBA16Float);
   dis=make(N,N,MTLPixelFormatRGBA16Float,3,1,true);swell126=0;
   for(auto& m:maps)m=make(N,N,MTLPixelFormatRGBA16Float,3,1,true);
   for(auto& m:history)m=make(1024,1024,MTLPixelFormatRG16Float);
   sham120=nil;
}
// 接着算的逐张走一遍。放掉、寄存、取回都用这一张单子
template<class F> void Sea::waters(F f){
   for(auto *a:{wave86,wood86,froth86,roll86,wakes74,maps,history})for(int i=0;i<2;i++)f(a[i]);
   for(__strong Tex *t:{&band86,&skin86,&seen86,&warp86,&wakeSlope,&dis})f(*t);
#ifdef VOYAGE97
   for(__strong Tex *t:{&sunDepth,&lanes87})f(*t);
#endif
   f(beadPool86);f(drops);f(busy);
}
// 船上的火，船和桅帆在水里搅出的坑
template<class F> void Sea::wounds(F f){
   for(auto &b:blaze85)for(__strong Tex *t:{&b.vel,&b.gas,&b.press,&b.coarse})f(*t);
   for(auto &c:cuts88)f(c.touch),f(c.stir);
   for(auto &w:wrecks97)for(__strong Tex *t:{&w.pool,&w.ground,&w.skin})f(*t);
}
template<class... T> static void bin120(NSMutableArray<id<MTLResource>> *a,T &...t){((t&&t.storageMode!=MTLStorageModeMemoryless?[a addObject:t]:(void)0,t=nil),...);}
// 自己那份画面全放掉，船位、天色、账都不动。keep：回来要接着原来那一格（单挑），水面和火先原样寄存；不要就从平水面重来（航行让给海战）。
// 显卡手上还没画完的，它自己攥着，画完才真的放
void Sea::shed(bool keep){
   if(shed97)return;shed97=true;if(keep)park();drop();
   if(keep)return;
   auto a=[NSMutableArray<id<MTLResource>> new];waters([&](auto &t){bin120(a,t);});gone(a);for(auto &e:escorts)e.rowers=e.palette=e.cloth=e.body=e.paint=nil;keepFleet(0);
}
// 海战提前造好、等着开打的这一阵：画布都放掉，船模留着。开打时照窗口的大小重开，和刚造好的一样
void Sea::rest(){if(shed97)return;shed97=true;drop();auto a=[NSMutableArray<id<MTLResource>> new];waters([&](auto &t){bin120(a,t);});gone(a);}
void Sea::wake(int w,int h){
   if(!shed97){resize(w,h);return;}
   shed97=false;W=w;H=h;p.width=w;p.height=h;newSky=true;haveShadows62=lightPrior66=false;surfaces();for(auto &e:escorts)if(e.body)shadowRoom(e);
#ifdef VOYAGE97
   if(native97)nativeColor=make(W,H,MTLPixelFormatBGRA8Unorm);shadeAfresh();back98=true;cachedSun=0;
#endif
   cut86=true;
}
// 置空还不算还：驱动把每批命令用过的画布记在名单上，等下一批重用才清，画面一停就一直挂着。所以交到这里：排在手上所有活后头，画完就声明内容不要了，当场还。
// 只交自己开的、再也不用的；别人递进来的（target84）和别处的别名（depth84）只置空
void Sea::gone(NSArray<id<MTLResource>> *a){
   if(!a.count)return;Cmd c=[queue commandBuffer];[c addCompletedHandler:^(id<MTLCommandBuffer>){for(id<MTLResource> r in a)if(!r.heap)[r setPurgeableState:MTLPurgeableStateEmpty];}];[c commit];
}
void Sea::drop(){
   auto a=[NSMutableArray<id<MTLResource>> new];target84=depth84=nil;
   bin120(a,bare,seat,seatDepth,tint);for(auto &n:nets120)bin120(a,n.place,n.mesh);levels120=nil;
   bin120(a,msColor,depth,nearWater70,castMap,clothDepth,solidDepth,reflection,mirrorDepth,under83,light,air,skytex);domeHi=domeLo-1;
#ifdef VOYAGE97
   bin120(a,shoreInk9,shoreFar9);kept9=0;
#endif
   bin120(a,active,scratch,cloudHistory);
   for(auto &s:spare85)bin120(a,s.vel,s.gas,s.press,s.div,s.block);bin120(a,spill85,spareTouch88,spareStir88);
   bin120(a,bank84,smoke84,lit84,sparse84,low84,range84);for(__strong Tex &t:depths84)bin120(a,t);depths84.clear();
   for(auto &e:escorts)bin120(a,e.depthMap,e.clothDepth,e.solidDepth);
#ifdef VOYAGE97
   native97=nativeColor!=nil;bin120(a,nativeColor,shoreMirror,craftShade);
#endif
   gone(a);
}
// 整片海不要了：画布、水面、火和船伤那几样都还掉，再拆
void Sea::scrap(){drop();auto a=[NSMutableArray<id<MTLResource>> new];waters([&](auto &t){bin120(a,t);});wounds([&](auto &t){bin120(a,t);});gone(a);}
void Sea::refill(int s,float time,unsigned frame){
   if(!shed97)return;shed97=false;newSky=true;haveShadows62=lightPrior66=false;
#ifdef VOYAGE97
   if(native97)nativeColor=make(W,H,MTLPixelFormatBGRA8Unorm);
   shadeAfresh();
#endif
   if(duel){keepFine121(~0ull);pictures();unpark();for(auto &e:escorts)if(e.body)shadowRoom(e);for(auto &t:litAt109)t=0;litSelf109=0;drawn116=~0u;return;}      // 影子图是新开的空白，头一格全画
   // 水面上原来的痕迹不要了（back98），影子从头画。走一格不动的，把船模也装上
   surfaces();cut86=true;
#ifdef VOYAGE97
   back98=true;cachedSun=0;
#endif
   Cmd c=draw(s,time,0,frame,nil,nil,nil,true);[c waitUntilCompleted];
}
// 寄存：抄进一块映射着临时文件的内存，系统不把它算在程序头上，抄回来一个数不差。文件一开就删名，程序怎么退都不留下；
// 盘上先占好地方，占不到（盘满了）就不寄存，那几张图照旧留在显卡上
static size_t texel(MTLPixelFormat f){switch(f){case MTLPixelFormatRGBA32Float:return 16;case MTLPixelFormatRGBA16Float:return 8;case MTLPixelFormatRG16Float:case MTLPixelFormatR32Float:return 4;case MTLPixelFormatR16Float:case MTLPixelFormatDepth16Unorm:return 2;default:return 0;}}
template<class F> static size_t slices(Tex t,F f){                   // 一张图的每层、每级小图：在文件里从哪儿起，多大
   size_t at=0;const size_t one=texel(t.pixelFormat);
   for(NSUInteger l=0;l<t.arrayLength;l++)for(NSUInteger m=0;m<t.mipmapLevelCount;m++){
     const MTLSize s=MTLSizeMake(max<NSUInteger>(1,t.width>>m),max<NSUInteger>(1,t.height>>m),max<NSUInteger>(1,t.depth>>m));f(at,l,m,s,s.width*one);at+=s.width*s.height*s.depth*one;}
   return at;
}
void Sea::park(){
   auto &k=parked;size_t size=0;auto big=[](auto t){if constexpr(std::is_same_v<decltype(t),Tex>)return t&&texel(t.pixelFormat)?slices(t,[](auto...){}):size_t(0);else return t?size_t(t.length):size_t(0);};
   auto add=[&](auto &t){size+=big(t)+255&~size_t(255);};waters(add);wounds(add);size=size+vm_page_size-1&~size_t(vm_page_size-1);
   std::string name=[NSTemporaryDirectory() stringByAppendingPathComponent:@"seaXXXXXX"].fileSystemRepresentation;const int file=mkstemp(name.data());if(file<0)return;unlink(name.c_str());
   fstore_t room={F_ALLOCATEALL,F_PEOFPOSMODE,0,off_t(size),0};void *p=MAP_FAILED;if(fcntl(file,F_PREALLOCATE,&room)!=-1&&!ftruncate(file,size))p=mmap(nullptr,size,PROT_READ|PROT_WRITE,MAP_SHARED,file,0);close(file);if(p==MAP_FAILED)return;
   Buf to=[dev newBufferWithBytesNoCopy:p length:size options:MTLResourceStorageModeShared deallocator:nil];if(!to){munmap(p,size);return;}
   k.room=p;k.size=size;size_t at=0;Cmd c=[queue commandBuffer];auto b=[c blitCommandEncoder];
   auto a=[NSMutableArray<id<MTLResource>> new];
   auto put=[&](auto &t){const size_t n=big(t);if(!n){k.all.push_back({nil,0});return;}      // 眼下没有的、认不得格式的，原样不动
     if constexpr(std::is_same_v<std::decay_t<decltype(t)>,Tex>){
       slices(t,[&](size_t o,NSUInteger l,NSUInteger m,MTLSize s,size_t row){[b copyFromTexture:t sourceSlice:l sourceLevel:m sourceOrigin:MTLOriginMake(0,0,0) sourceSize:s toBuffer:to destinationOffset:at+o destinationBytesPerRow:row destinationBytesPerImage:row*s.height];});
       auto d=[MTLTextureDescriptor new];d.textureType=t.textureType;d.pixelFormat=t.pixelFormat;d.width=t.width;d.height=t.height;d.depth=t.depth;d.arrayLength=t.arrayLength;d.mipmapLevelCount=t.mipmapLevelCount;d.usage=t.usage;d.storageMode=t.storageMode;k.all.push_back({d,n});
     }else{[b copyFromBuffer:t sourceOffset:0 toBuffer:to destinationOffset:at size:n];k.all.push_back({nil,n});}
     at+=n+255&~size_t(255);bin120(a,t);};
   waters(put);wounds(put);[b endEncoding];[c commit];[c waitUntilCompleted];gone(a);
}
void Sea::unpark(){
   auto &k=parked;if(!k.room)return;
   Buf from=[dev newBufferWithBytesNoCopy:k.room length:k.size options:MTLResourceStorageModeShared deallocator:^(void *p,NSUInteger n){munmap(p,n);}];size_t at=0,i=0;Cmd c=[queue commandBuffer];auto b=[c blitCommandEncoder];
   auto get=[&](auto &t){auto &o=k.all[i++];if(!o.size)return;
     if constexpr(std::is_same_v<std::decay_t<decltype(t)>,Tex>){
       t=[dev newTextureWithDescriptor:o.d];slices(t,[&](size_t q,NSUInteger l,NSUInteger m,MTLSize s,size_t row){[b copyFromBuffer:from sourceOffset:at+q sourceBytesPerRow:row sourceBytesPerImage:row*s.height sourceSize:s toTexture:t destinationSlice:l destinationLevel:m destinationOrigin:MTLOriginMake(0,0,0)];});
     }else{t=[dev newBufferWithLength:o.size options:MTLResourceStorageModePrivate];[b copyFromBuffer:from sourceOffset:at toBuffer:t destinationOffset:0 size:o.size];}
     at+=o.size+255&~size_t(255);};
   waters(get);wounds(get);[b endEncoding];[c commit];k={};      // 那块内存由显卡抄完以后自己还
}
