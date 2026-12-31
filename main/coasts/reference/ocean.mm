#import <MetalKit/MetalKit.h>
#import <QuartzCore/QuartzCore.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include <random>
#include <chrono>
#include "model/waterline.h"
#include "manifest.h"
#include "model/duty.h"
using namespace std;
using Tex=id<MTLTexture>;
using Buf=id<MTLBuffer>;
using Cmd=id<MTLCommandBuffer>;
using CS=id<MTLComputePipelineState>;
using PS=id<MTLRenderPipelineState>;
struct Params {float t,dt,width,height; unsigned scene,nx,ny,frame; simd_float2 cam; float rough,chop,overcast;float yaw,scale,distance,travel;float speed,rudder,load,sheet; simd_float2 track,move,focus,shift;simd_float4 brace,fill,flow,wakeBounds;float distanceRun,eye,horizon;simd_float4 flex,spill,wing,escorts[4],vesselSize,vesselSpeed;unsigned batteries,holds,outfit,hull,identity,escortHulls,drydock,duty; float watchTime; simd_float4 pressure,trianglePressure,windSea,airOffset,waveOffset,breeze,windWaves,reef,haul,skyTime,climate,orbit,seaMix; float patrol,belly;simd_float4 stow,freight;unsigned ordnance;float liftStock;simd_float4 chart;};
constexpr int N=256;
struct Wave{float re,im,omega,invr;};
constexpr float sizes[3]={311,63.7,11.37};
struct Sea{
 id<MTLDevice> dev;
 struct Part {int start,n,id,bits,armor,battery;bool watch;};
 vector<Part> parts[20];
 int twinPlate=getenv("LATINA_PLATE")?clamp(atoi(getenv("LATINA_PLATE")),0,2):0;
 int twinEnds=getenv("LATINA_ENDS")?clamp(atoi(getenv("LATINA_ENDS")),0,5):0;
 int gunOverride=-1,defaults[5],plating[5],guns[5],cargo[5],berths[5],extraHands[5],armorOverride=-1,banksOverride=-1;
 id<MTLCommandQueue> queue;
 id<MTLLibrary> lib;
 simd_float4 historyPath[30]{},stations[31+4*16]{};float lastStation=0;
 CS rollPS; PS roller,bore; Buf boreIndex,rollBank,rollIndex;
 CS portPS,washPS,drainPS,clothPS,linePS; Buf marks,fabric;
 CS wakePS,impactPS,resolvePS; Tex disturbed; Buf arcs; Tex trail[2],shelter[13]; CS pose; PS vessel,cast,mirror,splash; Buf hullMesh[20],hullIndex[20],motion; Tex castMap,reflection,mirrorDepth;
 // Hull, insignia and refit are independent. No Galleon guns on the caravel.
 bool cut=getenv("CUTAWAY")!=nullptr;
 bool showLines=getenv("DRYDOCK")!=nullptr||cut;
 unsigned caravel=getenv("COASTER")?8u:getenv("JUNK")?7u:getenv("CARRACK")?6u:getenv("LIGHT")?5u:getenv("NAO")?4u:getenv("REDONDA")?3u:getenv("LATINA")?2u:getenv("CARAVEL")?1u:0u;
 int hullArmor[4]={twinPlate,twinPlate,twinPlate,twinPlate},hullEnds[4]={twinEnds,twinEnds,twinEnds,twinEnds},hullGun[4]={3,3,3,3};
 bool raised[2]={getenv("RUDDER_UP")!=nullptr,getenv("RUDDER_UP")!=nullptr};
 float stock[2]={0,0};
 int &activePlate(){return caravel>=5?hullArmor[caravel-5]:twinPlate;}
 int &activeEnds(){return caravel>=5?hullEnds[caravel-5]:twinEnds;}
 bool mixed=getenv("MIXED")!=nullptr;
 int identity=getenv("INSIGNIA")?clamp(atoi(getenv("INSIGNIA")),0,3):(caravel?1:0);
 int rig=4, shot=0;float yaw=-.40f; bool spin=false;
 bool locked=getenv("LOCKED")!=nullptr,runup=false,veer=false,helm=false,ramp=false,inspect=false,flyby=false;
 float workDemand=0,fore=0,aft=0,blade=0,wind=0; bool customWind=false;
 float throttle=1, velocity=0, heading=0, turnRate=0, sheet=0;
 simd_float2 track{},previousFoam{};
 double distanceRun=0;
 bool noTrimTorque=getenv("NO_TRIM_TORQUE")!=nullptr;
 bool record=getenv("LOG_ROUTE")!=nullptr;
 CS escortPS,crewPS; Buf crew; Tex craft;
 #include "weather.inc"
 #include "environment.inc"
 #include "sailing.inc"
 #include "drive.inc"
 Muster muster;
 #include "accounts.inc"
 void poseWatch(id<MTLComputeCommandEncoder> e,Buf palette){
   [e setComputePipelineState:crewPS];[e setBuffer:palette offset:0 atIndex:8];
   [e dispatchThreads:MTLSizeMake(8,1,1) threadsPerThreadgroup:MTLSizeMake(8,1,1)];
 }
 #include "fleet.inc"
 #include "feedback.inc"
 void advance(float t,float dt,unsigned frame){
    // The track is integrated in ship space (waterline length 35), not
    // camera pixels. Reframing never generates travel or rotates the wake.
    receive(frame,dt);
    float demand=throttle;
    if(ramp){
      float u=clamp((t-.65f)/3.65f,0.f,1.f);
      demand=u*u*(3-2*u);
    }
    if(runup){
      auto ease=[](float value){float u=clamp(value,0.f,1.f);return u*u*(3.f-2*u);};
      demand=1.25f*ease((t-1.25f)/6.5f)*(1-ease((t-11.75f)/2.65f));
    }
    if(drillSails)demand=t<2.f?0.f:t<5.f?.5f:t<9.f?1.f:t<12.f?.5f:0.f;
    if(drillWind)windGain=t<3.f?.55f:t<7.f?1.f:t<14.f?1.55f:.85f;
    if(spin||inspect)demand=0;
    int ar=caravel>=2?activePlate():caravel?0:armorOverride>=0?armorOverride:plating[rig];
    p.hull=caravel;
    staff(p,0,rig,t,dt);
    auto &loadBook=book();
    float hands=loadBook.ability();
    if(!loadBook.crew.current)demand=0;
    p.liftStock=0;
    if(caravel>=7){
       int k=caravel-7;
       float goal=raised[k]?1.f:0.f;
       if(getenv("LIFT_TEST"))goal=t>1.f && t<5.f?1.f:0.f;
       stock[k]=frame?approach(stock[k],goal,dt,.68f):goal;
       p.liftStock=stock[k];
    }
    auto traits=handling(caravel,ar,caravel?0:cargo[rig]);
    float nominal=(float[]){11.6f,14.5f,10.4f,12.0f,11.05f}[rig];
    // View scale never changes the speed used by the hydrodynamics.
    traits.helm*=1.f-.41f*p.liftStock;
    float designSpeed=caravel==7?12.25f:caravel==8?11.7f:caravel==5?13.35f:caravel==6?10.68f:caravel==4?11.9f:caravel==3?13.8f:caravel?14.2f:nominal;
    float burden=loadBook.target.mass/plane[caravel][24].mass;
    traits.inertia*=clamp(.5f+.5f*burden,.83f,1.31f);
    float hullSpeed=designSpeed*(1.f-.055f*ar)*hands*clamp(1.f-.24f*(burden-1.f),.8f,1.06f);
    // World wind (towards, not from) is fixed on a reach. Apparent wind
    // is resolved against the previous velocity, independently of the helm.
    float desired=yaw+(helm?(count?.42f:.765f)*sinf((count?.34f:.389f)*max(t,0.f)-1.46f):0);
    if(!frame){
       if(!customWind) wind=helm||veer?yaw:yaw-.53f;
       heading=desired;
       float initialWind=simd_length(bearing(wind)*windGain*(22.8f+4.1f*p.rough)-current);
       velocity=demand*hullSpeed*min(1.f,initialWind/23.5f)*SailPlan::ease((cosf(wind-heading)+.70f)/.65f);turnRate=0;distanceRun=0;
       track={cosf(heading)*t*velocity,sinf(heading)*t*velocity};
       blade=leewaySpeed=0;
    }
    simd_float2 air=weatherStep(t,dt,frame);
    float windRatio=simd_length(air)/23.5f;
    p.hull=caravel;
    p.load=.6f+ar*.19f;
    // Waiting for a slow escort eases the flagship's sails. The crew
    // astern still receives the original order, so it can catch up.
    float pace=count?convoyPace(frame,dt):1.f;
    float sailOrder=min(demand,1.25f*pace)*sqrtf(hands);
    plan.update(p,sailOrder,windRatio,velocity/designSpeed,impact.x,t,dt,!frame,spin||inspect||showLines);
    plan.order=demand;
    float bearingNow=spin?yaw+.27f*t:heading;
    simd_float2 axis=bearing(bearingNow);
    float wa=atan2f(air.y,air.x)-bearingNow;
    float along=simd_dot(air,axis)-velocity;
    float side=simd_dot(air,across(axis))-leewaySpeed;
    float awa=atan2f(side,along);
    rigResponse(dt,.5f*ar,velocity,clamp(side/22.f,-1.f,1.f));
    float error=remainderf(desired-heading,6.28318531f);
    float helmOrder=clamp(3.55f*error-1.27f*turnRate,-1.f,1.f);
    if(inspect||spin)helmOrder=0;
    blade+=(helmOrder-blade)*(1-expf(-dt*4.8f/traits.inertia));
    float trim=sheetAngle(along,side,caravel,frame?fore:0.f);
    float squareTrim=caravel>=3?sheetAngle(along,side,false,fore):trim;
    float wantFore=clamp(squareTrim-.38f*helmOrder,-.893f,.893f);
    float wantMain=clamp(.91f*trim+.09f*helmOrder,-.832f,.832f);
    float wantAft=clamp(trim+.44f*helmOrder,-.98f,.98f);
    if(caravel>=7){
       wantFore=clamp(trim*1.13f+.13f*helmOrder,-1.15f,1.15f);
       wantMain=clamp(trim*1.02f-.18f*helmOrder,-1.10f,1.10f);
       wantAft=0;
    }else if(caravel>=5){
       // The forward course leads a turn; the main follows on a
       // slightly shorter brace. The mizzen can change tack independently.
       wantFore=clamp(squareTrim-.23f*helmOrder,-.691f,.691f);
       wantAft=clamp(.92f*squareTrim+.11f*helmOrder,-.648f,.648f);
    }
    auto lag=[&](float& a,float b,float rate,float limit){
        float advance=dt*traits.sheetRate;
        a=!frame?b:a+clamp((b-a)*(1-expf(-rate*advance)),-limit*advance,limit*advance);
    };
    lag(fore,wantFore,3.85f,1.04f); lag(sheet,wantMain,2.65f,.76f);lag(aft,wantAft,2.11f,.82f);
    if(caravel>=5&&caravel<=6)aft=clamp(aft,fore-.235f,fore+.235f);
    // spare channel shared with watchStep, smoothed through the end of a turn
    float trimWork=clamp(4.2f*fabsf(wantMain-sheet)+2.f*fabsf(wantFore-fore)+2.2f*fabsf(turnRate),0.f,1.f);
    if(!frame)workDemand=0;
    workDemand+=(trimWork-workDemand)*(1-expf(-dt*(trimWork>workDemand?4.8f:1.38f)));
    p.spill.w=workDemand;
    p.hull=caravel;
    p.brace={fore,sheet,aft,.53f*blade};
    // Integrate once using the load at the start of this time step.
    loadSails(p,p.pressure,p.trianglePressure,along,side,dt,!frame,p.belly);
    auto force=forces(p,along,side);
    float sailMoment=force.moment;
    float steerage=clamp(velocity/8.5f,0.f,1.f);
    float rudderRate=traits.helm*blade*steerage*hands;
    float trimRate=noTrimTorque?0.f:.278f*sailMoment*steerage/traits.inertia;
    float yawRate=clamp(rudderRate+trimRate,-.465f,.465f);
    // Added mass delays yaw. Integrate sway in body coordinates: when
    // the bow turns the centre of mass initially follows the old course.
    turnRate+=(yawRate-turnRate)*(1-expf(-dt*3.61f/traits.inertia));
    heading+=turnRate*dt;
    const float reach=SailPlan::ease((cosf(wa)+(caravel>=3?.626f:caravel?.743f:.574f))/.59f);
    const float drive=min(force.ahead,0.f)+max(0.f,force.ahead)*reach;
    float windScale=min(1.f,windRatio*1.83f)*(.75f+.25f*min(1.f,windRatio));
    // Canvas already accounts for reefing. Speed orders only limit available
    // power. Diminishing returns give a broad, controllable cruising range.
    float power=max(0.f,drive)*(caravel>=3?1.51f:caravel?1.86f:1.35f)*windRatio;
    float fraction=sqrtf(power/(.39f+.61f*power));
    float limit=min(1.12f,fraction)*windScale;
    float target=hullSpeed*min(demand,limit*(1.f+.19f*max(0.f,demand-1.f)));
    target*=pace;
    float response=1.49f/traits.inertia;
    // No thrust: free run-down; reverse pressure produces extra braking.
    if(target>velocity)response*=1.f+.83f*max(0.f,1.f-velocity/3.f);
    if(target<velocity)response=demand<.005f?1.43f:(drive<=0?.33f:.87f)/traits.inertia;
    // Convert the delayed GPU sample to a short impulse on a deep entry.
    // No added resistance from a passing swell as the bow lifts clear.
    float displacement=caravel?0.f:clamp(.34f*ar+.09f*cargo[rig],0.f,1.f);
    float impulse=impact.y*impact.z*displacement*SailPlan::ease((p.rough-.63f)/.35f);
    float drag=(noDrag||spin||inspect)?0.f:(impact.x*.071f+impulse*.068f)*velocity/(1.f+.145f*ar);
    drag+=.82f*max(0.f,-drive)+.26f*fabsf(turnRate);
    resistance=drag*velocity;
    float rate=response+drag;
    float equilibrium=target*response/rate;
    velocity+= (equilibrium-velocity)*(1-expf(-dt*rate));
    if(velocity<.001f && target==0)velocity=0;
    if(logSail && t>=0)fprintf(stderr,"FORCE %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",t,along,side,force.ahead,drive,force.side,force.area,reach);
    if(record && t>=0)fprintf(stderr,"LOAD %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %u\n",
       t,impact.x,resistance,drive,target,velocity,flex.x,flex.y,flex.z,spill.x,spill.y,spill.z,misses);
    float speed=velocity;
    simd_float2 fwd={cosf(heading),sinf(heading)};
    float drift=force.side*(caravel?.94f:.72f);
    float slip=drift-turnRate*speed*traits.swayTime;
    // Keep the transverse component small enough to retain steerage.
    float cap=speed*.215f;
    leewaySpeed=approach(leewaySpeed,clamp(slip,-cap,cap),dt,traits.swayTime);
    leewaySpeed=clamp(leewaySpeed,-cap,cap);
    simd_float2 through=fwd*speed+across(fwd)*leewaySpeed;
    p.move=frame?through*dt:simd_float2{0,0};
    track+=p.move;distanceRun+=frame?speed*dt:0;
    p.track=track;p.distanceRun=float(distanceRun);
    tideOffset+=current*(frame?dt:t);
    groundPosition=track+tideOffset;
    groundVelocity=through+current;
    // Stern stations are retained in water coordinates; refresh at 5 Hz.
    // The leading station follows the stern every frame, not the camera.
    simd_float2 transom=track+fwd*sternWaterX[caravel];
    if(!frame){
       for(int j=0;j<30;++j){
         auto v=transom-through*((j+1)*.20f);
         historyPath[j]={v.x,v.y,t-(j+1)*.20f,speed};
       }
       lastStation=t;
    }
    if(t-lastStation>=.20f){
       for(int j=29;j>0;--j)historyPath[j]=historyPath[j-1];
       historyPath[0]={transom.x,transom.y,t,speed};
       lastStation=t;
    }
    stations[0]={transom.x-track.x,transom.y-track.y,0,speed};
    for(int j=0;j<30;++j){
       auto v=historyPath[j];
       stations[j+1]={v.x-track.x,v.y-track.y,t-v.z,v.w};
    }

    simd_float2 low={0,0},high={0,0};
    for(auto const& h:stations){
       low.x=min(low.x,h.x);low.y=min(low.y,h.y);high.x=max(high.x,h.x);high.y=max(high.y,h.y);
    }
    p.wakeBounds={low.x-32,low.y-32,high.x+32,high.y+32};
    p.speed=speed;p.rudder=turnRate;p.load=.6f+ar*.19f;p.sheet=sheet;
    p.brace={fore,sheet,aft,.53f*blade};
    // Re-evaluate the angular load with this tick's ground velocity.
    auto actualAxis=bearing(spin?yaw+.27f*t:heading);
    auto apparent=air-through;
    along=simd_dot(apparent,actualAxis);
    side=simd_dot(apparent,across(actualAxis));
    awa=atan2f(side,along);
    p.hull=unsigned(caravel);
    p.flow={cosf(awa),sinf(awa),min(1.65f,simd_length(apparent)/22.f),clamp(side/25.f,-1.f,1.f)};
    p.fill.w=clamp(force.side,-1.f,1.f);
    if(logSail && t>=0)fprintf(stderr,"TRIM %.6f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f\n",t,demand,windRatio,speed,p.reef.x,p.reef.y,p.reef.z,p.reef.w,p.patrol,p.pressure.x,p.pressure.y,impact.x);
    if(record && t>=0){
       fprintf(stderr,"ENV %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",
        t,p.windSea.x,p.windSea.y,current.x,current.y,groundVelocity.x,groundVelocity.y,
        groundPosition.x,groundPosition.y,along,side,p.pressure.x,p.pressure.y,p.pressure.z,p.pressure.w,
        p.trianglePressure.x,p.trianglePressure.y,p.trianglePressure.z,p.trianglePressure.w,
        p.airOffset.x,p.airOffset.y,p.airOffset.z,p.airOffset.w,p.breeze.x,p.breeze.y,
        p.windWaves.x,p.windWaves.y,p.windWaves.z,p.windWaves.w,p.waveOffset.x,p.waveOffset.y,
        p.waveOffset.z,p.waveOffset.w);
    }
    if(record&&t>=0)fprintf(stderr,"MOTION %.6f %u %d %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",t,p.hull,ar,speed,leewaySpeed,turnRate,force.side,force.area,p.reef.x,p.reef.y);
    if(record&&t>=0)fprintf(stderr,"RIG %.5f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f\n",t,heading,awa,fore,sheet,aft,p.fill.x,p.fill.y,p.fill.z,p.brace.w,rudderRate,trimRate);
    p.yaw=spin?yaw+.27f*t:heading;
    p.scale=shot==1?.148f:shot==2?.42f:shot==4?1.57f:.699f;
    float broad=fabsf(sinf(p.yaw));
    p.distance=shot==1?64.f:shot==2?49.f:shot==3?34.85f+9.8f*broad*broad+1.9f*p.rough:40.6f+9.95f*broad*broad;
    // A little lead room and a delayed heel on the turn.
    p.focus={shot==1?(-.1475f*p.width/p.height*p.distance/1.015f):(-1.55f-.31f*p.speed*fwd.x)*p.scale,p.distance};
    if(locked)p.focus.x=-1.65f*p.scale;
    if(shot==3)p.focus.x=-2.8f*fwd.x;
    if(shot==4){
       p.distance=44.f-14.5f*p.scale*fwd.y;
       p.focus={-14.5f*p.scale*fwd.x,p.distance};
    }
    // Leave the new masthead staffs in view when a galleon crests.
    if(!caravel && !count && shot==3){
      p.distance+=2.45f;
      p.focus.y=p.distance;
    }
    p.eye=shot==5?8.25f:shot==3?(caravel?23.52f:25.05f):25.f;p.horizon=shot==5?.516f:.13333f;
    if(shot==5){
       p.distance=38.4f+7.8f*broad;
       p.focus={-1.8f*p.scale,p.distance};
    }
    if(shot==15){
       // Keep the full rig and the bow-wave contact in the frame.
       p.eye=14.6f;p.horizon=.389f;
       p.distance=41.5f+8.4f*broad*broad;
       p.focus={-2.65f*fwd.x,p.distance};
    }
    if(shot==16){
       p.eye=16.4f;p.horizon=.414f;
       p.distance=60.f+6.f*broad;
       p.focus={5.6f,p.distance};
    }
    if(shot==17){
       // A low, wide view with the coast to port. No change to navigation.
       p.eye=22.f;p.horizon=.436f;
       p.distance=82.f+4.f*broad;
       p.focus={26.8f,p.distance};
    }
    if(shot==20){
       // Deck observer at the port rail, looking across the river.
       p.eye=8.85f;p.horizon=.61f;p.distance=-3.85f;p.focus={0,p.distance};
    }
    if(shot==23){
       p.eye=3.32f;p.horizon=.556f;p.distance=-22.12f;
       p.focus={0,p.distance};
    }
    if(shot==22){
       p.eye=5.21f;p.horizon=.586f;p.distance=-12.4f;
       p.focus={0,p.distance};
    }
    if(shot==21){
       p.eye=16.55f;p.horizon=.535f;p.distance=60.f+3.7f*broad;p.focus={23.8f,p.distance};
    }
    if(shot==19){
       p.eye=35.f;p.horizon=.394f;p.distance=78.f+4.f*broad;
       p.focus={29.6f,p.distance};
    }
    if(shot==18){
       p.eye=7.84f;p.horizon=.532f;
       p.distance=56.f+5.6f*broad;
       p.focus={17.86f,p.distance};
    }
    if(shot==6){
      p.scale=1.94f;p.distance=40.8f;p.eye=34.f;p.horizon=.055f;
      p.focus={.5f,p.distance};
    }
    if(shot==7){
      p.scale=.699f;p.distance=22.8f;p.eye=12.8f;p.horizon=.168f;
      p.focus={0,p.distance};
    }
    if(shot>=8&&shot<=10){
       float px=shot==8?3.8f:shot==9?-9.6f:12.8f;
       float pz=shot==8?-3.05f:shot==9?-.2f:-.12f;
       float py=shot==8?5.45f:shot==9?7.46f:7.05f;
       p.scale=shot==9?6.35f:shot==10?6.6f:5.86f;
       p.distance=42.f-p.scale*(px*fwd.y+pz*fwd.x);
       p.focus={-p.scale*(px*fwd.x-pz*fwd.y),p.distance};
       p.eye=py*p.scale+17.5f;p.horizon=.078f;
    }
    if(shot==11){
       p.scale=1.68f;p.distance=26.f;p.eye=14.34f;p.horizon=.074f;
       p.focus={0,p.distance};
    }
    if(shot>=12 && shot<=14){
       // Shoulder-height handoff, working canvas, and the caulked planking.
       float x=shot==12?12.93f:shot==13?9.f:3.55f;
       float z=shot==12?-.35f:shot==13?-.6f:-2.8f;
       float y=shot==12?6.78f:shot==13?13.52f:5.28f;
       p.scale=shot==12?9.56f:shot==13?2.48f:8.3f;
       p.distance=42.f-p.scale*(x*fwd.y+z*fwd.x);
       p.focus={-p.scale*(x*fwd.x-z*fwd.y),p.distance};
       p.horizon=.085f;
       p.eye=y*p.scale+16.9f;
    }
    if(count){
       p.scale=count==4?.469f:.546f;
       p.eye=count==4?33.8f:34.6f;p.horizon=.057f;
       float look=count==4?30.f:14.f;
       float orient=(!frame||priorCount!=count)?p.yaw:course;
       p.distance=(count==4?64.f:66.f)+look*p.scale*sinf(orient);
       p.focus={look*p.scale*cosf(orient),p.distance};
    }
    if(flyby) p.focus.x+=.52f*(track.x-32.0f);
    if(!spin && !inspect && shot!=1){
       p.focus.x+=.21f*sinf(.89f*t)*p.scale+.47f*p.rudder;
       p.focus.y+=.33f*sinf(.68f*t)+.17f*sinf(1.81f*t+.33f);
       p.distance=p.focus.y;
    }
    p.drydock=showLines && !count?(cut?2:1):0;
    if(p.drydock){
       if(cut)p.yaw=0;
       float sideYaw=p.yaw;
       p.distance=(caravel?28.5f:31.2f)+9.f*fabsf(sinf(sideYaw));
       p.eye=.25f;p.horizon=.63f;p.scale=1.f;
       p.focus={-(caravel?1.72f:3.16f)*cosf(sideYaw),p.distance};
    }
    if(caravel>=7 && !count && shot==3 && !p.drydock){
       p.eye=caravel==7?25.3f:21.6f;p.distance+=caravel==7?1.82f:-1.3f;p.focus.y=p.distance;
    }
    if((caravel==5||caravel==6) && !count && shot==3 && !p.drydock){
       p.eye=caravel==6?27.24f:25.8f;p.distance+=caravel==6?4.8f:3.2f;p.focus.y=p.distance;
    }
    if(caravel>=5 && !count && shot==15){p.distance+=4.f;p.focus.y=p.distance;p.eye+=2.0f;}
    if(caravel==4 && !count && shot==3 && !p.drydock){
       p.eye=24.87f;p.distance+=2.6f;p.focus.y=p.distance;
    }
    if((caravel==2||caravel==3) && !p.drydock){
       // Smaller footprint at shared camera distances. Reframe close views.
       if(!count && shot==3){p.eye=21.83f;p.distance-=1.28f;p.focus.y=p.distance;p.focus.x=-1.3f*fwd.x;}
       else if(!count && shot<=2)p.scale*=.88f;
    }
    // Each ship has a metric scale. Solo near views frame the full
    // rig; fleet and distant views always use the same world lens.
    if(!p.drydock){
       float size=unit(caravel);
       p.scale*=size;
       if(!count && shot!=1 && shot!=2){
          p.eye*=size;p.distance*=size;p.focus*=size;
       }
    }
    p.cam=track*p.scale+simd_float2{0,42}-p.focus;
    simd_float2 origin=(groundPosition-p.focus/p.scale)*.699f+simd_float2{chartX,42.f+chartZ};
    p.chart={origin.x,origin.y,p.scale/.699f,coast&&!p.drydock?(lisbon?(shot>=22?3.f:2.f):1.f):0.f};
    simd_float2 atlas={floorf(p.cam.x/.1875f)*.1875f,floorf(p.cam.y/.1875f)*.1875f};
    p.shift=frame?atlas-previousFoam:simd_float2{0,0};previousFoam=atlas;
    p.travel=speed*p.scale;
    p.identity=identity;
    // Six bits per escort. Slots 0, 1, 2 are galleon, three and two masts.
    p.escortHulls=(mixed||caravel)?(2u | (1u<<18)):0u;
    // Six-bit runtime slots. Each new flagship sails with its sister,
    // a second lateen ship, and two square-rigged escorts.
    if(caravel>=7)p.escortHulls=(caravel==7?8u:7u)|(5u<<6)|(4u<<12)|(3u<<18);
    else if(getenv("EAST_FLEET"))p.escortHulls=7u|(8u<<6)|(6u<<12)|(5u<<18);
    else if(caravel>=5)p.escortHulls=2u|((caravel==6?5u:6u)<<6)|(4u<<18);
    else if(getenv("SHIPYARD28"))p.escortHulls=5u|(6u<<6)|(4u<<12)|(3u<<18);
    else if(caravel>=3)p.escortHulls=2u | ((caravel==3?4u:3u)<<12) | (1u<<18);
    else if(mixed && getenv("IBERIAN_FLEET"))p.escortHulls=3u | (4u<<12) | (2u<<18);
    p.outfit=caravel?1:rig;
    p.wing={0,0,1,float(count)};
    formation(t,dt,frame);
    if(record&&t>=0)fprintf(stderr,"ROUTE %.6f %.4f %.4f %.4f %.6f %.4f %.4f %.4f\n",t,track.x,track.y,speed,heading,distanceRun,p.cam.x,p.cam.y);
 }

 CS reset,launch,shadows,shafts,breaks,fft,grad,noise2,noise3,cloud;
 #include "shore/chart.inc"
 PS sky,water,spray,rain,lantern;
 Buf active,drawArgs,drops,seed[4],scratch,indices;
 Tex light,air,history[2],dis,maps[2],volume,noise,skytex,highSky,lowSky;
 Params p{};
 unsigned icount;
 bool newSky=true;
 id<MTLDepthStencilState> ztest,zread;
 Tex depth,msColor; int samples=1;
 int W,H;
 CS compute(NSString *s){
   NSError *err=nil;auto f=[lib newFunctionWithName:s];auto c=[dev newComputePipelineStateWithFunction:f error:&err];
   if(!c){NSLog(@"%@",err);abort();}return c;
 }
 PS render(NSString *vs,NSString *fs){
   NSError *err=nil; auto d=[MTLRenderPipelineDescriptor new];
   bool shadowVS=[vs isEqualToString:@"sunMapV"] || [vs isEqualToString:@"portSunV"];
   bool mirrorVS=[vs isEqualToString:@"landMirrorV"] || [vs isEqualToString:@"portMirrorV"];
   if(!shadowVS&&![vs isEqualToString:@"castV"]&&![vs isEqualToString:@"mirrorV"]&&!mirrorVS) d.rasterSampleCount=samples;
   d.vertexFunction=[lib newFunctionWithName:vs]; d.fragmentFunction=[lib newFunctionWithName:fs];
   if(!shadowVS&&![vs isEqualToString:@"castV"])d.colorAttachments[0].pixelFormat=MTLPixelFormatBGRA8Unorm; d.depthAttachmentPixelFormat=shadowVS?MTLPixelFormatDepth16Unorm:MTLPixelFormatDepth32Float;
   if([vs isEqualToString:@"townShadeV"]||[vs isEqualToString:@"surfV"]||[vs isEqualToString:@"lanternV"]||[vs isEqualToString:@"rainV"]||[vs isEqualToString:@"boreV"]||[vs isEqualToString:@"sprayV"]||[vs isEqualToString:@"bowV"]||[vs isEqualToString:@"rollerV"]){
     auto a=d.colorAttachments[0];a.blendingEnabled=YES;a.writeMask=MTLColorWriteMaskRed|MTLColorWriteMaskGreen|MTLColorWriteMaskBlue;
     a.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;a.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
   }
   auto c=[dev newRenderPipelineStateWithDescriptor:d error:&err]; if(!c){NSLog(@"%@",err);abort();} return c;
 }
 Tex msTarget(MTLPixelFormat format){
   auto t=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:W height:H mipmapped:NO];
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
   return [dev newTextureWithDescriptor:d];
 }
 void spectrum(int s){
   // Two principal directions plus short local wind waves, amplitude normalized by band.
   float rms[4][3]={{.216,.079,.0165},{.575,.176,.021},{.88,.239,.029},{.415,.123,.018}};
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
       if(lisbon && c==0 && s!=2){
          // The mouth and the returning longer waves share the lowest
          // band. Its RMS is normalized below, just like the offshore sea.
          float west=(.958f*xx+.287f*yy)/r;
          float spread=max(proj,0.f);
          float second=logf(sizes[c]/(r*.558f*len[s][0]))/.432f;
          amp=(expf(-.25f*ratio*ratio)*powf(spread,5.f)+
               .494f*expf(-.25f*second*second)*powf(max(west,0.f),4.f))/r;
       }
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
   if(flat)for(auto& z:v)z.re=z.im=0;
   seed[s]=[dev newBufferWithBytes:v.data() length:v.size()*sizeof(Wave) options:MTLResourceStorageModeShared];
 }
 Sea(int w,int h):W(w),H(h){
   dev=MTLCreateSystemDefaultDevice();samples=([dev supportsTextureSampleCount:4]&&!getenv("NO_MSAA"))?4:1;queue=[dev newCommandQueue];
   NSError* err=nil;
   lib=[dev newLibraryWithURL:[NSURL fileURLWithPath:@"bin/ocean.metallib"] error:&err];if(!lib){NSLog(@"%@",err);abort();}
   reset=compute(@"resetArgs");launch=compute(@"launch");shadows=compute(@"occlusion");shafts=compute(@"mistLight");breaks=compute(@"breakers");fft=compute(@"fourier");
   loadCape();
   lantern=render(@"lanternV",@"lanternF");
   rain=render(@"rainV",@"rainF");
   bore=render(@"boreV",@"boreF");
   vector<uint16_t> apron;
   for(int j=0;j<40;j++)for(int i=0;i<44;i++){
      int a=j*45+i;
      for(int corner:{0,1,45,1,46,45})apron.push_back(a+corner);
   }
   boreIndex=[dev newBufferWithBytes:apron.data() length:apron.size()*sizeof(uint16_t) options:MTLResourceStorageModeShared];
   rollPS=compute(@"rollStep");roller=render(@"rollerV",@"rollerF");
   rollBank=[dev newBufferWithLength:16*97*16 options:MTLResourceStorageModePrivate];
   vector<uint16_t> folds;
   for(int k=21;k>=0;k--)for(int i=0;i<96;i++){
      int a=i*23+k;
      for(int j:{a,a+1,a+23,a+23,a+1,a+24})folds.push_back(j);
   }
   rollIndex=[dev newBufferWithBytes:folds.data() length:folds.size()*sizeof(uint16_t) options:MTLResourceStorageModeShared];
   drainPS=compute(@"drainDeck");
   auto mat=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:2048 height:1024 mipmapped:YES];
   mat.textureType=MTLTextureType2DArray;mat.arrayLength=4;
   mat.storageMode=MTLStorageModeShared;mat.usage=MTLTextureUsageShaderRead;
   craft=[dev newTextureWithDescriptor:mat];
   NSData* data=[NSData dataWithContentsOfFile:@"model/craft.rgba" options:NSDataReadingMappedIfSafe error:nil];
   constexpr size_t stride=2048*1024*4;
   if(data.length!=4*stride){fprintf(stderr,"Build the material array first.\n");abort();}
   for(int i=0;i<4;i++)
      [craft replaceRegion:MTLRegionMake2D(0,0,2048,1024) mipmapLevel:0 slice:i withBytes:(const char*)data.bytes+i*stride bytesPerRow:8192 bytesPerImage:stride];
   crewPS=compute(@"watchStep");
   crew=[dev newBufferWithLength:8*20*64 options:MTLResourceStorageModePrivate];
   escortPS=compute(@"escortPose");
   portPS=compute(@"portWatch");
   washPS=compute(@"paintWash");marks=[dev newBufferWithLength:(512+2*140*40+56+512*4)*16 options:MTLResourceStorageModePrivate];
   clothPS=compute(@"clothStep");
   linePS=compute(@"haulLines");
   fabric=[dev newBufferWithLength:(16*17*13+34*13)*32 options:MTLResourceStorageModePrivate];
   pose=compute(@"solvePose");resolvePS=compute(@"resolveWake");disturbed=make(768,768,MTLPixelFormatRGBA16Float);impactPS=compute(@"launchSpray");arcs=[dev newBufferWithLength:8192*48 options:MTLResourceStorageModePrivate];wakePS=compute(@"wakeStep");
   for(auto &x:trail)x=make(768,768,MTLPixelFormatRGBA16Float);
   motion=[dev newBufferWithLength:256 options:MTLResourceStorageModePrivate];
   for(auto &buf:loadSamples)buf=[dev newBufferWithLength:16 options:MTLResourceStorageModeShared];
   NSDictionary* conf=[NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:@"model/rig.json"] options:0 error:nil];
   for(int l=0;l<5;l++){
      NSDictionary* setup=conf[@"presets"][l];defaults[l]=[setup[@"gun"] intValue];plating[l]=[setup[@"armor"] intValue];cargo[l]=[setup[@"holds"] intValue];
      berths[l]=[setup[@"marines"] intValue];extraHands[l]=[setup[@"extraHands"] intValue];
      guns[l]=0;for(NSNumber* x in setup[@"battery"])guns[l]|=1<<x.intValue;
   }
   initAccounts();
   for(int i=0;i<13;i++){
     auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:256 height:128 mipmapped:NO];
     td.textureType=MTLTextureType3D;td.depth=96;td.storageMode=MTLStorageModeShared;td.usage=MTLTextureUsageShaderRead;
     shelter[i]=[dev newTextureWithDescriptor:td];
     NSData* ao=[NSData dataWithContentsOfFile:[NSString stringWithFormat:@"model/ao%d.vol",i]];
     if(ao.length!=256*128*96){fprintf(stderr,"Run model/ambient.py first.\n");abort();}
     [shelter[i] replaceRegion:MTLRegionMake3D(0,0,0,256,128,96) mipmapLevel:0 slice:0 withBytes:ao.bytes bytesPerRow:256 bytesPerImage:256*128];
   }
   for(int lod=0;lod<20;lod++){
     NSString* path=lod==19?@"model/coaster_far":lod==18?@"model/coaster":lod==17?@"model/junk_far":lod==16?@"model/junk":lod==15?@"model/carrack_far":lod==14?@"model/carrack":lod==13?@"model/light_far":lod==12?@"model/light":lod==11?@"model/nao_far":lod==10?@"model/nao":lod==9?@"model/redonda_far":lod==8?@"model/redonda":lod==7?@"model/latina_far":lod==6?@"model/latina":lod==5?@"model/lookouts":lod==4?@"model/caravel_far":lod==3?@"model/caravel":lod==2?@"model/watch":lod?@"model/small":@"model/hull";
     NSData* bin=[NSData dataWithContentsOfFile:[path stringByAppendingString:@".vtx"]];
     NSData* ids=[NSData dataWithContentsOfFile:[path stringByAppendingString:@".idx"]];
     if(!bin.length||!ids.length){fprintf(stderr,"Run model/yard.py first.\n");abort();}
     hullIndex[lod]=[dev newBufferWithBytes:ids.bytes length:ids.length options:MTLResourceStorageModeShared];
     hullMesh[lod]=[dev newBufferWithBytes:bin.bytes length:bin.length options:MTLResourceStorageModeShared];
     NSArray* rows=[NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:[path stringByAppendingString:@".json"]] options:0 error:nil];
     for(NSArray* r in rows){
        NSString* tag=r[0]; NSArray* tokens=[tag componentsSeparatedByString:@" "];
        int armor=[tag hasPrefix:@"Armor "]?[tokens[1] intValue]:-1;
        int bank=([tag hasPrefix:@"Ports "]||[tag hasPrefix:@"Battery "])?[tokens[1] intValue]:-1;
        if(lod>=12 && [tag hasPrefix:@"Battery "])bank+=8;
        if([tag hasPrefix:@"Trade deck "])continue;
        parts[lod].push_back({[r[2] intValue],[r[3] intValue],[r[4] intValue],[r[1] intValue],armor,bank,bool([tag hasPrefix:@"11 Watch"])});
     }
   }
   cutPS=render(@"timberV",@"timberF");
   splash=render(@"bowV",@"sprayF");cast=render(@"castV",@"castF");vessel=render(@"shipV",@"shipF");mirror=render(@"mirrorV",@"mirrorF");
   castMap=make(2048,2048,MTLPixelFormatDepth32Float);
   shoreMirror=make(512,288,MTLPixelFormatBGRA8Unorm,1,1,true);
   auto transientDepth=[&](int w,int h){
       auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float width:w height:h mipmapped:NO];
       d.storageMode=MTLStorageModeMemoryless;d.usage=MTLTextureUsageRenderTarget;
       return [dev newTextureWithDescriptor:d];
   };
   shoreZ=transientDepth(512,288);
   reflection=make(768,432,MTLPixelFormatBGRA8Unorm,1,1,true);mirrorDepth=transientDepth(768,432);
grad=compute(@"gradient");noise2=compute(@"noise2");noise3=compute(@"noise3");cloud=compute(@"atmosphere");
   spray=render(@"sprayV",@"sprayF");sky=render(@"skyV",@"skyF");water=render(@"waterV",@"waterF");
   auto ds=[MTLDepthStencilDescriptor new];ds.depthCompareFunction=MTLCompareFunctionLessEqual;ds.depthWriteEnabled=YES;ztest=[dev newDepthStencilStateWithDescriptor:ds];ds.depthWriteEnabled=NO;zread=[dev newDepthStencilStateWithDescriptor:ds];
   if(samples>1){msColor=msTarget(MTLPixelFormatBGRA8Unorm);depth=msTarget(MTLPixelFormatDepth32Float);}
   else depth=make(w,h,MTLPixelFormatDepth32Float);
   for(int i=0;i<4;i++)spectrum(i);
   active=[dev newBufferWithLength:640*400*4 options:MTLResourceStorageModePrivate];
   drawArgs=[dev newBufferWithLength:16 options:MTLResourceStorageModePrivate];
   drops=[dev newBufferWithLength:640*400*32 options:MTLResourceStorageModePrivate];
   scratch=[dev newBufferWithLength:N*N*3*sizeof(Wave) options:MTLResourceStorageModePrivate];
   dis=make(N,N,MTLPixelFormatRGBA16Float,3,1,true);
   for(auto& m:maps)m=make(N,N,MTLPixelFormatRGBA16Float,3,1,true);
   for(auto& m:history)m=make(1024,1024,MTLPixelFormatRG16Float);
   light=make(320,320,MTLPixelFormatR8Unorm,1,1,true);air=make(640,320,MTLPixelFormatR8Unorm);
   volume=make(128,128,MTLPixelFormatRG8Unorm,1,128);noise=make(512,512,MTLPixelFormatRGBA8Unorm,1,1,true);
   highSky=make(min(1920,w),min(h,1080)*2/15,MTLPixelFormatRGBA8Unorm);
   lowSky=make(min(1600,w),min(h,900)*45/100,MTLPixelFormatRGBA8Unorm);
   p.nx=w>=2560?736:576; p.ny=w>=2560?480:352; p.width=w;p.height=h;
   // The navigation camera resolves the capillary bands in waterF.
   // Leave the projected grid invariant through weather changes and zooms.
   if(lisbon && w>=2560){p.nx=544;p.ny=352;}
   vector<unsigned> ids;
   ids.reserve(6*p.nx*p.ny);
   for(unsigned y=0;y<p.ny;y++)for(unsigned x=0;x<p.nx;x++){
     unsigned i=y*(p.nx+1)+x,j=i+p.nx+1;
     ids.insert(ids.end(),{i,j,i+1,i+1,j,j+1});
   }
   icount=ids.size();indices=[dev newBufferWithBytes:ids.data() length:4*ids.size() options:MTLResourceStorageModeShared];
   Cmd cb=[queue commandBuffer];auto e=[cb computeCommandEncoder];
   [e setComputePipelineState:noise3];[e setTexture:volume atIndex:0];[e dispatchThreads:MTLSizeMake(128,128,128) threadsPerThreadgroup:MTLSizeMake(8,8,4)];
   [e setComputePipelineState:noise2];[e setTexture:noise atIndex:0];[e dispatchThreads:MTLSizeMake(512,512,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[e endEncoding];
   auto bl=[cb blitCommandEncoder];[bl generateMipmapsForTexture:noise];[bl generateMipmapsForTexture:craft];[bl endEncoding];[cb commit];[cb waitUntilCompleted];
 }
 #include "holdview.inc"
 void boat(id<MTLRenderCommandEncoder> r,PS pipe,Escort* mate=nullptr){
   const Params& p=mate?mate->view:this->p;
   Buf fabric=mate?mate->cloth:this->fabric,marks=mate?mate->paint:this->marks,motion=mate?mate->body:this->motion;
   Tex castMap=mate?mate->depthMap:this->castMap;
   int rig=mate?mate->outfit:this->rig;
   int lod=(mate || shot==1 || pipe==mirror)?1:0;
   lod+=p.hull>=3?2*p.hull+2:3*p.hull;
   Buf crew=mate?mate->palette:this->crew;
   bool detail=!mate && !p.hull && shot>3 && shot!=5 && shot!=15 && shot!=16 && shot!=17 && shot!=18 && shot!=19 && shot!=20 && shot!=21 && shot!=22 && shot!=23 && pipe!=cast && pipe!=mirror;
   [r setDepthStencilState:ztest];[r setRenderPipelineState:pipe];
   [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:hullMesh[lod] offset:0 atIndex:1];[r setVertexBuffer:fabric offset:0 atIndex:4];[r setVertexBuffer:marks offset:0 atIndex:7];[r setVertexBuffer:crew offset:0 atIndex:8];[r setVertexBuffer:motion offset:0 atIndex:2];
   if(pipe!=cast){[r setFragmentTexture:craft atIndex:7];[r setFragmentBuffer:crew offset:0 atIndex:8];[r setFragmentTexture:disturbed atIndex:6];[r setFragmentTexture:skytex atIndex:5];[r setFragmentBuffer:marks offset:0 atIndex:2];[r setFragmentTexture:shelter[p.hull?4+p.hull:rig] atIndex:4];[r setFragmentTexture:castMap atIndex:0];[r setFragmentTexture:light atIndex:1];[r setFragmentTexture:noise atIndex:2];[r setFragmentTexture:dis atIndex:3];[r setFragmentBuffer:motion offset:0 atIndex:1];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];}
   int type=!mate&&gunOverride>=0?gunOverride:defaults[rig];
   int armor=!mate&&armorOverride>=0?armorOverride:plating[rig];
   int banks=p.batteries;
   if(p.hull>=2){
     armor=mate?0:activePlate();
     banks=(mate?0:(int[]){0,1,2,3,4,6}[activeEnds()]) | (int(p.batteries)<<8);
   }
   for(auto part:parts[lod]){
      if(part.watch){
        if(!detail || !p.duty)continue;
        part.n=dutyIndices[2][p.duty];
      }
      if(part.id>=0&&part.id!=type)continue;
      if(part.armor>=0){if(part.armor>armor)continue;}
      else if(part.battery>=0){if(!(banks&(1<<part.battery)))continue;}
      else if(!(part.bits&(1<<rig)))continue;
      [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:part.n indexType:MTLIndexTypeUInt32
          indexBuffer:hullIndex[lod] indexBufferOffset:part.start*sizeof(unsigned)];
   }
   if(!detail && p.duty && pipe!=mirror){
      bool distant=mate || count || shot==1;
      int slot=distant?5:2;
      [r setVertexBuffer:hullMesh[slot] offset:0 atIndex:1];
      [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:dutyIndices[distant?0:1][p.duty] indexType:MTLIndexTypeUInt32 indexBuffer:hullIndex[slot] indexBufferOffset:0];
   }
   if(pipe==vessel && !p.drydock && p.skyTime.y<.85f){
      [r setDepthStencilState:zread];[r setRenderPipelineState:lantern];
      [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:(p.hull==2||p.hull==3)?1:2];
   }
 }
 Cmd draw(int s,float time,float dt,unsigned frame,Tex out,Buf read=nil,id<CAMetalDrawable> drawable=nil,bool simOnly=false){
   p.t=.82f*time;p.dt=.82f*dt;p.frame=frame;
   s=climateStep(s,time,dt,frame);
   p.scene=s;
   bool spindrift=spectrumMix.y+spectrumMix.z>.015f;
   advance(time,dt,frame);
   Cmd cb=[queue commandBuffer];Tex map=maps[frame%2];
   auto e=[cb computeCommandEncoder];[e setBytes:&p length:sizeof(p) atIndex:0];
   [e setComputePipelineState:fft];[e setBuffer:seed[0] offset:0 atIndex:1];for(int i=1;i<4;i++)[e setBuffer:seed[i] offset:0 atIndex:6+i];[e setBuffer:scratch offset:0 atIndex:2];[e setTexture:dis atIndex:0];
   // Switching shoreline visibility must not change the simulated waves.
   const unsigned estuary=lisbon?1u:0u;
   [e setBytes:&estuary length:sizeof(estuary) atIndex:10];
   for(unsigned a=0;a<2;a++){[e setBytes:&a length:4 atIndex:3];[e dispatchThreadgroups:MTLSizeMake(N,3,1) threadsPerThreadgroup:MTLSizeMake(N,1,1)];}

   [e setComputePipelineState:grad];[e setTexture:maps[1-frame%2] atIndex:1];[e setTexture:map atIndex:2];
   [e dispatchThreads:MTLSizeMake(N,N,3) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
   [e setComputePipelineState:breaks];[e setTexture:map atIndex:0];[e setTexture:history[1-frame%2] atIndex:1];
   [e setTexture:history[frame%2] atIndex:2];[e setTexture:noise atIndex:3];
   [e dispatchThreads:MTLSizeMake(1024,1024,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
   if(spindrift){
     [e setBuffer:active offset:0 atIndex:4];[e setBuffer:drawArgs offset:0 atIndex:5];
     [e setComputePipelineState:reset];[e dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];
     [e setComputePipelineState:launch];[e setBuffer:drops offset:0 atIndex:1];[e setTexture:dis atIndex:0];[e setTexture:history[frame%2] atIndex:1];
     [e dispatchThreads:MTLSizeMake(640*400,1,1) threadsPerThreadgroup:MTLSizeMake(256,1,1)];
   }

   if(!caravel){
   [e setComputePipelineState:clothPS];[e setBuffer:fabric offset:0 atIndex:1];
   [e dispatchThreadgroups:MTLSizeMake(16,1,1) threadsPerThreadgroup:MTLSizeMake(221,1,1)];
   [e setComputePipelineState:linePS];
   [e dispatchThreadgroups:MTLSizeMake(34,1,1) threadsPerThreadgroup:MTLSizeMake(13,1,1)];
   }
   bindSample(e,cb,dt);
   [e setComputePipelineState:pose];[e setTexture:dis atIndex:0];[e setBuffer:motion offset:0 atIndex:1];
   [e dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];
   if(!simOnly && p.duty)poseWatch(e,crew);
   [e setBuffer:rollBank offset:0 atIndex:4];
   [e setComputePipelineState:wakePS];[e setBuffer:motion offset:0 atIndex:1];[e setTexture:trail[1-frame%2] atIndex:0];[e setTexture:trail[frame%2] atIndex:1];[e setTexture:noise atIndex:2];
   [e dispatchThreads:MTLSizeMake(768,768,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
   [e setComputePipelineState:resolvePS];
   [e setBytes:stations length:(31+16*count)*sizeof(simd_float4) atIndex:1];
   [e setTexture:trail[frame%2] atIndex:0];[e setTexture:disturbed atIndex:1];
   [e dispatchThreads:MTLSizeMake(768,768,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
   [e setBuffer:motion offset:0 atIndex:1];
   [e setComputePipelineState:washPS];[e setBuffer:marks offset:0 atIndex:2];[e setTexture:dis atIndex:0];[e setTexture:disturbed atIndex:1];
   [e dispatchThreads:MTLSizeMake(512,1,1) threadsPerThreadgroup:MTLSizeMake(128,1,1)];
   if(!caravel||caravel>=5){
   [e setComputePipelineState:portPS];
   [e dispatchThreads:MTLSizeMake(56,1,1) threadsPerThreadgroup:MTLSizeMake(56,1,1)];
   }
   [e setComputePipelineState:rollPS];[e setTexture:noise atIndex:2];
   [e dispatchThreads:MTLSizeMake(194,1,1) threadsPerThreadgroup:MTLSizeMake(64,1,1)];
   [e setComputePipelineState:drainPS];
   [e dispatchThreads:MTLSizeMake(140,40,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
   [e setBuffer:marks offset:0 atIndex:3];
   [e setComputePipelineState:impactPS];[e setBuffer:arcs offset:0 atIndex:2];[e setTexture:dis atIndex:0];[e setTexture:disturbed atIndex:1];
   [e dispatchThreads:MTLSizeMake(8192,1,1) threadsPerThreadgroup:MTLSizeMake(256,1,1)];
   if(count)updateEscorts(e);
   if(p.chart.w && !lisbon){
       unsigned clear=(!frame||wetSeed);
       [e setComputePipelineState:runoff];
       [e setBytes:&clear length:sizeof(clear) atIndex:1];
       [e setTexture:dis atIndex:0];[e setTexture:depths atIndex:1];
       [e setTexture:tideLine[1-frame%2] atIndex:2];
       [e setTexture:tideLine[frame%2] atIndex:3];
       [e dispatchThreads:MTLSizeMake(1024,256,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
       wetSeed=false;
   }else wetSeed=true;
   if(simOnly){newSky=true;[e endEncoding];[cb commit];return cb;}
   [e setComputePipelineState:shadows];[e setTexture:volume atIndex:0];[e setTexture:light atIndex:1];
   [e dispatchThreads:MTLSizeMake(320,320,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
   if(p.skyTime.z>.05f){[e setComputePipelineState:shafts];[e setTexture:light atIndex:0];[e setTexture:air atIndex:1];
   [e dispatchThreads:MTLSizeMake(640,320,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
   }
   if(p.chart.w && lisbon){settleBoats(e);prepareCrowd(e);}
   Tex cameraSky=(shot==5||shot==15||shot==16||shot==17||shot==18||shot==19||shot==20||shot==21||shot==22||shot==23)?lowSky:highSky;
   if(cameraSky!=skytex){newSky=true;skytex=cameraSky;}
   [e setComputePipelineState:cloud];[e setTexture:light atIndex:2];[e setTexture:volume atIndex:0];[e setTexture:skytex atIndex:1];
   // Seed the whole sky after switching scenes. Subsequent frames refresh
   // interleaved 2x2 cells, retaining full spatial coverage when paused.
   unsigned phase=(newSky||frame==0||p.dt>.03f||p.climate.w>.006f)?4u:frame%4u;
   newSky=false;
   [e setBytes:&phase length:4 atIndex:3];
   [e dispatchThreads:MTLSizeMake(phase==4?skytex.width:(skytex.width+1)/2,phase==4?skytex.height:(skytex.height+1)/2,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];[e endEncoding];
   auto bl=[cb blitCommandEncoder];[bl generateMipmapsForTexture:dis];[bl generateMipmapsForTexture:map];[bl generateMipmapsForTexture:light];[bl endEncoding];
   updateSunDepth(cb);
   auto shadow=[MTLRenderPassDescriptor renderPassDescriptor];
   shadow.depthAttachment.texture=castMap;shadow.depthAttachment.loadAction=MTLLoadActionClear;shadow.depthAttachment.storeAction=MTLStoreActionStore;
   auto sr=[cb renderCommandEncoderWithDescriptor:shadow];boat(sr,cast);[sr endEncoding];
   for(int j=0;j<count;j++){
     shadow.depthAttachment.texture=escorts[j].depthMap;
     auto pass=[cb renderCommandEncoderWithDescriptor:shadow];boat(pass,cast,&escorts[j]);[pass endEncoding];
   }
   auto refl=[MTLRenderPassDescriptor renderPassDescriptor];
   refl.colorAttachments[0].texture=reflection;refl.colorAttachments[0].loadAction=MTLLoadActionClear;refl.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,0);refl.colorAttachments[0].storeAction=MTLStoreActionStore;
   refl.depthAttachment.texture=mirrorDepth;refl.depthAttachment.loadAction=MTLLoadActionClear;refl.depthAttachment.storeAction=MTLStoreActionDontCare;
   // Filter shore and hull separately so the near wake never samples
   // a second copy of the sails from the wider littoral lobe.
   if(p.chart.w){
      refl.colorAttachments[0].texture=shoreMirror;refl.depthAttachment.texture=shoreZ;
      auto coastPass=[cb renderCommandEncoderWithDescriptor:refl];
      drawCape(coastPass,landMirror);[coastPass endEncoding];
      refl.colorAttachments[0].texture=reflection;refl.depthAttachment.texture=mirrorDepth;
   }
   auto rr=[cb renderCommandEncoderWithDescriptor:refl];boat(rr,mirror);for(int j=0;j<count;j++)boat(rr,mirror,&escorts[j]);[rr endEncoding];
   // Alpha and reflected radiance filter together against transparent water.
   auto prefilter=[cb blitCommandEncoder];[prefilter generateMipmapsForTexture:reflection];if(p.chart.w)[prefilter generateMipmapsForTexture:shoreMirror];[prefilter endEncoding];
   auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
   auto color=pass.colorAttachments[0];color.loadAction=MTLLoadActionDontCare;
   if(samples>1){
     color.texture=msColor;color.resolveTexture=out;color.storeAction=MTLStoreActionMultisampleResolve;
   }else{color.texture=out;color.storeAction=MTLStoreActionStore;}
   pass.depthAttachment.texture=depth;pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.storeAction=MTLStoreActionDontCare;
   auto r=[cb renderCommandEncoderWithDescriptor:pass];
   [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setRenderPipelineState:sky];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentTexture:skytex atIndex:0];[r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
   if(!p.drydock){
   if(p.chart.w && p.skyTime.y>.003f && p.climate.y<.71f){
      [r setDepthStencilState:ztest];[r setRenderPipelineState:gulls];
      [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:60 instanceCount:21];
   }
   drawCape(r,land);drawCrowd(r);[r setFragmentTexture:depths atIndex:8];[r setFragmentTexture:shoreMirror atIndex:9];[r setFragmentTexture:localLight atIndex:10];
   [r setRenderPipelineState:water];[r setDepthStencilState:ztest];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexTexture:dis atIndex:0];[r setVertexTexture:light atIndex:1];[r setVertexTexture:noise atIndex:2];[r setVertexTexture:air atIndex:3];
   [r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentTexture:map atIndex:0];[r setFragmentTexture:noise atIndex:1];[r setFragmentTexture:history[frame%2] atIndex:2];
   [r setFragmentTexture:skytex atIndex:3];[r setFragmentTexture:reflection atIndex:4];[r setFragmentTexture:castMap atIndex:5];
   [r setFragmentBuffer:motion offset:0 atIndex:1];[r setFragmentTexture:disturbed atIndex:6];[r setVertexTexture:disturbed atIndex:4];[r setVertexTexture:depths atIndex:5];[r setVertexTexture:sunDepth atIndex:6];
   // Leave an overscan margin for displacement at the foot of the screen.
   unsigned rows=p.orbit.w>.0001f?p.ny:min(p.ny,unsigned(ceilf(p.ny*(1.f-p.horizon+.08f+.125f*p.rough)/1.085f)));
   [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:6*rows*p.nx indexType:MTLIndexTypeUInt32 indexBuffer:indices indexBufferOffset:0];
   if(p.chart.w && !lisbon){
      [r setRenderPipelineState:surf];[r setDepthStencilState:zread];
      [r setVertexBuffer:surfSites offset:0 atIndex:1];[r setFragmentTexture:noise atIndex:0];
      [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:9*surfSites.length/16];
   }
   if(spindrift){
      [r setRenderPipelineState:spray];[r setDepthStencilState:zread];[r setVertexBuffer:drops offset:0 atIndex:1];[r setVertexBuffer:active offset:0 atIndex:2];[r setVertexTexture:light atIndex:1];
      [r setFragmentTexture:noise atIndex:0];[r drawPrimitives:MTLPrimitiveTypeTriangleStrip indirectBuffer:drawArgs indirectBufferOffset:0];
   }
   }
   for(int j=0;j<count;j++)boat(r,vessel,&escorts[j]);
   boat(r,vessel);
   outfitting(r);
   if(!p.drydock){
   if(shot!=1){
      [r setRenderPipelineState:roller];[r setDepthStencilState:zread];
      [r setVertexBuffer:rollBank offset:0 atIndex:5];
      [r setFragmentTexture:noise atIndex:0];[r setFragmentTexture:light atIndex:1];
      [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:96*22*6 indexType:MTLIndexTypeUInt16 indexBuffer:rollIndex indexBufferOffset:0 instanceCount:2];
   }
   if(p.orbit.w>.01f && shot!=1 && !caravel){
      [r setRenderPipelineState:bore];[r setDepthStencilState:zread];
      [r setVertexTexture:noise atIndex:2];
      [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:40*44*6 indexType:MTLIndexTypeUInt16 indexBuffer:boreIndex indexBufferOffset:0];
   }
   [r setDepthStencilState:zread];[r setRenderPipelineState:splash];
   [r setVertexTexture:light atIndex:0];[r setVertexBuffer:arcs offset:0 atIndex:3];[r setFragmentTexture:noise atIndex:0];
   [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:8192];
   if(p.climate.y>.015f){
     [r setRenderPipelineState:rain];[r setVertexBytes:&p length:sizeof(p) atIndex:0];
     [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:4608];
   }
   }
   [r endEncoding];
   if(read){auto b=[cb blitCommandEncoder];[b copyFromTexture:out sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(W,H,1) toBuffer:read destinationOffset:0 destinationBytesPerRow:4*W destinationBytesPerImage:4*W*H];[b endEncoding];}
   if(drawable)[cb presentDrawable:drawable afterMinimumDuration:1.0/60.0];
   if(frame>=45 && getenv("CREW_DUMP")){
      auto buf=[dev newBufferWithLength:crew.length options:MTLResourceStorageModeShared];
      auto b=[cb blitCommandEncoder];
      [b copyFromBuffer:crew sourceOffset:0 toBuffer:buf destinationOffset:0 size:crew.length];
      [b endEncoding];[cb commit];[cb waitUntilCompleted];
      if(cb.error)abort();
      FILE* f=fopen(getenv("CREW_DUMP"),frame==45?"wb":"ab");if(!f)abort();
      fwrite(buf.contents,1,crew.length,f);fclose(f);return cb;
   }
   if(frame==284 && getenv("WAKE_DUMP")){
      auto dump=[dev newBufferWithLength:768*768*8 options:MTLResourceStorageModeShared];
      auto b=[cb blitCommandEncoder];
      [b copyFromTexture:disturbed sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(768,768,1) toBuffer:dump destinationOffset:0 destinationBytesPerRow:768*8 destinationBytesPerImage:768*768*8];
      [b endEncoding];[cb commit];[cb waitUntilCompleted];
      if(cb.error){NSLog(@"%@",cb.error);abort();}
      FILE *file=fopen(getenv("WAKE_DUMP"),"wb");
      if(!file)abort();
      fwrite(dump.contents,1,768*768*8,file);fclose(file);return cb;
   }
   [cb commit];return cb;
 }
};
static void check(Cmd cb){
 [cb waitUntilCompleted];if(cb.error){NSLog(@"%@",cb.error);exit(2);}
}
int live();
int main(int argc,char **argv){@autoreleasepool{
 if(argc==1)return live();
 if(argc<6){fprintf(stderr,"usage: ocean [raw|test] rig(1-5) width frames fps [start time]\n");return 1;}
 int s=atoi(argv[2])-1,w=atoi(argv[3]),h=w*9/16,n=atoi(argv[4]),fps=atoi(argv[5]);
 if(s<0||s>=5||w<320||w%64||fps<1||n<1)return 1;
 float start=argc>6?atof(argv[6]):0;
 bool raw=strcmp(argv[1],"raw")==0;
 Sea sea(w,h);
 sea.rig=s;if(getenv("GUN"))sea.gunOverride=clamp(atoi(getenv("GUN")),0,5); s=getenv("SEA")?clamp(atoi(getenv("SEA"))-1,0,5):0;
 if(getenv("GUN")&&sea.caravel>=5)sea.hullGun[sea.caravel-5]=sea.gunOverride;
 if(getenv("PLATE"))sea.armorOverride=clamp(atoi(getenv("PLATE")),0,2);
 if(getenv("BANKS"))sea.banksOverride=clamp(atoi(getenv("BANKS")),0,15);
 if(getenv("WIND")){sea.wind=atof(getenv("WIND"));sea.customWind=true;}
 if(getenv("YAW"))sea.yaw=atof(getenv("YAW"));
 if(getenv("SHOT"))sea.shot=atoi(getenv("SHOT"));
 sea.runup=getenv("RUNUP")!=nullptr;sea.veer=getenv("VEER")!=nullptr;sea.helm=getenv("COURSE")!=nullptr;sea.ramp=getenv("RAMP")!=nullptr;sea.flyby=getenv("FLYBY")!=nullptr;sea.inspect=getenv("DOCK")!=nullptr;
 if(getenv("FLEET")){sea.count=atoi(getenv("FLEET"))==3?2:4;sea.practice=getenv("DRILL")!=nullptr;}
 if(getenv("THROTTLE"))sea.throttle=clamp(float(atof(getenv("THROTTLE"))),0.f,1.4f);
 sea.spin=getenv("SPIN")!=nullptr; Tex out=sea.make(w,h,MTLPixelFormatBGRA8Unorm);
 size_t size=w*h*4; Buf buf[3];Cmd q[3];
 if(raw)for(auto& b:buf)b=[sea.dev newBufferWithLength:size options:MTLResourceStorageModeShared];
 for(int a=0;a<45;a++){@autoreleasepool{auto c=sea.draw(s,start+(a-45)*.066667f,.066667f,a,out,nil,nil,a<40);if(a==44)check(c);}}
 vector<double> ms;auto begin=chrono::steady_clock::now();
 for(int i=0;i<n+3;i++){@autoreleasepool{
    int j=i%3;
    if(i>=3){check(q[j]);ms.push_back((q[j].GPUEndTime-q[j].GPUStartTime)*1000);
      if(raw&&fwrite(buf[j].contents,1,size,stdout)!=size)return 3;}
    if(i<n)q[j]=sea.draw(s,start+float(i)/fps,1.f/fps,i+45,out,raw?buf[j]:nil);
 }}
 double dt=chrono::duration<double>(chrono::steady_clock::now()-begin).count();
 sort(ms.begin(),ms.end());
 fprintf(stderr,"%s %s scene=%d %dx%d %d frames GPU_ms p50=%.3f p95=%.3f p99=%.3f max=%.3f wall_s=%.2f fps=%.2f\n",sea.dev.name.UTF8String,argv[1],s+1,w,h,n,ms[n/2],ms[int(n*.95)],ms[int(n*.99)],ms.back(),dt,n/dt);
 return 0;
}}
@interface OceanView:MTKView<MTKViewDelegate,NSWindowDelegate>{
  Sea* sea;
  int state,weather;
  float time;
  double last;
  unsigned frame;
  BOOL frozen;
  int smokeStep;
}
@end
@implementation OceanView
-(BOOL)acceptsFirstResponder{return YES;}
-(void)keyDown:(NSEvent*)ev{
  if(ev.keyCode==53){[NSApp terminate:nil];return;}
  NSString* str=ev.charactersIgnoringModifiers;
  if([str isEqualToString:@" "]){frozen=!frozen; self.paused=frozen;last=0;return;}
  if([str isEqualToString:@"f"]){[self.window toggleFullScreen:nil];return;}
  if([str isEqualToString:@"r"]){self.paused=frozen=NO;time=0;frame=0;if(sea)sea->elapsedVoyage=sea->clockBias=0;return;}
  if(!sea)return;
  // Player views never detach from the ship. Do not let legacy inspection
  // keys select rigging close-ups, dry dock or the free shoreline cameras.
  if(getenv("OCEAN_CAPE") && [@[@"Y",@"J",@"V",@"L",@"R",@"B",@"j",@"k",@"y",@"\t"] containsObject:str])return;
  if(frozen){self.paused=frozen=NO;last=0;}
  if(ev.keyCode==123 || ev.keyCode==124){
    if(sea->spin){sea->yaw=sea->p.yaw;sea->heading=sea->yaw;}
    sea->spin=sea->helm=false;sea->yaw+=ev.keyCode==123?-.23f:.23f;
  }
  if(ev.keyCode==126||ev.keyCode==125){
    if(sea->spin){sea->yaw=sea->p.yaw;sea->heading=sea->yaw;}
    sea->runup=false;sea->spin=false;sea->throttle=clamp(sea->throttle+(ev.keyCode==126?.25f:-.25f),0.f,1.25f);
    self.window.subtitle=[NSString stringWithFormat:@"航速档位 %.0f%%",sea->throttle*100];
  }
  auto &book=sea->book();
  auto &load=book.input;
  if([str isEqualToString:@"\t"]){
    sea->cut=!(sea->cut&&sea->showLines);sea->showLines=sea->cut;sea->count=0;sea->shot=3;
    sea->spin=sea->helm=false;sea->showLoad=true;time=0;frame=0;return;
  }
  if([str isEqualToString:@"/"] || [str isEqualToString:@";"] || [str isEqualToString:@"'"] || [str isEqualToString:@"\\"]){
    if([str isEqualToString:@"/"])load.trade=load.trade>=.999f?0.f:min(1.f,load.trade+.25f);
    if([str isEqualToString:@";"])load.food=load.water=load.water>=.999f?0.f:min(1.f,load.water+.25f);
    if([str isEqualToString:@"'"])load.bias=load.bias>.5f?-1.f:load.bias<-.5f?0.f:1.f;
    if([str isEqualToString:@"\\"]){
        auto &spec=shipPlan[sea->caravel];
        int maxRooms=min(4,spec.batteries+spec.trade+spec.supplies+spec.marines-book.rooms.guns-1);
        load.marines=(book.rooms.quarters+1)%(maxRooms+1);
    }
    sea->showLoad=true;sea->loadDrill=false;return;
  }
  if([str isEqualToString:@"y"]){
    sea->cut=false;
    sea->showLines=!sea->showLines;sea->count=0;sea->shot=3;
    sea->spin=sea->helm=false;sea->yaw=sea->p.yaw;sea->heading=sea->yaw;
    self.window.subtitle=sea->showLines?@"型线检查 · A 环视 · 左右转向 · Y 回海面":@"全船近航 · Y 查看水下船型";
    time=0;frame=0;return;
  }
  if([str isEqualToString:@"s"]){sea->helm=!sea->helm;sea->spin=false;sea->yaw=sea->p.yaw;sea->heading=sea->yaw;}
  if([str isEqualToString:@"l"]){
    sea->runup=sea->spin=sea->helm=false;sea->yaw=sea->p.yaw;
    sea->throttle=.25f;self.window.subtitle=@"慢航 25% · X 停船";
  }
  if([str isEqualToString:@"e"] || [str isEqualToString:@"q"]){
    if(sea->spin){sea->yaw=sea->p.yaw;sea->heading=sea->yaw;}
    sea->spin=sea->runup=false;
    sea->throttle=[str isEqualToString:@"e"]?1.f:.5f;
    self.window.subtitle=sea->throttle==1?@"全帆 · 强风自动缩帆":@"半帆 · 低速航行";
    return;
  }
  if([str isEqualToString:@"x"]){sea->runup=false;sea->throttle=0;sea->yaw=sea->p.yaw;sea->spin=sea->helm=false;self.window.subtitle=@"减速停船 · 按 ↑ 加速";}
  if([str isEqualToString:@"b"]){sea->sweep=false;sea->customWind=true;sea->veer=!sea->veer;sea->wind=sea->heading;self.window.subtitle=sea->veer?@"来风左右变化":@"结束变风";}
  if([str isEqualToString:@"d"]){
    sea->runup=!sea->runup;sea->spin=sea->helm=false;
    time=0;frame=0;frozen=NO;
    self.window.subtitle=sea->runup?@"静止 → 加速 → 全速 → 停船":@"手动航行";
  }
  if(sea->caravel>=7 && [str.lowercaseString isEqualToString:@"u"] && (ev.modifierFlags&NSEventModifierFlagShift)){
    bool &up=sea->raised[sea->caravel-7];up=!up;
    self.window.subtitle=up?@"提舵 · 舵效降低 · Shift U 下放":@"降舵 · 恢复舵效";return;
  }
  if([str isEqualToString:@"u"]){
    sea->currentMode=(sea->currentMode+1)%4;
    auto d=Sea::bearing(sea->heading);
    sea->current=sea->currentMode==1?d*2.8f:sea->currentMode==2?d*(-2.8f):sea->currentMode==3?Sea::across(d)*2.8f:simd_float2{0,0};
    sea->displayWind=true;
  }
  if([str isEqualToString:@"i"]){sea->showLoad=false;sea->displayWind=!sea->displayWind;if(!sea->displayWind)self.window.subtitle=@"";}
  if([str isEqualToString:@"-"]||[str isEqualToString:@"="]||[str isEqualToString:@"+"]){
    sea->windGain=clamp(sea->windGain+([str isEqualToString:@"-"]?-.25f:.25f),0.f,1.5f);
    sea->displayWind=true;
  }
  if([str isEqualToString:@"v"]){sea->customWind=true;sea->sweep=false;sea->wind+=.523599f;self.window.subtitle=@"风向偏转 30°";}
  if((ev.keyCode==33)||(ev.keyCode==30)||[str.lowercaseString isEqualToString:@"t"]){
    int &actual=sea->muster.sailors[0][sea->caravel];
    if(![str.lowercaseString isEqualToString:@"t"])actual=clamp(book.crew.current+(ev.keyCode==33?-1:1)*((ev.modifierFlags&NSEventModifierFlagShift)?10:1),0,book.crew.capacity);
    else if(ev.modifierFlags&NSEventModifierFlagShift)actual=min(book.crew.capacity,book.crew.required);
    sea->showLoad=true;
    return;
  }
  if([str isEqualToString:@"n"]){
    sea->identity=(sea->identity+1)%4;
    self.window.subtitle=(@[@"本色 · 无徽",@"葡萄牙 · 基督骑士团",@"1588 年巴尔德斯分舰队 · 圣地亚哥",@"私家罗盘 · 虚构"])[sea->identity];
    return;
  }
  if([str isEqualToString:@"`"] || ev.keyCode==50){
    sea->caravel=sea->caravel==7?8:7;sea->shot=3;time=0;frame=0;
    self.window.subtitle=sea->caravel==7?@"28 · 福建海船 · ` 换船 · Shift U 提舵":@"27 · 近海小船 · ` 换船 · Shift U 提舵";
    return;
  }
  if(ev.keyCode==36||ev.keyCode==76||[str isEqualToString:@"\r"]){
    sea->caravel=sea->caravel==5?6:5;sea->shot=3;frame=0;time=0;
    self.window.subtitle=sea->caravel==5?@"05 · 轻盖伦 · 回车换船 · Tab 剖舱 · M 混编":@"04 · 卡瑞克 · 回车换船 · Tab 剖舱 · M 混编";
    return;
  }
  if([str isEqualToString:@"9"]){
    sea->caravel=sea->caravel==3?4:3;
    sea->shot=3;frame=0;time=0;
    self.window.subtitle=sea->caravel==3?@"02 · 方帆卡拉维尔 · 9 瑙船 · Y 型线 · M 编队":@"03 · 瑙船 · 9 方帆卡拉维尔 · Y 型线 · M 编队";
    return;
  }
  if([str isEqualToString:@"7"]){
    if(sea->caravel!=2){sea->caravel=2;sea->shot=3;frame=0;time=0;}
    self.window.subtitle=@"01 · 双桅拉丁帆卡拉维尔 · T 水手 · Y 型线 · M 混编";
    return;
  }
  if([str isEqualToString:@"6"]){
    if(sea->caravel!=1){
       sea->caravel=true; sea->shot=3; frame=0; time=0;
    }
    self.window.subtitle=@"三桅卡拉维尔 · T 水手 · M 混编";
    return;
  }
  if(sea->caravel>=2 && [str isEqualToString:@"h"]){
    sea->activePlate()=(sea->activePlate()+1)%3;
    self.window.subtitle=[NSString stringWithFormat:@"追加装甲 %d 层",sea->activePlate()];return;
  }
  if(sea->caravel>=2 && [str.lowercaseString isEqualToString:@"p"] && (ev.modifierFlags&NSEventModifierFlagShift)){
    load.banks=(book.rooms.guns+1)%(sea->caravel>=4&&sea->caravel!=8?5:3);sea->showLoad=true;return;
  }
  if(sea->caravel>=2 && [str isEqualToString:@"p"]){
    sea->activeEnds()=(sea->activeEnds()+1)%6;
    self.window.subtitle=(@[@"标准首尾装备",@"艏炮",@"艉炮",@"艏炮和艉炮",@"撞角",@"撞角和艉炮"])[sea->activeEnds()];return;
  }
  if(sea->caravel>=5 && [str isEqualToString:@"g"]){
    int& gun=sea->hullGun[sea->caravel-5];gun=(gun+1)%6;
    self.window.subtitle=(@[@"霰弹",@"曲射",@"加农曲射",@"加农",@"重加农",@"连射"])[gun];return;
  }
  if(sea->caravel && [@[@"h",@"g",@"p",@"j",@"k"] containsObject:str]){
    self.window.subtitle=@"此功能限盖伦船 · 1–5 切回盖伦船";return;
  }
  if([str isEqualToString:@"h"]){
    int a=sea->armorOverride<0?sea->plating[state]:sea->armorOverride;
    sea->armorOverride=(a+1)%3;
    self.window.subtitle=[NSString stringWithFormat:@"试装 · 装甲 %d 层",sea->armorOverride];
  }
  if([str isEqualToString:@"p"]){
    int b=sea->p.batteries;load.banks=-1;
    sea->banksOverride=(1<<((__builtin_popcount(b)+1)%5))-1;
    self.window.subtitle=[NSString stringWithFormat:@"试装 · 侧舷炮仓 %d 组",__builtin_popcount(sea->banksOverride)];
  }
  if([str isEqualToString:@"g"]){
    int g=sea->gunOverride<0?sea->defaults[state]:sea->gunOverride;
    if(state==0||state>=3||sea->banksOverride>0){sea->gunOverride=(g+1)%6;
      self.window.subtitle=(@[@"霰弹",@"曲射",@"加农曲射",@"加农",@"重加农",@"连射"])[sea->gunOverride];}
    else self.window.subtitle=@"此预设没有外露炮位";
  }
  if([str isEqualToString:@"j"]){
    if(sea->count){sea->count=0;time=0;frame=0;}
    sea->shot=(sea->shot>=12&&sea->shot<14)?sea->shot+1:12;
    self.window.subtitle=(@[@"交接望远镜",@"帆布和补缀",@"收缆与板缝"])[sea->shot-12];
  }
  if([str isEqualToString:@"k"]){
    if(sea->count){sea->count=0;time=0;frame=0;}
    sea->shot=(sea->shot>=8&&sea->shot<11)?sea->shot+1:8;
    self.window.subtitle=(@[@"拉索",@"舵位与海图",@"巡甲板与瞭望",@"木板与铁甲"])[sea->shot-8];
  }
  if([str isEqualToString:@"8"]){
    if(sea->count){sea->count=0;time=0;frame=0;}
    sea->shot=sea->shot==15?3:15;
    self.window.subtitle=sea->shot==15?@"整船迎浪 · 8 返回近航 · R 重播":@"整船近航 · 8 迎浪 · R 重播";
    return;
  }
  if([str isEqualToString:@"z"]||[str isEqualToString:@"Z"]){
    if(getenv("OCEAN_CAPE") && (ev.modifierFlags & NSEventModifierFlagShift))return;
    if(sea->count){sea->count=0;sea->shot=0;time=0;frame=0;}
    else if(!sea->caravel && (ev.modifierFlags & NSEventModifierFlagShift))sea->shot=(sea->shot+1)%15;
    else sea->shot=sea->shot==0?3:sea->shot==3?2:sea->shot==2?1:0;
    self.window.subtitle=(@[@"全船",@"航行远景",@"跟航",@"整船近航",@"船首卷浪",@"低位迎浪",@"甲板值更",@"舷炮特写",@"拉索",@"舵位",@"船首瞭望",@"船板近景",@"换岗",@"补帆细节",@"收缆细节"])[sea->shot];
  }
  if([str isEqualToString:@"a"]){sea->helm=false;sea->spin=!sea->spin;sea->yaw=sea->p.yaw-(sea->spin?.27f*time:0);sea->heading=sea->p.yaw;}
  if([str isEqualToString:@"m"]){
    sea->showLines=sea->cut=false;
    sea->count=sea->count==4?0:sea->count+2;
    sea->practice=false;sea->closeRanks=false;
    sea->shot=0;time=0;frame=0;
    self.window.subtitle=sea->count?@"舰队 · C 收拢或展开 · S 转向":@"单船";
  }
  if([str isEqualToString:@"c"] && sea->count){
    sea->practice=false;sea->closeRanks=!sea->closeRanks;
  }
  if([str isEqualToString:@"G"] && getenv("OCEAN_CAPE")){
    NSString *path=[NSFileManager.defaultManager.currentDirectoryPath stringByAppendingPathComponent:@"atlas/index.html"];
    [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:path]];return;
  }
  if([str isEqualToString:@"C"]){
    sea->coast=!sea->coast; self.window.subtitle=sea->coast?@"近岸":@"外海";return;
  }
  if([str isEqualToString:@"w"]){
    sea->frontDemo=false;weather=(weather+1)%6;sea->newSky=true;
    self.window.subtitle=(@[@"晴朗",@"多云涌浪",@"风暴",@"薄云长涌",@"风暴云隙",@"海雾"])[weather];
  }
  if([str isEqualToString:@"o"]||[str isEqualToString:@"."]||[str isEqualToString:@","]){
    bool cycle=[str isEqualToString:@"o"];
    sea->manualTime=true;sea->hour=sea->displayHour;sea->clockBias=0;
    sea->dayLength=cycle && !sea->dayLength?sea->cycleSeconds:0.f;
    if(sea->dayLength)sea->clockBias=-sea->elapsedVoyage*24.f/sea->dayLength;
    if(!cycle){
       float times[]={6.18f,12.5f,17.78f,22.5f};int k=0;
       if([str isEqualToString:@"."]){while(k<4 && times[k]<sea->hour+.04f)k++;k=k%4;}
       else {k=3;while(k>=0 && times[k]>sea->hour-.04f)k--;if(k<0)k=3;}
       sea->hour=times[k];
    }
    sea->newSky=true;
    int mins=int(sea->hour*60+.5f)%1440;
    self.window.subtitle=[NSString stringWithFormat:@"%02d:%02d · %@",mins/60,mins%60,sea->dayLength?@"昼夜流转":@"固定时刻"];
  }
  if([str isEqualToString:@"0"]){
    sea->frontDemo=!sea->frontDemo;
    self.window.subtitle=sea->frontDemo?@"循环风暴 · W 恢复手动":@"手动海况";
  }
  int value=str.intValue;
  if(value>0&&value<=5){
     if(sea->caravel){sea->caravel=false;frame=0;time=0;}
     state=value-1;sea->rig=state;sea->gunOverride=sea->banksOverride=sea->armorOverride=-1;self.window.subtitle=@"";}
}
-(void)windowWillClose:(NSNotification*)note{[NSApp terminate:nil];}
-(void)mtkView:(MTKView*)v drawableSizeWillChange:(CGSize)size{}
-(void)drawInMTKView:(MTKView*)v{
  @autoreleasepool{
   id<CAMetalDrawable> d=self.currentDrawable;if(!d)return;
   if(!sea){sea=new Sea(int(d.texture.width),int(d.texture.height));
     state=sea->rig=0;
     if(getenv("OCEAN_CAPE")){
       if(getenv("THROTTLE"))sea->throttle=clamp(float(atof(getenv("THROTTLE"))),0.f,1.4f);
       sea->shot=3;sea->yaw=getenv("YAW")?atof(getenv("YAW")):3.04f;sea->wind=2.24f;sea->customWind=true;
       weather=getenv("SEA")?clamp(atoi(getenv("SEA"))-1,0,5):0;
       self.window.subtitle=@"整船近航 · ⇧G 海图 · W 海况 · 0 风暴过境 · 逗号和句号切换时刻 · O 昼夜 · Z 视距 · R 重播";
     }else if(getenv("OCEAN_EAST")){
       sea->yaw=-.23f;sea->shot=3;sea->wind=-1.28f;sea->customWind=true;sea->throttle=1.f;
       self.window.subtitle=sea->caravel==7?@"28 · 福建海船 · ` 换船 · Shift U 提舵 · Tab 剖舱":@"27 · 近海小船 · ` 换船 · Shift U 提舵 · Tab 剖舱";
     }else if(getenv("OCEAN_YARD28")){
       sea->yaw=-.46f;sea->shot=3;sea->wind=-1.09f;sea->customWind=true;sea->throttle=1.f;
       self.window.subtitle=sea->caravel==5?@"05 · 轻盖伦 · 回车换船 · Y 型线 · Tab 剖舱 · M 混编":@"04 · 卡瑞克 · 回车换船 · Y 型线 · Tab 剖舱 · M 混编";
     }else if(getenv("OCEAN_TRIM")){
        sea->yaw=-.32f;sea->shot=3;sea->wind=-.99f;sea->customWind=true;sea->throttle=0;
     }else if(getenv("OCEAN_IBERO")){
        sea->shot=3;sea->yaw=-.47f;sea->wind=-.93f;sea->customWind=true;sea->throttle=1.f;
        self.window.subtitle=sea->caravel==3?@"02 · 方帆卡拉维尔 · 9 瑙船 · Y 型线 · M 编队":@"03 · 瑙船 · 9 方帆卡拉维尔 · Y 型线 · M 编队";
     }else if(getenv("OCEAN_VOYAGE")){
        sea->shot=3;sea->yaw=2.67f;sea->wind=1.94f;sea->customWind=true;
        sea->throttle=1.f;
        self.window.subtitle=@"O 启停昼夜 · , / . 选择时刻 · W 海况 · 0 风暴循环 · S 转向 · M 混编";
     }else if(getenv("OCEAN_REEF")){
        sea->shot=3;sea->yaw=-.28f;sea->wind=-1.02f;sea->customWind=true;
        sea->displayWind=true;sea->throttle=1;
        self.window.subtitle=@"Q 半帆 · E 全帆 · X 停泊 · W 海况 · −/= 调风";
     }else if(getenv("OCEAN_LATINA")){
       sea->shot=3;sea->yaw=-.16f;sea->wind=-1.05f;sea->customWind=true;
       sea->throttle=.85;sea->steady=true;sea->sweep=true;
       self.window.subtitle=@"01 · 双桅拉丁帆卡拉维尔 · W 海况 · Y 型线 · M 混编";
     }else if(getenv("OCEAN_LINES")){
        sea->showLines=true;sea->yaw=-.08f;sea->shot=3;sea->spin=true;sea->wind=-.73f;sea->customWind=true;
        self.window.subtitle=@"型线检查 · A 停止环视 · 1–5 盖伦船 · 6 三桅  7 双桅 · Y 回海面";
     }else if(getenv("OCEAN_PASS")){
        sea->shot=3;sea->yaw=0;sea->wind=-.99f;sea->customWind=true;sea->throttle=.75f;
        sea->steady=true;sea->sweep=true;
        self.window.subtitle=@"卡拉维尔换风 · T 查水手 · [ ] 调整 · 1–5 盖伦 · M 混编";
     }else if(getenv("OCEAN_WIND")){
        sea->shot=3;sea->yaw=-.18f;sea->wind=-.18f;sea->customWind=true;sea->veer=true;sea->displayWind=true;
        sea->throttle=.75f;weather=0;
     }else if(getenv("OCEAN_CARAVEL")){
        weather=3;sea->shot=3;sea->yaw=-.28f;sea->wind=-1.13f;sea->customWind=true;sea->throttle=.96f;
        self.window.subtitle=@"卡拉维尔 · N 切换帆徽 · S 转向 · M 混编";
     }else if(getenv("OCEAN_MIXED")){
        state=sea->rig=4;sea->count=4;sea->practice=true;sea->helm=true;
        sea->yaw=-.12f;sea->throttle=1.12f;
        self.window.subtitle=@"混编航行 · N 全队帆徽 · C 收拢或展开";
     }else if(getenv("OCEAN_DAWN")){
        sea->shot=3;sea->yaw=-.21f;sea->wind=-1.07f;sea->customWind=true;sea->throttle=.9f;
        self.window.subtitle=@"晨光 · 8 迎浪 · V 转风 · S 转向 · W 海况";
     }else if(getenv("OCEAN_STORM")){
        state=sea->rig=4;weather=2;sea->shot=3;sea->yaw=-.78f;sea->wind=-1.31f;
        sea->throttle=1.25f;sea->customWind=true;sea->locked=true;
        if(getenv("OCEAN_BREAKER"))sea->shot=15;
        self.window.subtitle=@"巨浪试航 · 8 换视角 · R 重播 · Z 远近 · W 海况 · ← → 转向";
     }else if(getenv("OCEAN_GALLERY")){
        weather=3;sea->shot=3;sea->yaw=2.26f;sea->wind=1.73f;sea->customWind=true;
        self.window.subtitle=@"船尾窗廊 · 1–5 配置 · ← → 转向 · S 蛇行 · M 编队";
     }else if(getenv("OCEAN_CRUISE")){
        weather=3;sea->shot=3;sea->yaw=-.78f;sea->wind=-1.31f;sea->customWind=true;
        self.window.subtitle=@"整船近航 · Z 远近 · W 海况 · S 蛇行 · B 变风";
     }else if(getenv("OCEAN_WATCH")){
        sea->shot=12;sea->throttle=.65f;sea->yaw=-.33f;sea->wind=-.86f;sea->customWind=true;
        self.window.subtitle=@"船首换岗 · J 细节镜头 · K 岗位 · R 重播";
     }else if(getenv("OCEAN_HANDS")||getenv("OCEAN_WOOD")){
        bool wood=getenv("OCEAN_WOOD")!=nullptr;
        sea->shot=wood?11:8;sea->throttle=.65f;sea->yaw=wood?-.145f:-.39f;
        sea->wind=sea->yaw-.53f;sea->customWind=true;
        self.window.subtitle=wood?@"船板近景 · 1 木船 5 铁甲":@"K 轮换拉索、舵位、瞭望与船板";
     }else if(getenv("OCEAN_PORTS")){
        state=sea->rig=4;weather=1;sea->shot=7;sea->throttle=1.25f;
        sea->yaw=-.18f;sea->wind=-.74f;sea->customWind=true;
        self.window.subtitle=@"舷炮收放 · W 海况 · G 炮型 · Z 全船";
     }else if(getenv("OCEAN_FLEET")){
        state=sea->rig=4;sea->count=4;sea->practice=true;sea->helm=true;
        sea->yaw=-.1f;sea->throttle=1.12f;
        self.window.subtitle=@"五船编队 · S 转向 · C 收拢或展开 · M 单船";
     }else if(getenv("OCEAN_DECK")){
        state=sea->rig=0;sea->shot=6;sea->yaw=-.12f;sea->throttle=.65f;
        self.window.subtitle=@"甲板值更 · Z 全船";
     }else if(getenv("OCEAN_HEAVY")){
        state=sea->rig=4;weather=1;sea->shot=5;sea->throttle=1.25f;
        sea->yaw=-.87f;sea->wind=-1.43f;sea->customWind=true;
        self.window.subtitle=@"重装迎浪 125% · Z 全船 · R 重播";
     }else if(getenv("OCEAN_BOW")){
        sea->shot=4;sea->throttle=1.25f;sea->yaw=-.41f;sea->wind=-.98f;sea->customWind=true;
        self.window.subtitle=@"船首卷浪 125% · L 慢航 · Z 全船";
     }else{
        sea->throttle=.25f;self.window.subtitle=@"慢航 25% · X 停船";
     }
   }
   if(getenv("CAPE_TEST")){
     int i=smokeStep++;
     if(i>=1260){[NSApp terminate:nil];return;}
     if(i && i%180==0){
       NSString* k=(@[@"",@"w",@"w",@"w",@".",@"C",@"C"])[i/180];
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:i>=900?NSEventModifierFlagShift:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:k charactersIgnoringModifiers:k isARepeat:NO keyCode:0]];
       if(sea->coast!=(i!=900)||weather!=min(3,i/180))abort();
     }
     if(getenv("OCEAN_CAPE") && sea->shot!=3)abort();
     if(getenv("OCEAN_CAPE") && i==37){
       for(NSString* label in @[@"J",@"Y",@"V",@"j",@"k",@"R",@"L",@"B",@"Z"]){
          [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:NSEventModifierFlagShift timestamp:0 windowNumber:self.window.windowNumber context:nil characters:label charactersIgnoringModifiers:label isARepeat:NO keyCode:0]];
          if(sea->shot!=3||sea->showLines)abort();
       }
       for(int expected : {2,1,0,3}){
          [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"z" charactersIgnoringModifiers:@"z" isARepeat:NO keyCode:0]];
          if(sea->shot!=expected)abort();
       }
       fprintf(stderr,"locked view test passed: nearest=3, range cycle=2/1/0/3\n");
     }
     int visible=(self.window.occlusionState&NSWindowOcclusionStateVisible)!=0;
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present %d %d %.8f\n",i,visible,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_EAST")){
     int i=smokeStep++;if(i>=1080){[NSApp terminate:nil];return;}
     if(i>0&&i%60==0){
       NSString* k=(@[@"",@"q",@"e",@"U",@"h",@"P",@"g",@"`",@"y",@"y",@"\t",@"\t",@"w",@"w",@"m",@"m",@"`",@"s"])[i/60];
       auto mods=([k isEqualToString:@"P"]||[k isEqualToString:@"U"])?NSEventModifierFlagShift:0;
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:mods timestamp:0 windowNumber:self.window.windowNumber context:nil characters:k charactersIgnoringModifiers:k isARepeat:NO keyCode:0]];
     }
     if(i==400 && (sea->p.liftStock<.95f||sea->p.batteries!=1||sea->p.ordnance!=4))abort();
     if(i==450 && (sea->caravel!=8||sea->activePlate()!=0||sea->p.liftStock!=0))abort();
     if(i==1010 && (sea->caravel!=7||sea->count!=4||sea->activePlate()!=1))abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present 29 %d %.7f\n",i,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_YARD28")){
     int i=smokeStep++; if(i>=1080){[NSApp terminate:nil];return;}
     if(i>0 && i%60==0){
        NSString* k=(@[@"",@"h",@"p",@"g",@"P",@"\r",@"y",@"y",@"\t",@"\t",@"w",@"w",@"m",@"m",@"s",@"\r",@"e",@"w"])[i/60];
        auto mods=[k isEqualToString:@"P"]?NSEventModifierFlagShift:0;
        [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:mods timestamp:0 windowNumber:self.window.windowNumber context:nil characters:k charactersIgnoringModifiers:k isARepeat:NO keyCode:0]];
     }
     if(i==275 && (sea->book().rooms.guns!=3||sea->p.ordnance!=4))abort();
     if(i==330 && (sea->caravel!=6||sea->activePlate()!=0||sea->activeEnds()!=0||sea->book().rooms.guns!=1))abort();
     if(i==986 && (sea->caravel!=5||sea->activePlate()!=1||sea->activeEnds()!=1||sea->count!=4))abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present 28 %d %.7f\n",i,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_TRIM")){
     int i=smokeStep++;if(i>=960){[NSApp terminate:nil];return;}
     if(i>0&&i%60==0){
       NSString* k=(@[@"",@"/",@"/",@"'",@";",@"\\",@"p",@"5",@"\t",@"9",@"9",@"7",@"m",@"m",@"e",@"s"])[i/60];
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:k charactersIgnoringModifiers:k isARepeat:NO keyCode:0]];
     }
     if(i==150 && sea->book().input.trade!=1)abort();
     if(i==900 && (sea->count!=4||sea->caravel!=2))abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present 27 %d %.7f\n",i,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_IBERO")){
     int i=smokeStep++;
     if(i>=960){[NSApp terminate:nil];return;}
     if(i && i%60==0){
       NSString *key=(@[@"",@"q",@"e",@"h",@"p",@"9",@"w",@"w",@"y",@"y",@"m",@"m",@"9",@"7",@"9",@"9"])[i/60];
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0]];
     }
     if(i==675 && (sea->caravel!=4||sea->count!=4))abort();
     if(i==930 && (sea->caravel!=4||sea->count!=4))abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present 9 %d %.7f\n",i,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_VOYAGE")){
     int i=smokeStep++;
     if(i>=1200){[NSApp terminate:nil];return;}
     if(i>0 && i%60==0){
       NSString *key=(@[@"",@"o",@".",@".",@",",@"o",@"w",@"w",@"w",@"w",@"w",@"m",@"m",@"7",@"6",@"5",@"0",@"0",@"s",@"w"])[i/60];
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0]];
       fprintf(stderr,"CHANGE %d key=%s hour=%.2f mode=%d count=%d hull=%d cycle=%.1f front=%d\n",i,key.UTF8String,sea->displayHour,weather,sea->count,sea->caravel,sea->dayLength,sea->frontDemo);
     }
     if(i==130 && fabsf(sea->displayHour-17.78f)>.01)abort();
     if(i==190 && fabsf(sea->displayHour-22.50f)>.01)abort();
     if(i==800 && (sea->count!=4 || sea->caravel!=2))abort();
     if(i==900 && sea->displayHour<19.42f)abort();
     if(i==980 && !sea->frontDemo)abort();
     if(i==1170 && weather!=0)abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present 1 %d %.7f\n",i,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_REEF")){
     int i=smokeStep++;
     if(i>=960){[NSApp terminate:nil];return;}
     if(i && i%60==0){
       NSString *key=(@[@"",@"q",@"e",@"x",@"e",@"w",@"w",@"=",@"=",@"-",@"-",@"w",@"m",@"m",@"7",@"t"])[i/60];
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0]];
       fprintf(stderr,"CONTROL %d %s order=%.2f weather=%d fleet=%d main=%.3f guard=%.3f\n",i,key.UTF8String,sea->throttle,weather,sea->count+1,sea->p.reef.x,sea->p.reef.z);
     }
     if(sea->throttle!=(i>=60&&i<120?.5f:i>=180&&i<240?0.f:1.f))abort();
     if(i==580 && (sea->p.reef.z<.98f || sea->p.reef.x>.46f))abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present 1 %d %.7f\n",i,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_LATINA")){
     if(smokeStep>=900){[NSApp terminate:nil];return;}
     int i=smokeStep++;
     if(i>0 && i%60==0){
       NSString *key=(@[@"",@"h",@"h",@"p",@"y",@"y",@"w",@"w",@"m",@"m",@"6",@"1",@"7",@"m",@"t"])[i/60];
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0]];
       fprintf(stderr,"CONTROL %d %s hull=%u armor=%d ends=%d fleet=%d\n",i,key.UTF8String,sea->caravel,sea->twinPlate,sea->twinEnds,sea->count+1);
     }
     if(sea->caravel!=(i<600||i>=720?2:i<660?1:0) || sea->count!=(i<480||i>=780?0:i<540?2:4)
        ||sea->showLines!=(i>=240&&i<300)||sea->twinPlate!=min(2,i/60)||sea->twinEnds!=int(i>=180))abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present 1 %d %.7f\n",i,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_LINES")){
     if(smokeStep>=900){[NSApp terminate:nil];return;}
     int i=smokeStep++;
     if(i>0 && i%180==0){
       NSString *key=(@[@"",@"5",@"y",@"6",@"y"])[i/180];
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0]];
     }
     if(sea->showLines!=(i<360||i>=720)||sea->caravel!=(i>=540))abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present 1 %d %.7f\n",i,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_PASS")){
     if(smokeStep>=600){[NSApp terminate:nil];return;}
     int i=smokeStep++;
     if(!sea->caravel||!sea->sweep||!sea->steady||sea->shot!=3)abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present 1 %d %.7f\n",i,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_WIND")){
     int i=smokeStep++;
     if(i>=1080){[NSApp terminate:nil];return;}
     if(i>0 && i%120==0){
       NSString *key=(@[@"",@"u",@"u",@"u",@"u",@"v",@"b",@"-",@"="])[i/120];
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0]];
       if(sea->currentMode!=((i<480)?i/120:0))abort();
       fprintf(stderr,"WEATHER key=%s mode=%d gain=%.3f wind=%.5f veer=%d\n",key.UTF8String,sea->currentMode,sea->windGain,sea->wind,sea->veer);
     }
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present 1 %d %.7f\n",i,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && (getenv("OCEAN_CARAVEL")||getenv("OCEAN_MIXED"))){
     int i=smokeStep++;
     if(i>=1080){[NSApp terminate:nil];return;}
     if(getenv("OCEAN_CARAVEL")){
       if(i && i%120==0){
          NSString *key=(@[@"",@"n",@"5",@"1",@"6",@"n",@"n",@"n",@"s"])[i/120];
          [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0]];
          fprintf(stderr,"switch %d hull=%d rig=%d identity=%d\n",i,sea->caravel,sea->rig,sea->identity);
       }
       if(sea->caravel!=(i<240||i>=480)||sea->identity!=(int[]){1,2,2,2,2,3,0,1,1}[i/120])abort();
     }else if(sea->count!=4||!sea->mixed)abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){fprintf(stderr,"present 6 %d %.7f\n",i,obj.presentedTime);}];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_STORM")){
     if(smokeStep>=900){[NSApp terminate:nil];return;}
     if(getenv("OCEAN_BREAKER") && (smokeStep==180 || smokeStep==360)){
        [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"8" charactersIgnoringModifiers:@"8" isARepeat:NO keyCode:0]];
     }
     if(sea->shot!=(getenv("OCEAN_BREAKER")&&(smokeStep<180||smokeStep>=360)?15:3)||weather!=2||sea->rig!=4)abort();
     int index=smokeStep++;
     [d addPresentedHandler:^(id<MTLDrawable> obj){
       fprintf(stderr,"present 3 %d %.7f\n",index,obj.presentedTime);
     }];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_GALLERY")){
     if(smokeStep>=900){[NSApp terminate:nil];return;}
     if(smokeStep%180==0){
       NSString* k=[NSString stringWithFormat:@"%d",1+smokeStep/180];
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:k charactersIgnoringModifiers:k isARepeat:NO keyCode:0]];
     }
     int index=smokeStep++,which=sea->rig;
     if(which!=index/180 || sea->shot!=3)abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){
       fprintf(stderr,"present %d %d %.7f\n",which+1,index,obj.presentedTime);
     }];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_CRUISE")){
     if(smokeStep>=1080){[NSApp terminate:nil];return;}
     if(smokeStep==300||smokeStep==420||smokeStep==540||smokeStep==660||smokeStep==780){
       NSString *key=smokeStep==780?@"s":@"z";
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0]];
     }
     int index=smokeStep++,shot=sea->shot;
     if(shot!=(index<300?3:index<420?2:index<540?1:index<660?0:3))abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){
       fprintf(stderr,"present %d %d %.7f\n",shot,index,obj.presentedTime);
     }];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_WATCH")){
     if(smokeStep>=1080){[NSApp terminate:nil];return;}
     if(smokeStep==840||smokeStep==960){
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"j" charactersIgnoringModifiers:@"j" isARepeat:NO keyCode:0]];
     }
     int index=smokeStep++,shot=sea->shot;
     if(shot!=(index<840?12:index<960?13:14))abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){
       fprintf(stderr,"present %d %d %.7f\n",shot,index,obj.presentedTime);
     }];
   }else if(getenv("OCEAN_SMOKE") && (getenv("OCEAN_HANDS")||getenv("OCEAN_WOOD"))){
     if(smokeStep>=720){[NSApp terminate:nil];return;}
     if(smokeStep==180||smokeStep==360||smokeStep==540){
       NSString *key=getenv("OCEAN_WOOD")?(smokeStep==360?@"1":@"5"):@"k";
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0]];
     }
     int index=smokeStep++,shot=sea->shot;
     if(!getenv("OCEAN_WOOD")&&shot!=8+index/180)abort();
     if(getenv("OCEAN_WOOD")&&(shot!=11||state!=(index/180%2?4:0)))abort();
     [d addPresentedHandler:^(id<MTLDrawable> obj){
       fprintf(stderr,"present %d %d %.7f\n",shot,index,obj.presentedTime);
     }];
   }else if(getenv("OCEAN_SMOKE") && (getenv("OCEAN_FLEET")||getenv("OCEAN_PORTS")||getenv("OCEAN_DECK"))){
     bool fleet=getenv("OCEAN_FLEET")!=nullptr;
     if(fleet && (sea->count!=4||state!=4))abort();
     if(getenv("OCEAN_DECK")&&sea->shot!=6)abort();
     if(getenv("OCEAN_PORTS")&&sea->shot!=7)abort();
     if(smokeStep>=(fleet?900:360)){[NSApp terminate:nil];return;}
     int index=smokeStep++;
     if(fleet && index==0)sea->helm=true;
     [d addPresentedHandler:^(id<MTLDrawable> obj){
       fprintf(stderr,"present 5 %d %.7f\n",index,obj.presentedTime);
     }];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_HEAVY")){
     if(smokeStep%10==0)fprintf(stderr,"DRIVE %.4f %.5f %.5f %.5f %u\n",time,sea->p.speed,sea->resistance,sea->p.flex.x,sea->misses);
     if(sea->shot!=5||sea->rig!=4||weather!=1||sea->throttle!=1.25f)abort();
     if(smokeStep>=720){[NSApp terminate:nil];return;}
     int index=smokeStep++;
     [d addPresentedHandler:^(id<MTLDrawable> obj){
       fprintf(stderr,"present 5 %d %.7f\n",index,obj.presentedTime);
     }];
   }else if(getenv("OCEAN_SMOKE") && getenv("OCEAN_BOW")){
     if(sea->shot!=4 || sea->throttle!=1.25f)abort();
     if(smokeStep>=360){[NSApp terminate:nil];return;}
     int index=smokeStep++;
     [d addPresentedHandler:^(id<MTLDrawable> obj){
       fprintf(stderr,"present 1 %d %.7f\n",index,obj.presentedTime);
     }];
   }else if(getenv("OCEAN_SMOKE")){
     if(smokeStep%180==0){
       if(smokeStep>=900){[NSApp terminate:nil];return;}
       NSString* title=[NSString stringWithFormat:@"%d",smokeStep/180+1];
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:title charactersIgnoringModifiers:title isARepeat:NO keyCode:0]];
       if(state!=smokeStep/180){fprintf(stderr,"scene switch failed\n");exit(3);}
     }
     int phase=smokeStep%180;
     if(phase==24||phase==48||phase==72||phase==96||phase==120||phase==144){
       NSString* key=(state==0?@"g":state==1?@"z":state==2?@"p":state==3?@"h":@"w");
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0]];
       fprintf(stderr,"INPUT %d %s gun=%d shot=%d banks=%d plating=%d weather=%d\n",state+1,key.UTF8String,sea->gunOverride,sea->shot,sea->banksOverride,sea->armorOverride,weather);
     }
     if(state==0 && (phase==171||phase==175)){
       NSString* key=phase==171?@"x":@"l";
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0]];
       if(sea->throttle!=(phase==171?0.f:.25f))abort();
       fprintf(stderr,"SLOW %s %.2f\n",key.UTF8String,sea->throttle);
     }
     if(phase==3&&state==0)sea->runup=true; if(phase==170&&state==0)sea->runup=false;
     if(phase==48 && state==1)sea->veer=true;
     if(phase==144 && state==1)sea->veer=false;
     if(phase==33 || phase==103){
       unsigned short kc=state==0?123:state==1?124:state==2?(phase==33?125:126):0;
       NSString* ch=state==3?@"s":state==4?@"a":@" ";
       [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:(kc?@"":ch) charactersIgnoringModifiers:(kc?@"":ch) isARepeat:NO keyCode:kc]];
       fprintf(stderr,"HELM %d heading=%.3f throttle=%.2f course=%d turntable=%d\n",state,sea->yaw,sea->throttle,sea->helm,sea->spin);
     }
     int shot=smokeStep++,scene=state+1;
     [d addPresentedHandler:^(id<MTLDrawable> obj){
       fprintf(stderr,"present %d %d %.7f\n",scene,shot,obj.presentedTime);
     }];
   }
   double now=CACurrentMediaTime();
   float dt=last?min(.06,now-last):1./60;
   last=now;
   if(!frame){
     for(int i=0;i<45;i++)sea->draw(weather,(i-45)/15.f,1.f/15,frame++,d.texture,nil,nil,true);
     last=CACurrentMediaTime();
   }
   if(!frozen)time+=dt;
   sea->draw(weather,time,frozen?0.f:dt,frame++,d.texture,nil,d);
   if(sea->showLoad && frame%6==0){
     const auto& s=sea->book();auto crew=s.crew;
     auto &spec=shipPlan[sea->caravel];
     self.window.subtitle=[NSString stringWithFormat:@"%02d  船长 %.1fm   静吃水 %.2fm   纵倾 %+.2f°   货仓 %d · %.0f%%   粮水 %.0f%%   炮 %d   水兵室 %d   水手 %d / 需 %d / 限 %d   值班 %d%@",
      spec.code,35*spec.metres,spec.metres*(s.sink-spec.keel),atan(s.trim)*57.29578,s.rooms.holds,s.input.trade*100,s.input.water*100,s.rooms.guns,s.rooms.quarters,crew.current,crew.required,crew.capacity,crew.onDeck,crew.current<crew.required?@" · 缺员":@""];
   }else if(sea->displayWind && frame%12==0){
     auto wind=sea->p.windSea;
     float leeway=simd_dot(Sea::bearing(sea->heading),sea->current);
     NSString* stream=simd_length(sea->current)<.01?@"无流":leeway>1.4?@"顺流":leeway< -1.4?@"逆流":@"横流";
     int minutes=int(sea->displayHour*60.f+.5f)%1440;
     self.window.subtitle=[NSString stringWithFormat:@"%02d:%02d · %@ · 指令 %.0f%% · 主帆 %.0f%% · %@ · 真风 %.1f · 视风 %.1f · 对水 %.1f · 对地 %.1f · 流 %+.1f",minutes/60,minutes%60,stream,sea->throttle*100,sea->p.reef.x*100,sea->p.reef.z>.5f?@"抓稳":@"值班",
       hypotf(wind.x,wind.y),sea->p.flow.z*22,sea->p.speed,simd_length(sea->groundVelocity),leeway];
   }

  }
}
@end
int live(){
 [NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
 auto screen=NSScreen.mainScreen.visibleFrame;
 double w=floor(min(1440.,min(.9*screen.size.width,screen.size.height*1.51))/16)*16;
 NSRect bounds=NSMakeRect(0,0,w,w*9/16);
 auto win=[[NSWindow alloc]initWithContentRect:bounds styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
 win.title=@"远洋 XXIII · 沿岸航行   ⇧G 海图   ⇧C 海岸   Z 整船视距   8 迎浪   ← → 转向   ↑ ↓ 航速   W 天气   O 昼夜   空格暂停   F 全屏";
 win.releasedWhenClosed=NO;
 auto view=[[OceanView alloc] initWithFrame:bounds device:MTLCreateSystemDefaultDevice()];
 view.colorPixelFormat=MTLPixelFormatBGRA8Unorm;view.preferredFramesPerSecond=60;
 view.autoResizeDrawable=NO;view.drawableSize=getenv("ECO")?CGSizeMake(2560,1440):CGSizeMake(3840,2160);
 CAMetalLayer *layer=(CAMetalLayer*)view.layer;
 layer.contentsGravity=kCAGravityResizeAspect;layer.backgroundColor=NSColor.blackColor.CGColor;
 view.delegate=view; win.delegate=view;win.contentView=view;win.contentAspectRatio=NSMakeSize(16,9);
 [win center];[win makeFirstResponder:view];[win makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];[NSApp run];return 0;
}
