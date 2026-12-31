// 一片海的全部声明。大函数的函数体各在自己的文件里，改一处只重编那一块：
//   sea_make.mm 造  sea_step.mm 走  sea_draw.mm 画  sea_shapes.mm 海怪的形体  sea_battle.mm 单独出海和海战的窗口  sea_voyage.mm 航行的窗口
// 只加一个小函数，写在类里就行；一个函数超过几十行、又只有一处调用，就照上面几个的样子把函数体放出去。
#pragma once
#include "thrift.h"
#include "play/shells/shells.h"
#ifdef VOYAGE97
#include "water_frame.hpp"
#import <ImageIO/ImageIO.h>
#import <QuartzCore/CAMetalDisplayLink.h>
#if TARGET_OS_IPHONE
#include <os/proc.h>
#endif
#include "tables.h"                // 由 build.py 从原程序的数据写出
#include "budget.hpp"
#include <sys/sysctl.h>
#include "motion.hpp"
#include <queue>
#include <set>
#include <mutex>
#include <atomic>
#include <dlfcn.h>
#include <future>
#include <memory>
#include <map>
#include <sstream>
#include <optional>
#include <fcntl.h>
#include "app/link.h"
#include "play/homeport/ranks.h"
#include "play/landmark/marks.h"
#include "play/landmark/wonders.h"
#include "app/input.h"
#include "play/lantern/lamp.h"
#include "scribe.h"
#ifdef _WIN32
extern "C" void stage_underway(void);                     // 船在走、仗在打：没人碰也别让画面歇（port/gpu/kit.mm 的 lazy）
#endif
#include "pilot.hpp"
#include "lens.hpp"
#include "giveway.hpp"
#include "column.hpp"
#include "tow.hpp"
#include "seek.hpp"
#include "ashore.hpp"
#include "basins.hpp"
#endif
#import <MetalKit/MetalKit.h>
#import "app/view.h"
#import <QuartzCore/QuartzCore.h>
#include "app/pipes.h"
#include "app/shelf.h"
#include "app/away.h"
#include "play/crest/crest.h"
#include "forge/own.h"
void goods_lost(const char *what);[[noreturn]] void goods_halt(const char *what);id<MTLLibrary> goods_lib(id<MTLDevice>,NSString *path);extern std::atomic<bool> goodsLost;      // 非有不可的素材读不出来（sea_battle.mm）
#include "forge/paint.h"
#include "app/options.h"
#include "steady.hpp"
#include "app/display.h"
#ifdef VOYAGE97
// 玩家推拉远近：航行、海战都从这儿走。停手一会儿才记下，免得一边推一边写；自检不写
static inline void reachBy(double by){
 passage::FollowCamera::pull(by);static unsigned turn;static const bool test=getenv("WORLD_TEST")!=nullptr;const unsigned mine=++turn;
 if(!test)dispatch_after(dispatch_time(0,400*NSEC_PER_MSEC),dispatch_get_main_queue(),^{if(mine==turn)option_setFar(passage::FollowCamera::reach);});
}
#endif
#include "pack/pack.h"
#include "app/device.h"
#include <algorithm>
#import <QuartzCore/CAMetalDisplayLink.h>
#include <cmath>
#include <vector>
#include <array>
#include <unordered_map>
#include <unordered_set>
#include "seats97.h"
#include "mix56.h"
#include <random>
#include <chrono>
#include "model/waterline.h"
#include "manifest.h"
#include "yardRig.h"
#include "armorFit.h"
#include "frame49.h"
#include <atomic>
#include "model/duty.h"
#include "model/dutyEast.h"
#include "model/dutyJP.h"
using namespace std;
using Tex=id<MTLTexture>;
using Buf=id<MTLBuffer>;
using Cmd=id<MTLCommandBuffer>;
using CS=id<MTLComputePipelineState>;
using PS=id<MTLRenderPipelineState>;
struct Params {float t,dt,width,height; unsigned scene,nx,ny,frame; simd_float2 cam; float rough,chop,overcast;float yaw,scale,distance,travel;float speed,rudder,load,sheet; float skyFloor;simd_float2 track,move,focus,shift;simd_float4 brace,fill,flow;float distanceRun,eye,horizon;simd_float4 flex,spill,wing,escorts[9];float vesselSize[9];unsigned batteries,holds,outfit,hull,identity;uint64_t escortHulls;unsigned drydock,duty; float watchTime; simd_float4 pressure,trianglePressure,windSea,airOffset,waveOffset,breeze,windWaves,reef,haul,skyTime,climate,orbit,seaMix; float patrol,belly;simd_float4 stow,freight;unsigned ordnance;float liftStock;simd_float4 rowing,banks,link45,battery50,gun50,impact50,times50[3],damage51,rig51,fire51,breach51[16],wake51[10],fracture52,glint52[10],strike53,flex53,impactWake53[10],hearth53[6],draft53,fuse54[3],blastLocal54,blastInfo54,ventWake54[10],aimC[60];simd_float2 sheetAt;unsigned rigFit,stowG,clay,stowHi,lost97,sails34;simd_float4 surge,run15,far74,fend107,beast[5];simd_float4 dome{0,.2f,25,0};simd_uint4 crest;
#ifdef VOYAGE97
 simd_float4 chart,shadowSun,world;simd_float4 sites[4];simd_float2 coastAxes[4];float worldWeight,shoreRange,rasterCount,cityVisible;simd_float2 portTurn,canal;simd_float4 district[4],apron[4];simd_float4 reliefTown[4],landform[4],wings[4];unsigned numTowns;float quayMirror,rock=1;simd_float4 waterTone;simd_uchar2 rim[100];simd_float4 waveBase[3],travelStep;float shutter,swift;simd_float2 roam,pivot,loft{1,0};simd_float4 base116,castFrom;      // rock：船身点头、摇摆画几成（steady.hpp），占的是对齐空出来的地方；swift：快进到海图上的花纹掠得太快有几分；roam：船在罗盘方向上一共走了多远；pivot：头转的时候绕着哪一点，僚舰那几份也是旗舰这一点；loft：镜头升高（loft.inc），x 空气薄了几成，y 地形网格升到第几级，小数是正往上一级并了几成
#endif
 };
#ifdef VOYAGE97
static_assert(sizeof(Params)<=4096,"Params outgrew setBytes");
#include "surge.hpp"
#endif
constexpr int N=256;
struct Wave{float re,im,omega,invr;};
constexpr float sizes[3]={311,63.7,11.37};
#include "model/decks114.inc"
#include "model/decks_shells.inc"
#include "battle50.h"
#ifdef VOYAGE97
#include "battle97.h"
#endif
#include "tearGeometry.h"
#include "stage56.h"
#include <set>
#include <array>
#include "figure/carved.h"
#include "roster105.h"
extern "C" int kit_dye(void);void tagSails(void*,size_t,unsigned);      // 帆的号码藏在颜色里，只有安卓两款骁龙要，见 sea_make.mm
NSString* shell_path(NSString *asset);                                  // main 目录，见 app/shell.inc
// 自己调帆的开关：航行、海战同一个，哪边切了另一边都跟着。自检不读也不写玩家的选择，TRIM=1 是一开局就自己调
inline int trimHand=-1;
inline bool handTrim(){if(trimHand<0)trimHand=getenv("TRIM")?atoi(getenv("TRIM"))!=0:!getenv("WORLD_TEST")&&option_get(OPTION_TRIM_HAND);return trimHand;}
inline void handTrim(bool on){trimHand=on;if(!getenv("WORLD_TEST"))option_set(OPTION_TRIM_HAND,on);}
// 海上日升月落（作者 2026-12-27）：玩家那几份外壳给 DAY_CYCLE=240，一昼夜走多少秒真时间；没给就停着，走查和出图都靠这个。玩家在设置里选过“停在此刻”就一直停着
// 少晃：航行、海战同一个。走查认 CALM_VIEW=1（别叫 STEADY：那是老名字，风稳住的意思，备战时游戏自己会设，撞了名就替玩家打开了）；玩家没动过这一项的，跟着系统的“减弱动态效果”（app 外壳 steadySeed 头一回替他写下）
inline bool steadyTrial(){return getenv("WORLD_TEST")||getenv("QA_MONITOR")||getenv("IN_FILE");}      // 走查不读也不记，免得一趟开了，这台机器上别的都跟着开（同 app/display.inc 的 ownFrame）
inline bool steadyWant(){
    if(const char *e=getenv("CALM_VIEW")){if(const char *h=getenv("CALM_HAND"))sscanf(h,"%lf,%lf",&Steady::Quick,&Steady::Lead);return atoi(e);}if(steadyTrial())return false;
    if(!option_known(OPTION_STEADY)&&display_calm())option_set(OPTION_STEADY,true);return option_get(OPTION_STEADY);
}
inline void steadySet(bool on){steadyView=on;fprintf(stderr,"[少晃] %s\n",on?"开了":"关了");if(!steadyTrial()&&!getenv("CALM_VIEW"))option_set(OPTION_STEADY,on);}
inline bool skyHeld(){return !getenv("WORLD_TEST")&&option_get(OPTION_SKY_HELD);}
inline void skyHeld(bool on){if(!getenv("WORLD_TEST"))option_set(OPTION_SKY_HELD,on);}
struct Sea{
 id<MTLDevice> dev;
 Yard::Locker locker;

 bool sisterRig=getenv("SISTER_RIG")!=nullptr;
 struct Part {int start,n,id,bits,armor,battery;bool watch;int consignment=0,shutter=-1;bool canvas34=false,clip=false,backed55=false;int infill34=0,fitPart=-1;int coveredBy=0;int pair98=0;bool still108=false,hard124=false;int base=0,seq=0;bool bow=false,gear=false;int stuff=0;};      // stuff：玩家换的金属、玉这些料，单一种画法（forge/own.inc）
 static constexpr int Legend34=184,Meshes34=Legend34+4*(SHELLS-1);
 vector<Part> parts[Meshes34]; // as built, then as they come out of a fight
 #include "batch125.inc"
 Plating::Fit armorFit;
 bool ironTrial=getenv("IRON_TURN")!=nullptr;
 float reviewAzimuth=getenv("SUN_AZIMUTH")?atof(getenv("SUN_AZIMUTH")):0.f;
 bool clayPreview=getenv("PLATE_CLAY")!=nullptr;
 int twinEnds=getenv("LATINA_ENDS")?clamp(atoi(getenv("LATINA_ENDS")),0,5):0;
 int gunOverride=-1,defaults[5],plating[5],guns[5],cargo[5],berths[5],extraHands[5],armorOverride=-1,banksOverride=-1;
 id<MTLCommandQueue> queue;
 id<MTLLibrary> lib;
 CS portPS,washPS,drainPS,clothPS,linePS; Buf marks,fabric;
 Tex shelter[39+SHELLS]; CS pose; PS canvasPS34,wholePS34,pitPS124,farPS126,farSailPS126,farWholePS126,tinyPS126,opaqueVessel,vessel,cast,mirror,layerPS,sheetPS,mixedPS,shadePS,benchLayer;Tex layerZ124[4]; Tex clothDepth,solidDepth; Buf hullMesh[Meshes34],hullIndex[Meshes34],motion,flagRows;int flagHull=-1; Tex castMap,reflection,mirrorDepth,under83; PS transmit83;
 // Hull, insignia and refit are independent. No Galleon guns on the caravel.
 bool cut=getenv("CUTAWAY")!=nullptr;
 bool showLines=getenv("DRYDOCK")!=nullptr||cut;
 unsigned caravel=selectHull();
 static unsigned selectHull(){
#ifdef VOYAGE97
    if(!getenv("SHIP_CODE"))return Chart::slot[14];
#endif
    if(auto raw=getenv("SHIP_CODE")){char *end=nullptr;long code=strtol(raw,&end,10);if(raw==end||*end||code<0||code>=34){fprintf(stderr,"Invalid SHIP_CODE\n");exit(2);}return Chart::slot[code];}
    for(unsigned i=18;i<Chart::Count;i++)if(getenv([NSString stringWithUTF8String:Chart::ship(i).name].uppercaseString.UTF8String))return i;
    return getenv("SUE")?17u:getenv("TEKKO")?16u:getenv("ATAKE")?15u:getenv("SEKI")?14u:getenv("GALLEASS")?13u:getenv("GALIOT")?11u:getenv("REAL")?12u:getenv("GALLEY")?10u:getenv("TRADER")?9u:getenv("COASTER")?8u:getenv("JUNK")?7u:getenv("CARRACK")?6u:getenv("LIGHT")?5u:getenv("NAO")?4u:getenv("REDONDA")?3u:getenv("LATINA")?2u:getenv("CARAVEL")?1u:0u;
 }
 bool alternate=getenv("ALT_RIG")!=nullptr;
 int hullEnds[30]={twinEnds,twinEnds,twinEnds,twinEnds,twinEnds,twinEnds,twinEnds,twinEnds,twinEnds,twinEnds,twinEnds,twinEnds,twinEnds};
 bool raised[3]={getenv("RUDDER_UP")!=nullptr,getenv("RUDDER_UP")!=nullptr,getenv("RUDDER_UP")!=nullptr};
 float stock[3]={0,0,0};
 int &activePlate(){return armorFit.levels[0][caravel];}
 int plateFor(unsigned h,int seat,int type)const {
#ifdef VOYAGE97
    if(fits103[seat].any())return fits103[seat].plates();
#endif
    // Slot zero keeps the original five galleon outfit presets.
    if(!h)return !seat&&armorOverride>=0?armorOverride:plating[type];
    return armorFit.levels[seat][h];
 }
 int pickedGun[Chart::Count];      // 试装的炮，-1 用这个船型出厂的
 int earlyEnds[3]={twinEnds,twinEnds,twinEnds};
 int &activeEnds(){return caravel>=5?hullEnds[caravel-5]:caravel>=2?earlyEnds[caravel-2]:twinEnds;}
 bool mixed=getenv("MIXED")!=nullptr;
 int identity=getenv("INSIGNIA")?clamp(atoi(getenv("INSIGNIA")),0,9):(caravel>=18?9:caravel==17?8:caravel==16?7:caravel==15?6:caravel==14?5:caravel==13?4:1);
 bool worn98[crowd97]{}; // see wounds98 in fates97.inc
 bool secure15=false,exercise15=getenv("PORT_DRILL15")!=nullptr;
 int rig=4, shot=0;float yaw=-.40f; bool spin=false;
 bool sideLens61=getenv("SIDE61")!=nullptr;
 bool waveLens59=getenv("SURF59")!=nullptr;
 bool locked=getenv("LOCKED")!=nullptr,runup=false,veer=false,helm=false,ramp=false,inspect=false;
 float workDemand=0,fore=0,aft=0,blade=0,wind=0; bool customWind=false;
 float throttle=1, velocity=0, heading=0, turnRate=0, sheet=0;
 simd_float2 track{},previousFoam{};
 double distanceRun=0;
 bool record=getenv("LOG_ROUTE")!=nullptr;
 bool pairTrial=getenv("PAIR_TRIAL")!=nullptr;
 CS escortPS,crewPS; Buf crew; Tex craft,marco;
 #include "weather.inc"
 #include "environment.inc"
 #include "sailing.inc"
 #include "drive.inc"
 Muster muster;
 #include "accounts.inc"
 void poseWatch(id<MTLComputeCommandEncoder> e,Buf palette,const Params *own=nullptr){
   [e setComputePipelineState:crewPS];[e setBuffer:palette offset:0 atIndex:8];
   [e dispatchThreads:MTLSizeMake(8,1,1) threadsPerThreadgroup:MTLSizeMake(8,1,1)];if(own&&ownShell(int(fameOf(*own)))&&!plainSea())ownWatch(e,*own);
 }
 #include "rowing.inc"
 // The command changes the target course only. Yaw, drive, drag, and
 // position continue to be integrated by the same pilot as manual input.
 bool turn46=false,manualWheel46=false;
 float signalTime46=0.f,side46=1.f;
 bool trimming46()const{return count && (turn46||helm||manualWheel46);}
 void takeHelm46(){
    if(turn46){yaw=heading;turn46=false;signalTime46=0;}
 }
 #include "seamanship47.inc"
 float phase97=0;
 #include "duel50.inc"
 #include "fend107.inc"
 #include "lever34.inc"
 #include "debris52.inc"
 #include "watch67.inc"
 #include "passage68.inc"
 #include "fleet.inc"
 #include "lens46.inc"
 #include "feedback.inc"
 void advance(float t,float dt,unsigned frame);                        // sea_step.mm

 bool caps77=!getenv("NO_CAPS77");
 CS reset,launch,shadows,shafts,breaks,fft,grad,noise2,noise3,cloud;
#ifdef VOYAGE97
 #include "shore/chart.inc"
#endif
 Tex wakeSlope;
 struct {float time;simd_float2 shift,move,way;} since104{};unsigned face104=0;
 struct {float time=0;simd_float2 shift{},move{},step{},turn{1,0};unsigned face=0,count=0;bool late=false;} foam120;      // 碎浪的历史隔一张画算一次：欠着多久、镜头挪了转了多少
#ifdef VOYAGE97
 #include "livewake.inc"
 #include "company97.inc"
 #include "omen.inc"
#endif
 CS carry74; Tex wakes74[2];simd_float2 residual74{};
 PS sky,water,dayWater,squallWater,spray,rain,lantern;
 // 水面每像素只上一次色（ocean.metal 的 waterMesh 一段）：网格各点、每像素落在海面哪一处、上好的颜色
 struct {unsigned frame=~0u-1;int shot=-1;float sun=0;simd_uint3 ships{};float eye=0,horizon=0,scale=0;simd_float2 focus{};} lit97;       // 上一格画影子图时的样子，变了就全部重画
 PS seatPS,pastePS,pasteNotePS;CS meshPS;Buf bare;Tex seat,seatDepth,tint;unsigned noted=0,sinceNote=0;double turnNote=0;
 Buf active,drawArgs,drops,busy,seed[4],scratch;
 struct Net120{unsigned nx=0,ny=0;Buf indices,place;Tex mesh;} nets120[3];int net120=0;           // 水面网格：0 密，1、2 越来越疏
 bool trimGrid77=!getenv("FULL_GRID77");
 static constexpr int lightSide=384;      // 云影图一边多少格，管船周围 2304 见方，一格 6。取的时候本来就往糊里取（light43.inc），再细用不上
 Tex light,air,history[2],dis,maps[2],volume,noise,skytex;
 Params p{};

 simd_float4 airPrior66{},skyPrior119{};simd_float3 orbitPrior66{};
#ifdef VOYAGE97
#endif
bool lightPrior66=false;
 Buf cloudHistory;bool rainySky=false;
 float domeSpan=.75f;double viewWas119=0,domeView=0,domeAt=0,domeLo=0,domeHi=-1;int domeTop=0;double domeShape=0;void dome();      // 云图从地平线往上管到多大的正切；镜头上一格朝哪边；转了多少圈（不折回）；图里眼下新的是哪几列、从哪行起
 bool newSky=true;
 id<MTLDepthStencilState> ztest,zread,zfree;
 Tex depth,msColor; int samples=1;
#ifdef VOYAGE97
#include "adaptive.inc"
#include "snap.inc"
#endif
 int W,H;
 // Reserve a display-sized scene before presenting the first frame.
 FrameBudget49 budget49;
 double cost97=0;
#ifdef VOYAGE97
 bool atSea()const{return !duel;}                                    // 在航行。打仗和单独出海是另一套画面档位
#else
 bool atSea()const{return false;}
#endif
 #include "travel70.inc"
 #include "mirror69.inc"
 bool haveShadows62=false;
 unsigned ships62=0,scene62=0;uint64_t slot62=0;
 float light62=0;
 // A three-entry ring is enough for both the early warning (two frames
 // still in flight) and the last actual duration. Poll, never wait.
 Cmd recent49[3];
 double submitted49[3]{},target75[3]{},commit49=0;
 unsigned cursor49=0;
 bool fastPanel49=false,lock60=TARGET_OS_IPHONE||getenv("SAIL_LOCK_60")!=nullptr;
 void budgetStep49(){
   unsigned two=(cursor49+1)%3;
   Cmd old=recent49[cursor49];
   if(!old)return;
   bool busy=recent49[two].status<MTLCommandBufferStatusCompleted;
   double gpu=0,wait=0,gpuEnd=0;
   if(old.status==MTLCommandBufferStatusCompleted){
      gpuEnd=old.GPUEndTime;
      gpu=(gpuEnd-old.GPUStartTime)*1000.;
      wait=max(0.,(old.GPUStartTime-submitted49[cursor49])*1000.);
   }else{
      gpu=50.;busy=true;
   }
   budget49.fleet73=count==4 && shot==0 && !duel && !p.drydock && p.scale<.8f;
   budget49.fleetView75=count==4 && !duel && !p.drydock;
   cost97=gpu;
   budget49.observe75(gpu,wait,busy,gpuEnd,target75[cursor49]);
   budget49.sample(gpu,wait,busy,fastPanel49,false,gpuEnd);
 }
 void track49(Cmd cmd,double beforeCommit,double target){
    target75[cursor49]=target;
    recent49[cursor49]=cmd;
    submitted49[cursor49]=beforeCommit;
    cursor49=(cursor49+1)%3;
 }
 // 渲染程序建好就不再改，几片海同时在的时候用同一个，不重建；都不用了自动放掉
 #include "forge/own.inc"
 NSString *plate(NSString *a,NSString *b,unsigned kin)const{return [NSString stringWithFormat:@"plate %d %d %u %@ %@",int(duel),samples,kin,a,b];}
 CS compute(NSString *s,id<MTLLibrary> from=nil){
   if(!from){NSString *mine=duel?@"duel":@"ocean",*at=pipesFrom(mine,s);if(at!=mine)from=[dev newLibraryWithURL:[NSURL fileURLWithPath:[NSString stringWithFormat:@"bin/%@.metallib",at]] error:nil];}
   NSString *tag=plate(s,@"",0);if(from)tag=[@"own " stringByAppendingString:tag];if(CS c=shelf_find(tag))return c;
   NSError *err=nil;auto f=made108(from?:lib,s);auto c=[dev newComputePipelineStateWithFunction:f error:&err];
   if(!c){NSLog(@"%@ %@",s,err);abort();}shelf_put(tag,c);return c;
 }
 // The same function, made for one kind of batch (kin108).
 id<MTLFunction> made108(id<MTLLibrary> from,NSString *name,unsigned kin=0){
   auto k=[MTLFunctionConstantValues new];[k setConstantValue:&kin type:MTLDataTypeUInt atIndex:108];
   NSError *err=nil;auto f=[from newFunctionWithName:name constantValues:k error:&err];if(!f){NSLog(@"%@ %@",name,err);abort();}return f;
 }
 // A ship's pass, and the same pass for plain timber and for crew.
 std::unordered_map<const void*,std::array<PS,4>> kin108;
 PS shipPass(NSString *vs,NSString *fs,id<MTLLibrary> from=nil){
   PS whole=render(vs,fs,from);kin108[(__bridge void*)whole]={render(vs,fs,from,1),render(vs,fs,from,2)};return whole;
 }
 PS of108(PS whole,unsigned kin)const{auto k=kin?kin108.find((__bridge void*)whole):kin108.end();return k==kin108.end()?whole:k->second[kin-1];}
 PS render(NSString *vs,NSString *fs,id<MTLLibrary> from=nil,unsigned kin=0){
   NSString *tag=!from||from==lib?plate(vs,fs,kin):from==ownLib?[@"own " stringByAppendingString:plate(vs,fs,kin)]:nil;if(tag)if(PS c=shelf_find(tag)){named(c,vs,fs,kin);return c;}
   NSError *err=nil; auto d=[MTLRenderPipelineDescriptor new];
#ifdef VOYAGE97
   bool shadowVS=[vs isEqualToString:@"sunMapV"] || [vs isEqualToString:@"portSunV"];
   bool mirrorVS=[vs isEqualToString:@"strandMirrorV"]||[vs isEqualToString:@"coasterMirrorV"]||[vs isEqualToString:@"blockMirrorV"]||[vs isEqualToString:@"landMirrorV"] || [vs isEqualToString:@"portMirrorV"];
#else
   const bool shadowVS=false,mirrorVS=false;
#endif
   bool shadowPass=[fs isEqualToString:@"castF"]||[fs isEqualToString:@"castF51"];
   const bool sheet=[fs isEqualToString:@"layerF"],layered=sheet||[fs hasPrefix:@"hard"];
   if(!shadowVS&&!mirrorVS&&!shadowPass&&!layered&&![fs isEqualToString:@"mirrorF"]&&![fs isEqualToString:@"submergedF83"]&&![fs isEqualToString:@"ribWetF83"]&&![fs isEqualToString:@"beastWetF"]&&![fs isEqualToString:@"beastMirrorF"]) d.rasterSampleCount=samples;
   bool post70=[fs isEqualToString:@"passageF70"];
   if(post70)d.rasterSampleCount=1;
   const bool seats=[fs isEqualToString:@"seatF"],tints=[fs isEqualToString:@"waterF"]||[fs isEqualToString:@"daylightF"]||[fs isEqualToString:@"squallF"];
   if(seats||tints)d.rasterSampleCount=1;
   if([vs isEqualToString:@"volleyV50"]||[vs isEqualToString:@"impactV81"])d.rasterSampleCount=1;
   if(!from)from=lib;
   d.vertexFunction=made108(from,vs,kin); d.fragmentFunction=made108(from,fs,kin);
   if([fs isEqualToString:@"depthC"])d.colorAttachments[0].writeMask=MTLColorWriteMaskNone;
   if(layered){
     d.colorAttachments[0].pixelFormat=MTLPixelFormatRGBA16Float;
     d.colorAttachments[1].pixelFormat=MTLPixelFormatR16Float;d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;d.colorAttachments[sheet].writeMask=MTLColorWriteMaskNone;
#if TARGET_OS_SIMULATOR
     if(sheet){auto a=d.colorAttachments[0];a.blendingEnabled=YES;a.rgbBlendOperation=a.alphaBlendOperation=MTLBlendOperationMin;}      // 见 shadow44.inc 的 SIM_GPU
#endif
   }else{
     if(!shadowVS&&!shadowPass)d.colorAttachments[0].pixelFormat=seats?MTLPixelFormatRG16Uint:MTLPixelFormatBGRA8Unorm;
     if(!post70&&!tints)d.depthAttachmentPixelFormat=shadowVS||shadowPass?MTLPixelFormatDepth16Unorm:MTLPixelFormatDepth32Float;      // 船影也用 16 位：采样时让开 0.0007，合 46 格，看不出差别，占用省一半
   }
   if(
#ifdef VOYAGE97
      [vs isEqualToString:@"omenMistV"]||[vs isEqualToString:@"omenSpoutV"]||[vs isEqualToString:@"tenderWashV"]||[vs isEqualToString:@"rockPuffV"]||[vs isEqualToString:@"townShadeV"]||
#endif
      [vs isEqualToString:@"impactV81"]||[vs isEqualToString:@"volleyV50"]||[vs isEqualToString:@"fleckV"]||[vs isEqualToString:@"lanternV"]||[vs isEqualToString:@"rainV"]||[vs isEqualToString:@"sprayV"]||[vs isEqualToString:@"beadV86"]||[vs isEqualToString:@"markV111"]){
     auto a=d.colorAttachments[0];a.blendingEnabled=YES;a.writeMask=MTLColorWriteMaskAll;
     a.sourceAlphaBlendFactor=MTLBlendFactorOne;a.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
     a.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;a.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
   }
   if([vs isEqualToString:@"forgeFumeV"]||[vs isEqualToString:@"forgeGroundV"]||[vs isEqualToString:@"forgeDabV"]){auto a=d.colorAttachments[0];a.blendingEnabled=YES;a.sourceRGBBlendFactor=a.sourceAlphaBlendFactor=MTLBlendFactorOne;a.destinationRGBBlendFactor=a.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;}
   auto c=[dev newRenderPipelineStateWithDescriptor:d error:&err]; if(!c){NSLog(@"%@ %@ %@",vs,fs,err);abort();} if(tag)shelf_put(tag,c);named(c,vs,fs,kin);return c;
 }
 // 海战提前在后台热身画的那一张从不上屏，只为让驱动把着色器备好，画布里是什么都行：全叠在同一小块显存上，不各占一份
 static inline thread_local bool rehearse120=false;id<MTLHeap> sham120=nil;
 Tex open120(MTLTextureDescriptor *d){if(sham120)if(Tex t=[sham120 newTextureWithDescriptor:d]){[t makeAliasable];return t;}return [dev newTextureWithDescriptor:d];}
 // 画帆影时比远近用的，不落内存；几种边长各一张
#ifndef PORT_GAME
 static int gpu_rung(){return 0;}static void gpu_title(bool){}
#endif
 // 帆影图：两层帆布、一层实物。安卓上显卡掉过线的不画这一道，清成“没有遮挡”，帆和船身少一层自己投的影子
#if defined(PLAIN_GPU)
 void layerPass(Cmd cb,MTLRenderPassDescriptor *pass,Escort *mate=nullptr){layerDepth124(pass);layers44(cb,pass,mate);}
#else
 void layerPass(Cmd cb,MTLRenderPassDescriptor *pass,Escort *mate=nullptr){if(!gpu_rung())layerDepth124(pass);auto r=[cb renderCommandEncoderWithDescriptor:pass];if(!gpu_rung())boat(r,layerPS,mate);[r endEncoding];}
#endif
 void layerDepth124(MTLRenderPassDescriptor *pass){
   const auto side=pass.colorAttachments[0].texture.width;Tex __strong *t=layerZ124;while(*t&&(*t).width!=side&&t<layerZ124+3)t++;
   if(!*t||(*t).width!=side){auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float width:side height:side mipmapped:NO];d.storageMode=MTLStorageModeMemoryless;d.usage=MTLTextureUsageRenderTarget;*t=[dev newTextureWithDescriptor:d];}
   auto z=pass.depthAttachment;z.texture=*t;z.loadAction=MTLLoadActionClear;z.clearDepth=1;z.storeAction=MTLStoreActionDontCare;
 }
 Tex makeLayer(int side,MTLPixelFormat fmt){
   auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:side height:side mipmapped:NO];
   d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
   return open120(d);
 }
 Tex msTarget(MTLPixelFormat format,int width=0,int height=0){
   auto t=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:(width?width:W) height:(height?height:H) mipmapped:NO];
   t.textureType=MTLTextureType2DMultisample;t.sampleCount=samples;
   t.usage=MTLTextureUsageRenderTarget;t.storageMode=MTLStorageModeMemoryless;
   return [dev newTextureWithDescriptor:t];
 }
 Tex make(int w,int h,MTLPixelFormat fmt,int layers=1,int depth=1,bool mips=false){
   auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:w height:h mipmapped:mips];
   d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;
   if(fmt==MTLPixelFormatDepth16Unorm||fmt==MTLPixelFormatDepth32Float||fmt==MTLPixelFormatBGRA8Unorm)d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
   if(layers>1){d.textureType=MTLTextureType2DArray;d.arrayLength=layers;}
   if(depth>1){d.textureType=MTLTextureType3D;d.depth=depth;}
   return open120(d);
 }
 void spectrum(int s){
   // Two principal directions plus short local wind waves, amplitude normalized by band.
   float rms[4][3]={{.286,.106,.016},{.575,.176,.021},{.88,.239,.029},{.415,.123,.018}};
   float len[4][3]={{34,6.1,1.21},{35,7.3,1.24},{44,8.4,1.56},{38,6.9,1.35}};
   mt19937 rng(512+s*19);normal_distribution<float> gauss;
   vector<Wave> v(N*N*3);
   for(int c=0;c<3;c++){
     float ss=0;
     for(int y=0;y<N;y++)for(int x=0;x<N;x++){
       int xx=x>=128?x-256:x, yy=y>=128?y-256:y;
       float r=hypotf(xx,yy);if(r<1||r>109)continue;
       float k=r*2*M_PI/sizes[c];
       float angle=(c==0?.54f:-.52f)+(s==3?.17f:0);
       float proj=(xx*sinf(angle)-yy*cosf(angle))/r;
       float ratio=logf(sizes[c]/(r*len[s][c]))/(c==0?.38f:.54f);
       // Leave the two short bands isotropic until the FFT samples the wind.
       float amp=expf(-.25f*ratio*ratio)*(c==0?powf(max(0.f,proj),8.f):1.f)/r;
       Wave q={gauss(rng)*amp,gauss(rng)*amp,sqrtf(9.81f*k),1/r};
       v[c*N*N+y*N+x]=q;ss+=2*(q.re*q.re+q.im*q.im);
     }
     for(int i=c*N*N;i<(c+1)*N*N;i++){v[i].re*=rms[s][c]/sqrtf(ss);v[i].im*=rms[s][c]/sqrtf(ss);}
   }
   // A crossing swell packet in the periodic long band. Frequencies
   // disperse under the existing FFT; the focus is in world coordinates,
   // independent of ship position, throttle, helm and camera.
   if(s==2){
      float weights[N*N]={},total=0;
      for(int z=1;z<=14;z++)for(int x=-14;x<3;x++){
         float along=-.54f*x+.842f*z,across=.842f*x+.54f*z;
         float w=expf(-.5f*(powf((along-6.45f)/1.64f,2.f)+powf(across/1.32f,2.f)));
         weights[z*N+(x+N)%N]=w;
         total+=w;
      }
      for(int z=1;z<=14;z++)for(int x=-14;x<3;x++){
         int n=z*N+(x+N)%N;
         float phase=v[n].omega*5.08f-2*M_PI*(45.f*x-3.f*z)/sizes[0];
         float amp=1.50f*weights[n]/total;
         v[n].re+=amp*cosf(phase);
         v[n].im+=amp*sinf(phase);
      }
   }
   #include "swell67.inc"
   if(flat)for(auto& z:v)z.re=z.im=0;
   seed[s]=shelf_bytes(dev,v.data(),v.size()*sizeof(Wave));
 }
 // 船模的箱子（pack/mesh.py）里按标签各取一样。有一样没读出来、或者 good 说长短不对，隔 0.2 秒重读，一共三回；还不成，那样是 nil 或者照读到的给，由叫的人定怎么办。这些都是包里非有不可的，说“没有这个文件”也重读：盘断了就是这么说的
 static std::vector<NSData*> packed(NSString *path,std::initializer_list<int> tags,bool(*good)(const std::vector<NSData*>&)){
     for(int go=1;;go++){
        std::vector<NSData*> out;Pack box;const char *step="";int err=0;const char *at=path.UTF8String;const bool ok=pack_open1(&box,at,&step,&err);bool all=ok;
        for(int t:tags){size_t n=0;errno=0;void *p=ok?pack_take(&box,t,&n):nullptr;if(ok&&!p&&all)all=false,step="解开内容",err=errno;out.push_back(pack_data(p,n));}
        if(ok)pack_close(&box);if(all&&!good(out))all=false,step="内容不对",err=0;
        if(all){if(go>1)pack_tell(at,go,nullptr,0);return out;}
        pack_tell(at,go,step,err);if(go==3)return out;usleep(200000);
     }
 }
 // 不装箱的小份，一样三回
 static NSData *plain34(const char *at,size_t least){for(int go=1;;go++){errno=0;NSData *d=pack_feign(at)?nil:[NSData dataWithContentsOfFile:@(at)];if(d.length>=least){if(go>1)pack_tell(at,go,nullptr,0);return d;}pack_tell(at,go,"读内容",errno);if(go==3)return nil;usleep(200000);}}
 // 船身各处被挡住多少天光，一型一份；39 往后是自己另烘了一份的新船壳（shells.h 的 shade）
 int shadeAt(const Params &v,int rig)const{const unsigned f=fameOf(v);return f&&SHELL[f].shade&&shelter[39+f]?39+f:v.hull?4+v.hull:rig;}
 // slight：别家船用的小份，长宽高各减一半，三兆变四百 KB。船在屏上不到三百个像素长，一格还是一个像素上下
 Tex shadeOf120(int i,bool slight=false){
     const int part=slight?2:1;auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:256/part height:128/part mipmapped:NO];
     td.textureType=MTLTextureType3D;td.depth=96/part;td.storageMode=MTLStorageModeShared;td.usage=MTLTextureUsageShaderRead;
     NSString *key=i>=39?[NSString stringWithFormat:@"legend/%s_ao",SHELL[i-39].mesh]:[NSString stringWithFormat:@"ao%d",i];NSString *tag=slight?[key stringByAppendingString:@"_slight"]:key;if(Tex on=shelf_find(tag))return on;
     Tex to=[dev newTextureWithDescriptor:td];
     NSData* ao=packed([NSString stringWithFormat:@"model/%@.pack",key],{1},[](const std::vector<NSData*> &b){return b[0].length==256*128*96;})[0];
     const bool bare=ao.length!=256*128*96;if(bare){NSMutableData *w=[NSMutableData dataWithLength:256*128*96];memset(w.mutableBytes,255,w.length);ao=w;fprintf(stderr,"[RED] 船身遮光 %s 读不出来，先当没有遮挡画，下回用到再试（开发时：先跑 model/ambient.py、pack/mesh.py）\n",key.UTF8String);}
     vector<uint8_t> half;const auto *q=(const uint8_t*)ao.bytes;
     if(slight){half.resize(128*64*48);for(int z=0;z<48;z++)for(int y=0;y<64;y++)for(int x=0;x<128;x++){int sum=4;for(int k=0;k<8;k++)sum+=q[2*x+(k&1)+256*(2*y+(k>>1&1)+128*(2*z+(k>>2)))];half[x+128*(y+64*z)]=uint8_t(sum/8);}q=half.data();}
     [to replaceRegion:MTLRegionMake3D(0,0,0,256/part,128/part,96/part) mipmapLevel:0 slice:0 withBytes:q bytesPerRow:256/part bytesPerImage:256*128/part/part];
     if(!bare)shelf_put(tag,to);return to;
 }
 void loadShade(int i,bool slight=false){if(i>=39+SHELL_OWN){shadeOwn(i);return;}shelter[i]=shadeOf120(i,slight);}
 // 三艘终极船（play/lantern）换整副船壳，骨架还是 29、5、15 型的：零件名、桅、炮、关节都一样，只多出新零件（model/legend.py）。
 // 网号接在最后：184 起每副壳近、远两张，再往后是战损的两张。哪副看 p.crest.x：终极船在第 4、5 位，船厂卖的新船在 16–20 位（shells.h）
 static unsigned fameOf(const Params &v){const unsigned s=v.crest.x>>16&31u;return s?s:v.crest.x>>4&3u;}
 static unsigned sweepHull(const Params &v){return Chart::oared(v.hull)?v.hull:SHELL[fameOf(v)].oars;}      // 桨照哪一型桨船的摆，0 是没有桨。新船壳也能带桨
 bool rows(int seat)const{return sweepHull(seat?escorts[seat-1].view:p)!=0;}
 static int legendMesh(unsigned fame){return Legend34+2*(int(fame)-1);}
 int meshOf(const Params &v)const{const unsigned f=fameOf(v);if(f){const int i=legendMesh(f);if(hullMesh[i]||hullMesh[i+1])return i;}return shipMesh(v.hull);}
 static int wornMesh(int lod){return lod+(lod>=Legend34?2*(SHELLS-1):92);}
 unsigned loadedFame=0;uint64_t loadedPlain=0;
 // 哪几型有人穿着原来那身船壳。全换了新壳的，底船的网格一份也不装，只留遮挡图当“这型在场”的记号
 uint64_t plains()const{if(cacheAtlas49)return ~0ull;uint64_t m=0;if(!fameOf(p))m|=1ull<<p.hull;EACH104(j)if(!fameAt(j+1))m|=1ull<<hullAt97(j);return m;}      // 僚舰认名册，不认 escorts[].view：那份晚一拍，船队一换就会把刚装好的底船当成没人穿，放掉重装
 unsigned fames()const{unsigned m=1u<<fameOf(p);EACH104(j)m|=1u<<fameAt(j+1);return m&~1u;}
 void loadMesh(int lod,bool worn=false){
     const int at=worn?wornMesh(lod):lod;
     if(lod>=Legend34)if(const unsigned f=unsigned(lod-Legend34)/2+1;ownShell(int(f))){loadOwn(at,f,lod&1);return;}
     NSString *legend=nil;unsigned shellNo=0;if(lod>=Legend34){shellNo=unsigned(lod-Legend34)/2+1;const Shell &shell=SHELL[(lod-Legend34)/2+1];const int far=lod&1;
        legend=[NSString stringWithFormat:@"model/legend/%s%s",shell.mesh,far?"_far":""];lod=shipMesh(Chart::slot[shell.type])+far;}
     NSString* path=lod>=58?[NSString stringWithUTF8String:Chart::mesh[lod-58]]:lod==57?@"model/rowers32_far":lod==56?@"model/rowers32":lod==55?@"model/sue_far":lod==54?@"model/sue":lod==53?@"model/rowers33_far":lod==52?@"model/rowers33":lod==51?@"model/tekko_far":lod==50?@"model/tekko":lod==49?@"model/rowers31_far":lod==48?@"model/rowers31":lod==47?@"model/atake_far":lod==46?@"model/atake":lod==45?@"model/lookoutsJP":lod==44?@"model/watchJP":lod==43?@"model/rowers30_far":lod==42?@"model/rowers30":lod==41?@"model/seki_far":lod==40?@"model/seki":lod==39?@"model/rowers23_far":lod==38?@"model/rowers23":lod==37?@"model/galleass_far":lod==36?@"model/galleass":lod==35?@"model/rowers22_far":lod==34?@"model/rowers22":lod==33?@"model/rowers20_far":lod==32?@"model/rowers20":lod==31?@"model/real_far":lod==30?@"model/real":lod==29?@"model/galiot_far":lod==28?@"model/galiot":lod==27?@"model/rowers_far":lod==26?@"model/rowers":lod==25?@"model/lookoutsEast":lod==24?@"model/watchEast":lod==23?@"model/galley_far":lod==22?@"model/galley":lod==21?@"model/trader_far":lod==20?@"model/trader":lod==19?@"model/coaster_far":lod==18?@"model/coaster":lod==17?@"model/junk_far":lod==16?@"model/junk":lod==15?@"model/carrack_far":lod==14?@"model/carrack":lod==13?@"model/light_far":lod==12?@"model/light":lod==11?@"model/nao_far":lod==10?@"model/nao":lod==9?@"model/redonda_far":lod==8?@"model/redonda":lod==7?@"model/latina_far":lod==6?@"model/latina":lod==5?@"model/lookouts":lod==4?@"model/caravel_far":lod==3?@"model/caravel":lod==2?@"model/watch":lod?@"model/small":@"model/hull";
     // Use a combat skin only for combat hulls, never for shared crew or oars.
     bool iber=lod==0||lod==1||lod==12||lod==13;
     bool eastHull=lod>=16 && lod<=21;
     bool arabHull=lod>=58&&lod<=63;
     bool yard34=(lod>=6&&lod<=11)||(lod==14||lod==15)||(lod>=22&&lod<=23)||(lod>=28&&lod<=31)||(lod>=36&&lod<=37)||(lod>=64&&lod<80)||lod>=84;
     if(yard34)path=[path stringByAppendingString:@"Open"];
     if(arabHull)path=[path stringByAppendingString:@"Open"];
     if(eastHull)path=[path stringByAppendingString:@"Open"];
     if(iber)path=[path stringByAppendingString:@"Open"];
     if(lod>=80 && lod<84)path=[path stringByAppendingString:@"Open"];
     bool combatSkin=worn;for(int k=0;duel&&k<fleet97();k++)combatSkin|=lod==shipMesh(Chart::slot[code97(k)]);
     const bool closeSkin=combatSkin;
     // From afar she fights in her sailing mesh, sorted the same way.
     for(int k=0;duel&&k<fleet97();k++)combatSkin|=lod==shipMesh(Chart::slot[code97(k)])+1;
     if(closeSkin)path=[@"model/naval34/" stringByAppendingString:path.lastPathComponent];
     if(legend)path=closeSkin&&!(lod&1)?[legend stringByAppendingString:@"_war"]:legend;
     unsigned hull34=0;while(hull34<Chart::Count&&shipMesh(hull34)!=lod&&shipMesh(hull34)+1!=lod)hull34++;
     const auto whole34=[](const std::vector<NSData*> &b){return b[0].length&&b[1].length&&b[2]&&b[3].length==b[1].length/12*2;};
     auto box=packed([path stringByAppendingString:@".pack"],{1,2,3,6},whole34);
     if(!whole34(box)){goods_lost(path.UTF8String);static const uint32_t none[18]{};      // 这一拍先当它是一片看不见的三角，画完就停下来跟玩家说（开发时：先跑 model/yard.py、pack/mesh.py）
        box={[NSData dataWithBytes:none length:72],[NSData dataWithBytes:none length:12],[@"[]" dataUsingEncoding:NSUTF8StringEncoding],[NSData dataWithBytes:none length:2]};}
     NSData *bin=box[0],*ids=box[1];
     hullIndex[at]=[dev newBufferWithBytes:ids.bytes length:ids.length options:MTLResourceStorageModeShared];
     // 每个角朝哪边（pack/slim.py 算好的，三个角三位三位挤在两字节里）先搭在顶点号的高三位上，跟着次序表一起挪，排完再摘下来给 thin 用
     const auto tagged=(uint32_t*)hullIndex[at].contents;{const auto way=(const uint16_t*)box[3].bytes;for(size_t i=0;i<ids.length/4;i++)tagged[i]|=uint32_t(way[i/3]>>i%3*3&7)<<29;}
     const vector<uint32_t> whole(tagged,tagged+ids.length/4);
     hullMesh[at]=[dev newBufferWithBytes:bin.bytes length:bin.length options:MTLResourceStorageModeShared];if(kit_dye()&&hull34<Chart::Count)tagSails(hullMesh[at].contents,bin.length/24,hull34);
     NSArray* rows=[NSJSONSerialization JSONObjectWithData:box[2] options:0 error:nil];
     for(NSArray* r in rows){
        NSString* tag=r[0]; NSArray* tokens=[tag componentsSeparatedByString:@" "];
        int armor=[tag hasPrefix:@"Armor "]?[tokens[1] intValue]:-1;
        int bank=([tag hasPrefix:@"Ports "]||[tag hasPrefix:@"Battery "])?[tokens[1] intValue]:-1;
        if((lod>=6||iber) && [tag hasPrefix:@"Battery "])bank+=8;
        if([tag hasPrefix:@"Trade deck "]||[tag hasPrefix:@"Caravel Figure "]||[tag hasPrefix:@"HoldC "])continue;   // 旧饰牌不装，船头的雕像在 figure/；里壳谁也看不见，重装过的船模包里已经没有
        parts[at].push_back({[r[2] intValue],[r[3] intValue],[r[4] intValue],[r[1] intValue],armor,bank,bool([tag hasPrefix:@"11 Watch"]),[tag hasPrefix:@"Caravel Cargo "]?[tokens[2] intValue]:0,[tag hasPrefix:@"Caravel Shutter "]?[tokens[2] intValue]:-1});
        // 24-byte packed hull vertices carry the joint in the upper nibble.
        // Classify a complete indexed part once, including mixed fittings.
        Part& part=parts[at].back();part.gear=[tag hasPrefix:@"Caravel Standing gear"]||[tag hasPrefix:@"Caravel Haul "];
        if(legend&&(at<wornMesh(Legend34)?at-Legend34:at-wornMesh(Legend34))/2>=KEEL_KING)part.bow=[tag hasPrefix:@"Caravel Legend figure 0"];      // 自带的船头雕像：装了船首像就卸下。三艘终极船的和船身长在一起，留着
        if(legend&&at/2==(Legend34+2)/2&&([tag hasPrefix:@"Caravel Course "]||[tag hasPrefix:@"Caravel Upper "]))part.clip=true;      // 荷兰人号的破帆要能镂空
        if([tag hasPrefix:@"Caravel 02 Unplated "])part.coveredBy=[tokens[3] intValue];
        if([tag hasPrefix:@"Caravel Clad "]){
           part.armor=[tokens[2] intValue];
           if([tokens[3] isEqualToString:@"moving"])part.battery=8+[tokens[4] intValue];
           if([tokens[3] isEqualToString:@"blank"])part.shutter=[tokens[4] intValue];
        }
        if(armor>0 && tokens.count==4 && [tokens[2] isEqualToString:@"Rim"] && [tokens[3] intValue]>=0)
           part.battery=8+[tokens[3] intValue];
        bool banked=yard34||eastHull||arabHull||(lod>=40&&lod<=41)||(lod>=46&&lod<=47)||(lod>=50&&lod<=51)||(lod>=54&&lod<=55);
        if(banked && [tag hasPrefix:@"Caravel Rebates "])part.battery=8+[tokens[2] intValue];
        if(banked && part.shutter>=0 && tokens.count>3)part.armor=[tokens[3] intValue];
        if(iber||(lod>=80&&lod<84))part.fitPart=Yard::group(tag.UTF8String);
        else if(hull34<Chart::Count)part.fitPart=Sails::group(Muster::catalogue[hull34],tag.UTF8String);
        if([tag containsString:@" Infill34 "])part.infill34=1<<[tokens.lastObject intValue];
        // UV.x on both the shell and working decks is normalized. Its
        // sign bit survives dynamic clipping and marks enclosed material.
        if(combatSkin&&([tag hasSuffix:@"oak shell"]||[tag hasSuffix:@"Working decks"])){
           part.backed55=true;
           auto dst=(uint32_t*)hullMesh[at].contents;
           auto indices=(const uint32_t*)ids.bytes;
           for(int j=part.start;j<part.start+part.n;j++)dst[6*indices[j]+4]|=0x80000000u;
        }
        // Only the standing gear belongs to the hinge. The aft gallery,
        // cap rails and bowsprit share the original rigid joint.
        if(combatSkin && (lod>=58||iber) && [tag hasPrefix:@"Caravel Standing gear "]){
           unsigned mast=unsigned([tokens.lastObject intValue]);
           if(mast>2)abort();
           auto dst=(uint32_t*)hullMesh[at].contents;
           auto indices=(const uint32_t*)ids.bytes;
           for(int j=part.start;j<part.start+part.n;j++){
              auto &shade=dst[6*indices[j]+3];
              shade=(shade&0x0fffffffu)|((9u+mast)<<28);
           }
        }
        // 桅杆、接高的桅顶（加了上帆才有）：钉死的点里没写明长在哪根桅上的，照零件名补上，断桅时跟着倒（caravel.inc 的 standing）
        if(combatSkin&&([tag hasPrefix:@"Caravel Standing timber "]||([tag hasPrefix:@"Caravel Upper "]&&[tag hasSuffix:@".1"]))){
           const int mast=[tokens.lastObject intValue];if(mast<0||mast>2)abort();
           auto dst=(uint32_t*)hullMesh[at].contents;auto indices=(const uint32_t*)ids.bytes;
           for(int j=part.start;j<part.start+part.n;j++){auto *q=dst+6*indices[j];float v;memcpy(&v,q+5,4);if(!(q[3]>>28)&&v>=-1&&v<440)v+=512+128*mast,memcpy(q+5,&v,4);}
        }
        const auto words=(const uint32_t*)bin.bytes;
        const auto index=(const uint32_t*)ids.bytes;
        for(int i=part.start;i<part.start+part.n;i++){
           unsigned joint=words[6*index[i]+3]>>28;
           if(joint>=10&&joint<=12){part.clip=true;break;}
        }
        unsigned h=2;while(h<Chart::Count&&shipMesh(h)!=lod&&shipMesh(h)+1!=lod)h++;
        if((part.battery==8||!part.shutter)&&part.n&&h<Chart::Count){
           auto dest=(uint32_t*)hullIndex[at].contents;auto rest=(const float*)bin.bytes;
           const float middle=Duel::ships34[Muster::catalogue[h]].pins[2].x;
           vector<uint32_t> near,other;
           for(int a=part.start;a<part.start+part.n;a+=3){
              float x=(rest[6*index[a]]+rest[6*index[a+1]]+rest[6*index[a+2]])/3;
              auto &to=fabsf(x-middle)<.58f?near:other;to.insert(to.end(),whole.begin()+a,whole.begin()+a+3);
           }
           std::copy(near.begin(),near.end(),dest+part.start);
           std::copy(other.begin(),other.end(),dest+part.start+near.size());part.pair98=int(near.size());
        }
        else if(combatSkin&&!part.watch&&part.n){
           // Attribute dispatch happens at upload. Keep positions and muzzle
           // vertex IDs immutable, partition only complete indexed triangles.
           auto dest=(uint32_t*)hullIndex[at].contents;
           vector<uint32_t> canvas;int cursor=part.start;
           for(int a=part.start;a<part.start+part.n;a+=3){
             unsigned mat=(words[6*index[a]+3]>>24)&15u;
             if(mat>=4&&mat<=8)canvas.insert(canvas.end(),whole.begin()+a,whole.begin()+a+3);
             else for(int v=0;v<3;v++)dest[cursor++]=whole[a+v];
           }
           if(canvas.size()){
             std::copy(canvas.begin(),canvas.end(),dest+cursor);
             if(cursor==part.start)part.canvas34=true;
             else{
                Part cloth=part;
                part.n=cursor-part.start;
                cloth.canvas34=true;cloth.n=int(canvas.size());cloth.start=cursor;
                parts[at].push_back(cloth);
             }
           }
        }
     }
     // 装了船首像就要让开的：扎到船底的支索、撑船首帆的正中那根杆，各自单拆成一件，画的时候跳过（figure/clearBow.h）
     if(const int no=legend?34+int(shellNo):hull34<Chart::Count?int(Muster::catalogue[hull34]):-1;no>=0&&no<CARVED_SHIPS){
        const auto skin=(const uint32_t*)hullMesh[at].contents;vector<Part> aside;
        for(Part &part:parts[at]){
           const bool spar=part.fitPart==6&&bowSpars[no].x>0;if(!spar&&(part.fitPart>=0||part.armor>=0||part.battery>=0||part.watch||part.pair98))continue;
           vector<uint32_t> stay,go;for(int i=part.start;i+2<part.start+part.n;i+=3){const uint32_t *q[3];for(int k=0;k<3;k++)q[k]=skin+6*(tagged[i+k]&0x1fffffffu);
              const bool out=spar?!(q[0][3]>>28||q[1][3]>>28||q[2][3]>>28):bow_stay(no,(const float*)q[0],(const float*)q[1],(const float*)q[2]);auto &to=out?go:stay;to.insert(to.end(),tagged+i,tagged+i+3);}
           if(go.empty())continue;
           std::copy(stay.begin(),stay.end(),tagged+part.start);std::copy(go.begin(),go.end(),tagged+part.start+stay.size());
           Part one=part;one.start=part.start+int(stay.size());one.n=int(go.size());one.bow=true;part.n=int(stay.size());aside.push_back(one);
           if(getenv("STREAM_LOG"))fprintf(stderr,"BOW 船 %d 网 %d：拆出%s %zu 片\n",no,at,spar?"撑杆":"支索",go.size()/3);
        }
        parts[at].insert(parts[at].end(),aside.begin(),aside.end());
     }
     const auto points=(const uint32_t*)hullMesh[at].contents,order=(const uint32_t*)hullIndex[at].contents;
     for(Part& part:parts[at])part.still108=std::all_of(order+part.start,order+part.start+part.n,[&](uint32_t v){return points[6*(v&0x1fffffffu)+3]>>28==0;});
     // 一片帆布也没有的零件（材质 4、5、6 是帆布，13 号关节往上是人）：画帆影时只走实物那一路
     for(Part& part:parts[at])part.hard124=std::all_of(order+part.start,order+part.start+part.n,[&](uint32_t v){const uint32_t w=points[6*(v&0x1fffffffu)+3],m=w>>24&15;return m<4||m>6||w>>28>=13;});
     for(size_t i=0;i<parts[at].size();i++)parts[at][i].seq=int(i);
     gather125(parts[at],tagged,hullIndex[at].length/4);
     {auto &way=ways120[at];way.assign(worn?0:ids.length/4,0);for(size_t i=0;i<ids.length/4;i++){if(!worn)way[i]=uint8_t(tagged[i]>>29);tagged[i]&=0x1fffffffu;}}      // 挨打用的那份不合粗网格
     hullMesh[at]=shelf_same(hullMesh[at]);hullIndex[at]=shelf_same(hullIndex[at]);   // 装好就不再改，别的海也用这一份
 }
 // 船模的省料档：落在同一小格里、同一个关节同一种料的顶点并成一个，缩没了的三角不要。顶点不动，只换次序表
 // 0 影子图和倒影用，格子大，比格子细的绳子就没了；1 到 4 主画面用，由近到远（粗模不建 2），格子在屏上一两个像素，颜色不同的不并
 // 次序表一个数占两字节：每个零件的顶点挨在一起，从它自己头一个顶点数起就够用；有零件超过六万五千个的那张才用四字节
 // 量真机：FLEET_AB=几样相加，同一局里每十张照新的画、每十张照旧的画，日志交给 qa/海战84/对半.py
 // 1 省料船模 4 水面网格放疏 8 船边的浪隔张推 16 手机海战每秒推 60 拍 32 远处的水横减半（旧的那十张整张算） 64 天空和云影（“旧的”那十张整个不算，量它值多少）
 const int ab120=getenv("FLEET_AB")?atoi(getenv("FLEET_AB")):0;unsigned pics120=0;
 bool oldWay120(int which)const{return ab120&which&&pics120/10%2;}
 // 画质“老电脑”少算的几样（display.h）。1 隔张算的门槛按三十张定（碎浪、船边水纹、船影轮换、云慢慢补）：原来按六十张定，一慢就全失灵，越慢画得越多
 // 2 天和云影隔一张补  4 船影子图六张轮一遍  16 船用省料的模型  64 水只算四分之一的点，画幅不到 560 行的不省：点本来就少，再省浪花成一条条方块（8 不照倒影、32 不画飞沫水珠量下来只省 0–2%，撤了）
 // LEAN=几样相加 只开这几样；LEAN_AB=一样 每四十张关一回这样，同一局里对拍，账和 FLEET_AB 一个写法
 bool lean130=false;static int leanAB(){static const int v=getenv("LEAN_AB")?atoi(getenv("LEAN_AB")):0;return v;}
 bool lean(int which)const{static const int on=getenv("LEAN")?atoi(getenv("LEAN")):~0;return lean130&&on&which&&!(leanAB()&which&&pics120/40%2);}
 void log120(Cmd cb){if((!ab120&&!leanAB())||pics120<60)return;const unsigned n=pics120;const int old=n/(leanAB()?40:10)%2;[cb addCompletedHandler:^(id<MTLCommandBuffer> c){fprintf(stderr,"AB120 %u %d %.3f %.6f\n",n,old,1e3*(c.GPUEndTime-c.GPUStartTime),c.GPUEndTime);}];}
 bool unseen120=false;                                          // 这一拍不出画面
 int swell126=0;                                           // 最大那层浪：0 还没推过，1 上一张推了，2 上一张没推
 bool count120=getenv("BOAT120");size_t drawn120[5]{};
 struct Thin120{Buf index;bool narrow=false;vector<Part> parts;};vector<vector<uint8_t>> ways120=vector<vector<uint8_t>>(Meshes34);      // 每个角朝哪边，合完粗网格就放掉
 vector<std::array<Thin120,5>> thin120=vector<std::array<Thin120,5>>(Meshes34);      // 放堆上：Sea 有时摆在栈上，手机一个函数占栈不许过 400 KB
 template<class T> struct Room120{T *at=nullptr;size_t n;Room120(size_t k):n(k*sizeof(T)){if(n){void *p=mmap(nullptr,n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);if(p==MAP_FAILED)abort();at=(T*)p;}}~Room120(){if(at)munmap(at,n);}
    Room120(const Room120&)=delete;Room120 &operator=(const Room120&)=delete;T &operator[](size_t i){return at[i];}};      // 大块临时表：系统给的就是零，用完当场退
 struct Slots120{               // 开放寻址的查找表：装模时一条船要查几十万次，标准库那种一格一格申请内存的太慢
    // 一张表几兆到十几兆，直接向系统单要、用完当场退。走普通申请的话，放掉了系统也先留着，十条船能挂几百兆到仗打完
    struct __attribute__((packed,aligned(4))) Slot{uint64_t first;uint32_t second;};static size_t room(size_t n){size_t m=1024;while(m<2*n)m*=2;return m*sizeof(Slot);}Slot *at;size_t mask;Slots120(size_t n){size_t m=1024;while(m<2*n)m*=2;mask=m-1;void *p=mmap(nullptr,m*sizeof(Slot),PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);if(p==MAP_FAILED)abort();at=(Slot*)p;}
    ~Slots120(){munmap(at,(mask+1)*sizeof(Slot));}Slots120(const Slots120&)=delete;Slots120 &operator=(const Slots120&)=delete;
    std::pair<uint32_t*,bool> put(uint64_t key,uint32_t v){key*=0x9E3779B97F4A7C15ull;key^=key>>29;key*=0xBF58476D1CE4E5B9ull;key^=key>>32;key|=!key;for(size_t i=key&mask;;i=(i+1)&mask){if(!at[i].first){at[i].first=key;at[i].second=v;return {(uint32_t*)((char*)(at+i)+8),true};}if(at[i].first==key)return {(uint32_t*)((char*)(at+i)+8),false};}}
 };
 void thin(int at,int level,bool near){
    const double t120=CACurrentMediaTime();auto &t=thin120[at][level];t={};const float wide=(float[]){.4f,near?.08f:.115f,.15f,.3f,.5f}[level];
    const auto points=(const uint32_t*)hullMesh[at].contents,order=(const uint32_t*)hullIndex[at].contents;vector<uint32_t> out;out.reserve(hullIndex[at].length/4/2);size_t was=0;
    // 同一处常有几个顶点，各带各的贴图坐标：并到一处以后，挑坐标最接近原来的那个，木纹才不会扯歪
    auto place=[&](uint32_t v){const uint32_t *w=points+6*v;return (uint64_t(w[0])*0x9E3779B97F4A7C15ull^uint64_t(w[1])*0xC2B2AE3D27D4EB4Full^uint64_t(w[2])*0x165667B19E3779F9ull)+(w[3]>>24);};
    const uint32_t many=uint32_t(hullMesh[at].length/24);Room120<uint32_t> next(level?many:0),home(level?many:0);      // 同一处的连成一串：home 是串头，next 存下一个的号加一，0 就是到头
    uint64_t round=0;
    if(level){Slots120 twins(many);for(uint32_t v=0;v<many;v++){auto [slot,fresh]=twins.put(place(v),v);home[v]=*slot;if(!fresh){next[v]=next[*slot];next[*slot]=v+1;}}}      // 查表用完当场退，下面两张才开
    Slots120 first(many),had(hullIndex[at].length/12);
    // 每个角朝哪边（上下前后左右，或者都不是）：薄板两面的顶点不许并，不然底面的颜色会翻上来。打包时照原来的船模算好的，见 pack/slim.py
    const uint8_t *way=ways120[at].data();
    auto rows=parts[at];std::sort(rows.begin(),rows.end(),[](const Part& a,const Part& b){return a.seq<b.seq;});      // 照模型里原来的先后并，并到一处时先到的作数；并完再归堆
    for(Part part:rows){
       const int from=int(out.size());was+=part.n;round++;
       auto one=[&](uint32_t v,uint8_t face){
          const uint32_t *w=points+6*v;const float *q=(const float*)w;const float cell=w[3]>>28>=10&&w[3]>>28<=12&&level?1.5f*wide:wide;auto g=[&](float x){return uint64_t(int(floorf(x/cell))+4096)&8191;};      // 炮件密，格子放宽一半
          uint64_t key=g(q[0])|g(q[1])<<13|g(q[2])<<26|uint64_t(w[3]>>24)<<39;if(level==4)key|=uint64_t(w[3]>>22&3)<<47|uint64_t(w[3]>>14&3)<<50|uint64_t(w[3]>>6&3)<<53|uint64_t(face==3||face==4?face:0)<<56;      // 最远那档：颜色分得粗些，朝向只分朝天朝海
          else if(level)key|=uint64_t(w[3]>>21&7)<<47|uint64_t(w[3]>>13&7)<<50|uint64_t(w[3]>>5&7)<<53|uint64_t(face)<<56;
          // 会动的件和几处特别的木头，贴图坐标里写着编号，不同的不并
          if(level&&(w[3]>>28||q[5]<-40||q[5]>=440))key^=(uint64_t(uint32_t(int(floorf(q[4]*4))))*0x9E3779B97F4A7C15ull^uint64_t(uint32_t(int(floorf(q[5]*4))))*0xC2B2AE3D27D4EB4Full)|1ull<<63;
          return *first.put(key^round*0xD6E8FEB86659FD93ull,v).first;
       };
       auto like=[&](uint32_t to,uint32_t v){
          if(!level||to==v)return to;const float *a=(const float*)(points+6*v);
          // 这几种料的花纹照位置算，炮件的贴图坐标只记编号：合用一个顶点，画起来少算一半多
          {const uint32_t w=points[6*v+3],m=w>>24&15,j=w>>28;const float *b=(const float*)(points+6*to);if(((m<4||m==10||m==13)&&!j||j>=10&&j<=12)&&signbit(a[4])==signbit(b[4]))return to;}
          float best=1e30f;uint32_t pick=to;
          for(uint32_t o=home[to]+1;o;o=next[o]){o--;const float *b=(const float*)(points+6*o);const float d=(a[4]-b[4])*(a[4]-b[4])+(a[5]-b[5])*(a[5]-b[5]);if(d<best)best=d,pick=o;}
          return pick;
       };
       const int pairs=part.pair98;
       for(int i=part.start;i+2<part.start+part.n;i+=3){
          if(pairs&&i-part.start==pairs)part.pair98=int(out.size())-from,round++;
          uint32_t v[3]={one(order[i],way[i]),one(order[i+1],way[i+1]),one(order[i+2],way[i+2])};if(v[0]==v[1]||v[1]==v[2]||v[0]==v[2])continue;
          uint32_t s[3]={v[0],v[1],v[2]};std::sort(s,s+3);if(!had.put((uint64_t(s[0])|uint64_t(s[1])<<21|uint64_t(s[2])<<42)^round*0xD6E8FEB86659FD93ull,0).second)continue;
          for(int k=0;k<3;k++)out.push_back(like(v[k],order[i+k]));
       }
       part.start=from;part.n=int(out.size())-from;t.parts.push_back(part);
    }
    if(out.empty())out.push_back(0);      // 没读出来的船模一片也没有
    gather125(t.parts,out.data(),out.size());
    // 同一套的零件尽量共用一个起点，画的时候才并得成一批；凑到装不下两字节为止
    t.narrow=true;
    for(size_t i=0;i<t.parts.size();){
       uint32_t low=~0u,high=0;size_t j=i;
       for(;j<t.parts.size();j++){auto &q=t.parts[j];if(!q.n)continue;auto [lo,hi]=std::minmax_element(out.begin()+q.start,out.begin()+q.start+q.n);const uint32_t l=min(low,*lo),h=max(high,*hi);if(h-l>=65536&&high>=low)break;low=l;high=h;}
       if(high>=low)t.narrow&=high-low<65536;
       for(;i<j;i++)t.parts[i].base=high>=low?int(low):0;
    }
    vector<uint16_t> slim;if(t.narrow){slim.resize(out.size());for(auto &part:t.parts)for(int i=part.start;i<part.start+part.n;i++)slim[i]=uint16_t(out[i]-part.base);}else for(auto &part:t.parts)part.base=0;
    t.index=shelf_bytes(dev,t.narrow?(const void*)slim.data():out.data(),max(size_t(4),out.size()*(t.narrow?2:4)));
    if(getenv("STREAM_LOG"))fprintf(stderr,"THIN120 网 %d 档 %d：%zu → %zu 个三角，%zu KB，%.1f 毫秒\n",at,level,was/3,out.size()/3,size_t(t.index.length/1024),1e3*(CACurrentMediaTime()-t120));
 }
 // Each hull owns two mesh levels and an occlusion volume. Only the
 // galleon varies the volume with outfit. Crew meshes are shared.
 static int shipMesh(unsigned h){
    constexpr int base[]={0,3,6,8,10,12,14,16,18,20,22,28,30,36,40,46,50,54};
    return h<18?base[h]:58+2*(h-18);
 }
 static int benchMesh(unsigned h){
    constexpr int base[]={26,32,34,38,42,48,52,56};
    return base[h-10];
 }
 uint64_t loadedEscorts=0,loadedTrail97=0;
 // 航行里细船模只有旗舰画得到，僚舰和别家船从来只画粗的那张，就只装粗的（细的一张三到十三兆）；别家船的遮光图也只要小份
 bool spare104()const{return !duel&&!slipPS&&!cacheAtlas49&&!p.drydock&&shot!=20&&shot!=21;}
 uint64_t fineOf104()const{return fine121&(!spare104()?~0ull:fameOf(p)?0:1ull<<p.hull);}
 bool nearFame104(unsigned f)const{return !spare104()||fameOf(p)==f;}
 bool nearBench104(int oars)const{return !spare104()||int(sweepHull(p))==oars;}
 uint64_t ours104()const{if(!spare104())return ~0ull;uint64_t m=1ull<<p.hull;for(int j=0;j<mine97();j++)m|=1ull<<hullAt97(j);return m;}
 unsigned oursFame104()const{if(!spare104())return ~0u;unsigned m=1u<<fameOf(p);for(int j=0;j<mine97();j++)m|=1u<<fameAt(j+1);return m;}
 uint64_t slight104=0;unsigned slightFame104=0;                      // 眼下装的是小份遮光图的
 bool wanting104()const{const unsigned f=fameOf(p),o=sweepHull(p);return slight104&ours104()||slightFame104&oursFame104()||spare104()&&(fine121>>p.hull&1)&&(!hullMesh[meshOf(p)]||(o&&!hullMesh[benchMesh(o)]));}      // 旗舰换了船，或者别家的归了自己
 uint64_t trailHulls97()const{uint64_t v=0;for(int j=mates97;j<count;j++)v|=1ull<<hullAt97(j);for(int j=trail97;j<stern104();j++)v|=1ull<<hullAt97(j);return v;}      // 后头那几条是哪几型
 // The catalogue browser can switch to any hull on the next click.
 // Preload there only, before the window is shown, when memory permits.
 bool cacheAtlas49=false;
 void prepareFleet(){
   uint64_t active=cacheAtlas49?~0ull:1ull<<p.hull;
   EACH104(j)active|=1ull<<hullAt97(j);
   keepFleet(active,plains());
 }
 // 精细模只给这几型留。白刃战期间海战停着不画，一型也不留，回来再装
 uint64_t fine121=~0ull;
 static inline void(^aside121)(bool)=nil;                             // 航行那片海也为打完回来备着同一份船模：白刃战开场请它先松手，打完再备好
 void keepFine121(uint64_t types){
   fine121=types;for(unsigned h=0;h<Chart::Count;h++)if(shelter[h+4]){const int i=shipMesh(h);if(types>>h&loadedPlain>>h&1){if(!hullMesh[i])@autoreleasepool{loadMesh(i);ways120[i]={};}}else{hullMesh[i]=hullIndex[i]=nil;parts[i].clear();}}      // 零件表是往后追加的，不清的话重装会画两遍
 }
 // 一批网各抽各的省料档
 void thinAll(const vector<simd_int2> &due120){const simd_int2 *list=due120.data();const size_t n=due120.size();std::atomic<size_t> next{0};auto *turn=&next;
    vector<char> close;for(auto d:due120){bool far=d.x>=Legend34&&d.x&1;for(unsigned h=0;h<Chart::Count;h++)far|=d.x==shipMesh(h)+1;close.push_back(!far);}const char *near=close.data();
    // 并一档大船要三四十兆临时表，几个一起开就是一两百兆的尖。所以最多四个一起，临时表加起来不过 64 MB，轮不上的等一等；单独一个超了也放行
    std::mutex gate;std::condition_variable freed;size_t used=0;auto *g=&gate;auto *f=&freed;auto *u=&used;
    if(n){dispatch_apply(min<size_t>(4,n),DISPATCH_APPLY_AUTO,^(size_t){for(size_t k;(k=(*turn)++)<n;)@autoreleasepool{
       const int at=list[k].x;const size_t want=Slots120::room(hullMesh[at].length/24)+Slots120::room(hullIndex[at].length/12)+hullMesh[at].length/2;
       {std::unique_lock<std::mutex> l(*g);f->wait(l,[&]{return !*u||*u+want<=(64u<<20);});*u+=want;}
       thin(at,list[k].y,near[k]);{std::lock_guard<std::mutex> l(*g);*u-=want;}f->notify_all();}});}for(auto &w:ways120)w={};}
 vector<simd_int2> tiers120(int i,bool far)const{vector<simd_int2> v;if(i>=legendMesh(SHELL_OWN))return v;if(far)v.push_back(simd_int2{i,0});if(duel||(far&&!slipPS))for(int l:far?std::initializer_list<int>{1,3,4}:std::initializer_list<int>{1,2})v.push_back(simd_int2{i,l});return v;}
 // 别家船队快露面了，先在后台把它的船模备好。以前是露面那一帧当场装、当场抽，手机上主线程一停就是 40 到 75 毫秒。
 // 只写眼下没人穿的那几型的格子，画面那边不碰它们；keepFleet 来收之前先等这边做完
 struct Brew120{dispatch_group_t g=dispatch_group_create();std::atomic<bool> busy{false};std::atomic<double> done{0};uint64_t hulls=0;unsigned fame=0;vector<Tex> shade;~Brew120(){dispatch_group_wait(g,DISPATCH_TIME_FOREVER);}} brew120;
 bool foreFleet(uint64_t hulls,uint64_t plain,unsigned fame){         // 备齐了没有；没备过就开始备。plain：哪几型要底船那身；fame：哪几副换装的壳
  if(static const char *const lag=getenv("LAG97");lag&&strchr(lag,',')){static double from=0;const double now=CACurrentMediaTime();if(now-from>30)from=now;if(now-from<atof(strchr(lag,',')+1))return false;}      // 走查 LAG97=海战造几秒,船模备几秒：装作机器慢
   if(brew120.busy)return false;
   bool grown=true;for(int f=SHELL_OWN;f<SHELLS;f++)if(fame>>f&1)grown&=forge::ready(f);fame&=(1u<<SHELL_OWN)-1;      // 玩家捏的没有烘好的船模、遮光文件，往下一概不许碰文件（从前当成有的去读，读不到就停机，内测 某位玩家）。它从报来那一刻起自己在后台长，这儿只问长好没有：没好就晚几拍露面，不叫主线程干等
   for(unsigned h=0;h<Chart::Count;h++)if(shelter[h+4])hulls&=~(1ull<<h);
   hulls&=~brew120.hulls;fame&=~loadedFame&~brew120.fame&~1u;if(!hulls&&!fame)return grown;
   plain&=hulls;brew120.hulls|=hulls;brew120.fame|=fame;brew120.done=0;brew120.busy=true;auto *me=this;const bool lean=spare104();
   dispatch_group_async(brew120.g,dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{@autoreleasepool{const double t0=CACurrentMediaTime();vector<simd_int2> due;auto load=[&](int i,bool ship,bool far){if(me->hullMesh[i])return;me->loadMesh(i);if(ship)for(auto d:me->tiers120(i,far))due.push_back(d);};
     for(unsigned h=0;h<Chart::Count;h++)if(hulls>>h&1){for(unsigned i=h?h+4:0;i<=h+4;i++)me->brew120.shade.push_back(me->shadeOf120(i,lean));
       if(plain>>h&1)for(int k=lean;k<2;k++)if(k||me->fine121>>h&1)load(shipMesh(h)+k,true,k);if(Chart::oared(h))for(int k=lean;k<2;k++)load(benchMesh(h)+k,false,k);}
     for(unsigned f=1;f<SHELLS;f++)if(fame>>f&1){if(SHELL[f].shade)me->brew120.shade.push_back(me->shadeOf120(39+f,lean));if(const int oars=SHELL[f].oars)for(int k=lean;k<2;k++)load(benchMesh(oars)+k,false,k);for(int k=lean;k<2;k++)load(legendMesh(f)+k,true,k);}
     me->thinAll(due);if(getenv("STREAM_LOG"))fprintf(stderr,"BREW120 后台备好 %zu 档，%.0f 毫秒\n",due.size(),1e3*(CACurrentMediaTime()-t0));me->brew120.done=CACurrentMediaTime();me->brew120.busy=false;}});return false;
 }
 // 后台正备着下一支的船模，眼下要用的又都在：换了谁排前头、走了一支，都先不收拾，等那边做完。以前在这儿干等，一停就是一秒半
 bool later97()const{
   if(!brew120.busy)return false;uint64_t need=1ull<<p.hull;EACH104(j)need|=1ull<<hullAt97(j);
   for(unsigned h=0;h<Chart::Count;h++)if(need>>h&1&&!shelter[h+4])return false;return !(plains()&~loadedPlain)&&!(fames()&~loadedFame);
 }
 void keepFleet(uint64_t active,uint64_t plain=~0ull){               // 只留这几型的船模，别的放掉，缺的装上。plain：哪几型要底船那身；船队还没排好就来装的（混战的背景海）不给，照全装
   if(alone){loadedFame=fames();shelter[4+p.hull]=shelter[39+SHELL_EASEL];return;}
   const double t0=CACurrentMediaTime();
   // Retained command buffers keep in-flight resources alive on a switch.
   vector<simd_int2> due120;                                       // 要并省料档的：网号、档
   const auto coarse=[&](int i,bool far){for(auto d:tiers120(i,far))due120.push_back(d);};
   loadedPlain=active?plain:0;const uint64_t near=fineOf104(),ours=ours104();const unsigned oursFame=oursFame104();
   dispatch_group_wait(brew120.g,DISPATCH_TIME_FOREVER);const auto drop=[&](int i){hullMesh[i]=hullIndex[i]=nil;parts[i].clear();for(auto &t:thin120[i])t={};};
   // 后台备着的留着等人来领：船队露面时头一拍只有人数、还没报船型，那时扔了下一拍又得当场装。十秒没人领才放掉
   const bool stale=!active||(brew120.done>0&&CACurrentMediaTime()-brew120.done>10);
   if(stale){for(unsigned h=0;h<Chart::Count;h++)if(brew120.hulls>>h&~active>>h&1){drop(shipMesh(h));drop(shipMesh(h)+1);if(Chart::oared(h))drop(benchMesh(h)),drop(benchMesh(h)+1);}
     for(unsigned f=1;f<SHELLS;f++)if(brew120.fame>>f&~(active?fames():0)>>f&1)if(const int o=SHELL[f].oars;o&&!(active>>o&1))drop(benchMesh(o)),drop(benchMesh(o)+1);brew120.hulls=brew120.fame=0;}
   for(unsigned h=0;h<Chart::Count;h++){
     bool present=bool(active&(1ull<<h));
     if(present==(shelter[h+4]!=nil))continue;
     @autoreleasepool{
       for(unsigned i=h?h+4:0;i<=h+4;i++){
         if(present)loadShade(i,!(ours>>h&1));else shelter[i]=nil;
       }
       if(present&&!(ours>>h&1))slight104|=1ull<<h;else slight104&=~(1ull<<h);
       for(int group=0;group<1+int(Chart::oared(h));group++){
         int base=group?benchMesh(h):shipMesh(h);
         for(int i=base;i<base+(slipPS&&!group?1:2);i++){         // 船台上只看近的，不装远看那一档；桨手画影子要用远的
           if(present&&(group?i==base&&!nearBench104(h):(i==base&&!(near>>h&1))||!(loadedPlain>>h&1)))continue;
           if(present){if(hullMesh[i])continue;loadMesh(i);if(!group)coarse(i,i>base);}
           else {hullMesh[i]=nil;hullIndex[i]=nil;parts[i].clear();for(auto &t:thin120[i])t={};}
         }
       }
     }
   }
   for(unsigned h=0;h<Chart::Count;h++)if(shelter[h+4])@autoreleasepool{const int base=shipMesh(h);
     if(slight104>>h&ours>>h&1){for(unsigned i=h?h+4:0;i<=h+4;i++)loadShade(i);slight104&=~(1ull<<h);}
     if(Chart::oared(h)&&nearBench104(h)&&!hullMesh[benchMesh(h)])loadMesh(benchMesh(h));
     // 在场不变、只是换了壳的：补装或放掉底船那一对
     for(int i=base;i<base+(slipPS?1:2);i++){
       if(!(loadedPlain>>h&1)||(i==base&&spare104()&&!(near>>h&1))){if(hullMesh[i]){hullMesh[i]=hullIndex[i]=nil;parts[i].clear();for(auto &t:thin120[i])t={};}continue;}
       if(hullMesh[i]||(i==base&&!(near>>h&1)))continue;
       loadMesh(i);coarse(i,i>base);}}
   loadedFame=active?fames():0;
   for(unsigned f=1;f<SHELLS;f++)@autoreleasepool{const int base=legendMesh(f);const bool present=loadedFame>>f&1;if(!present&&brew120.fame>>f&1)continue;if(!present)shelter[39+f]=nil,slightFame104&=~(1u<<f);else if(SHELL[f].shade&&(!shelter[39+f]||slightFame104&oursFame&1u<<f)){const bool slight=!(oursFame>>f&1);loadShade(39+f,slight);if(slight)slightFame104|=1u<<f;else slightFame104&=~(1u<<f);}
     for(int i=base;i<base+2;i++){
       if(!present||(i==base&&spare104()&&!nearFame104(f))){hullMesh[i]=hullIndex[i]=nil;parts[i].clear();for(auto &t:thin120[i])t={};continue;}
       if(const int oars=SHELL[f].oars)for(int b=benchMesh(oars),k=b;k<b+2;k++)if(!hullMesh[k]&&(k>b||nearBench104(oars)))loadMesh(k);      // 桨和它自己那一型共用
       if(hullMesh[i]||(i>base&&slipPS))continue;
       loadMesh(i);coarse(i,i>base);
     }}
   thinAll(due120);brew120.hulls&=~active;brew120.fame&=~loadedFame;if(!brew120.hulls&&!brew120.fame)brew120.shade.clear();      // 领走的不再记着
   if(getenv("STREAM_LOG"))fprintf(stderr,"KEEP120 换船模 %.1f 毫秒，当场抽 %zu 档\n",1e3*(CACurrentMediaTime()-t0),due120.size());
 }
// 取景照画面中间 16:9 的那一块定，屏幕更高或更宽就多看出去一些；着色器里是同一套（ocean.metal 的 stretch）。
 // 镜头各处写的 p.horizon 都是中间那一块里的高度，落到整张画面上才是 horizonLine()。
 float stretch()const{return min(1.f,p.width/p.height*.5625f);}
 float focal()const{return 1.015f*stretch();}
 float horizonLine()const{return .5f+(p.horizon-.5f)*stretch();}
 // 镜头升起来以后省到第几步，和 ocean.metal 的 aloft、leafy97 是同一个数：一个船身单位在屏上占几个像素，和船模换档（fleet.inc 的 px126）同一把尺子
 static float ease97(float a,float b,float v){v=clamp((v-a)/(b-a),0.f,1.f);return v*v*(3-2*v);}
 float grain97()const{return p.scale*focal()*p.height/max(p.distance,1.f);}
 float aloft97()const{
#ifdef VOYAGE97
  return duel?0.f:(1-ease97(.55f,.9f,p.loft.x))*(1-ease97(3.3f,6.6f,grain97()));
#else
  return 0;
#endif
 }
 bool lofty97()const{return aloft97()>=1;}               // 淡完了，换短画法
 float slope()const{return .5f*p.width/p.height/focal();}         // 一个单位远处，画面半边有多宽
 simd_float2 onGlass(simd_float2 xz,float y)const{return {.5f+focal()*xz.x/xz.y*p.height/p.width,horizonLine()-focal()*y/xz.y};}   // 落在画面的几分之几，左上角是 0,0
 // 随画面大小开的贴图。窗口比例一变就重来一次，船、浪和时间都不动
 float tall123=1;                                        // 上屏的高 ＝ p.height*tall123。画小了照样按上屏多大来判“看不看得见”，不然远处的东西提早收掉、升降档时一开一关
 bool shrunk123=false;                  // shrunk123：海战这一张画小了，画完放大
 void resize(int w,int h){
   if(w==W&&h==H)return;
   W=w;H=h;p.width=w;p.height=h;targets();
   if(skytex&&fabs(double(w)/h/domeShape-1)>.02)dome();       // 只是画小一档的不算，比例几乎不变
   if(sweeps70())nearWater70=make(W,H,MTLPixelFormatBGRA8Unorm);
 }
 void targets(){
   seat=seatDepth=tint=nil;
   if(samples>1){msColor=msTarget(MTLPixelFormatBGRA8Unorm);depth=msTarget(MTLPixelFormatDepth32Float);}
   else depth=make(W,H,MTLPixelFormatDepth32Float);
 }
 // 开多大一张画：所有机器一律 1080P（作者 2026-12-24：“4K 也看不出来”“全平台都降到 1080p”）。比例照屏幕，正好包住 1920×1080，和 app/screen.h 的画布一样大：
 // 电脑上选了 4K 那一档（app/display.h）长宽各放开一倍，最大 3840×2160。
 // iPhone 2347×1080，iPad 1920×1440，16:9 的屏幕 1920×1080；系统放大上屏。界面和字在别的层，照屏幕原样的清晰度画。窗口比这还小就照窗口。w、h 是屏幕像素
 static constexpr double Full=3840.*2160;                            // 清晰度各档的宽是按一张 4K 说的
 static simd_int2 canvas(double w,double h){
   const double most=display_fine()==LOOK_4K?2:1,k=min(1.,max(1920.*most/max(w,1.),1080.*most/max(h,1.)));return {max(8,int(lround(w*k/4))*4),max(8,int(lround(h*k/4))*4)};
 }
 static simd_int2 canvas(NSView *v){
   if(const char *px=getenv("WIN_PX")){int w=3840,h=2160;sscanf(px,"%dx%d",&w,&h);display_sized(w,h);return shown=canvas(double(w),double(h));}      // 测试：当窗口有这么多像素，小屏上也量得出 4K
   const double s=stage_scale(v);display_sized(int(lround(v.bounds.size.width*s)),int(lround(v.bounds.size.height*s)));return shown=canvas(v.bounds.size.width*s,v.bounds.size.height*s);
 }
 static inline std::atomic<int> retouch{0};                          // 停着的画面还要补画几格：窗口变了大小、换了画质（fill.inc 记，clock.inc 画）
 static inline simd_int2 shown{3840,2160};                           // 窗口现在这么大：海战提前在后台造，照这个造（主线程读写）
 Sea(int w,int h,bool yard=false);      // sea_make.mm。yard：只造船台上的一条船，见 sea_slip.mm
 void loadCraft();
 // 玩家的纹章：每格看一眼换没换。只给自己的船队，俘获归队的也算
 CrestLook crest{};Tex crestInk;bool unmarked=false,crestAsked=false;void crestCheck();simd_uint4 crestFor(int seat)const;
 // 这条船此刻挂的帆：有账照账，没账照出厂
 Yard::Bits sailsOf34(int seat,unsigned hull)const{
  const Duel::Fit103 *f=duel&&fight?&fight->fit103[seat]:nullptr;
#ifdef VOYAGE97
  if(!duel)f=&gear111(seat);
#endif
  static const unsigned more=getenv("BOW_SAIL")?0x1000:0;      // 出图用：旗舰加装船首帆
  const unsigned code=Muster::catalogue[hull];return Sails::marked(code,(f&&f->any()?Sails::of(f->mast,f->flags):Sails::stock(code))|more);
 }
 static bool worn34(const Params &v,int group){if(group==16&&aftSquare(int(fameOf(v))))return true;return Yard::enabled(v.hull)?Yard::visible(v.rigFit,group):Sails::shown(Muster::catalogue[v.hull],v.sails34,group);}
 // 帆上还没有一处要漏：索具伤不到 9%（tearField51）、三根桅都没烧到帆（scorch54）、船身没重伤也没烧过（canvasFault 的 damage 到不了 .045）。荷兰人号本来就是破的
 static bool whole34(const Params &v){
  float burn=0,char_=0;for(int k=0;k<3;k++)burn=max(burn,v.fuse54[k].x);for(int k=0;k<6;k++)char_=max(char_,v.hearth53[k].z);
  return fameOf(v)!=2&&v.battery50.y<.09f&&burn<1&&v.drydock!=2&&(v.battery50.x<.18f||(char_<=0&&v.damage51.w<=.1f&&v.battery50.x<.45f));
 }
 // 船厂船台：没有海，没有天，只有船、墩木和影子，底子透明。sea_slip.mm
 struct Slip {int code=14;const void *way=nullptr;bool afloat=false;Duel::Fit103 fit;float turn=0,time=0,dt=0,distance=62,eye=6,zoom=1;int look=0;simd_float2 at{};float reef=0,top=0,slack=0;};
 PS beamPS,floorPS,aimPS;simd_float3 slipFrame{};struct{simd_float4 square,triangle;bool on=false;}slipFull;bool slipAim(float at[4]);CS slipPS;Tex slipPage;Buf slipBytes;void slipMake(),slipRoom();Cmd slip(const Slip &ask);
 void pictures(),surfaces();                                         // 画布和模拟用的中间图，里面没有读来的东西，随时可以重开。sea_make.mm
 bool mixed116=false;                                                 // 再近一点、平常开船和停船那个距离：船身用粗的，绳梯和索具还用细的（粗模的绳梯稀，看得出）
 bool plain116=false;                                                 // 航行时旗舰在屏上够小（和僚船一样大）就用粗模型，推近换细的；船首像不跟着变
 bool shed97=false;void shed(bool keep=false),refill(int s,float time,unsigned frame),drop(),rest(),scrap(),wake(int w,int h),gone(NSArray<id<MTLResource>> *a);      // 让出显存、再要回来。船位、天色、账都不动
 struct Parked{struct One{MTLTextureDescriptor *d;size_t size;};void *room=nullptr;size_t size=0;std::vector<One> all;} parked;void park(),unpark();
 template<class F> void waters(F f);template<class F> void wounds(F f);
#ifdef VOYAGE97
 bool native97=false;
#endif
 #include "fates97.inc"
 #include "cutMesh.inc"
 #include "entry81.inc"
 #include "draw50.inc"
 #include "figure/carved.inc"
 #include "smog84.inc"
 #include "holdview.inc"
#if defined(PLAIN_GPU)
 // Intel、AMD 显卡读不回正在画的那张，帆影两层布分两遍剥（shadow44.inc）：一遍最近的，抄一份；二遍照着它留第二近的；三遍才是实物。趟数写在 peel44 里，boat 照着只画那一样
 int peel44=0;Tex front44,none44;
 void layers44(Cmd cb,MTLRenderPassDescriptor *pass,Escort *mate=nullptr){
   Tex cloth=pass.colorAttachments[0].texture;
   if(!none44){auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:1 height:1 mipmapped:NO];d.usage=MTLTextureUsageShaderRead;none44=[dev newTextureWithDescriptor:d];const __fp16 far[4]={-999,0,0,0};[none44 replaceRegion:MTLRegionMake2D(0,0,1,1) mipmapLevel:0 withBytes:far bytesPerRow:8];}
   if(front44.width!=cloth.width)front44=makeLayer(int(cloth.width),MTLPixelFormatRGBA16Float);
   for(peel44=1;peel44<4;peel44++){
     if(peel44==2){auto b=[cb blitCommandEncoder];[b copyFromTexture:cloth toTexture:front44];[b endEncoding];for(int i=0;i<2;i++)pass.colorAttachments[i].loadAction=MTLLoadActionLoad;}
     auto r=[cb renderCommandEncoderWithDescriptor:pass];[r setFragmentTexture:peel44==2?front44:none44 atIndex:9];boat(r,layerPS,mate);[r endEncoding];
   }
   peel44=0;
 }
#endif
 // 船模没备好就这一格先不画，记一行，下一拍补装。拿空的去画，显卡驱动当场崩：iPhone 0.1.3785 碰上带板屋船的船队就是这么闪退的（某位玩家，2026-12-27）
 bool short104=false;void unready104(const Params &p,int seat){short104=true;static int said=0;if(said++<20)fprintf(stderr,"[RED] 船模没备好，这一格先不画：第 %d 条，船型 %u，船壳 %d\n",seat,unsigned(p.hull),int(fameOf(p)));}
 void boat(id<MTLRenderCommandEncoder> r,PS pipe,Escort* mate=nullptr){
   const Params& p=mate?mate->view:this->p;
   const int seat97=mate?int(mate-escorts)+1:0;
   if(ownShell(int(fameOf(p)))){ownBoat(r,pipe,mate);return;}
   // She carries the marks of a fight: her own hull with its holes, and the
   // battle's shaders. Everything below then holds for her as in a battle.
   const bool hurt=worn98[seat97],duel=this->duel||hurt;
   auto own=[&](PS x){return hurt?scarred98(x):x;};
   if(duel&&p.damage51.x>49.f)return;
   Buf fabric=mate?mate->cloth:this->fabric,marks=mate?mate->paint:this->marks,motion=mate?mate->body:this->motion;
   Tex castMap=mate?mate->depthMap:this->castMap;
   int rig=mate?mate->outfit:this->rig;
   // Only the two escorts on the camera rail need near rigging and crew.
   // Retain one mesh throughout a shot, including the handoff to the rear.
   bool hero=duel || count==4 && ((shot==21 && (!mate || mate==&escorts[0] || mate==&escorts[2]))
                          || (shot==20 && mate==&escorts[2]));
   // At high refresh use the smaller silhouette mesh for escort depth
   // only. Keep full material geometry and both cloth layers on the
   // tracked ships. Never simplify the flagship or the duel this way.
   bool smallShadow62=fastPanel49 && mate && count==4 && !duel && pipe==cast;
   int lod=((mate&&!hero) || shot==1 || pipe==mirror || smallShadow62)?1:0;
   if(duel)lod=!hurt&&distant113(seat97,pipe==mirror||pipe==transmit83||pipe==touchPS88,pipe==cast||pipe==layerPS)?1:0;
   const int afar=lod,fine116=meshOf(p);
   const auto geared=[&](int at){return std::any_of(parts[at].begin(),parts[at].end(),[](const Part &q){return q.gear;});};
   const bool mixed=!mate&&!duel&&mixed116&&!plain116&&!p.drydock&&!lod&&hullMesh[fine116]&&hullMesh[fine116+1]&&geared(fine116)&&geared(fine116+1);      // 没单拆出绳梯的船型照旧整条用细的
   if((!mate&&plain116&&!duel)||mixed)lod=1;
   const bool rough120=lod==1;
   lod+=meshOf(p);
   const bool separated=duel&&p.fracture52.y>0.f;
   if(hurt)lod=wornMesh(lod);
   auto &fallen=separated?sectionMesh(lod,rough120,seat97,p):wrecks97[seat97].cut[0];
   auto positions=separated?fallen.points:hullMesh[lod];
   const bool map120=pipe==cast||pipe==layerPS||pipe==mirror;const Thin120 *spare120=nullptr;
   bool narrow120=false;if(!oldWay120(1)&&!separated&&!hurt&&!p.drydock&&(map120?rough120:small113[seat97]))if(auto &t=thin120[lod][map120?0:rough120?(small113[seat97]==2?1:small113[seat97]):min<int>(2,small113[seat97])];t.index)spare120=&t,narrow120=t.narrow;
   auto triangles=separated?fallen.triangles:spare120?spare120->index:hullIndex[lod];
   if(!positions||!triangles){unready104(p,seat97);return;}
   Buf crew=mate?mate->palette:this->crew;
   bool detail=!mate && !p.hull && !p.rigFit && shot>3 && shot!=5 && shot!=15 && pipe!=cast && pipe!=mirror;
   if(pipe!=touchPS88)[r setDepthStencilState:ztest];[r setRenderPipelineState:own(pipe)];
   [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:positions offset:0 atIndex:1];[r setVertexBuffer:fabric offset:0 atIndex:4];[r setVertexBuffer:marks offset:0 atIndex:7];[r setVertexBuffer:crew offset:0 atIndex:8];[r setVertexBuffer:motion offset:0 atIndex:2];
   if(duel)[r setVertexTexture:dis atIndex:9];
   if(duel&&pipe==cast)[r setFragmentBytes:&p length:sizeof(p) atIndex:0];
   if(pipe==layerPS){
     [r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentTexture:p.crest.x&1?crestInk:marco atIndex:8];
   }else if(pipe!=cast){
     [r setFragmentTexture:(mate?mate->clothDepth:clothDepth) atIndex:9];
     [r setFragmentTexture:(mate?mate->solidDepth:solidDepth) atIndex:10];
     [r setFragmentTexture:p.crest.x&1?crestInk:marco atIndex:8];[r setFragmentTexture:craft atIndex:7];[r setFragmentBuffer:crew offset:0 atIndex:8];[r setFragmentTexture:seen86 atIndex:6];[r setFragmentTexture:skytex atIndex:5];[r setFragmentBuffer:marks offset:0 atIndex:2];[r setFragmentTexture:shelter[shadeAt(p,rig)] atIndex:4];[r setFragmentTexture:castMap atIndex:0];[r setFragmentTexture:light atIndex:1];[r setFragmentTexture:noise atIndex:2];[r setFragmentTexture:dis atIndex:3];[r setFragmentBuffer:motion offset:0 atIndex:1];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];}
   int type=!mate&&gunOverride>=0?gunOverride:defaults[rig];
   int armor=plateFor(p.hull,mate?int(mate-escorts)+1:0,rig);
   int banks=p.batteries;
   if(!p.hull&&p.rigFit){
     banks=Yard::guns(p.rigFit)|(int(p.batteries)<<8);
   }else if(p.hull>=2){
     banks=(mate?voyage97?ends97[seat97]&3:0:(int[]){0,1,2,3,4,6}[activeEnds()]) | (int(p.batteries)<<8);
     if(Yard::enabled(p.hull))banks=(banks&~7)|Yard::guns(p.rigFit);
     // The forward battery includes its centreline chase piece.
     if(Chart::oared(p.hull) && (p.batteries&1) && !(banks&4))banks|=1;
   }
   const bool holed=duel&&(p.rig51.w>=1||(p.blastLocal54.w>0&&p.blastInfo54.x>=.09f));
   // 影子图：没有帆布的零件不漏，走纯深度。还要裁掉沉到水里的，裁线还在水线以下时不用裁，和航行一样
   const PS shade124=duel&&pipe==cast&&p.damage51.x<.9f?(hurt?scars98.shade:shadePS):nil;
   bool split=pipe==vessel && p.drydock!=2 && !holed;
   // 弹孔涂黑、不挖穿（pitF）。要换就整条船一起换：只要还夹着一批会漏洞的部件，显卡前面攒好的遮挡就作废重来，一点不省
   const PS pit124=holed&&pipe==vessel?(hurt?scars98.pit:pitPS124):nil;
   // 短着色：一个船身单位不到 10.5 个像素的船（平常镜头下自己的旗舰也在内），木纹、铆钉这些缩没了的都不算。航行、海战一样
   const bool far126=pipe==vessel&&!hurt&&!p.drydock&&(plain126>>seat97&1||(this->duel&&afar));
   const bool tiny126=far126&&this->duel&&small113[seat97]>=4&&p.damage51.w<=0&&p.hull<35&&!fameOf(p);      // 再远一档，不到 3.6 个像素，只海战用：航行推远后试过，船舷发青、船尾发橙，看得出。颜色表 flank126 只有 35 型，新船型、三艘终极船没对过色就先不用，见 qa/海战84/极短对色.py
   const bool whole=pipe==vessel&&this->duel&&!hurt&&whole34(p);
   PS bound=own(pipe),held=nil;simd_int3 pend{};
   // 首尾相接、同一套画法、同一个起点的，攒成一批再派
   auto flush=[&]{if(!pend.y)return;if(held!=bound){[r setRenderPipelineState:held];bound=held;}
      [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:pend.y indexType:narrow120?MTLIndexTypeUInt16:MTLIndexTypeUInt32 indexBuffer:triangles indexBufferOffset:pend.x*(narrow120?2:4) instanceCount:1 baseVertex:pend.z baseInstance:0];pend.y=0;};
   auto send=[&](PS ps,simd_int3 run){if(!run.y)return;if(pend.y&&ps==held&&run.z==pend.z&&run.x==pend.x+pend.y){pend.y+=run.y;return;}flush();held=ps;pend=run;};
   if(duel)banks=(p.batteries<<8)|battleEnds(p,seat97);
   // 帆影分两趟：先是帆布，不比深度，层层都要；再是实物，比着深度画
   const bool swapped=seated(carved(seat97),p.hull,fameOf(p));
#if defined(PLAIN_GPU)
   for(int turn=pipe==layerPS&&peel44<3?0:1;turn<(pipe==layerPS&&peel44<3?1:2);turn++){      // 剥布的两遍都比着深度
#else
   for(int turn=pipe==layerPS?0:1;turn<2;turn++){if(pipe==layerPS)[r setDepthStencilState:turn?ztest:zfree];
#endif
   for(int gear=0;gear<(mixed&&!map120?2:1);gear++){
   if(gear){flush();[r setVertexBuffer:hullMesh[fine116] offset:0 atIndex:1];triangles=hullIndex[fine116];narrow120=false;}
   for(auto part:(gear?parts[fine116]:separated?fallen.ranges:spare120?spare120->parts:parts[lod])){
      if(mixed&&!map120&&part.gear!=bool(gear))continue;
      if(!turn&&part.hard124)continue;
      if(part.bow&&swapped)continue;
      // Both lashes and goods share an index range in colour, shadow and reflection.
      if(part.infill34&banks)continue;
      if(part.fitPart>=0&&!worn34(p,part.fitPart))continue;
      if(part.shutter>=0 && (p.batteries&(1u<<part.shutter)))continue;
      // Two guns alone: the indices of their ports come first in the part.
      const bool pair=p.batteries&pair98;
      if(pair&&!part.shutter){part.start+=part.pair98;part.n-=part.pair98;}
      if(pair&&part.battery==8)part.n=part.pair98;
      if(part.consignment && (!p.holds || p.freight.x<(part.consignment==1?.20f:.68f)))continue;
      if(part.watch){
        if(!detail || !p.duty)continue;
        part.n=dutyIndices[2][p.duty];
      }
      if(!part.n)continue;
      if(part.id>=0&&part.id!=type)continue;
      if(part.armor>armor || (part.coveredBy && armor>=part.coveredBy))continue;
      if(part.battery>=0 && !(banks&(1<<part.battery)) && !(pair&&part.battery==8))continue;
      if(part.armor<0 && part.battery<0 && !(part.bits&(1<<rig)))continue;
      // Backed hulls never punch through the last layer. Let hidden
      // shell fragments fail depth before evaluating their shading.
      bool early55=part.backed55 && p.rig51.w<.5f && pipe==vessel && p.drydock!=2;
      PS next=(early55||(split&&(duel||!part.clip)))?opaqueVessel:pipe;
      if(part.canvas34&&pipe==vessel)next=canvasPS34;
      if(!turn)next=sheetPS;else if(pipe==layerPS&&!part.hard124)next=mixedPS;else if(shade124&&part.hard124)next=shade124;
      const bool far=far126&&(this->duel||!part.clip||!fameOf(p));      // 荷兰人号的破帆要镂空，照旧
      next=of108(whole&&part.canvas34?far126?farWholePS126:wholePS34:far?part.canvas34?farSailPS126:tiny126?tinyPS126:farPS126:pit124&&next==pipe&&!part.canvas34?pit124:own(next),part.still108);
      if(count120)drawn120[pipe==cast?1:pipe==layerPS?2:pipe==mirror?3:0]+=part.n/3;
      send(next,simd_int3{part.start,part.n,part.base});
   }}flush();}
   if(mixed&&!map120)[r setVertexBuffer:positions offset:0 atIndex:1];
#if defined(PLAIN_GPU)
   if(pipe==layerPS&&peel44<3)return;
#endif
   {const float tall=3.f*p.scale*focal()*p.height/max(p.distance,1.f);const bool rough=afar||pipe==cast||pipe==layerPS||pipe==mirror;      // tall：船首像在屏上多高
   figurehead(r,of108(own(far126?farPS126:split||pit124?opaqueVessel:shade124?shade124:pipe),1),bound,p.hull,fameOf(p),seat97,p.drydock?int(rough):tall<45.f&&!duel?2:int(rough||tall<150.f),positions,worn34(p,6)?int(p.sails34>>23):-1);}
   if(pipe==transmit83||pipe==touchPS88||pipe==aimPS)return;
   if(const unsigned sweep=sweepHull(p);sweep && p.drydock!=2){
      int group=benchMesh(sweep)+int(mate||count||shot==1||pipe!=vessel);
      if(!hullMesh[group]||!hullIndex[group])unready104(p,seat97);else{[r setRenderPipelineState:pipe==cast?benchShadow:pipe==layerPS?benchLayer:pipe==mirror?benchMirror:bench];
      [r setVertexBuffer:hullMesh[group] offset:0 atIndex:1];
      [r setVertexBuffer:mate?mate->rowers:rowers offset:0 atIndex:8];
      [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:hullIndex[group].length/4 indexType:MTLIndexTypeUInt32 indexBuffer:hullIndex[group] indexBufferOffset:0];}
      [r setVertexBuffer:crew offset:0 atIndex:8];
      [r setRenderPipelineState:own(pipe)];
   }
   if(!detail && p.duty && pipe!=mirror && !SHELL[fameOf(p)].covered){
      [r setRenderPipelineState:of108(own(far126?farPS126:split||pit124?opaqueVessel:shade124?shade124:pipe),2)];
      bool distant=(!hero && (mate||count)) || shot==1;
      bool eastern=p.hull>=7&&p.hull<=9;
      int slot=Chart::jp(p.hull)?(distant?45:44):eastern?(distant?25:24):(distant?5:2);
      unsigned countWatch=Chart::jp(p.hull)?dutyJPIndices[distant?0:1][p.duty]:eastern?dutyEastIndices[distant?0:1][p.duty]:dutyIndices[distant?0:1][p.duty];
      if(!countWatch)return;if(!hullMesh[slot]||!hullIndex[slot]){unready104(p,seat97);return;}
      if(count120)drawn120[pipe==cast?1:pipe==layerPS?2:pipe==mirror?3:0]+=countWatch/3;
      [r setVertexBuffer:hullMesh[slot] offset:0 atIndex:1];
      [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:countWatch indexType:MTLIndexTypeUInt32 indexBuffer:hullIndex[slot] indexBufferOffset:0];
   }

 }
 Cmd draw(int s,float time,float dt,unsigned frame,Tex out,Buf read=nil,id<CAMetalDrawable> drawable=nil,bool simOnly=false,unsigned seedStart=0);   // sea_draw.mm
};
