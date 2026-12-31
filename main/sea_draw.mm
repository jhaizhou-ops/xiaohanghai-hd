// 出一帧画
#include "sea.h"
namespace Hulls{                                             // 各船型的船壳剖面。原是着色器用的表，这里借来，给水面着色器只交旗舰那一条
typedef simd_float2 float2;
#define constant static const
#define float2(a,b) simd_make_float2(a,b)
#include "model/sections.inc"
#undef float2
#undef constant
}
Cmd Sea::draw(int s,float time,float dt,unsigned frame,Tex out,Buf read,id<CAMetalDrawable> drawable,bool simOnly,unsigned seedStart){
   p.t=.82f*time;p.dt=.82f*dt;p.frame=frame;
#ifdef VOYAGE97
   mode97=s;
#endif
   s=climateStep(s,time,dt,frame);
   p.scene=s;lean130=display_fine()==LOOK_OLD;const float slow130=lean(1)?.09f:.045f;
   bool spindrift=caps77||spectrumMix.y+spectrumMix.z>.015f;
   if(duel&&dt<=0&&frame>=45)freeze111();else
   advance(time,dt,frame);
   colours127(dt);
#ifdef VOYAGE97
   setShadowProjection();
#endif
   if(blind114&&duel&&simOnly&&frame>45)return nil;      // 只推算船位，不上显卡：查压岸用，炮弹落点不算，见 qa/岸/查.py
   if(duel)span85+=dt;unseen120=simOnly;
   shutterStep70();
   // Live cuts and replays use a short transient history.
   // Preserve the entire CPU navigation, trim and formation pre-roll. Start
   // the new local wave field on an even parity step, never on stale buffers.
   if(simOnly && seedStart){
      if(frame<seedStart)return nil;
      if(frame==seedStart){
         p.frame=0;
         EACH104(j)escorts[j].view.frame=0;
         tick=seedStart;
      }
   }
   // Slopes, crests and old froth are only looked at. A battle's tick between
   // two pictures leaves its time and its way to the next one.
#ifdef VOYAGE97
   simd_float2 delta74={p.travelStep.x*p.world.z+p.travelStep.y*p.world.w,
                             p.travelStep.y*p.world.z-p.travelStep.x*p.world.w};
#else
   simd_float2 delta74=p.move;
#endif
   since104.time+=p.dt;since104.shift+=p.shift;since104.move+=p.move;since104.way+=delta74;
   // 海战里时间停着、这一刻已经整张画过：浪形是现成的。泡沫和水滴跟着镜头铺，照样得走
   const bool still116=duel&&!simOnly&&dt<=0&&frame>=46&&drawn116==frame&&lightPrior66&&!newSky;
   const bool looked104=!simOnly||!frame||since104.time>.03f;
   if(looked104){
      // Keep the history on a water-aligned lattice at two hull units per cell.
      residual74=p.frame?residual74+.5f*since104.way:simd_float2{};
      simd_float2 cells74={roundf(residual74.x),roundf(residual74.y)};
      residual74-=cells74;
      p.far74={residual74.x,residual74.y,cells74.x,cells74.y};
      face104^=1;
   }
   auto view104=p;view104.dt=since104.time;view104.shift=since104.shift;view104.move=since104.move;
   if(looked104)since104={};
   // 碎浪留下的白沫隔一张画才算，欠的时间和镜头挪动攒到下一次；没算的那张照镜头挪了多少去取
   auto &owe=foam120;bool foams120=looked104;simd_float4 late120={0,0,1,0};
#ifdef VOYAGE97
   const simd_float2 t120={p.travelStep.x,p.travelStep.y},r120={p.travelStep.z,p.travelStep.w};const auto turned120=[&](simd_float2 v){return simd_float2{r120.x*v.x-r120.y*v.y,r120.y*v.x+r120.x*v.y};};
   owe.time+=p.dt;owe.shift+=p.shift;owe.move+=p.move;owe.step=t120+turned120(owe.step);owe.turn=turned120(owe.turn);
   if(lofty97()){foams120=false;owe.late=true;}else foams120&=frame<45||owe.late||owe.time>(Thrift::own()||lean(1)?.045f:.02f);foamy120=foams120;      // 安卓慢了也照样隔一张：原来一格过 20 毫秒就改回张张算，越赶不上活越多
#endif
   Cmd cb=[queue commandBuffer];Tex map=maps[face104];
   if(duel){page97++;ground85Pass(cb,dt);touchPass88(cb,dt);}
   auto e=[cb computeCommandEncoder];[e setBytes:&p length:sizeof(p) atIndex:0];
   // The swell runs on one clock through a voyage and the battles in it.
   auto swell97=p;swell97.t+=phase97;[e setBytes:&swell97 length:sizeof(p) atIndex:0];
   [e setComputePipelineState:fft];[e setBuffer:seed[0] offset:0 atIndex:1];for(int i=1;i<4;i++)[e setBuffer:seed[i] offset:0 atIndex:6+i];[e setBuffer:scratch offset:0 atIndex:2];[e setTexture:dis atIndex:0];
   // 最大那层浪三百多米一格，六十分之一秒只走一两厘米：平常的海隔一张推一回。大风浪、赶路、画面慢的时候张张推
   const bool slow126=swell126==1&&dt>0&&dt<(Thrift::own()?.036f:.02f)&&p.rough<.44f&&(!Thrift::own()||foams120);if(!still116)swell126=slow126?2:1;      // 安卓：铺白沫的那张不推大浪，两样重活错开
   const bool rest97=lofty97()&&(frame&1);                    // 高处：最小那层浪不推，另两层隔一张推一回
   if(!still116&&!rest97)for(unsigned a=0;a<2;a++){const unsigned a126=a|(slow126&&!lofty97()?16u:0u);[e setBytes:&a126 length:4 atIndex:3];[e dispatchThreadgroups:MTLSizeMake(N,lofty97()||slow126?2:3,1) threadsPerThreadgroup:MTLSizeMake(N/4,1,1)];}
   [e setBytes:&p length:sizeof(p) atIndex:0];

   if(looked104){
   [e setBytes:&view104 length:sizeof(p) atIndex:0];
   [e setComputePipelineState:grad];[e setTexture:maps[1-face104] atIndex:1];[e setTexture:map atIndex:2];
   [e dispatchThreads:MTLSizeMake(N,N,3) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
   if(foams120){
   auto foam=view104;owe.face^=1;
#ifdef VOYAGE97
   foam.dt=owe.time;foam.shift=owe.shift;foam.move=owe.move;foam.travelStep={owe.step.x,owe.step.y,owe.turn.x,owe.turn.y};foam.frame=p.frame?1+owe.count++%2:0;
#endif
   const unsigned face=owe.face,count=owe.count;owe={};owe.face=face;owe.count=count;[e setBytes:&foam length:sizeof(p) atIndex:0];
   [e setComputePipelineState:breaks];[e setTexture:map atIndex:0];[e setTexture:history[1-owe.face] atIndex:1];
   [e setTexture:history[owe.face] atIndex:2];[e setTexture:noise atIndex:3];
   [e dispatchThreads:MTLSizeMake(1024,1024,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
   }else owe.late=true;
#ifdef VOYAGE97
   {const auto q=owe.step*p.scale,far=simd_float2{owe.turn.x*q.x+owe.turn.y*q.y,owe.turn.x*q.y-owe.turn.y*q.x}+owe.shift-owe.move*p.scale;late120={far.x,far.y,owe.turn.x,owe.turn.y};}
#endif
   [e setBytes:&p length:sizeof(p) atIndex:0];
   }
   if(!caravel){
   [e setComputePipelineState:clothPS];[e setBuffer:fabric offset:0 atIndex:1];
   [e dispatchThreadgroups:MTLSizeMake(16,1,1) threadsPerThreadgroup:MTLSizeMake(221,1,1)];
   [e setComputePipelineState:linePS];
   [e dispatchThreadgroups:MTLSizeMake(34,1,1) threadsPerThreadgroup:MTLSizeMake(13,1,1)];
   }
   bindSample(e,cb,dt);
   if(rowed104()){[e endEncoding];auto many=[cb computeCommandEncoderWithDispatchType:MTLDispatchTypeConcurrent];rowEscorts104(many);[many endEncoding];
     e=[cb computeCommandEncoder];[e setBytes:&p length:sizeof(p) atIndex:0];[e setBuffer:load104 offset:0 atIndex:6];}
#ifdef VOYAGE97
   bindHarbour(e);
#endif
   [e setComputePipelineState:crafted(0)?ownRun(pose,@"solvePose"):worn98[0]?scars98.pose:pose];[e setTexture:dis atIndex:0];[e setTexture:seen86 atIndex:6];[e setBuffer:motion offset:0 atIndex:1];
   [e dispatchThreads:MTLSizeMake(32,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
   if(rows(0))rowStep(e,motion,rowers,0);
   if(!simOnly&&p.duty)poseWatch(e,crew,&p);                   // 姿势当场从时间和船身算，不靠上一拍
   if(duel){stepSink85(e,frame);bindTears81(e);}
   if(duel)bindCuts88(e,13,20);
#ifdef VOYAGE97
   stepVoyage86(e,dt);
#else
   stepSurf86(e,dt);
#endif
   rowTrails(e);
   [e setBuffer:motion offset:0 atIndex:1];
   [e setComputePipelineState:craftedSea(0)?ownRun(washPS,@"paintWash"):washPS];[e setBuffer:marks offset:0 atIndex:2];[e setTexture:dis atIndex:0];[e setTexture:seen86 atIndex:1];
   [e dispatchThreads:MTLSizeMake(512,1,1) threadsPerThreadgroup:MTLSizeMake(128,1,1)];
   if(caravel!=1){
   [e setComputePipelineState:portPS];
   [e dispatchThreads:MTLSizeMake(60,1,1) threadsPerThreadgroup:MTLSizeMake(60,1,1)];
   }
   [e setComputePipelineState:craftedSea(0)?ownRun(drainPS,@"drainDeck"):drainPS];
   [e dispatchThreads:MTLSizeMake(140,40,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
   if(stern104()){
     [e endEncoding];
     auto many=[cb computeCommandEncoderWithDispatchType:MTLDispatchTypeConcurrent];
     updateEscorts(many);if(duel)measureCrowns(many,!simOnly);
     [many endEncoding];
     e=[cb computeCommandEncoder];[e setBytes:&p length:sizeof(p) atIndex:0];
     if(duel){bindTears81(e);bindCuts88(e,13,20);sampleMasts52(e);}
   }
   // Drops are released by the clock: the next picture catches up on them.
   if(spindrift&&!simOnly&&!lofty97()){
     [e setBuffer:active offset:0 atIndex:4];[e setBuffer:drawArgs offset:0 atIndex:5];
     [e setComputePipelineState:reset];[e dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];
     [e setTexture:seen86 atIndex:2];
#ifdef VOYAGE97
     [e setTexture:(depths?:planet) atIndex:3];
#endif
     [e setComputePipelineState:launch];[e setBuffer:drops offset:0 atIndex:1];[e setBuffer:busy offset:0 atIndex:6];[e setTexture:dis atIndex:0];[e setTexture:history[foam120.face] atIndex:1];[e setBytes:&late120 length:sizeof(late120) atIndex:7];
     [e dispatchThreads:MTLSizeMake(640*400,1,1) threadsPerThreadgroup:MTLSizeMake(256,1,1)];
   }

   if(duel)updateEntry81(e);
   if(looked104){
   [e setBytes:&view104 length:sizeof(p) atIndex:0];
   if(craftedSea()){bindKin(e);[e setComputePipelineState:ownRun(carry74,@"carry74")];}else [e setComputePipelineState:carry74];[e setBytes:surf86 length:sizeof(surf86) atIndex:9];
   [e setTexture:wakes74[1-face104] atIndex:0];
   [e setTexture:seen86 atIndex:1];[e setTexture:wakes74[face104] atIndex:2];[e setTexture:noise atIndex:3];
   [e dispatchThreads:MTLSizeMake(384,384,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
   [e setBytes:&p length:sizeof(p) atIndex:0];
   }
   if(duel&&frame>=45&&(probe34||simOnly||frame<45+skip34)){
     // Run the real sea, rig, rowing, door, shot and damage solvers while
     // seeking. Only the final colour/shadow passes are omitted.
     levers34(e,frame-45);[e endEncoding];
     auto bl=[cb blitCommandEncoder];collectBattery(bl,cb);[bl endEncoding];
   if(frame>=45 && Chart::oared(caravel) && getenv("ROW_DUMP")){
      auto buf=[dev newBufferWithLength:rowers.length options:MTLResourceStorageModeShared];
      auto b=[cb blitCommandEncoder];[b copyFromBuffer:rowers sourceOffset:0 toBuffer:buf destinationOffset:0 size:rowers.length];
      [b endEncoding];[cb commit];[cb waitUntilCompleted];if(cb.error)abort();
      FILE* f=fopen(getenv("ROW_DUMP"),frame==45?"wb":"ab");fwrite(buf.contents,1,(caravel>=16&&getenv("ROW_ALL")?512+2*rowCount(caravel)*12:2*rowCount(caravel)*(caravel==13&&getenv("ROW_ALL")?28:16))*64,f);fclose(f);return cb;
   }
     log120(cb);
     [cb commit];return cb;
   }
   if(simOnly){newSky=true;[e endEncoding];log120(cb);[cb commit];return cb;}
   // Schedules spread over several pictures count pictures, not ticks.
   const unsigned picture85=duel?shown85++:frame;drawn116=frame;
   const float span116=span85;                             // 影子图跟着船走，船只是轻晃：画得再慢也照样轮着画，不然越慢画得越多
#ifdef VOYAGE97
   // 画的时候 travelStep 改说碎浪那张图比镜头晚了多少；出了这张画还原
   struct Back120{simd_float4 &at,was;~Back120(){at=was;}} back120{p.travelStep,p.travelStep};
   p.travelStep=late120;
#endif
   showSurf86(e);
#ifdef VOYAGE97
   if(p.chart.w && lisbon){if(p.worldWeight>.8f)prepareCrowd(e);else inView=0;}
   coastTypes(e);sampleLand(e,cb);placeReefs(e);dumpShore(e,cb);solveHarbour(e);
#endif
   if(duel)packEntry81(e);
   [e endEncoding];
   shrink(cb,dis,map);
   if(duel){auto bl=[cb blitCommandEncoder];collectBattery(bl,cb);[bl endEncoding];}
   // The sky follows its rays one reading at a time and leaves most of the
   // machine idle. In a pass of its own the hulls' maps are drawn meanwhile.
   // 云图是一整圈天，见 ocean.metal 的 skyLook。这一格镜头朝哪边、露出多高
#ifdef VOYAGE97
   const double view119=nav.view;
#else
   const double view119=0;
#endif
   const double looked97=remainder(view119-domeView,2*M_PI);domeAt+=looked97/(2*M_PI);domeView=view119;if(fabs(domeAt)>4096)domeAt=remainder(domeAt,1.),newSky=true;
   p.dome.x=float(domeAt-floor(domeAt));
   {const float eye=min(p.eye,25.f);p.dome.z=newSky||!frame||fabsf(eye-p.dome.z)>6?eye:p.dome.z+(p.dt>0?.03f:0)*(eye-p.dome.z);}      // 眼睛高低变了云跟着挪，慢慢跟，不然新旧格子错开
   const int tall=int(skytex.height);p.dome.y=domeSpan;
   const int top119=max(0,tall-4*int(ceil((max({.04f,p.skyFloor,horizonLine()})/focal()/domeSpan*tall+2)/4)));p.dome.w=(top119+.5f)/tall;
   EACH104(k)escorts[k].view.dome=p.dome;
#ifdef VOYAGE97
   {const float big=p.scale*focal()/max(p.distance,1.f);static const bool whole=getenv("MIX116")&&!atoi(getenv("MIX116"));if(duel||p.drydock||p.skyFloor>0||big>.0118f)plain116=false;else if(big<.0106f)plain116=true;
    if(whole||duel||p.drydock||p.skyFloor>0||big>.0150f)mixed116=false;else if(big<.0135f)mixed116=true;}      // 标题那条船占得大，用细的
#endif
   auto air72=[cb computeCommandEncoder];[air72 setBytes:&p length:sizeof(p) atIndex:0];
   // 海战里时间停住（推近切白刃战、暂停下令）：天和船影都没变，只有镜头在动，沿用上一格。以前时间一停反倒每格整张重算
   const bool held116=duel&&dt<=0&&frame>=46&&lightPrior66&&!newSky;
   const bool rest130=lean(2)&&picture85&1&&!newSky&&lightPrior66&&frame&&p.dt<.045f&&p.climate.y<=.015f&&simd_length((p.airOffset-airPrior66))<60.f;const unsigned round130=lean(2)?picture85/2:picture85;      // 歇的那张只补新转进来的天，别处用上一张的
   const bool calm105=oldWay120(64)||held116||rest130;
   [air72 setComputePipelineState:shadows];[air72 setTexture:volume atIndex:0];[air72 setTexture:light atIndex:1];
   // 云影图钉在云上，镜头走、转都不用重铺。十六格更新一遍；换场景、跳时辰、太阳猛一挪才整张铺
#ifdef VOYAGE97
   const simd_float3 sun97=sunChart97;
#else
   const simd_float3 sun97=p.orbit.xyz;
#endif
   const float gust119=simd_length(p.airOffset-airPrior66);const bool settled119=!getenv("SKYFULL")&&lightPrior66&&frame&&!newSky&&p.dt<.075f&&gust119<60.f&&simd_length(sun97-orbitPrior66)<.02f;
   lightPrior66=true;airPrior66=p.airOffset;orbitPrior66=sun97;
   const unsigned turn66=settled119?round130%16u:16u,lightSide66=settled119?lightSide/4:lightSide;
   [air72 setBytes:&turn66 length:4 atIndex:3];
   if(!calm105)[air72 dispatchThreads:MTLSizeMake(lightSide66,lightSide66,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
   if(p.skyTime.z>.05f){[air72 setComputePipelineState:shafts];[air72 setTexture:light atIndex:0];[air72 setTexture:air atIndex:1];
   if(!calm105||held116)[air72 dispatchThreads:MTLSizeMake(640,320,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
   }
   [air72 setComputePipelineState:cloud];[air72 setTexture:light atIndex:2];[air72 setTexture:volume atIndex:0];[air72 setTexture:skytex atIndex:1];
   bool clearDay=p.skyTime.y==1 && p.skyTime.z==0 && p.orbit.w<.00001f && p.climate.y<.00001f && p.climate.w<.00001f && p.overcast<.98f;
   // Only distant, normally moving daylight clouds can use the longer cycle.
   // Seed all pixels on lens jumps, after a stall, at launch or in lightning.
   bool rainLayer=p.climate.y>.015f;
   static const bool full119=getenv("SKYFULL");const bool resetSky=full119||!held116&&(newSky||frame==0||p.dt>.075f||rainLayer!=rainySky||(!rainLayer&&p.climate.w>.006f));
   rainySky=rainLayer;newSky=false;
   // 平常十六格补一遍；快进时云跑得快，四格一遍
   // 天正在变时也是：云没怎么挪，厚薄明暗却一张一个样，新旧格子一深一浅，露一片网点
   const bool turning119=simd_reduce_max(simd_abs(skyState-skyPrior119))>.0004f;skyPrior119=skyState;
   const bool slow119=p.dt<=slow130&&!turning119&&gust119<.25f&&(tall-top119)*domeSpan<.18f*tall;      // 抬头看得见头顶的云时也是：近，挪得快，十六格一遍新旧错得开
   // 雨天的云另存一份，几兆：下雨才开，雨停就放。刚下、刚开的那一格上面已经定了整张重算，里头不会有没写过的
   if(!rainLayer)cloudHistory=nil;else if(!cloudHistory)cloudHistory=[dev newBufferWithLength:16*(skytex.width/3)*skytex.height options:MTLResourceStorageModePrivate];
   [air72 setBuffer:(cloudHistory?:drawArgs) offset:0 atIndex:10];
   // 看得见的是哪几列哪几行，两边多留一点给倒影。上一格就在图里的照轮着补，新露出来的当场算全
   const double ring=skytex.width,half=atan(1.16*slope())/(2*M_PI),lo=4*floor((domeAt-half)*ring/4),hi=min(lo+ring,4*ceil((domeAt+half)*ring/4));
   const auto sweep=[&](double a,double b,int up,int down,unsigned how,unsigned grain){
      if(b<=a||down<=up||oldWay120(64))return;const unsigned schedule=(rainLayer?32u:0u)+how;const simd_uint2 from={unsigned(a-ring*floor(a/ring)),unsigned(up)};
      [air72 setBytes:&schedule length:4 atIndex:3];[air72 setBytes:&from length:8 atIndex:4];
      [air72 dispatchThreads:MTLSizeMake((unsigned(b-a)+grain-1)/grain,(down-up+grain-1)/grain,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
   };
   if(resetSky||lo>=domeHi||hi<=domeLo)sweep(lo,hi,top119,tall,4,1);
   else{
      if(!calm105)sweep(lo,hi,top119,tall,slow119?64*(round130%16u+1)+5:round130%4u,slow119?4:2);
      sweep(lo,domeLo,top119,tall,4,1);sweep(domeHi,hi,top119,tall,4,1);sweep(max(lo,domeLo),min(hi,domeHi),top119,domeTop,4,1);
   }
   domeLo=lo;domeHi=hi;domeTop=top119;
   if(rainLayer&&!calm105){                                 // 闪电、雾、雨帘每格都照新的合
      const unsigned composite=16;const simd_uint2 from={unsigned(lo-ring*floor(lo/ring)),unsigned(top119)};
      [air72 setBytes:&composite length:4 atIndex:3];[air72 setBytes:&from length:8 atIndex:4];
      [air72 dispatchThreads:MTLSizeMake(unsigned(hi-lo),tall-top119,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
   }
   [air72 endEncoding];
   if(!calm105){auto sunlit=[cb blitCommandEncoder];[sunlit generateMipmapsForTexture:light];[sunlit endEncoding];}
#ifdef VOYAGE97
   imprintCoast(cb);projectBlocks(cb);updateSunDepth(cb);
#endif
   // When the direct source is fully occluded, neither the hull nor
   // the sea can receive its shadow. Keep the baked ambient volume.
   // At high refresh alternate the flagship maps with reflection and the two
   // pairs of escort light maps. They live in ship space, independent of
   // camera motion. Invalidate after cuts, swaps, dawn or a hidden frame.
   bool mirrorHeld69=mirror69.reuse(p,escorts,shot,((drawable && fastPanel49) || mirror69.test)
       && !p.drydock && count==4 && !duel && frame>46 && fleetFrame>2 && !resetSky
       && dt>0 && dt<.00975f && p.climate.w<.01f);
   if(mirror69.test && frame>=45)fprintf(stderr,"MIRROR69 %u %d\n",frame,int(mirrorHeld69));
   bool reuse62=((drawable && fastPanel49) || mirror69.shadowTest) && count==4 && !duel && !p.drydock
       && frame>46 && fleetFrame>2 && dt>0 && dt<.0115f && !resetSky
       && haveShadows62 && slot62==p.escortHulls && ships62==p.hull
       && scene62==shot && fabsf(remainderf(light62-p.skyTime.x,24))<.01f;
   haveShadows62=p.overcast<.98f && !duel && count==4 && !p.drydock;
   slot62=p.escortHulls;ships62=p.hull;scene62=shot;light62=p.skyTime.x;
   if(static const bool weigh=getenv("TALLY104");weigh&&frame%120==60){size_t mesh=0,thin=0,shade=0,own=0,maps=0;for(int i=0;i<Meshes34;i++){mesh+=(hullMesh[i]?hullMesh[i].length:0)+(hullIndex[i]?hullIndex[i].length:0);for(auto &q:thin120[i])thin+=q.index?q.index.length:0;}for(auto &s:shelter)if(s)shade+=s.allocatedSize;
     EACH104(j){auto &e=escorts[j];for(Buf b:{e.palette,e.body,e.cloth,e.paint,e.rowers})own+=b?b.length:0;for(Tex q:{e.depthMap,e.clothDepth,e.solidDepth})maps+=q?q.allocatedSize:0;}
     fprintf(stderr,"TALLY104 船 %d 条，全部 %.0f MB｜船模 %.0f 省料档 %.0f 遮光图 %.0f 各船自己的 %.0f 影子图 %.0f\n",count+1,dev.currentAllocatedSize/1048576.,mesh/1048576.,thin/1048576.,shade/1048576.,own/1048576.,maps/1048576.);}
   if(count120){fprintf(stderr,"真画 主 %zu 影 %zu 帆影 %zu 倒影 %zu 水 %zu\n",drawn120[0],drawn120[1],drawn120[2],drawn120[3],drawn120[4]);memset(drawn120,0,sizeof(drawn120));}
   if(held116)measure113();if(!duel)cruise120();
   const unsigned renew109=duel&&!held116?renewed109(picture85,span116<.1f):0;
   if(duel&&!held116){lit116=0;for(int j=0;j<count;j++)if(picture85-litAt109[j]<=4)lit116|=1u<<j;}
   // 航行时影子图隔一格一换：双数格画旗舰的，单数格画僚船的。图跟着船走，镜头怎么转都不碍事
   const bool rota97=!duel&&!p.drydock&&!resetSky&&dt>0&&dt<slow130&&lit97.frame+1==frame&&simd_equal(lit97.ships,simd_uint3{unsigned(p.hull),unsigned(p.escortHulls),unsigned(count+100*tows104)})&&lit97.shot==shot&&fabsf(remainderf(lit97.sun-p.skyTime.x,24))<.01f;      // 只拦跳时辰。天自己走的时候一格不到百分之二钟头，影子差不出半根缆绳
   lit97.frame=p.overcast<.98f?frame:~0u-1;lit97.shot=shot;lit97.sun=p.skyTime.x;lit97.ships={unsigned(p.hull),unsigned(p.escortHulls),unsigned(count+100*tows104)};
   unsigned due116=0;
   auto reuseLight62=[&](int j){
      if(lofty97()&&(int(frame)+j+1)%8)return true;                 // 高处：船影子图八张换一遍，轮着来
      if(held116){if(j<0||lit116>>j&1)return true;if(!idle97(j))due116|=1u<<j;return false;}      // 镜头凑近才头一回看得见的，补画她那张
      if(duel)return j>=0&&!(renew109>>j&1);
      if(rota97&&lean(4))return (int(frame)+j+1)%6!=0;                // 船影子六张换一遍：图跟着船走，船只是轻晃
      if(rota97&&j>=0&&(tiny104(j)||spared104(j)))return (frame+2*j)%6!=1;      // 别家的小船轮着来，六张画一回，也落在单数格
      if(rota97)return (frame&1)==(j<0?1u:0u);
      if(!reuse62 || mirror69.prime || j<0)return false;
      if(mirror69.wide)return mirror69.phase!=(j<2?1u:2u);
      return ((unsigned(j/2)^frame)&1u)!=0;
   };
   const bool turn116=duel&&!held116&&picture85>3&&picture85%2==0&&litSelf109+1==picture85&&span116<.1f||duel&&!held116&&lean(4)&&picture85>3&&picture85%4&&picture85-litSelf109<4;      // 海战里自家旗舰逢单数张画，敌旗舰逢双数张
   bool hold72=turn116||(lofty97()&&frame%8)?true:held116?reuseLight62(-1):rota97?reuseLight62(-1):reuse62 && haveShadows62 && mirror69.alternate;
   if(mirror69.shadowTest && frame>=45)fprintf(stderr,"SHADOW72 %u %d\n",frame,int(hold72));
   if(p.overcast<.98f){
   // 这一格要重画影子图的，先把眼前的船位抄到第三份：下几格拿它去对这张图（vessel.inc 的 slack）
   {id<MTLBlitCommandEncoder> b=nil;for(int j=-1;j<stern104();j=j<0?bow104():hop104(j)){if(j<0?hold72:reuseLight62(j)||idle97(j))continue;const Buf at=j<0?motion:escorts[j].body;if(!b)b=[cb blitCommandEncoder];[b copyFromBuffer:at sourceOffset:0 toBuffer:at destinationOffset:256 size:64];}[b endEncoding];}
   // Store optical depth for two cloth intersections and independently
   // keep the closest opaque object. Every ship uses its own local light space.
   for(int j=-1;j<stern104();j=j<0?bow104():hop104(j)){
     if(j<0?hold72:reuseLight62(j)||idle97(j))continue;
     Escort* other=j<0?nullptr:&escorts[j];
     auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
     for(int i=0;i<2;i++){
       auto attachment=pass.colorAttachments[i];
       attachment.texture=i?(other?other->solidDepth:solidDepth):(other?other->clothDepth:clothDepth);
       attachment.loadAction=MTLLoadActionClear;attachment.storeAction=MTLStoreActionStore;
       attachment.clearColor=MTLClearColorMake(96,TARGET_OS_SIMULATOR,96,TARGET_OS_SIMULATOR);
     }
     layerPass(cb,pass,other);
   }
   auto shadow=[MTLRenderPassDescriptor renderPassDescriptor];
   shadow.depthAttachment.texture=castMap;shadow.depthAttachment.loadAction=MTLLoadActionClear;shadow.depthAttachment.storeAction=MTLStoreActionStore;
   if(!hold72){litSelf109=picture85;auto sr=[cb renderCommandEncoderWithDescriptor:shadow];boat(sr,cast);castBeast(sr);[sr endEncoding];}
   EACH104(j){
     if(reuseLight62(j)||idle97(j))continue;
     shadow.depthAttachment.texture=escorts[j].depthMap;
     auto pass=[cb renderCommandEncoderWithDescriptor:shadow];boat(pass,cast,&escorts[j]);[pass endEncoding];
   }
   }
   lit116|=due116;
   // 倒影也隔一格一画，和僚船的影子错开；镜头在动就格格都画，它是照着镜头画的
   bool mirrorHeld=mirrorHeld69;
#ifdef VOYAGE97
   mirrorHeld|=rota97&&(frame&1)&&fabs(looked97)<1e-5&&fabsf(p.eye-lit97.eye)<.004f&&fabsf(p.horizon-lit97.horizon)<.00004f&&fabsf(p.scale-lit97.scale)<1e-6f&&simd_length(p.focus-lit97.focus)<.01f&&p.swift<=0.f;
#endif
   if(!mirrorHeld)lit97.eye=p.eye,lit97.horizon=p.horizon,lit97.scale=p.scale,lit97.focus=p.focus;
#ifdef VOYAGE97
   // 岸的倒影隔一格一画，和自家船的错开：水把它揉得很碎，差一格看不出。快进、猛转头时格格画
   const bool shored=(p.worldWeight>0||p.quayMirror>0)&&!lofty97(),shoreHeld=!oldWay(4)&&rota97&&!(frame&1)&&shored&&shoreAt97+1==frame&&p.swift<=0.f&&fabs(looked97)<.004;
   if(shored&&!shoreHeld&&!p.drydock){
      shoreAt97=frame;
      auto refl=[MTLRenderPassDescriptor renderPassDescriptor];refl.colorAttachments[0].texture=shoreMirror;refl.colorAttachments[0].loadAction=MTLLoadActionClear;refl.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,0);refl.colorAttachments[0].storeAction=MTLStoreActionStore;
      refl.depthAttachment.texture=shoreZ;refl.depthAttachment.loadAction=MTLLoadActionClear;refl.depthAttachment.storeAction=MTLStoreActionDontCare;
      auto coastPass=[cb renderCommandEncoderWithDescriptor:refl];
      if(p.worldWeight>0)drawCape(coastPass,landMirror);if(townGlass)drawFrontage(coastPass,true);drawMarks(coastPass,true);drawTraffic(coastPass,true);[coastPass endEncoding];
      auto small=[cb blitCommandEncoder];[small generateMipmapsForTexture:shoreMirror];[small endEncoding];
   }
#endif
   if(!p.drydock && !mirrorHeld && !lofty97()){
   auto refl=[MTLRenderPassDescriptor renderPassDescriptor];
   refl.colorAttachments[0].texture=reflection;refl.colorAttachments[0].loadAction=MTLLoadActionClear;refl.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,0);refl.colorAttachments[0].storeAction=MTLStoreActionStore;
   refl.depthAttachment.texture=mirrorDepth;refl.depthAttachment.loadAction=MTLLoadActionClear;refl.depthAttachment.storeAction=MTLStoreActionDontCare;
   auto rr=[cb renderCommandEncoderWithDescriptor:refl];boat(rr,mirror);EACH104(j)if(!idle97(j)&&!spared104(j)&&!((duel||alien104(j))&&small113[j+1]>=3))boat(rr,mirror,&escorts[j]);      // 海战里一个船身单位不到 6.6 个像素的船不画倒影：浪和白沫一搅，画不画看不出，三角却要再走一遍。航行里别家的船一样。门槛带回差，见 small120
   // 海怪不画倒影：水只在船边 36 格以内照这张图，海怪那个座是跳过的（vessel.inc 的 nearest47），画了整局最多万分之三的点有变
#ifdef VOYAGE97
   drawBuoys(rr,true);
#endif
   [rr endEncoding];
   // Alpha and reflected radiance filter together against transparent water.
   auto prefilter=[cb blitCommandEncoder];[prefilter generateMipmapsForTexture:reflection];[prefilter endEncoding];
   }
   bool drowning83=false;
   for(int k=0;k<=count&&duel;k++)drowning83|=p.wake51[k].x>0.f&&p.wake51[k].x<23.f;
   drowning83|=p.beast[0].w>0;
   if(drowning83){
      auto wet=[MTLRenderPassDescriptor renderPassDescriptor];
      auto img=wet.colorAttachments[0];img.texture=under83;
      img.loadAction=MTLLoadActionClear;img.clearColor=MTLClearColorMake(0,0,0,0);
      img.storeAction=MTLStoreActionStore;
      wet.depthAttachment.texture=mirrorDepth;
      wet.depthAttachment.loadAction=MTLLoadActionClear;
      wet.depthAttachment.storeAction=MTLStoreActionDontCare;
      auto wr=[cb renderCommandEncoderWithDescriptor:wet];
      for(int k=0;k<=count;k++)if(p.wake51[k].x>0.f&&p.wake51[k].x<23.f)boat(wr,transmit83,k?&escorts[k-1]:nullptr);
      drawTimbers52(wr,true);drawBeast(wr,beastWetPS);
      [wr endEncoding];
      auto mip=[cb blitCommandEncoder];[mip generateMipmapsForTexture:under83];[mip endEncoding];
   }
   auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
   auto color=pass.colorAttachments[0];color.loadAction=MTLLoadActionDontCare;
   // 画到哪。航行：窗口缩放那张，或直接上屏；慢了画进小一档的那张，画完放大
   const bool cruise=atSea();Tex sceneTarget=out;bool stretched=false;     // stretched：航行时画完要放大上屏
#ifdef VOYAGE97
   if(cruise){
     const bool exposed=surge.preset && nativeColor && p.surge.y>.002;
     if(exposed||(drawable && nativeColor && !(surge.preset && out.width==W)))sceneTarget=nativeColor;
     stretched=exposed||(drawable && nativeColor && sceneTarget!=out);
   }else if(out&&nativeColor&&W!=int(out.width)){sceneTarget=nativeColor;stretched=true;}      // 海战画小：和航行同一套
   shrunk123=stretched&&!cruise;
#endif
   bool sweep70=!cruise && p.surge.y>0.f && integrate70!=nil;
   bool post70=sweep70;
   if(post70)sceneTarget=nearWater70;
   if(samples>1){
     color.texture=msColor;color.resolveTexture=sceneTarget;color.storeAction=MTLStoreActionMultisampleResolve;
   }else{color.texture=sceneTarget;color.storeAction=MTLStoreActionStore;}
   pass.depthAttachment.texture=depth;pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.storeAction=MTLStoreActionDontCare;
   const bool smoke105=duel;
   if(smoke105){beginEffects84(cb,pass,sceneTarget);span85=0;}
#ifdef VOYAGE97
   stepOmen();
#endif
   unsigned rows=0;simd_uint4 ask97{};unsigned broad120=0;bool note97=false;
   // 粗糙度：平静 0.16，中浪 0.65，狂浪 1
   {static const char *fix=getenv("NET120");auto want=[&](float slack){return p.rough<.50f+slack?2:p.rough<.75f+slack?1:0;};
    if(net120<want(-.03f))net120=want(-.03f);else if(net120>want(.03f))net120=want(.03f);if(fix)net120=atoi(fix);if(oldWay120(4))net120=0;while(net120&&!nets120[net120].indices)net120--;}
   auto &net=nets120[net120];p.nx=net.nx;p.ny=net.ny;
   auto layWater=[&](id<MTLRenderCommandEncoder> r,PS pipe){
      [r setRenderPipelineState:pipe];[r setDepthStencilState:ztest];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:net.place offset:0 atIndex:3];
   };
   if(!p.drydock){
   // Leave an overscan margin for displacement at the foot of the screen.
   rows=p.orbit.w>.0001f?p.ny:min(p.ny,unsigned(ceilf(p.ny*(1.f-horizonLine()+.08f+.125f*p.rough)/1.085f)));
   // Below flat67.y = -1.152 the projection is pinned, even
   // under a crossing crest. Round outward and include a whole guard row.
   if(trimGrid77 && p.orbit.w>.0001f){
      float span=1.085f+.265f*p.orbit.w;
      rows=min(rows,1u+unsigned(ceilf(p.ny*max(.01f,1.076f-horizonLine())/span)));
   }
   rows=min(p.ny,(rows+15)/16*16);if(count120)drawn120[4]=4*rows*p.nx;
   if(!seat){
      auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRG16Uint width:W height:H mipmapped:NO];
      d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;seat=[dev newTextureWithDescriptor:d];
      d.pixelFormat=MTLPixelFormatDepth32Float;d.storageMode=MTLStorageModeMemoryless;d.usage=MTLTextureUsageRenderTarget;seatDepth=[dev newTextureWithDescriptor:d];
      tint=make(W,H,MTLPixelFormatBGRA8Unorm);bare=[dev newBufferWithLength:4*((W+15)/16)*((H+15)/16) options:MTLResourceStorageModePrivate];noted=0;
   }
   if(!net.mesh){net.mesh=make(p.nx+1,p.ny+1,MTLPixelFormatRGBA16Float,7);net.place=[dev newBufferWithLength:16*(p.nx+1)*(p.ny+1) options:MTLResourceStorageModePrivate];}
   auto m=[cb computeCommandEncoder];if(craftedSea()){bindKin(m);[m setComputePipelineState:ownRun(meshPS,@"waterMesh")];}else [m setComputePipelineState:meshPS];[m setBytes:&p length:sizeof(p) atIndex:0];
   [m setBuffer:motion offset:0 atIndex:1];[m setBuffer:poses97 offset:0 atIndex:2];[m setBuffer:net.place offset:0 atIndex:3];
   [m setTexture:dis atIndex:0];[m setTexture:light atIndex:1];[m setTexture:noise atIndex:2];[m setTexture:air atIndex:3];[m setTexture:seen86 atIndex:4];[m setTexture:map atIndex:5];[m setTexture:net.mesh atIndex:10];
#ifdef VOYAGE97
   [m setBytes:&omenSea length:sizeof(omenSea) atIndex:13];
   [m setTexture:(depths?:planet) atIndex:6];[m setTexture:planet atIndex:7];[m setTexture:approaches atIndex:8];[m setTexture:sunDepth atIndex:9];[m setTexture:types atIndex:12];
#endif
   [m dispatchThreads:MTLSizeMake(p.nx+1,rows+1,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
#ifdef VOYAGE97
   floatBuoys(m,net.mesh);
#endif
   [m endEncoding];
   const MTLViewport part={0,0,p.width,p.height,0,1};     // 海战降档时画面比底图小，只用左上那一块
   auto where=[MTLRenderPassDescriptor renderPassDescriptor];
   where.colorAttachments[0].texture=seat;where.colorAttachments[0].loadAction=MTLLoadActionClear;where.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,0);where.colorAttachments[0].storeAction=MTLStoreActionStore;
   where.depthAttachment.texture=seatDepth;where.depthAttachment.loadAction=MTLLoadActionClear;where.depthAttachment.storeAction=MTLStoreActionDontCare;
   auto s1=[cb renderCommandEncoderWithDescriptor:where];[s1 setViewport:part];layWater(s1,seatPS);[s1 setFragmentBytes:&p length:sizeof(p) atIndex:0];
   [s1 drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:6*rows*p.nx indexType:MTLIndexTypeUInt32 indexBuffer:net.indices indexBufferOffset:0];[s1 endEncoding];
   // 切画面、猛转头的那一格整张上色；海战里挡着水的东西少，一直整张
   bool every=!noted||duel||resetSky;
#ifdef VOYAGE97
   turnNote+=fabs(looked97)*focal()*p.height;every|=turnNote>12||(!duel&&fabs(hoist97.v)>.03);      // 镜头正在升降：山后头的水一露就是一大片，整屏都算
#endif
   ask97={unsigned(W+15)/16,unsigned(H+15)/16,noted,every?1u+(p.eye>8.f?unsigned(max(0.f,horizonLine()-.01f)*p.height):0u):0u};     // 眼睛高过浪尖时，海平线以上没有海水
   // 镜头稳着就四格记一回哪些块露着水；转头、快进时格格都记
   note97=!duel&&(every||++sinceNote>3||turnNote>2);
#ifdef VOYAGE97
   note97|=!duel&&p.swift>0.f;
#endif
#ifdef VOYAGE97
   // 水横着只算一半的点（washV 的 wide），平常天整屏都这样，十船打热时省一张的 7%。浪大了，近处长长的斜白沫会露一格一格的齿，
   // 只留俯角二十八度以内。浪高在 .44 和 .56 之间时分界线一行行挪，换过去看不出跳
   static const bool whole119=getenv("FULLWATER");      // 整张算，出对照用
   if(!whole119&&!oldWay120(32)){const float all=ceilf(H/16.f),far=min(all,max(0.f,horizonLine()+.54f*stretch())*p.height/16);broad120=unsigned(far+(all-far)*clamp((.56f-p.rough)/.12f,0.f,1.f));}
#endif
   auto dye=[MTLRenderPassDescriptor renderPassDescriptor];
   dye.colorAttachments[0].texture=tint;dye.colorAttachments[0].loadAction=noted?MTLLoadActionLoad:MTLLoadActionClear;dye.colorAttachments[0].storeAction=MTLStoreActionStore;
   auto s2=[cb renderCommandEncoderWithDescriptor:dye];[s2 setViewport:part];
#ifdef VOYAGE97
   const bool offshore113=p.shoreRange>=430.f&&p.chart.w==0.f&&p.worldWeight==0.f&&p.quayMirror==0.f;
   const unsigned kin119=lofty97()?4:offshore113&&aloft97()<=0?1:oldWay(1)?0:p.chart.w>0.f?0:reefless?2:3;      // 哪种场面：远离岸；有专属港池；没有礁石；其余近岸
   {const PS sea=of108(clearDay?dayWater:p.overcast>=.99999f?squallWater:water,kin119);const bool own=craftedSea();[s2 setRenderPipelineState:own?ownPass(sea):sea];if(own)[s2 setFragmentBuffer:kinBuffer() offset:0 atIndex:19];}
   [s2 setFragmentTexture:(depths?:planet) atIndex:8];[s2 setFragmentTexture:shoreMirror atIndex:9];[s2 setFragmentTexture:(localLight?:needles) atIndex:10];
   [s2 setFragmentTexture:imprint atIndex:11];[s2 setFragmentTexture:shoals atIndex:12];[s2 setFragmentTexture:lanes87 atIndex:20];
   [s2 setFragmentBytes:&omenSea length:sizeof(omenSea) atIndex:13];
#else
   [s2 setRenderPipelineState:(clearDay?dayWater:p.overcast>=.99999f?squallWater:water)];
#endif
   if(duel)[s2 setFragmentTexture:under83 atIndex:14];
   [s2 setFragmentTexture:volume atIndex:15];[s2 setFragmentTexture:wakes74[face104] atIndex:13];[s2 setFragmentTexture:wakeSlope atIndex:7];
   [s2 setFragmentBytes:&p length:sizeof(p) atIndex:0];[s2 setFragmentTexture:map atIndex:0];[s2 setFragmentTexture:noise atIndex:1];[s2 setFragmentTexture:history[foam120.face] atIndex:2];
   [s2 setFragmentTexture:skytex atIndex:3];[s2 setFragmentTexture:reflection atIndex:4];[s2 setFragmentTexture:castMap atIndex:5];
   if(craftedSea(0)){flagHull=-1;flagRows=nil;[s2 setFragmentBuffer:ownAt(fameOf(p)).rows offset:0 atIndex:12];}else{if(flagHull!=int(p.hull)||!flagRows){flagHull=p.hull;flagRows=[dev newBufferWithBytes:Hulls::shellRows[p.hull] length:sizeof Hulls::shellRows[0] options:MTLResourceStorageModeShared];}[s2 setFragmentBuffer:flagRows offset:0 atIndex:12];}
   [s2 setFragmentBuffer:motion offset:0 atIndex:1];[s2 setFragmentTexture:seen86 atIndex:6];[s2 setFragmentTexture:seat atIndex:16];[s2 setFragmentTexture:net.mesh atIndex:17];
   [s2 setVertexBytes:&p length:sizeof(p) atIndex:0];{auto ask=ask97;ask.x|=broad120<<16;if(lean(64)&&H>=560)ask.y|=65536u;[s2 setVertexBytes:&ask length:16 atIndex:4];}[s2 setVertexBuffer:bare offset:0 atIndex:5];
   [s2 drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:ask97.x*ask97.y];[s2 endEncoding];
   }
#ifdef VOYAGE97
   const bool backed9=keepShore9(cb);
#endif
   auto r=[cb renderCommandEncoderWithDescriptor:pass];
   if(duel&&getenv("CLOSE_C")){
     double mag=getenv("GLASS_C")?atof(getenv("GLASS_C")):(fight->clock<4?4.3:6.4);
     MTLViewport glass={W*(1.-mag)*.5,H*(1.-mag)*.5,W*mag,H*mag,0.,1.};
     [r setViewport:glass];
   }
   // Populate depth before the expensive water pixel work. Composite
   // only translucent layers after the sky, with depth writes disabled.
   EACH104(j)if(!hidden97(j))boat(r,vessel,&escorts[j]);
   boat(r,vessel);
   outfitting(r);
#ifdef VOYAGE97
   drawBuoys(r,false);drawRopes104(r);drawOmen(r);if(!duel){[r setVertexBytes:&omenSea length:sizeof(omenSea) atIndex:13];[r setFragmentBytes:&omenSea length:sizeof(omenSea) atIndex:13];}
#endif
   if(duel){drawBeast(r,beastPS);drawTimbers52(r);drawMen114(r);excludeOceanC(r);}
   if(!p.drydock){
#ifdef VOYAGE97
   [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];
   [r setFragmentTexture:skytex atIndex:0];
   if(p.worldWeight>.35f && p.skyTime.y>.003f && p.climate.y<.71f){
      [r setDepthStencilState:ztest];[r setRenderPipelineState:gulls];
      [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:60 instanceCount:21];
   }
   if(backed9){layShore9(r);still9=2;}shores9(r);still9=0;
#endif
   }
   // 水面。查船有没有上岸时还要单画一遍，见 dry114
   const auto flood=[&](id<MTLRenderCommandEncoder> r){
   if(note97){ask97.z=++noted;sinceNote=0;turnNote=0;}layWater(r,note97?pasteNotePS:pastePS);[r setFragmentBytes:&p length:sizeof(p) atIndex:0];{auto ask=ask97;ask.x|=broad120<<16;if(lean(64)&&H>=560)ask.y|=65536u;[r setFragmentBytes:&ask length:16 atIndex:4];}[r setFragmentBuffer:bare offset:0 atIndex:5];[r setFragmentTexture:seat atIndex:0];[r setFragmentTexture:tint atIndex:1];
   [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:6*rows*p.nx indexType:MTLIndexTypeUInt32 indexBuffer:net.indices indexBufferOffset:0];
   };
   if(!p.drydock)flood(r);
   // Far-depth sky shades only uncovered samples, including the moving
   // silhouette of the horizon. Keep wind spray above this opaque pair.
   [r setDepthStencilState:zread];
   [r setRenderPipelineState:sky];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentTexture:skytex atIndex:0];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
   if(!p.drydock){
#ifdef VOYAGE97
   drawTenderWash(r);drawRockMist(r);washBuoys(r,net.mesh);
#endif
   if(spindrift&&!lofty97()){
      [r setRenderPipelineState:spray];[r setDepthStencilState:zread];[r setVertexBuffer:drops offset:0 atIndex:1];[r setVertexBuffer:active offset:0 atIndex:2];[r setVertexTexture:light atIndex:1];
      [r setFragmentTexture:noise atIndex:0];[r drawPrimitives:MTLPrimitiveTypeTriangleStrip indirectBuffer:drawArgs indirectBufferOffset:0];
   }
   }
   if(!p.drydock && (p.skyTime.y<.85f || p.climate.z>.3f)){   // 天黑或大雾，各船点灯
      [r setDepthStencilState:zread];[r setRenderPipelineState:lantern];
      for(int i=stern104();i>=0;--i){
         if(i>count&&i<=trail97)continue;const bool tug=i>trail97;const auto& v=i?escorts[i-1].view:p;
         if(const bool own=ownShell(int(fameOf(v)));own&&plainSea())continue;else if(own){const Params q=ownNow(v);[r setRenderPipelineState:ownPass(lantern)];[r setVertexBytes:&q length:sizeof(q) atIndex:0];[r setFragmentBytes:&q length:sizeof(q) atIndex:0];}else{[r setRenderPipelineState:lantern];[r setVertexBytes:&v length:sizeof(v) atIndex:0];}
         [r setVertexBuffer:(i?escorts[i-1].body:motion) offset:0 atIndex:2];
         [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:tug?2:v.hull==30?4:(v.hull==2||v.hull==3)?1:2];
      }
   }
   if(!p.drydock){
   if(craftedSea())ownFumes(r);
   if(duel)drawMarks111(r);
   drawBeads86(r);
#ifdef VOYAGE97
   drawOmenAir(r);
#endif
   if(this->rows(0) && p.banks.w<.22f && p.banks.z>=1.f){
     [r setRenderPipelineState:flecks];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:rowers offset:0 atIndex:8];
     [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:2*rowCount(caravel)*32];
   }
   if(p.climate.y>.015f){
#ifdef VOYAGE97
     constexpr unsigned RAIN97=6540;                         // 方块比原来的盒子大四成，密度照旧
#else
     constexpr unsigned RAIN97=4608;
#endif
     [r setRenderPipelineState:rain];[r setVertexBytes:&p length:sizeof(p) atIndex:0];
     [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:RAIN97];
   }
   }
   [r endEncoding];p.width=W;p.height=H;
#ifdef VOYAGE97
   if(duel)dry114(cb,pass,flood);
#endif
   if(smoke105)effects84(cb);
#ifdef VOYAGE97
   p.travelStep=back120.was;
   if(stretched)finishWindow(cb,out);
#endif
   if(post70){
      auto finish=[MTLRenderPassDescriptor renderPassDescriptor];
      auto target=finish.colorAttachments[0];target.texture=out;
      target.loadAction=MTLLoadActionDontCare;target.storeAction=MTLStoreActionStore;
      auto post=[cb renderCommandEncoderWithDescriptor:finish];
      [post setFragmentBytes:&shutter70 length:sizeof(shutter70) atIndex:0];
      [post setRenderPipelineState:integrate70];[post setFragmentTexture:sceneTarget atIndex:0];
      [post drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
      [post endEncoding];
   }
   if(read){auto b=[cb blitCommandEncoder];[b copyFromTexture:out sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(out.width,out.height,1) toBuffer:read destinationOffset:0 destinationBytesPerRow:4*out.width destinationBytesPerImage:4*out.width*out.height];[b endEncoding];}
#ifdef VOYAGE97
   if(drawable){
       snap(cb,out,dt);
       auto pressure=budget;const unsigned submittedTier=renderTier;const double gap=tickWas>0?1000.*(tickBegan-tickWas):0;tickWas=tickBegan;
       [cb addCompletedHandler:^(id<MTLCommandBuffer> cmd){
           double ms=1000.*(cmd.GPUEndTime-cmd.GPUStartTime);
           pressure->sample(ms,submittedTier,gap);
           static const bool all=getenv("STREAM_LOG");if(all||ms>16.667||cmd.error)fprintf(stderr,"GPU_BUDGET tick=%u gpu_ms=%.3f status=%lu end=%.6f\n",frame-45,ms,(unsigned long)cmd.status,cmd.GPUEndTime);
       }];
       [cb presentDrawable:drawable];
   }
#else
   // The native display link schedules this drawable. No second
   // minimum duration, UI-thread nextDrawable, or manual frame drops.
   if(drawable)[cb presentDrawable:drawable];
#endif
   if(frame>=45 && Chart::oared(caravel) && getenv("ROW_DUMP")){
      auto buf=[dev newBufferWithLength:rowers.length options:MTLResourceStorageModeShared];
      auto b=[cb blitCommandEncoder];[b copyFromBuffer:rowers sourceOffset:0 toBuffer:buf destinationOffset:0 size:rowers.length];
      [b endEncoding];[cb commit];[cb waitUntilCompleted];if(cb.error)abort();
      FILE* f=fopen(getenv("ROW_DUMP"),frame==45?"wb":"ab");fwrite(buf.contents,1,(caravel>=16&&getenv("ROW_ALL")?512+2*rowCount(caravel)*12:2*rowCount(caravel)*(caravel==13&&getenv("ROW_ALL")?28:16))*64,f);fclose(f);return cb;
   }
   if(frame>=45 && getenv("CREW_DUMP")){
      auto buf=[dev newBufferWithLength:crew.length options:MTLResourceStorageModeShared];
      auto b=[cb blitCommandEncoder];
      [b copyFromBuffer:crew sourceOffset:0 toBuffer:buf destinationOffset:0 size:crew.length];
      [b endEncoding];[cb commit];[cb waitUntilCompleted];
      if(cb.error)abort();
      FILE* f=fopen(getenv("CREW_DUMP"),frame==45?"wb":"ab");if(!f)abort();
      fwrite(buf.contents,1,crew.length,f);fclose(f);return cb;
   }
   if(drawable)commit49=CACurrentMediaTime();
   log120(cb);pics120++;
   if(static const bool y=getenv("POSE_T");y){auto b=[cb blitCommandEncoder];Buf t=[dev newBufferWithLength:128 options:MTLResourceStorageModeShared];[b copyFromBuffer:motion sourceOffset:0 toBuffer:t destinationOffset:0 size:128];[b endEncoding];const unsigned n=frame;const float s=p.scale,m=p.stow.z,r=p.rough;[cb addCompletedHandler:^(id<MTLCommandBuffer>){auto f=static_cast<const float*>(t.contents);fprintf(stderr,"POSE_T %u %.3f %.4f %.2f\n",n,f[16]/s*m,f[17],r);}];}      // 走查 POSE_T（qa/捏船/抬.py）：旗舰眼下抬离平常水线几米、纵倾、海况
   [cb commit];return cb;
 }
