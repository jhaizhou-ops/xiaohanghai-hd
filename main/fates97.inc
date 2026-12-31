// Several ships may go down in the same battle, each in her own time and her
// own way. Everything the sea has to know about one of them lives here.
struct Vent82 {
 simd_float2 center;
 float time,last,clearance,rate,impulse;
};
struct Gulp84 {simd_float2 at;float born=-100,power=0;};
struct BrokenTimber {
  simd_float2 at,velocity;
  float height,vertical,heading,spin,size,seed,life,age,wet;
};
struct Pool85 {simd_float4 corner,shift,fate,lay,gulp[6];};
// The losing hull is cut into her own second set of buffers. Two ships may
// share one catalogue hull.
struct WreckMesh {
 Buf points=nil,triangles=nil;
 vector<Part> ranges;
};
struct Wreck97 {
 Vent82 vent[7]{};
 Gulp84 gulps[6]{};unsigned gulpCursor=0;float gulpNext[7]{};
 simd_float4 rebound[8]{};unsigned rising=0; // seven places, then axis and size
 BrokenTimber pieces[12]{};unsigned made=0,loose=0;
 simd_float4 ends[3]{};
 Pool85 sink{};Tex pool,ground,skin;simd_int2 cell{};bool sinking=false;
 WreckMesh cut[2];      // 断开的船：细的给近处主画面，粗的给影子、倒影、水下和远处
 simd_float4 set{};
} wrecks97[crowd97];
// 用完的画布当场还，光置空驱动还攥着
template<class... T> void back120(T __strong &...t){auto a=[NSMutableArray<id<MTLResource>> new];((t?[a addObject:t]:(void)0,t=nil),...);gone(a);}
// One sinking ship as the water step reads her.
struct Fate97 {
 simd_float4 wake,ship,size;  // as wake51 | place and heading | scale, seat, 0, how many of these
 simd_float4 joint[2],box,vent[7],timbers,timber[12],ends[3];
 Pool85 pool;
};
int fated97=0;
Params& view97(int k){return k?escorts[k-1].view:p;}
Buf body97(int k){return k?escorts[k-1].body:motion;}
Buf paint97(int k){return k?escorts[k-1].paint:marks;}
// Marks of a fight that a ship carries on over the sea. A battle keeps them in
// its own account; a voyage draws the ships that bear any with the battle's
// shaders, out of a second library, and all others as ever.
Duel::Scars98 wounds98[crowd97];
struct Scarred98 {PS opaque,pit,canvas,cast,mirror,layer,sheet,mixed,shade;CS pose,escort;} scars98;
PS scarred98(PS x)const{return x==canvasPS34||x==vessel?scars98.canvas:x==opaqueVessel?scars98.opaque:x==cast?scars98.cast:x==mirror?scars98.mirror:x==layerPS?scars98.layer:x==sheetPS?scars98.sheet:x==mixedPS?scars98.mixed:x;}
// Off the main thread, while the fight is on. Hulls already there stay.
void scarYard98(uint64_t hulls){
 if(!scars98.escort){
   NSError *err=nil;id<MTLLibrary> yard=[dev newLibraryWithURL:[NSURL fileURLWithPath:@"bin/duel.metallib"] error:&err];if(!yard){NSLog(@"%@",err);abort();}yard.label=@"duel";
   auto kernel=[&](NSString *name){NSError *bad=nil;CS c=[dev newComputePipelineStateWithFunction:made108(yard,name) error:&bad];if(!c){NSLog(@"%@ %@",name,bad);abort();}return c;};
   scars98.opaque=shipPass(@"shipV",@"opaqueF",yard);scars98.pit=shipPass(@"shipV",@"pitF",yard);scars98.canvas=shipPass(@"shipV",@"canvasF34",yard);
   scars98.cast=shipPass(@"castV51",@"castF51",yard);scars98.mirror=shipPass(@"mirrorV",@"mirrorF",yard);scars98.layer=shipPass(@"layerV",@"hardF",yard);scars98.sheet=shipPass(@"layerV",@"layerF",yard);scars98.mixed=shipPass(@"layerV",@"hardMixedF",yard);scars98.shade=shipPass(@"castV",@"castF",yard);
   scars98.pose=kernel(@"solvePose");scars98.escort=kernel(@"escortPose");
 }
 for(unsigned h=0;h<Chart::Count;h++)if(hulls>>h&loadedPlain>>h&1&&!hullMesh[92+shipMesh(h)])@autoreleasepool{loadMesh(shipMesh(h),true);}
 for(unsigned f=1;f<SHELL_OWN;f++)if(const int i=legendMesh(f);loadedFame>>f&1&&!hullMesh[wornMesh(i)])@autoreleasepool{loadMesh(i,true);}
}
void scarBerths98(uint64_t keep){
 for(unsigned h=0;h<Chart::Count;h++){int at=92+shipMesh(h);if(!(keep>>h&1)&&hullMesh[at]){hullMesh[at]=hullIndex[at]=nil;parts[at].clear();}}
 if(!keep)for(int at=wornMesh(Legend34);at<Meshes34;at++)if(hullMesh[at]){hullMesh[at]=hullIndex[at]=nil;parts[at].clear();}
}
// What her hull looks like, for the shaders.
void wear98(Params &v,int k){
 const auto &s=wounds98[k];const float clear=v.blastInfo54.w;      // 镜头推远了，船不该跟着发灰，见 handsky.inc
 v.battery50=0;v.damage51=v.rig51=v.fire51=v.fracture52=0;v.gun50=v.impact50=0;v.blastLocal54=0;v.blastInfo54={0,0,0,clear};v.draft53=0;
 for(auto &x:v.fuse54)x=0;for(auto &x:v.hearth53)x=0;for(auto &x:v.times50)x=0;const bool own=ownShell(int(fameOf(v)));if(!own)for(auto &x:v.aimC)x=0;      // 玩家捏的船拿这六十格装船形
 if(!s.any)return;
 v.battery50={1.f-s.hp.hull*.01f,1.f-s.hp.rig*.01f,float(s.hp.side),float(k+1)};
 v.damage51={s.wreck.sink,s.wreck.roll,s.wreck.pitch,0};
 v.rig51={s.wreck.angle(0),s.wreck.angle(1),s.wreck.angle(2),float(s.wreck.used)};
 v.fracture52=s.wreck.fracture(0);
 for(int i=0;i<16;i++)v.breach51[i]=s.wreck.holes[i];
 for(int i=0;i<6;i++)v.hearth53[i]=s.burn[i];
 for(int i=0;i<3;i++)v.fuse54[i]=s.fuse[i];
 v.blastLocal54={s.blast.local.x,s.blast.local.y,s.blast.local.z,s.blast.power};
 v.blastInfo54={s.blast.age,0,0,clear};
 for(auto &x:v.times50)x=10;
 if(!own)for(auto &x:v.aimC)x.w=-1;
}
// What the processor tells the water every tick. No more than six ticks are
// ever under way, so sixteen pages are plenty.
Buf feed97[16];unsigned page97=0;
static constexpr int guns97=40;
struct Feed97 {Fate97 fates[seats97];simd_float4 guns[2+guns97];Duel::Fight::Entry81 shots[Duel::Fight::rounds81],edges[12*seats97];};
Feed97& page()const{return *(Feed97*)feed97[page97%16].contents;}
