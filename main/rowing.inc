// Row clocks persist across changes of sail order. Distance and speed share
// the 35-unit hull coordinate system. These gains tune play, not sea trials.
static int rowCount(unsigned h){return h==17?10:h==16?12:h==15?10:h==14||h==11?8:h>=12?16:12;}
NSString* rowTitle()const{
 return caravel>=14?(@[@"帆橹协同",@"落帆摇橹",@"收橹扬帆"])[rowMode]:(@[@"桨帆协同",@"收帆划桨",@"停桨用帆"])[rowMode];
}
NSString* galleyTitle()const{
 if(caravel==17)return @"32 末次船 · J 帆橹模式 · K 近观 · S 转向 · M 混编";
 if(caravel==16)return @"33 铁甲船 · J 帆橹模式 · K 近观 · S 转向 · M 混编";
 if(caravel==15)return @"31 安宅船 · J 帆橹模式 · K 近观 · S 转向 · M 混编";
 if(caravel==14)return @"30 关船 · J 帆橹模式 · K 近观 · S 转向 · M 混编";
 return [NSString stringWithFormat:@"%@ · Shift 8 换船 · J 桨帆模式 · K 桨阵 · S 转向 · M 混编",caravel==13?@"23 巨型加莱赛":caravel==11?@"20 小型加莱":caravel==12?@"22 大型加莱":@"21 加莱"];
}
int rowMode=getenv("ROW_MODE")?clamp(atoi(getenv("ROW_MODE")),0,2):0;
bool rackDrill=getenv("RACK_DRILL")!=nullptr;
bool rowDrill=getenv("ROW_DRILL")!=nullptr;
struct BankState {
 // Each ship keeps its own reversible rack travel. Idle sweeps float clear
 // while waiting for an order; powered sailing locks them against the rail.
 bool securing=false;
 float rack=0,qualify=0;
 float phase=0,effort=0,frequency=0,fatigue=0,port=0,starboard=0;
};
BankState banks[crowd97];
simd_float4 bladeLoad[crowd97]{};
int rigMode(float t)const{
 if(rackDrill)return (t<3 || (t>=4.7f&&t<6.5f) || (t>=12.5f&&t<13.6f) || t>=16)?1:2;
 return rowDrill?(t<7?1:t<14?0:t<19?2:1):rowMode;
}
float galleyCanvas(float demand,float acrossWind,float windRatio,float t){
 if(rigMode(t)==1)return 0;
 // A headwind can exhaust a rower, but cannot inflate an unloaded sail.
 return demand*SailPlan::ease((acrossWind+.74f)/.49f)*SailPlan::ease(windRatio/.29f);
}
float strokePower(Params &v,int index,float demand,float speed,float loaded,float helm,float dt,float t){
 const unsigned sweep=sweepHull(v);auto &state=banks[index];
 auto crew=watch100[index]; // in a fight the benches are kept filled
 int size=rowCount(sweep);
 int pairs=min({size,(crew.current-crew.onDeck)/(sweep==13||sweep>=16?4:2),int(float(size)*crew.current/max(1,crew.required)+.5f)});
 if(!v.frame){
    state={};state.phase=.187f*index;
    bladeLoad[index]=0;
 }
 float idle=SailPlan::ease((speed-(sweep==17?3.57f:sweep==16?3.46f:sweep==15?3.68f:sweep==14?3.95f:sweep==13?3.48f:4.1f))/2.25f);
 float throttle=clamp(demand,0.f,1.f);
 float scale=rigMode(t)==1?1.f:1.f-.92f*SailPlan::ease(loaded/.73f);
 float command=throttle*scale*(1.f-idle)*(1.f-.52f*SailPlan::ease((v.rough-.72f)/.28f));
 if(!pairs||rigMode(t)==2||spin||inspect||showLines)command=0;
 // Hysteresis prevents the rack from cycling in every gust. Take the
 // weight off the handles before latching. Reverse from the current angle.
 int mode=rigMode(t);
 bool cruising=speed>6.55f && v.reef.x>.35f && loaded>.08f;
 state.qualify=cruising?state.qualify+dt:0.f;
 if(mode==2||showLines||!pairs)state.securing=true;
 else if(mode==1)state.securing=false;
 else if(state.qualify>.40f || (!v.frame&&cruising))state.securing=true;
 else if(demand>.01f && (speed<5.60f||v.reef.x<.17f))state.securing=false;
 if(!v.frame && state.securing)state.rack=1;
 if(state.securing){
    command=0;
    if(state.effort<.007f)state.rack=min(1.f,state.rack+dt/(sweep==17?3.22f:sweep==16?3.48f:sweep==15?2.90f:sweep==14?2.22f:sweep==13?3.28f:sweep==11?1.93f:sweep==12?2.82f:2.35f));
 }else state.rack=max(0.f,state.rack-dt/(sweep==17?2.75f:sweep==16?3.05f:sweep==15?2.55f:sweep==14?1.91f:sweep==13?2.88f:sweep==11?1.66f:sweep==12?2.48f:2.08f));
 if(state.rack>0)command=0;
 state.effort=approach(state.effort,command,dt,command>state.effort?(sweep==17?.8f:sweep==16?.93f:sweep==15?.71f:sweep==14?.46f:sweep==13?.84f:sweep==11?.42f:sweep==12?.66f:.51f):.26f);
 if(state.rack>0 || (state.effort<.002f&&command==0))state.effort=0;
 float work=state.effort;
 state.fatigue=clamp(state.fatigue+dt*(work*work*.011f-(1.f-work)*.016f),0.f,1.f);
 state.frequency=(.31f+.302f*sqrtf(work)+.17f*max(0.f,demand-1.f))*(1.f-.26f*state.fatigue)*SailPlan::ease(work/.12f);
 if(sweep==17)state.frequency=(.245f+.195f*sqrtf(work)+.076f*max(0.f,demand-1.f))*(1.f-.22f*state.fatigue)*SailPlan::ease(work/.12f);
 else if(sweep==16)state.frequency=(.237f+.178f*sqrtf(work)+.069f*max(0.f,demand-1.f))*(1.f-.22f*state.fatigue)*SailPlan::ease(work/.12f);
 else if(sweep==15)state.frequency=(.256f+.208f*sqrtf(work)+.083f*max(0.f,demand-1.f))*(1.f-.22f*state.fatigue)*SailPlan::ease(work/.12f);
 else if(sweep==14)state.frequency=(.30f+.225f*sqrtf(work)+.098f*max(0.f,demand-1.f))*(1.f-.22f*state.fatigue)*SailPlan::ease(work/.12f);
 else state.frequency*=sweep==13?.723f:sweep==11?1.175f:sweep==12?.843f:1.f;
 state.phase+=dt*state.frequency;
 if(state.phase>=128)state.phase-=128;
 v.rowing={state.phase,work,state.frequency,state.fatigue};
 // A positive yaw order swings the bow towards +Z: port pulls harder.
 float differential=clamp(helm*1.26f,-1.f,1.f);
 v.banks={work*(1.f+.72f*min(0.f,differential)),work*(1.f-.72f*max(0.f,differential)),float(pairs),state.rack+(index?2.f:0.f)};
 auto sampled=bladeLoad[index];
 state.port=approach(state.port,sampled.x,dt,.38f);
 state.starboard=approach(state.starboard,sampled.y,dt,.38f);
 float impulse=.5f*(state.port+state.starboard);
 // Accumulate catches into the hull's momentum. At a dead stop unladen
 // handles do no work, and a blade moving slower than the hull loses drive.
 return pairs&&work>0?clamp(impulse*(.5f+.5f*state.frequency/(sweep==17?.44f:sweep==16?.415f:sweep==15?.464f:sweep==14?.525f:sweep==13?.442f:sweep==11?.717f:sweep==12?.514f:.61f)),0.f,1.35f):0.f;
}
CS strokePS, oarWake, oarPower;
PS flecks,bench,benchMirror,benchShadow;
Buf rowers;
void rowStep(id<MTLComputeCommandEncoder> e,Buf poseBuf,Buf rowBuf,int slot){
 const Params &own=slot?escorts[slot-1].view:p;Params v=own;asBase(v);[e setBytes:&v length:sizeof(v) atIndex:0];      // 摆桨是底船那份
 [e setComputePipelineState:strokePS];[e setBuffer:poseBuf offset:0 atIndex:1];
 [e setBuffer:rowBuf offset:0 atIndex:2];[e setTexture:dis atIndex:0];
 // The surface of the step before; this step's is not solved yet.
 [e setTexture:seen86 atIndex:1];
 [e dispatchThreads:MTLSizeMake(2*rowCount(sweepHull(slot?escorts[slot-1].view:p)),1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
 [e setBytes:&own length:sizeof(own) atIndex:0];[e setComputePipelineState:oarPower];[e setBytes:&slot length:sizeof(int) atIndex:5];
 [e dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];
}
// 别的桨船一起划：摆船身、摆桨、量力三步，只在步与步之间等，不一条条排队。以前一条桨船让显卡空等三回，别家两支船队八成的账在这儿。
// 离得远的（一个船身单位不到三个像素）桨隔三张摆一回，收着桨的隔十二张；船身照样张张摆，桨是跟着船身走的。
// 后头那几条受的力没人读：写到备用的那块，loadSamples 只有二十格，写进去会出界
int rowGap104(int j)const{const auto &v=escorts[j].view;return duel||v.frame<3||j<mates97&&px126(v)>=3?1:v.banks.w>=2.999f&&v.rowing.y<=0?12:3;}
bool rowed104()const{EACH104(j)if(rows(j+1))return true;return false;}
void rowEscorts104(id<MTLComputeCommandEncoder> e){
 if(stern104()>mates97&&!spareLoad97)spareLoad97=[dev newBufferWithLength:32*16 options:MTLResourceStorageModePrivate];
 const auto each=[&](auto step){EACH104(j)if(rows(j+1)){auto &w=escorts[j];const int gap=rowGap104(j);[e setBuffer:j<mates97?load104:spareLoad97 offset:0 atIndex:6];step(w,j,gap,(pics120+j)%gap!=0);}[e memoryBarrierWithScope:MTLBarrierScopeBuffers];};
 [e setTexture:dis atIndex:0];[e setTexture:seen86 atIndex:6];[e setTexture:seen86 atIndex:1];
 each([&](Escort &w,int,int,bool){
   [e setBytes:&w.view length:sizeof(Params) atIndex:0];[e setComputePipelineState:ownShell(int(fameOf(w.view)))?ownRun(escortPS,@"escortPose"):escortPS];[e setBuffer:w.body offset:0 atIndex:1];
   [e dispatchThreads:MTLSizeMake(32,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];});
 each([&](Escort &w,int,int gap,bool rest){if(rest)return;
   Params v=w.view;v.dt*=gap;v.move*=float(gap);asBase(v);[e setBytes:&v length:sizeof(v) atIndex:0];[e setComputePipelineState:strokePS];[e setBuffer:w.body offset:0 atIndex:1];[e setBuffer:w.rowers offset:0 atIndex:2];
   [e dispatchThreads:MTLSizeMake(2*rowCount(sweepHull(v)),1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];});
 each([&](Escort &w,int j,int,bool){if(j>=mates97)return;      // 张张量：收据是几格轮着用的，隔着写有的格会一直是旧数
   const int slot=j+1;[e setBytes:&w.view length:sizeof(Params) atIndex:0];[e setComputePipelineState:oarPower];[e setBytes:&slot length:sizeof(int) atIndex:5];[e setBuffer:w.rowers offset:0 atIndex:2];
   [e dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];});
}
// Every blade that bites or lifts whitens the water it leaves, in the froth
// the hulls share. The next step of the water carries it on.
void rowTrails(id<MTLComputeCommandEncoder> e){
 bool any=false;
 for(int j=0;j<=count;j++){
   const Params &v=j?escorts[j-1].view:p;
   if(!sweepHull(v)||v.banks.w>=(j?2.22f:.22f)||v.banks.z<1.f||!live86)continue;
   if(!any){[e setComputePipelineState:oarWake];[e setBytes:surf86 length:sizeof(Surf86) atIndex:3];[e setTexture:froth86[turn86] atIndex:0];}
   any=true;
   [e setBytes:&v length:sizeof(Params) atIndex:0];[e setBuffer:j?escorts[j-1].body:motion offset:0 atIndex:1];[e setBuffer:j?escorts[j-1].rowers:rowers offset:0 atIndex:2];
   [e dispatchThreads:MTLSizeMake(128,128,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
 }
 if(any){[e setBytes:&p length:sizeof(p) atIndex:0];[e setBuffer:marks offset:0 atIndex:3];}
}
