#include "beast.inc"
// Relative stations in a smoothed turning formation. Escort displacement
// is measured from the last world position, not the moving camera.
struct Escort {
 Params view{};
 SailPlan watch;
 Buf rowers=nil,palette=nil,cloth=nil,body=nil,paint=nil;
 Tex depthMap=nil,clothDepth=nil,solidDepth=nil;
 simd_float2 at{},station{},velocity{};
 float yaw=0,headway=0,drift=0,turn=0,sail=1;
 float signal=0,tangent=0;
 int outfit=0;
};
Escort escorts[crowd97-1];Buf poses97;
float size97[crowd97-1]{};                                    // 每条僚船多大，按旗舰算
unsigned hullAt97(int j)const{
#ifdef VOYAGE97
 if(j>=mates97)return unsigned(Chart::slot[roll97[j]]);
#endif
 return (p.escortHulls>>(6*j))&63u;
}      // 第 j 条僚船是哪一型；画面参数里只装得下前九条
void shadowRoom(Escort &e){const int w=old_phone()||(&e-escorts>=mates97&&&e-escorts<trail97)?192:384;e.depthMap=make(2*w,2*w,MTLPixelFormatDepth16Unorm);e.clothDepth=makeLayer(w,MTLPixelFormatRGBA16Float);e.solidDepth=makeLayer(w,MTLPixelFormatR16Float);}      // 老手机的投影图边长减半
int count=0,priorCount=0;
unsigned fleetFrame=0;
float course=0,formationChange=0;
float leeStation68=0;
bool closeRanks=false,practice=false;
// On a voyage another fleet may follow the company in `escorts`: the last
// `strangers97` seats, which keep no station on the flagship. `joined97` marks
// seats just taken; of the strangers the last `friendly104` are on our side.
// Everyone else sails on without a cut. See company97.inc.
int strangers97=0,friendly104=0,passing104=0;unsigned joined97=0;      // passing104：主队之外附近还有一两支，排在最后，见 party104.inc
int tows104=0;                                          // 拖着的船，坐在 trail97 往后
int bow104()const{return count||!tows104?0:trail97;}
int stern104()const{return tows104?trail97+tows104:count;}
int hop104(int j)const{return ++j==count&&tows104?int(trail97):j;}
bool towed104(int j)const{return j>=trail97;}
// 手机、安卓上拖着的船能省都省（作者 要看得见她，整机又得压在 3 瓦里头）：不带弹孔——带伤的船走海战那套细船模、重着色，近六成的账在这儿；
// 船模照别家船的门槛换粗，多近都用短着色；影子和水迹六张算一回；不画倒影，不推浪不起沫，前头那条的尾流本来就裹着她。TOW_LIGHT=0 或 1 在电脑上看另一种
#if TARGET_OS_IPHONE || defined(__ANDROID__)
static constexpr bool Light104=true;
#else
static constexpr bool Light104=false;
#endif
static bool light104(){static const char *v=getenv("TOW_LIGHT");static const bool on=v?atoi(v)!=0:Light104;return on;}
bool spared104(int j)const{return towed104(j)&&light104();}
// 水面、着色器只认九格：先是前头那几条，空着的给拖着的船，水才贴着她起沫。slot104：第 j 条占哪一格，-1 没占上；wet104 倒过来
int wets104()const{return min(count+(light104()?0:tows104),int(mates97));}
int wet104(int slot)const{return slot<count?slot:trail97+slot-count;}
int slot104(int j)const{const int s=towed104(j)?count+j-trail97:j;return s<mates97&&!spared104(j)?s:-1;}
bool far104(int j)const{return j>=mates97&&!towed104(j);}               // 后头那些远处的船
int mine97()const{return count-strangers97-passing104;}
int end97()const{return count-passing104;}
int foes104()const{return strangers97-friendly104;}
bool wheelActive=false;
// If a weaker ship falls well astern, ease the flagship gradually. No
// acceleration bonus is applied to escorts that have lost their drive.
float convoyScale=1.f;
float convoyPace(unsigned frame,float dt){
 if(!frame||priorCount!=count||!fleetFrame){wait47=lag47=0;return convoyScale=1.f;}
 float aftError=0;
 auto forward=bearing(course);
 float straggler=0;
 for(int j=0;j<mine97();j++){
   auto& ship=escorts[j];
   float lag=(simd_length(track-ship.at)-simd_length(ship.station))*unit(p.hull,fameOf(p));
   straggler=max(straggler,lag);
   float behind=simd_dot(track+ship.station-ship.at,forward)*unit(p.hull,fameOf(p));
   float deficit=simd_dot(groundVelocity-current-ship.velocity,forward)*unit(p.hull,fameOf(p));
   aftError=max(aftError,behind+.85f*max(0.f,deficit));
 }
 lag47=aftError;
 // Decouple normal storm spacing from loss of contact. While the formation
 // opens, measure the deficit against the changing station, not its old one.
 float attention=room47*SailPlan::ease((lag47-2.6f)/13.f);
 wait47=approach(wait47,attention,dt,attention>wait47?.56f:2.6f);
 float ease=max(SailPlan::ease((straggler-8.f)/19.f),.71f*wait47);
 convoyScale=approach(convoyScale,1.f-.71f*ease,dt,ease>1.f-convoyScale?.42f:1.18f);
 return convoyScale;
}
void formation(float t,float dt,unsigned frame){
 const float war=dt*(duel?hurry112:1);             // 走船、转舵用战钟，帆布、桨、浪用自然秒
 if(!count&&!tows104){priorCount=0;return;}
 if(!frame||(priorCount!=count&&!(joined97&&priorCount))){fleetFrame=0;course=p.yaw;formationChange=0;wheelActive=false;}
 // Retain turning intervals after the helm is eased. The wake crossing
 // exercise has its own closing manoeuvre and must keep its original lane.
 if(!practice && !spin && !inspect && trimming46())wheelActive=true;
 priorCount=count;
 float rotation=clamp(remainderf(p.yaw-course,6.2831853f)*.97f,-.116f,.116f);
 course+=rotation*dt*clamp(p.speed/8.f,0.f,1.f);
 float turn=min(1.f,p.speed/5.f);
 float u=practice?.5f-.5f*cosf(.41f*max(0.f,t)):float(closeRanks);
 // Postpone deliberate wake crossing while boarding water.
 u*=1.f-SailPlan::ease(room47*1.55f);
 formationChange+=clamp(u-formationChange,-.23f*dt*turn,.23f*dt*turn);
 // In the lee of a ship of the line a light rear watch can take the
 // inner quarter in long swells. Move the station at walking pace on
 // weather or helm changes. Preserve the crossing exercise and battle.
 bool lee=count==4 && !duel && !practice && !wheelActive && !spin && !showLines && !inspect &&
          !flat && !frontDemo && !closeRanks && Muster::catalogue[p.hull]==15 &&
          Muster::catalogue[(p.escortHulls>>12)&63u]==14;
 float inner=lee?spectrumMix.y:0.f;
 if(!fleetFrame)leeStation68=inner;
 else leeStation68+=clamp(inner-leeStation68,-.092f*dt*turn,.092f*dt*turn);
 simd_float2 f={cosf(course),sinf(course)},r={-f.y,f.x};
 EACH104(j){
   auto& ship=escorts[j];
   const unsigned fleetFrame=joined97>>j&1?0:this->fleetFrame;
   const bool hulk=towed104(j),stranger=!hulk&&j>=mine97();      // hulk：俘来拖着的，帆收着、没有人
   if(!ship.body){
     ship.palette=[dev newBufferWithLength:crew.length options:MTLResourceStorageModePrivate];
     ship.body=[dev newBufferWithLength:384 options:MTLResourceStorageModePrivate];
     ship.cloth=[dev newBufferWithLength:fabric.length options:MTLResourceStorageModePrivate];
     ship.paint=[dev newBufferWithLength:marks.length options:MTLResourceStorageModePrivate];
     shadowRoom(ship);
   }
   int id=duel?1:(int[]){1,2,3,0}[j&3];
   ship.outfit=id;
   unsigned slot=hullAt97(j);
   if((Chart::oared(slot)||SHELL[fameAt(j+1)].oars)&&!ship.rowers)ship.rowers=[dev newBufferWithLength:rowers.length options:MTLResourceStorageModePrivate];
   float ratio=unit(slot,fameAt(j+1))/unit(p.hull,fameOf(p));
   float astern=(float[]){27.f,24.f,68.f,68.f}[j%4];
   float beamOffset=(float[]){-37.f,38.f,-36.f,34.f}[j%4];
   // A frigate following a ship of the line needs sea room to check way.
   if(wheelActive && j>=2 && j<mates97){
      unsigned ahead=(p.escortHulls>>(6*(j-2)))&63u;
      astern=max(astern,27.f+20.f*(unit(ahead)+unit(slot))+11.f);
   }
   // Close the aft diagonal by five units during a drill so the
   // trailing ship passes through the still-aerated wake under leeway.
   if(j==2){beamOffset+=40.f*formationChange;astern-=5.f*formationChange;}
   if(j==3)beamOffset+=6.f*formationChange;
   auto& local67=watch67[j+1];
   float room=room47;
   // Open the lee gap by changing the target, never the ship's position.
   // Wait for the local rise. The collision guard keeps the final say.
   float recovery67=fleetFrame && !duel && !practice ? local67.room : 0.f;
   astern+=recovery67*(j<2?2.4f:3.65f);
   beamOffset+=(j%2?1.f:-1.f)*recovery67*(j<2?1.25f:1.95f);
   float sideSign=j%2?1.f:-1.f;
   float scatter=1.f+.13f*clamp(simd_dot(r,simd_float2{p.windSea.x,p.windSea.y})/24.f,-1.f,1.f)*sideSign;
   beamOffset+=sideSign*room*scatter*(j<2?11.5f:17.5f);
   astern+=room*(j<2?6.f:21.f);
   if(j==2 && leeStation68>0.f){
      float shelter=SailPlan::ease((watch67[0].room-.38f)/.46f);
      float lee=leeStation68*(1.f-formationChange);
      beamOffset+=lee*(-18.f+3.8f*shelter-beamOffset);
      if(!wheelActive)astern-=lee*(4.f+1.4f*shelter);
   }
   simd_float2 offset=(r*beamOffset-f*astern)*(1.f/unit(p.hull,fameOf(p)));
   if(duel)offset=chaseG?(getenv("CHASE_SWAP")?-f*56.f+r*.91f:f*73.f+r*2.7f):place97(j+1,f,r);
   int escortArmor=plateFor(slot,j+1,id);
   auto traits=handling(slot,escortArmor,slot?0:cargo[id]);
   auto& previousLoad=books[j+1][slot];
   float priorBurden=fleetFrame?previousLoad.target.mass/plane[slot][24].mass:1.f;
   auto style=profile47(slot,previousLoad.input.trade,priorBurden);
   fitProfile47(traits,style,weatherRisk47);
   simd_float2 leadVel=(groundVelocity-current)/(duel?hurry112:1);
   if(!fleetFrame){
     ship.station=offset;
     ship.at=track+offset;
     ship.velocity=leadVel;
     ship.yaw=p.yaw;
     if(const float *at=duel&&!met97&&!j&&count==1?spot97():nullptr){ship.yaw=p.yaw+at[2]*.01745329f;ship.velocity=bearing(ship.yaw)*simd_length(leadVel);}
     if(duel&&met97){ship.yaw=p.yaw+berths97[j+1].turn;ship.velocity=bearing(ship.yaw)*simd_length(leadVel);}
     ship.signal=ship.tangent=ship.yaw;
     ship.headway=p.speed;
     ship.drift=leewaySpeed;
     ship.turn=0;ship.sail=1;
#ifdef VOYAGE97
     if(!duel)enter97(j,stranger);
#endif
   }
#ifdef VOYAGE97
   if(stranger)offset=ship.at-(track-p.move);
#endif
   // The station is a pilot's target in water coordinates. It can move
   // sideways during a turn, but the hull can only get there by steering.
   float response=(float[]){4.15f,2.85f,3.1f,3.47f}[duel?0:j&3];
   auto berth=(offset-ship.station)*(.95f/traits.inertia);
   ship.station+=berth*dt;
   auto error=(track-p.move-ship.at)+ship.station;
   auto chase=leadVel+turn*(berth*.85f+error*.55f);
   float through=simd_length(leadVel);
   auto a=bearing(ship.yaw),b=across(a);
   if(j==2 && leeStation68>0.f && !wheelActive){
      // Ignore small lateral station changes while crossing a wake.
      // Damping uses speed across the leader's course, not yaw error.
      float side=simd_dot(.37f*berth+.32f*error+.33f*(ship.velocity-leadVel),r);
      chase-=r*(side*turn*leeStation68*(1.f-formationChange));
   }
   if(wheelActive){
     // Relay the course down the column by distance sailed. Two stages
     // keep the rear rank on the old heading while the van falls in.
     float responseDistance=astern/(j<2?5.4f/traits.inertia:2.45f);
     // A light escort can put the helm over quickly once a clear turn
     // develops ahead. Keep the lag at the start and ease off on recovery.
     float develop=SailPlan::ease((fabsf(remainderf(p.yaw-ship.tangent,6.2831853f))-.19f)/.19f);
     float agility=SailPlan::ease((traits.helm-.295f)/.095f);
     float relay=1.f+develop*agility*(j<2?.36f:.22f);
     float step=1.f-expf(-through*dt*unit(p.hull,fameOf(p))*relay/responseDistance);
     ship.signal+=step*remainderf(p.yaw-ship.signal,6.2831853f);
     float bend=step*remainderf(ship.signal-ship.tangent,6.2831853f);
     ship.tangent+=bend;
     auto along=bearing(ship.tangent),side=across(along);
     // Equal angular travel requires a shorter run on the inside.
     float arc=beamOffset/unit(p.hull,fameOf(p))*bend/max(.001f,dt);
     float pace=through-clamp(arc,-.44f*through,.53f*through);
     float advance=simd_dot(error,along);
     float lateral=simd_dot(error,side);
     // Recover the lane gently while the leader is still swinging away.
     float lag=remainderf(p.yaw-ship.tangent,6.2831853f);
     float recovery=.15f-.078f*SailPlan::ease(fabsf(lag)/.38f);
     chase=along*max(.32f*through,pace+turn*.24f*advance)
          +side*clamp(turn*recovery*lateral,-.44f*through,.44f*through);
   }else ship.signal=ship.tangent=p.yaw;
   // Correct the target heading only. Let collision avoidance and the
   // same limited, damped rudder as normal station keeping steer the hull.
   if(fleetFrame && !duel)chase+=b*(min(through,11.f)*.088f*local67.check);
   // Forward rank has right of way. Predict the separation through the
   // next steering response. Sail less when overtaking, open the lee
   // side early when the aft diagonal is swinging through the wake.
   constexpr float Creep126=2.4f;float guard=100.f;const bool charge=duel&&t>=0&&fight->charges102(j+1);
   if(fleetFrame){
     // In a fight every ship has a head of her own: ahead is off her own bow.
     auto axis=wheelActive||duel?a:f,beam=wheelActive||duel?b:r;
     for(int k=-1;k<min(j,count);k++){
       if(charge&&k+1==fight->mark111[j+1])continue;   // she means to touch
       if(duel&&fight->lost[k+1]&&fight->wreck[k+1].sink>7.f)continue;      // 沉下去的不挡路，同 clear97
       simd_float2 gap=(k<0?track:escorts[k].at)-ship.at;
       if(simd_length_squared(gap)>75.f*75.f)continue;
       auto other=k<0?leadVel:escorts[k].velocity;
       auto dir=k<0?bearing(p.yaw):bearing(escorts[k].yaw);
       float size=k<0?1.f:size97[k];
       auto predicted=gap+(other-ship.velocity)*1.3f;
       float dx=simd_dot(gap,axis),dz=simd_dot(gap,beam);
       float stop=18.85f*(size+ratio)+3.f+room*5.f;
       float width=5.5f*(size+ratio)+5.f+room*3.f+
         17.f*(ratio*fabsf(simd_dot(a,beam))+size*fabsf(simd_dot(dir,beam)));
       float lane=SailPlan::ease((width+7.f-min(fabsf(dz),fabsf(simd_dot(predicted,beam))))/9.f);
       if(dx>12.f && lane>.01f){
          float cap=simd_dot(other,axis)+.73f*(dx-stop);
          // 海战里再挤也留一点船速：挡路的要是被俘的空船，它不会走开，停住就再也出不来了。撞不进去，船身是实的（constrain97）
          float creep=duel?Creep126:0.f;
          guard=min(guard,max(creep,cap)+(1.f-lane)*23.f);
       }
       float open=SailPlan::ease((stop+(wheelActive?0.f:8.f)-fabsf(simd_dot(predicted,axis)))/14.f);
       if(open>0.f && lane>0.f){
          float side=dz<0?1.f:-1.f;
          chase+=beam*(min(9.f,through)*side*open*lane);
       }
     }
   }

   if(duel){
     const int foe=fight->mark111[j+1]<0?0:fight->mark111[j+1];
     chase=t<0?(met97?bearing(p.yaw+berths97[j+1].turn)*simd_length(leadVel):leadVel):
       fight->orders(j+1,ship.at,fight->walled(foe)?fight->b[foe].at:foe?escorts[foe-1].at:track,fight->walled(foe)?fight->b[foe].vel:foe?escorts[foe-1].velocity:leadVel,ship.yaw,windHere97(ship.at),t<0?t:float(fight->war));
     if(const int me=j+1;t>=0&&fight->mine111(me)&&foe&&!fight->walled(foe)&&!fight->finned(foe)&&(fight->way111(me)==Duel::Fight::Broad111||(fight->way111(me)==Duel::Fight::Dart111&&!(fight->drawn111[me]=fight->spent111(me,simd_length(escorts[foe-1].at-ship.at)))))){const float to=broad129(me,foe,dt);chase=bearing(to)*fight->way112(me,ship.yaw);}
     if(count>1&&t>=0)chase+=clear97(j+1,ship.at,ship.velocity,ship.yaw,ratio,charge?foe:-1);
     if(chaseG&&t>=0&&(showDemo||fight->clock<7.6f)){
       float t0=fight->clock;
       float headingG=.78f+yawOffsetC+(t0>7.6f?1.65f:0.f);
       chase=bearing(headingG)*(t0<5.f?6.7f:7.6f);
     }
   }
#ifdef VOYAGE97
   const auto *ride=rides97(j);                             // 僚舰骑着旗舰的航迹走，见 line97.inc
   if(ride)chase=bearing(ship.yaw)*float(ride->way/sea97),guard=100;
   else{if(stranger)chase=roam97(j);chase=skirt112(j+1,ship.at,duel?chase:stranger?coast97(j,ship.at,chase,ship.headway):offing97(ship.at,chase),ship.yaw,ship.headway,duel);}
   if(duel&&aground114[j+1].hold>0)chase=bearing(aground114[j+1].order)*max(3.f,simd_length(chase));
#endif
#ifdef VOYAGE97
   const float beat=!duel&&stranger?dt*min(rate97,float(nav.pace)):war;      // 别家的船转舵、起步也和我们一个钟
#else
   const float beat=war;
#endif
   float want=simd_length_squared(chase)>.04f?atan2f(chase.y,chase.x):ship.yaw;
   // Backed sails still turn her. Hemmed in by a drifting hulk she has nothing else to get clear with, and works them hard.
   bool hemmed=duel&&fight->n>2&&guard<=Creep126;
#ifdef VOYAGE97
   hemmed|=snag112[j+1];
#endif
   float steer=clamp(ship.headway/5.f,hemmed?.60f:duel?.22f:0.f,1.f);
   float gain=wheelActive?4.4f/sqrtf(traits.inertia):2.6f;
   float helm=clamp(remainderf(want-ship.yaw,6.2831853f)*gain,-1.f,1.f);
   if(duel&&t>=0&&!fight->idle102(j+1))ship.turn=fight->turn112(j+1,remainderf(want-ship.yaw,6.2831853f),ship.turn,beat);
   else ship.turn=approach(ship.turn,helm*min(.39f,1.17f*traits.helm)*steer,beat,.20f*traits.inertia);
#ifdef VOYAGE97
   if(ride)ride97(ship,*ride,dt);
#endif
   float rudder=ship.turn;
   ship.yaw+=rudder*beat;
   a=bearing(ship.yaw);b=across(a);
   Params& v=ship.view;
   simd_float4 previous=v.brace,oldPressure=v.pressure,oldTri=v.trianglePressure;
   float sailed=fleetFrame?v.distanceRun:0;
   v=p;v.yaw=ship.yaw;v.frame=fleetFrame;
   v.liftStock=slot==Chart::slot[11]&&!(sailsOf34(j+1,slot)&2);v.scale=p.scale*ratio;
   v.rudder=clamp(rudder,-.465f,.465f);
   v.hull=slot;
   // Foreign devices do not transfer between incompatible rig families.
   if(p.identity && (slot>=13 || (slot>=7 && slot<=9) || p.identity>=4))
      v.identity=Chart::mark(slot);
   v.outfit=id;v.batteries=guns[id];v.holds=cargo[id];
   v.load=.6f+.19f*(fameOf(v)?0:escortArmor);      // 终极船不挂铁甲片，炮门照不挂甲的位置
   if(v.hull){v.batteries=0;v.holds=0;v.outfit=1;}
   staff(v,j+1,id,t,dt);
   ShipAccount& ledger=books[j+1][slot];
   const float hands=hands100(j+1);
   float burden=ledger.target.mass/plane[slot][24].mass;
   traits.inertia*=clamp(.5f+.5f*burden,.83f,1.31f);
   if(!fleetFrame && !ledger.crew.current){ship.velocity=0;ship.headway=ship.drift=0;}
   v.flex=0;v.spill=0;
   // Each watch trims to the wind crossing its own hull. Resolve the
   // instantaneous load before applying thrust, just as on the flagship.
   simd_float2 air=windHere97(ship.at);
   v.windSea={air.x,air.y,current.x,current.y};
   float windRatio=simd_length(air-current)/23.5f;
   const bool rule112=duel&&t>=0;
   const float cruise112=rule112?fight->way112(j+1,ship.yaw):0;       // 海战照原版，见 speed112.h
   float nominal=rule112?max(1.f,cruise112):slot>=18?Chart::ship(slot).speed:slot==17?11.05f:slot==16?8.90f:slot==15?10.25f:slot==14?11.35f:slot==13?9.36f:slot==12?10.4f:slot==11?11.5f:Chart::oared(slot)?10.65f:slot==9?10.95f:slot==7?12.25f:slot==8?11.7f:slot==5?13.35f:slot==6?10.68f:slot==4?11.9f:slot==3?13.8f:slot?14.2f:(float[]){14.5f,10.4f,12.f,11.6f}[duel?0:j&3];
   // Ease the upper sails while yielding on the inside of a turn;
   // recover the ordered canvas progressively as the berth opens.
   float catchup=turn*min(9.f,.42f*simd_length(error));
   float aim=clamp(simd_dot(chase,a),0.f,through*1.54f+catchup);
   // In the line she keeps the leader's pace, slow or fast; on her own she never loses steerage way.
   const bool inLine=duel&&t>=0&&fight->n>2&&fight->way111(j+1)==Duel::Fight::Follow111;
   if(duel)aim=fight->idle102(j+1)?0.f:clamp(simd_dot(chase,a),inLine&&fabsf(remainderf(want-ship.yaw,6.2831853f))<1.f?.6f:2.6f,inLine?simd_length(fight->b[fight->head111[j+1]].vel)*1.25f+1.f:rule112?cruise112:12.f);
   if(rule112&&!inLine&&!fight->idle102(j+1))aim=cruise112;
   if(stranger)aim=clamp(simd_dot(chase,a),2.6f,13.f);      // 要掉头也得有船速，舵才有用
   float margin=(through-min(aim,guard))/max(3.f,through);
   float requested=1.f-.39f*SailPlan::ease((margin-.06f)/.46f);
   bool trimTurn=trimming46() && !spin && !inspect && !showLines;
   float responseTime=.56f*traits.inertia;
   if(trimTurn){
      // The watch sees its own arc and speed cap. A ship gaining on its
      // berth shortens sail first. A ship falling astern keeps its drive.
      float inside=SailPlan::ease((margin-.025f)/.40f);
      float outside=SailPlan::ease(-margin/.30f);
      float bend=SailPlan::ease((fabsf(rudder)-.018f)/.175f);
      float loaded=SailPlan::ease(windRatio/.53f)*SailPlan::ease(ship.headway/4.f);
      float ease=.45f*inside+.22f*bend*(1.f-inside)*(1.f-outside);
      requested=1.f-ease*loaded;
      responseTime=(requested<ship.sail?.26f:.38f)*sqrtf(traits.inertia)
                   /traits.sheetRate;
   }
   float behind=simd_dot(error,f)*unit(p.hull,fameOf(p));
   float regain=SailPlan::ease((behind-1.f)/9.f);
   // Yield when close, then use the remaining safe canvas to close up.
   // The watch's weather reef remains a hard ceiling even in pursuit.
   if(room47>0.f){
     requested=requested+(1.f-requested)*regain*room47*.55f;
     requested*=1.f-room47*(.08f+.22f*SailPlan::ease((margin-.03f)/.42f))*(1.f-regain);
   }
   local67.advance(seaLoad47[j],p.rough,ship.headway,traits.inertia,dt,!fleetFrame,
      !duel && !spin && !inspect && !showLines && !rows(j+1),crossLoad68[j]);
   requested*=1.f-local67.bow*(.17f-.08f*regain);
   requested*=1.f-.13f*local67.wash*(1.f-.52f*regain);
   if(duel)requested=fight->idle102(j+1)?0.f:rule112?1.f:clamp(aim/11.5f,.25f,1.f);
   if(stranger)requested=clamp(aim/11.5f,.25f,1.f);
   ship.sail=approach(ship.sail,requested,dt,responseTime);
   float sailOrder=(duel||stranger?1.f:plan.order)*ship.sail;
   if(trimTurn && !rows(j+1))sailOrder=min(sailOrder,ship.sail);
   if(hulk)sailOrder=0;
   if(rows(j+1))sailOrder=galleyCanvas(sailOrder,simd_dot(air-current,a)/max(.01f,23.5f*windRatio),windRatio,t);
   auto seaLoad=seaLoad47[j];
   float pulse=clamp(.34f*seaLoad.x+.40f*seaLoad.y+.26f*seaLoad.z,0.f,1.f);
   ship.watch.update(v,sailOrder,windRatio,ship.headway/nominal,pulse,t,dt,!fleetFrame,spin||inspect);
   simd_float2 apparentWind=air-current-ship.velocity;
   float along=simd_dot(apparentWind,a),cross=simd_dot(apparentWind,b);
   float angle=clamp(sheetAngle(along,cross,v.hull,fleetFrame?previous.x:0.f),-.86f,.86f);
   float foreTrim=slot>=3?clamp(sheetAngle(along,cross,false,previous.x),-.81f,.81f):angle;
   simd_float4 target={foreTrim-.23f*rudder,.92f*angle,angle+.26f*rudder,.6f*rudder};
   if(slot>=18||v.rigFit){
     // v was copied from the lead ship. Preserve this watch's own tack
     // through the apparent-wind dead band on a run.
     if(trimTurn && fleetFrame)v.brace=previous;
     auto angles=canvasAngles(v,along,cross,rudder);
     target={angles.x,angles.y,angles.z,.53f*rudder};
   }else if(slot==17){
     target={sekiBrace(sheetAngle(along,cross,false,previous.x),rudder),clamp(1.09f*angle-.19f*rudder,-1.12f,1.12f),0.f,.53f*rudder};
   }else if(slot>=14){
     float yard=sekiBrace(sheetAngle(along,cross,false,previous.x),rudder);
     target={yard,yard,0.f,.53f*rudder};
   }else if(slot==13){
     auto angles=galleassTrim(angle,rudder);
     target={angles.x,angles.y,angles.z,.53f*rudder};
   }else if(Chart::oared(slot))target={clamp(1.08f*angle+.115f*rudder,-1.03f,1.03f),slot==12?clamp(.90f*angle-.155f*rudder,-1.03f,1.03f):angle,0,.53f*rudder};
   else if(slot>=7){
     target.x=clamp(1.13f*angle+.13f*rudder,-1.15f,1.15f);
     target.y=clamp(1.02f*angle-.18f*rudder,-1.10f,1.10f);target.z=slot==9?clamp(.94f*angle+.29f*rudder,-1.f,1.f):0.f;
   }else if(slot>=5){
     target.x=clamp(target.x,-.691f,.691f);
     target.z=clamp(.92f*foreTrim+.11f*rudder,-.648f,.648f);
   }
   if(slot<18&&!v.rigFit){float x=target.x,y=target.y,z=target.z;swapTrim34(v,along,cross,rudder,x,y,z);target.x=x;target.y=y;target.z=z;}
   if(hulk)target=0;
   v.brace=fleetFrame?previous+(target-previous)*(1.f-expf(-dt*response*.83f*traits.sheetRate)):target;
   if(trimTurn && fleetFrame){
      // Stagger the yards under load. A wind reversal can change a
      // lateen target by two radians, much faster than a crew can haul.
      float advance=dt*traits.sheetRate;
      for(int mast=0;mast<3;++mast){
         float rate=response*(1.22f-.21f*mast);
         float travel=(target[mast]-previous[mast])*(1.f-expf(-rate*advance));
         float limit=((slot==5||slot==6) && mast==2?1.44f:1.44f-.21f*mast)*advance;
         v.brace[mast]=previous[mast]+clamp(travel,-limit,limit);
      }
   }
   if(slot>=5&&slot<=6)v.brace.z=clamp(v.brace.z,v.brace.x-.235f,v.brace.x+.235f);
   // The blade is a deflection, not angular velocity in radians/sec.
   // Keep its geometry inside the helming range used by the leader.
   if(trimTurn)v.brace.w=.53f*clamp(rudder/max(.05f,min(.39f,1.17f*traits.helm)),-1.f,1.f);
   v.sheet=v.brace.y;
   float slack=min(1.f,2.7f*fabsf(target.x-v.brace.x)+.47f*fabsf(rudder));
   if(trimTurn){
      float aftGoal=slot==5||slot==6?clamp(target.z,target.x-.235f,target.x+.235f):target.z;
      float work=max(fabsf(target.y-v.brace.y),fabsf(aftGoal-v.brace.z));
      slack=max(slack,min(1.f,1.95f*work));
   }
   v.spill={.56f*slack,.39f*slack,.25f*slack,slack};
   local67.spillInto(v,true);
   loadSails(v,oldPressure,oldTri,along,cross,dt,!fleetFrame,v.belly);
   auto load=forces(v,along,cross);
   v.fill.w=load.side;
   float down=simd_dot(air-current,a)/max(.01f,23.5f*windRatio);
   float reach=SailPlan::ease((down+(slot>=3?.626f:slot?.743f:.574f))/.59f);
   float power=max(0.f,load.ahead)*reach*windRatio*(slot>=3?1.51f:slot?1.86f:1.35f);
   float capacity=nominal*(1.f-.055f*escortArmor)*hands*clamp(1.f-.24f*(burden-1.f),.8f,1.06f)*1.64f*sqrtf(power/(.20f+.80f*power))*min(1.f,windRatio*1.73f);

   if(rows(j+1)){
      float push=strokePower(v,j+1,min(stranger?1.f:plan.order,aim/4.f),ship.headway,max(0.f,load.ahead)*windRatio,rudder,dt,t);
      if(!rule112)capacity=hypotf(capacity,(slot==17?4.51f:slot==16?4.18f:slot==15?4.55f:slot==14?5.14f:slot==13?4.61f:5.38f)*sqrtf(push)*hands);
   }
   if(rule112)capacity=cruise112;
   else if(duel||voyage97)capacity=max(capacity,.25f*nominal*hands);      // Without way on, no rudder bites.
   if(inLine)capacity=max(capacity,simd_length(fight->b[fight->head111[j+1]].vel)*1.25f+1.f);   // the original's line never straggles
   float thrust=min(guard,min(aim,capacity));
   float tau=guard<aim?.34f:thrust>.01f?.49f*traits.inertia:plan.order<.005f?.73f:1.7f*traits.inertia;
   if(thrust<ship.headway&&guard>=aim)tau/=style.braking;
   // Work lost to the actual bow strike is dissipative. The helmsman
   // may ask for more canvas after falling behind, never more than capacity.
   float loss=noDrag?0.f:weatherRisk47*(.024f+style.seaLoss*pulse)*ship.headway;
   if(!noDrag)loss+=local67.bow*.085f/max(.7f,traits.inertia);
   if(rule112)loss=0;                                          // 浪只管颠簸，不改稳定航速
   float responseRate=1.f/max(.04f,tau);
   const float before97=ship.headway;ship.headway=approach(ship.headway,thrust*responseRate/(responseRate+loss),beat,1.f/(responseRate+loss));
#ifdef VOYAGE97
   if(ride)ship.headway=float(ride->way/sea97);
   else if(stranger&&!duel&&fleetFrame&&!beast97(j+1))ship.headway=approach(before97,min(aim,max(guard,.6f)),beat,1.4f);      // 别家的脚程原程序已经算过风和船了，照它给的走，不再吃一遍风
#endif
   float slip=load.side*(slot?.94f:.72f)-rudder*ship.headway*traits.swayTime;
   float bound=fabsf(ship.headway)*.145f;                       // 倒着走时速度是负的，不取绝对值，下限就跑到上限上头去
   ship.drift=clamp(approach(ship.drift,slip,beat,traits.swayTime),-bound,bound);
   ship.velocity=a*ship.headway+b*ship.drift;
   float speed=simd_length(ship.velocity);
   simd_float2 delta=fleetFrame?ship.velocity*beat:simd_float2{0,0};
   simd_float2 at=ship.at+delta;
#ifdef VOYAGE97
   if(ride)at=rideAt97(*ride);else if(fleetFrame)carry97(j,at);
   if(!ride)
#endif
   if(beast97(j+1))swim(j,dt,at,a);
   // A battery needs no hull: the one that keeps its seat waits out of sight.
   else if(duel&&fight->walled(j+1)){at=track+simd_float2{0,3000};ship.velocity=(groundVelocity-current)/hurry112;ship.headway=ship.drift=ship.turn=0;}
   else{                                                   // 船身是实的，航行、海战都一样
      const auto free=at;constrain97(j+1,at,ship.yaw,ratio);
#ifdef VOYAGE97
      snag112[j+1]=false;const bool parted=part112(j+1,at,ship.yaw,ship.headway);
      if(!duel||parted)for(int i=0;i<4;i++){const auto was=at;constrain97(j+1,at,ship.yaw,ratio);if(simd_all(at==was))break;part112(j+1,at,ship.yaw,ship.headway);}      // 挤在几条船当中，推一遍会推到另一条身上
      if(!duel&&simd_any(at!=free)&&ashore97(at)&&!ashore97(free))at=free;      // 让船不能让上岸
      if(duel&&t>=0)ground114(j+1,at,ship.yaw,ship.headway);
#endif
   }
   offset=at-track;
   v.wing={offset.x,offset.y,ratio,1};
#ifdef VOYAGE97
   rebase97(v,offset);
#endif
   v.focus=p.focus+offset*p.scale;
   v.distance=v.focus.y;v.speed=speed/ratio;
   v.track=at/ratio;v.move=delta/ratio;v.travel=speed*p.scale;
   v.distanceRun=sailed+v.speed*beat;
   along=simd_dot(air-current-ship.velocity,a);
   cross=simd_dot(air-current-ship.velocity,b);
   float apparent=max(.1f,hypotf(along,cross));
   v.flow={along/apparent,cross/apparent,min(apparent/22.f,1.65f),clamp(cross/25.f,-1.f,1.f)};
   auto vel=ship.velocity;
   if(logWave67 && t>=0.f){
      auto side=crossLoad68[j];
      fprintf(stderr,"QUARTER68 %.6f %d %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",
              t,j+1,side.x,side.y,side.z,side.w,local67.wash,local67.check,rudder,ship.sail);
   }
   if(record&&t>=0)fprintf(stderr,"PILOT %.6f %d %u %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n",t,j+1,slot,air.x,air.y,along,cross,v.reef.x,v.reef.y,ship.headway,ship.drift,rudder,load.ahead,thrust,simd_length(error),convoyScale,v.reef.z,v.brace.y);
   ship.at=at;
   size97[j]=ratio;if(const int s=slot104(j);s>=0)p.escorts[s]={offset.x,offset.y,a.x,a.y},p.vesselSize[s]=ratio;
   if(record&&t>=0)fprintf(stderr,"WING %.6f %d %d %.5f %.5f %.5f %.5f %.5f %.5f\n",t,j+1,id+1,at.x,at.y,ship.yaw,speed,v.brace.x,ratio);
 }
 // Every receiver must see this tick’s complete source list, including
 // the escort whose station was updated last. Keep world scale separate.
 EACH104(j){
   auto& v=escorts[j].view;
   v.link45=p.link45; v.link45.x=slot104(j)>=0?slot104(j)+1:mates97;      // 着色器按它找自己那一格；后头的船另给一份没人看的量数，见 updateEscorts
   // Escorts need the way of the leader for their oar contacts.
   v.shift=p.move;
   memcpy(v.vesselSize,p.vesselSize,sizeof(v.vesselSize));
   for(int k=0;k<wets104();k++)v.escorts[k]=p.escorts[k];
 }
 if(record&&t>=0)fprintf(stderr,"STATION %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",t,weatherRisk47,room47,lag47,wait47,convoyScale,formationChange);
 fleetFrame++;joined97=0;
}
// Whether a ship lies wholly outside the picture, `off` hull units from the
// flagship. A ship the lens does not see needs no picture, no shadows of her
// own ropes and no mirror image; a wreck may have drifted wider than a hull.
bool unseen97(simd_float2 off,float margin=26.f)const{
 float z=off.y+p.distance/p.scale,x=fabsf(off.x+p.focus.x/p.scale);
 return z<-margin||x>(slope()+.024f)*max(z,0.f)+margin||simd_length(off)>1240.f;
}
bool hidden97(int j)const{return beast97(j+1)||unseen97(escorts[j].at-track,duel?45.f:26.f);}
bool idle97(int j)const{return escorts[j].view.frame>2&&(far104(j)||(!duel&&simd_length(escorts[j].at-track)>330.f)||hidden97(j));}
// A ship so far off that all of her is a few hundred pixels of a 4K picture.
bool tiny110(int k){
 auto &b=fight->b[k];simd_float2 to=(b.at-track)*p.scale+p.focus;
 return to.y>10.f&&b.scale*p.scale*1.015f/to.y<.0035f;
}
// A ship whose planks and ropes are finer than the picture is drawn from her
// sailing mesh: a third of the triangles, most of them no longer smaller than
// a pixel. Broken masts and hulls are only modelled close to.
// The maps of her own shadows, 384 and 768 texels wide, give up the fine mesh
// sooner; only the lining behind a shot hole would tell, and that close to.
unsigned coarse113=0,maps113=0,plain126=0;uint8_t small113[crowd97]{};
bool distant113(int k,bool image,bool map)const{
 return image||(map?maps113:coarse113)>>k&1||!map&&k>1&&small113[k]>2&&(k?escorts[k-1].view:p).fracture52.y>0.f;
}
// 船员在屏上不到八个像素高：八张摆一回姿势，姿势记的是人在甲板上的位置，船怎么走都不会错开
bool crew120(const Escort &w)const{return 1.1f*w.view.scale*focal()*p.height*tall123/max(w.view.focus.y,1.f)<8;}
// 主画面用哪一档省料的船模，看一个船身单位在屏上占几个像素。四档：细模用 0、1、2，粗模用 1、3、4
static constexpr float war126[4]={16,12,6.6f,3.6f},cruise126[4]={8.8f,6.6f,3.3f,0};      // 航行里自家的船晚些换；别家的照海战那套
bool alien104(int j)const{return !duel&&j>=mine97()&&j<count;}
void small120(int k,float px){
 auto &s=small113[k];auto want=[&](float slack){const float (&at)[4]=duel||alien104(k-1)||spared104(k-1)?war126:cruise126;int s=0;for(float a:at)s+=px<a*slack;return s;};
 if(int(s)<want(1.f))s=want(1.f);else if(int(s)>want(1.12f))s=want(1.12f);
}
// 航行：每条船按自己离镜头多远，一个船身单位在屏上占几个像素
float px126(const Params &v)const{return v.distance>1?v.scale*focal()*p.height/v.distance*(lean(16)?.4f:Thrift::ship()):1e6f;}
void cruise120(){for(int k=0;k<=stern104();k++){if(k>count&&k<=trail97)continue;const Params &v=k?escorts[k-1].view:p;small120(k,px126(v));if(px126(v)<10.5f||(k&&spared104(k-1)))plain126|=1u<<k;else if(px126(v)>10.5f*1.12f)plain126&=~(1u<<k);}}
void measure113(){
 // 一个船身单位在屏上占几个像素以内就换：船 8，中没中弹一样（弹孔涂黑、不挖洞，里头没东西可看了）；影子图粗，23。
 // 原来照 4K 定的数，画成 1080 高等于一直不换。COARSE113 是更狠的一档，11.4，同航行里旗舰：看得出绳梯和弹孔变了，默认不开
 static const bool more=getenv("COARSE113");const float tall=1/max(1.f,p.height);
 for(int k=0;k<=count;k++){
   simd_float2 to=(fight->b[k].at-track)*p.scale+p.focus;const unsigned bit=1u<<k;
   float fine=to.y>10.f?fight->b[k].scale*p.scale*1.015f/to.y:1.f;
   auto settle=[&](unsigned &set,float limit){if(fine<limit)set|=bit;else if(fine>limit*1.12f)set&=~bit;};
   settle(coarse113,tall*(more?11.4f:8.f));settle(maps113,tall*23.f);
   settle(plain126,tall*10.5f);      // 短着色比粗船模早一点换：手机上打到后半场，停在 9、10 个像素的两条船一样就占整张两成
   small120(k,fine/tall*(lean(16)?.6f:1.f));
 }
}
// Which consorts have their light drawn anew. The foe has it on even pictures,
// the flagship on odd ones (sea_draw.mm), and everyone else at least every
// other one, in two shares of the same weight:
// as ships sink, one of the larger share goes early once and has changed over.
// Tiny ones take turns, one picture in four.
unsigned litAt109[crowd97]{},litSelf109=0;
unsigned renewed109(unsigned picture,bool everyTick){
 measure113();
 unsigned due=0,rest=0;size_t all=0,now=0;
 auto weight=[&](int j){return hullIndex[meshOf(escorts[j].view)].length;};
 for(int j=0;j<count;j++)if(!idle97(j)){
   if(everyTick&&picture>2&&(tiny110(j+1)||lean(4))){if((picture+j)%4==0||picture-litAt109[j]>4)due|=1u<<j;continue;}
   if((j==fight->foe[0]-1&&picture%2==0)||picture<3||!everyTick||picture-litAt109[j]>1){due|=1u<<j;if(j!=fight->foe[0]-1)now+=weight(j);}
   else rest|=1u<<j;
   if(j!=fight->foe[0]-1)all+=weight(j);
 }
 for(int j=0;j<count;j++)if(rest>>j&1&&2*(now+weight(j))<=all+weight(j)/2){due|=1u<<j;now+=weight(j);}
 for(int j=0;j<count;j++)if(due>>j&1)litAt109[j]=picture;
 return due;
}
// The ships do not wait for one another: each step is given out for all of them
// at once, and only the next step waits. `e` is a concurrent encoder.
Buf spareLoad97;                                            // 后头那几条船受了多大力：写到这儿，没人读
bool tiny104(int j)const{return alien104(j)&&small113[j+1]>=3;}      // 航行里别家的船，一个船身单位不到 6.6 个像素
bool rests97(int j)const{return (far104(j)||spared104(j))&&escorts[j].view.frame>2&&(pics120+j)%6;}      // 远处的船，水迹六张算一回
void updateEscorts(id<MTLComputeCommandEncoder> e){
 if(stern104()>mates97&&!spareLoad97)spareLoad97=[dev newBufferWithLength:32*16 options:MTLResourceStorageModePrivate];
 auto settle=[&]{[e memoryBarrierWithScope:MTLBarrierScopeBuffers];};
 auto each=[&](auto step){
   EACH104(j){auto& w=escorts[j];[e setBytes:&w.view length:sizeof(Params) atIndex:0];[e setBuffer:w.body offset:0 atIndex:1];if(j>=mates97)[e setBuffer:spareLoad97 offset:0 atIndex:6];step(w,j);}
   if(stern104()>mates97)[e setBuffer:load104 offset:0 atIndex:6];
   settle();
 };
 [e setTexture:dis atIndex:0];[e setTexture:seen86 atIndex:1];[e setTexture:seen86 atIndex:6];[e setBuffer:load104 offset:0 atIndex:6];
 bool ropes=false;
 each([&](Escort& w,int j){
   if(!w.view.hull){
     ropes=true;
     [e setComputePipelineState:clothPS];[e setBuffer:w.cloth offset:0 atIndex:1];
     [e dispatchThreadgroups:MTLSizeMake(16,1,1) threadsPerThreadgroup:MTLSizeMake(221,1,1)];
     [e setBuffer:w.body offset:0 atIndex:1];
   }
   if(sweepHull(w.view))return;
   [e setComputePipelineState:crafted(j+1)?ownRun(escortPS,@"escortPose"):worn98[j+1]?scars98.escort:escortPS];
   [e dispatchThreads:MTLSizeMake(32,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
 });
 if(ropes)each([&](Escort& w,int){
   if(w.view.hull)return;
   [e setComputePipelineState:linePS];[e setBuffer:w.cloth offset:0 atIndex:1];
   [e dispatchThreadgroups:MTLSizeMake(34,1,1) threadsPerThreadgroup:MTLSizeMake(13,1,1)];
 });
 each([&](Escort& w,int j){
   if(w.view.duty&&!unseen120&&!rests97(j)&&!(duel&&w.view.frame>2&&crew120(w)&&(pics120+j)%8))poseWatch(e,w.palette,&w.view);
   if(rests97(j))return;[e setComputePipelineState:craftedSea(j+1)?ownRun(washPS,@"paintWash"):washPS];[e setBuffer:w.paint offset:0 atIndex:2];
   [e dispatchThreads:MTLSizeMake(512,1,1) threadsPerThreadgroup:MTLSizeMake(128,1,1)];
 });
 each([&](Escort& w,int j){
   if(w.view.hull==1||rests97(j))return;
   [e setComputePipelineState:portPS];[e setBuffer:w.paint offset:0 atIndex:2];
   [e dispatchThreads:MTLSizeMake(60,1,1) threadsPerThreadgroup:MTLSizeMake(60,1,1)];
 });
 each([&](Escort& w,int j){
   if(rests97(j))return;[e setComputePipelineState:craftedSea(j+1)?ownRun(drainPS,@"drainDeck"):drainPS];[e setBuffer:w.paint offset:0 atIndex:2];
   [e dispatchThreads:MTLSizeMake(140,40,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
 });
 // The surface is drawn round every hull at once: lay the poses side by side.
 [e setComputePipelineState:gatherPS86];
 for(int j=0;j<wets104();j++){
   [e setBuffer:escorts[wet104(j)].body offset:0 atIndex:0];[e setBuffer:poses97 offset:j*256 atIndex:1];
   [e dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];
 }
 settle();
}
