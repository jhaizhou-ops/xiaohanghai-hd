// Host side of the water around sailing hulls. One sea for everybody: hulls,
// guns, wash and shot meet the same surface the picture shows. So it runs on
// the clock of the game and never on that of the pictures.
struct Surf86 {simd_float4 corner,shift,ship,sheet,moved,place,view,tune;};
// One hull as the water meets it: place and heading from the flagship, way
// through the water, size against hers, weight in the picture.
struct Craft86 {simd_float2 at,axis,way;float size,weight;unsigned hull;};
static constexpr unsigned craft86=seats97;
// Where water behind the flagship lies on the sea (xy) and in the solver (zw).
// Apart only on a voyage under a fast route clock.
struct Trail86 {simd_float4 head,node[64];} trail86{};
CS gatherPS86,rowPS86,columnPS86,backPS86,skinPS86,frothPS86,seenPS86,flatPS86,slopePS86,beadPS86;PS beadDraw86;Buf beadPool86,mates86;
Tex wave86[2],band86,wood86[2],skin86,froth86[2],roll86[2],seen86,warp86;
Surf86 surf86[craft86]{};
simd_int2 waveAt86{},sheetAt86{};simd_double2 ran86{};
bool live86=false;unsigned turn86=0;
bool foamy120=false;                              // 这张画轮到碎浪算（sea_draw.mm），船边的水错开
float foam86=0;                                  // 泡沫欠的时间：航行里它每张画都铺，浪隔一张
float owed86=0;                                   // seconds the water has yet to live through
float airborne86=0;simd_float2 left86{};bool cut86=true; // the same for drops, which only pictures move on
static constexpr int side86=512;
static constexpr unsigned beads86=8192;
unsigned flying86()const{return beast97(1)?beads86/4*9:beads86;}   // a beast throws as much again, and some wait for it to strike a hull
CS shrink120[2];NSMapTable *levels120=nil;           // 每张图各层的句柄；图放掉时（shed）跟着清
// 逐层缩小，代替 generateMipmaps；只管 N 见方三层那种。要自成一段：塞在前头那一长串里，单看快四倍，整格反而慢 0.18 毫秒，因为没法和别的活叠着跑
void shrink(Cmd cb,Tex a,Tex b){
 if(!shrink120[0])shrink120[0]=compute(@"shrink120"),shrink120[1]=compute(@"shrink121");if(!levels120)levels120=[NSMapTable strongToStrongObjectsMapTable];
 auto e=[cb computeCommandEncoderWithDispatchType:MTLDispatchTypeConcurrent];[e setThreadgroupMemoryLength:32*32*8 atIndex:0];
 for(int step=0;step<2;step++){
   [e setComputePipelineState:shrink120[step]];
   for(Tex t:{a,b}){
     NSArray<Tex> *v=[levels120 objectForKey:t];
     if(!v){NSMutableArray *all=[NSMutableArray new];for(int i=0;i<9;i++)[all addObject:[t newTextureViewWithPixelFormat:t.pixelFormat textureType:t.textureType levels:NSMakeRange(i,1) slices:NSMakeRange(0,3)]];[levels120 setObject:v=all forKey:t];}
     if(step){for(int i=0;i<3;i++)[e setTexture:v[6+i] atIndex:i];[e dispatchThreads:MTLSizeMake(3,1,1) threadsPerThreadgroup:MTLSizeMake(3,1,1)];}
     else{for(int i=0;i<7;i++)[e setTexture:v[i] atIndex:i];[e dispatchThreadgroups:MTLSizeMake(4,4,3) threadsPerThreadgroup:MTLSizeMake(32,32,1)];}
   }
   if(!step)[e memoryBarrierWithScope:MTLBarrierScopeTextures];
 }
 [e endEncoding];
}
void prepareSurf86(){
 rowPS86=compute(@"waveRow86");columnPS86=compute(@"waveColumn86");backPS86=compute(@"waveBack86");skinPS86=compute(@"skin86");frothPS86=compute(@"froth86");
 seenPS86=compute(@"seen86");flatPS86=compute(@"flat86");beadPS86=compute(@"bead86");beadDraw86=render(@"beadV86",@"beadF86");
 slopePS86=compute(@"slope86");
 gatherPS86=compute(@"gather86");mates86=[dev newBufferWithLength:(craft86-1)*256 options:MTLResourceStorageModePrivate];poses97=[dev newBufferWithLength:mates97*256 options:MTLResourceStorageModePrivate];
}
void poolSurf86(){
 beadPool86=[dev newBufferWithLength:beads86/4*9*48 options:MTLResourceStorageModePrivate];
 // 浪自己那张留 32 位，它一直接着往下推；推到一半的两张 16 位够用，少搬一半。每趟先除掉 512，数才装得进 16 位
 wave86[0]=make(side86,side86,MTLPixelFormatRGBA32Float);wave86[1]=make(side86,side86,MTLPixelFormatRGBA16Float);
 band86=make(side86,side86,MTLPixelFormatRGBA16Float);
 for(auto &t:wood86)t=make(side86,side86,MTLPixelFormatRGBA16Float);
 skin86=make(side86,side86,MTLPixelFormatRGBA16Float);
 for(auto &t:froth86)t=make(768,768,MTLPixelFormatRGBA16Float);
 for(auto &t:roll86)t=make(side86,side86,MTLPixelFormatRGBA16Float);
 seen86=make(768,768,MTLPixelFormatRGBA16Float);warp86=make(768,768,MTLPixelFormatRG16Float);
 wakeSlope=make(768,768,MTLPixelFormatRGBA16Float);
}
float frothDue120=0;simd_int2 frothSlid120{};      // 泡沫欠着多少秒、这中间那张图挪了几格
void layFroth120(id<MTLComputeCommandEncoder> e,const Surf86 *s,Buf mates){
 [e setBytes:s length:sizeof(surf86) atIndex:0];auto group=MTLSizeMake(16,16,1);
 turn86^=1;
 [e setComputePipelineState:frothPS86];[e setTexture:froth86[turn86^1] atIndex:0];[e setTexture:froth86[turn86] atIndex:1];[e setTexture:skin86 atIndex:2];[e setTexture:noise atIndex:4];[e setTexture:roll86[0] atIndex:3];
 [e dispatchThreads:MTLSizeMake(768,768,1) threadsPerThreadgroup:group];
}
// One exact step of deep water, however long the picture took.
void solveSurf86(id<MTLComputeCommandEncoder> e,const Surf86 *s,Buf mates){
 auto lines=MTLSizeMake(side86,1,1),line=MTLSizeMake(64,1,1),group=MTLSizeMake(16,16,1);
 [e setBytes:s length:sizeof(surf86) atIndex:0];
 [e setBuffer:motion offset:0 atIndex:3];[e setBuffer:mates offset:0 atIndex:4];[e setBytes:swim89 length:sizeof(swim89) atIndex:9];
 [e setThreadgroupMemoryLength:side86*16 atIndex:0];
 const bool own=craftedSea();if(own)bindKin(e);[e setComputePipelineState:own?ownRun(rowPS86,@"waveRow86"):rowPS86];[e setTexture:wave86[0] atIndex:0];[e setTexture:band86 atIndex:1];[e setTexture:dis atIndex:2];
 [e setTexture:wood86[0] atIndex:3];[e setTexture:wood86[1] atIndex:4];[e dispatchThreadgroups:lines threadsPerThreadgroup:line];
 swap(wood86[0],wood86[1]);
 [e setComputePipelineState:columnPS86];[e setTexture:band86 atIndex:0];[e setTexture:wave86[1] atIndex:1];[e dispatchThreadgroups:lines threadsPerThreadgroup:line];
 [e setComputePipelineState:backPS86];[e setTexture:wave86[1] atIndex:0];[e setTexture:wave86[0] atIndex:1];[e dispatchThreadgroups:lines threadsPerThreadgroup:line];
 [e setComputePipelineState:own?ownRun(skinPS86,@"skin86"):skinPS86];[e setTexture:wood86[0] atIndex:1];[e setTexture:wave86[0] atIndex:0];[e setTexture:skin86 atIndex:2];[e setTexture:roll86[0] atIndex:3];[e setTexture:roll86[1] atIndex:4];[e setTexture:dis atIndex:5];[e setTexture:noise atIndex:8];
 [e dispatchThreads:MTLSizeMake(side86,side86,1) threadsPerThreadgroup:group];
 swap(roll86[0],roll86[1]);
}
// `run`: how far the flagship has come, in axes that never turn. `view` turns
// those axes into the picture. `seconds` pass on the water in `parts` equal
// steps, `drops` seconds pass for flying drops, which the ship leaves behind
// by `gone`.
void flowSurf86(id<MTLComputeCommandEncoder> e,const Craft86 *ships,unsigned n,Buf mates,simd_double2 run,simd_float2 view,
                float seconds,int parts,float clock,float drops,simd_float2 gone,bool fresh){
 float cell=.25f*p.link45.z,dx=1.5f*cell;
 bool flows=parts>0;
 // The sheet lies where the picture wants it: round the flagship, or round the fight.
 auto heart=run+simd_double2{view.x*p.sheetAt.x+view.y*p.sheetAt.y,view.x*p.sheetAt.y-view.y*p.sheetAt.x};
 auto anchor=[&](float d,int half){return simd_int2{int(floor(heart.x/d))-half,int(floor(heart.y/d))-half};};
 // The sheets stay put in the world and move on by whole cells, only when they are solved.
 const bool drift=!flows&&!duel&&foam86>0;            // 这张画只铺泡沫
 auto home=flows||drift?anchor(cell,384):sheetAt86,base=flows?anchor(dx,side86/2):waveAt86;
 auto slid=fresh?simd_int2{}:home-sheetAt86,went=fresh?simd_int2{}:base-waveAt86;sheetAt86=home;waveAt86=base;
 auto grain=[](double x){x*=.031;return float(x-floor(x));};
 float part=flows?seconds/parts:0,wash=duel||fresh||foam86<=0?part:foam86/max(1,parts);foam86=0;
 for(unsigned k=0;k<craft86;k++){
   auto &s=surf86[k];const auto &c=ships[min(k,n-1)];
   s.corner={float(base.x*double(dx)-run.x),float(base.y*double(dx)-run.y),dx,fresh?1.f:far86()?-1.f:0.f};
   s.shift={float(went.x),float(went.y),part,0};
   s.ship={c.way.x,c.way.y,c.size,k<n?c.weight:0.f};
   s.sheet={float(home.x*double(cell)-run.x),float(home.y*double(cell)-run.y),cell,wash};
   s.moved={float(slid.x),float(slid.y),clock,float(n)};
   s.place={c.at.x,c.at.y,c.axis.x,c.axis.y};
   s.view={view.x,view.y,gone.x,gone.y};
   s.tune={float(c.hull)+.5f,drops,grain(run.x),grain(run.y)};
 }
 auto group=MTLSizeMake(16,16,1),full=MTLSizeMake(768,768,1);
 // 上一回推算到现在多久了，见 then120
 surf86[1].sheet.w=flows?0:owed86*(duel?churn120:1.f);
 [e setBytes:&p length:sizeof(p) atIndex:1];
 if(drift)layFroth120(e,surf86,mates);
 // 海战的泡沫只给人看，不必跟着浪的小步走：一张画铺一遍，不出画面的拍先攒着。打海怪照旧一小步一遍
 const bool thrift=duel&&!fresh&&!beast97(1);
 for(int i=0;i<parts;i++){
   Surf86 s[craft86];memcpy(s,surf86,sizeof(s));
   for(auto &v:s){
     v.shift.w=(parts-1-i)*part;
     if(i){v.corner.w=min(v.corner.w,0.f);v.shift.x=v.shift.y=v.moved.x=v.moved.y=0;}
   }
   solveSurf86(e,s,mates);if(!thrift)layFroth120(e,s,mates);
 }
 if(thrift){
   frothDue120+=flows?seconds:0;frothSlid120+=slid;
   if(frothDue120>0&&!unseen120){
     Surf86 s[craft86];memcpy(s,surf86,sizeof(s));
     s[0].sheet.w=frothDue120;s[0].moved.x=frothSlid120.x;s[0].moved.y=frothSlid120.y;for(auto &v:s)v.shift.w=0;
     [e setBuffer:motion offset:0 atIndex:3];[e setBuffer:mates offset:0 atIndex:4];[e setBytes:swim89 length:sizeof(swim89) atIndex:9];
     layFroth120(e,s,mates);frothDue120=0;frothSlid120={};
   }
 }else{frothDue120=0;frothSlid120={};}
 [e setBytes:surf86 length:sizeof(surf86) atIndex:0];[e setBytes:&trail86 length:sizeof(trail86) atIndex:2];
 [e setTexture:skin86 atIndex:2];
 [e setThreadgroupMemoryLength:528 atIndex:0];                                     // Legs86
 [e setComputePipelineState:seenPS86];[e setTexture:froth86[turn86] atIndex:1];[e setTexture:roll86[0] atIndex:7];
 [e setTexture:seen86 atIndex:4];[e setTexture:warp86 atIndex:5];
 [e dispatchThreads:full threadsPerThreadgroup:group];
 [e setBytes:&p length:sizeof(p) atIndex:0];[e setTexture:noise atIndex:5];
 airborne86+=drops;left86+=gone;cut86|=fresh;
 [e setBuffer:motion offset:0 atIndex:1];[e setBuffer:marks offset:0 atIndex:3];
}
// What only the picture needs: slopes to light, and the drops in the air.
void showSurf86(id<MTLComputeCommandEncoder> e){
 auto full=MTLSizeMake(768,768,1);
 [e setBytes:&p length:sizeof(p) atIndex:0];
 [e setComputePipelineState:slopePS86];[e setTexture:seen86 atIndex:0];[e setTexture:wakeSlope atIndex:1];[e setTexture:warp86 atIndex:2];
 [e dispatchThreads:full threadsPerThreadgroup:MTLSizeMake(16,16,1)];
 if(airborne86>0){
   for(auto &s:surf86){s.tune.y=airborne86;s.view.z=left86.x;s.view.w=left86.y;s.corner.w=cut86?1.f:0.f;}
   airborne86=0;left86={};cut86=false;
   if(craftedSea()){bindKin(e);[e setComputePipelineState:ownRun(beadPS86,@"bead86")];}else [e setComputePipelineState:beadPS86];[e setBuffer:beadPool86 offset:0 atIndex:0];[e setBytes:&p length:sizeof(p) atIndex:1];
   [e setBytes:surf86 length:sizeof(surf86) atIndex:2];[e setBuffer:motion offset:0 atIndex:3];[e setBuffer:mates86 offset:0 atIndex:4];[e setBytes:swim89 length:sizeof(swim89) atIndex:9];
   [e setTexture:dis atIndex:0];[e setTexture:seen86 atIndex:1];[e setTexture:skin86 atIndex:2];
   if(duel)bindCuts88(e,5,10);
   [e dispatchThreads:MTLSizeMake(flying86(),1,1) threadsPerThreadgroup:MTLSizeMake(64,1,1)];
   [e setBytes:&p length:sizeof(p) atIndex:0];
 }
 [e setBuffer:motion offset:0 atIndex:1];[e setBuffer:marks offset:0 atIndex:3];
}
// A fight wanders off from the flagship. Lay the living water round her, her
// opponent and whoever else is near enough to share it. Ships alone decide:
// hulls ride on this, so where the player looks must not matter.
simd_float2 heart104{};bool held104=false;
void centreSheet104(float dt){
 if(!duel||!fight){held104=false;p.sheetAt={};}
 else{
   const int n=min(fight->n,count+1);const float room=2*82*p.link45.z;
   simd_float2 at[seats97];int order[seats97],m=0;
   for(int k=0;k<n;k++){at[k]=k?escorts[k-1].at-track:simd_float2{};if(!k||fight->went(k)<44)order[m++]=k;}
   const int foe=fight->foe[0];
   auto mid=foe>0&&foe<n?.5f*at[foe]:simd_float2{};
   // A beast throws its water wide. The sheet makes room for that on its side.
   if(beast97(1)&&n>1){auto a=simd_abs(at[1]);const float spare=min(34.f,room-simd_reduce_max(a));if(spare>0)at[1]+=at[1]*(spare/max(1.f,simd_reduce_max(a)));}
   sort(order+1,order+m,[&](int a,int b){
     float u=a==foe?-1:simd_length_squared(at[a]-mid),v=b==foe?-1:simd_length_squared(at[b]-mid);return u!=v?u<v:a<b;});
   simd_float2 lo{},hi{};
   for(int i=1;i<m;i++){
     auto l=simd_min(lo,at[order[i]]),h=simd_max(hi,at[order[i]]);
     if(simd_reduce_max(h-l)<=room){lo=l;hi=h;}
   }
   if(!held104){held104=true;heart104=track;}
   auto way=track+.5f*(lo+hi)-heart104;
   float far=simd_length(way);
   if(far>0)heart104+=way*(min(far*(1-expf(-1.1f*dt)),28*dt)/far);
   p.sheetAt=heart104-track;
 }
 EACH104(j)escorts[j].view.sheetAt=p.sheetAt;
}
// 赶路、镜头升到短画法那么高（lofty97）：一张画只推一步，平常推两步。省在推浪那四道；铺白沫并成一遍试过，不省电；隔一张推一步也试过，白沫窄一圈（2026-12-29）
bool far86()const{static const bool off=getenv("SURF97")&&!atoi(getenv("SURF97"));return !off&&!duel&&churn120>1&&lofty97();}
float churn120=1;                                // 船边的水比自然秒快多少。船快几倍水就快几倍，见 helm120.h 的 natural
// Never let a hull jump farther than the edge of its bow is wide.
int parts86(simd_float2 way,float dt){
 if(far86())return dt>0?clamp(int(ceilf(dt/churn120*60-.01f)),1,8):0;
 if(duel&&!beast97(1))return dt>0?clamp(int(ceilf(max(simd_length(way)*dt/1.05f,dt*11.f))),1,4):0;      // 海战：沫子另铺，浪一步走得动船头一格多宽就行，一拍 1/30 秒平常也只要一步
 return dt>0?clamp(int(ceilf(max(simd_length(way)*dt/.52f,dt*(beast97(1)?64.f:18.18f)))),1,churn120>1?max(beast97(1)?3:2,int(ceilf(dt/churn120*120-.01f))):8):0;}      // 一步最长 1/120 真秒：画面掉帧就多分几步，一秒里解的遍数不变，浪不会变窄变少。六十帧时一张画最多解两遍，和三遍并排分不出；只解一遍，船两侧外翻的白浪就没了。海怪水花猛，留三遍
// Nothing on the water yet, or a ship in the yard.
void restSurf86(id<MTLComputeCommandEncoder> e){
 live86=false;owed86=0;
 [e setComputePipelineState:flatPS86];[e setTexture:seen86 atIndex:0];[e setTexture:warp86 atIndex:1];
 [e dispatchThreads:MTLSizeMake(768,768,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
}
// Alone, in company or in battle.
void stepSurf86(id<MTLComputeCommandEncoder> e,float dt){
 if(p.drydock||!p.frame){restSurf86(e);return;}
 simd_double2 run={track.x,track.y};
 auto gone=run-ran86;ran86=run;
 // The ships come into the picture under way. Give the water the last seconds
 // of their run before anybody sees it, or the waves would grow from nothing.
 bool fresh=!live86||simd_length(gone)>9;live86=true;if(fresh)gone={};
 // In battle guns are laid from hulls that ride on this. There the water keeps
 // sixty steps a second, however many of them end in a picture.
 owed86+=dt;
 float due=!duel||owed86>1.f/70?owed86:0.f;owed86-=due;
 Craft86 ships[craft86];
 // 船在战钟里走得多快就推多大的浪，船边的水也按战钟演，不然船真快了几倍，水会被顶成墙。
 const float brisk=duel?churn120:1,eased=duel?hurry112/churn120:1;auto way=p.move/max(dt*brisk,1e-5f);due*=brisk;
 // A beaten ship still runs on for seconds. Her waves last as long as her way does.
 auto left=[&](int k,simd_float2 v,float size){return beast97(k)?0.f:duel&&fight->went(k)>0?Duel::ease51(1.2f,3.6f,simd_length(v)/size):1.f;};
 ships[0]={{0,0},{cosf(p.yaw),sinf(p.yaw)},way,1.f,left(0,way,1.f),unsigned(p.hull)};
 const int near=wets104();for(int k=0;k<near;k++){
   const auto &s=escorts[wet104(k)];const auto &v=s.view;simd_float2 axis={cosf(v.yaw),sinf(v.yaw)};float size=p.vesselSize[k];
   ships[k+1]={s.at-track,axis,s.velocity*eased,size,left(wet104(k)+1,s.velocity,size),unsigned(v.hull)};
   [e setComputePipelineState:gatherPS86];[e setBuffer:s.body offset:0 atIndex:0];[e setBuffer:mates86 offset:k*256 atIndex:1];
   [e dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];
 }
 const int parts=fresh?181:parts86(way,due);
 if(beast97(1)&&parts)wadeBeast(fresh?181/30.f:due,fresh,{1,0});
 flowSurf86(e,ships,near+1,mates86,run,{1,0},fresh?181/30.f:due,parts,p.t,dt,{float(gone.x),float(gone.y)},fresh);
}
void drawBeads86(id<MTLRenderCommandEncoder> r){
 [r setDepthStencilState:zread];[r setRenderPipelineState:beadDraw86];
 [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:beadPool86 offset:0 atIndex:1];
 [r setVertexBytes:surf86 length:sizeof(Surf86) atIndex:2];
 [r setVertexTexture:light atIndex:0];[r setFragmentTexture:noise atIndex:0];
 [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:flying86()];
}
