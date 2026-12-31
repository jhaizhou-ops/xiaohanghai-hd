// Relative stations in a smoothed turning formation. Escort displacement
// is measured from the last world position, not the moving camera.
struct Escort {
 Params view{};
 SailPlan watch;
 Buf palette=nil,cloth=nil,body=nil,paint=nil;
 Tex depthMap=nil;
 simd_float2 at{},station{},velocity{};
 simd_float4 history[14]{};
 float yaw=0,headway=0,drift=0,turn=0,sail=1;
 int outfit=0;
};
Escort escorts[4];
int count=0,priorCount=0;
unsigned fleetFrame=0;
float course=0,formationChange=0;
bool closeRanks=false,practice=false;
// If a weaker ship falls well astern, ease the flagship gradually. No
// acceleration bonus is applied to escorts that have lost their drive.
float convoyScale=1.f;
float convoyPace(unsigned frame,float dt){
 if(!frame||priorCount!=count||!fleetFrame)return convoyScale=1.f;
 float straggler=0;
 for(int j=0;j<count;j++){
   auto& ship=escorts[j];
   float lag=(simd_length(track-ship.at)-simd_length(ship.station))*unit(p.hull);
   straggler=max(straggler,lag);
 }
 float ease=SailPlan::ease((straggler-8.f)/19.f);
 convoyScale=approach(convoyScale,1.f-.71f*ease,dt,ease>1.f-convoyScale?.42f:1.18f);
 return convoyScale;
}
void formation(float t,float dt,unsigned frame){
 if(!count){priorCount=0;return;}
 if(!frame||priorCount!=count){fleetFrame=0;course=p.yaw;formationChange=0;}
 priorCount=count;
 float rotation=clamp(remainderf(p.yaw-course,6.2831853f)*.97f,-.116f,.116f);
 course+=rotation*dt*clamp(p.speed/8.f,0.f,1.f);
 float turn=min(1.f,p.speed/5.f);
 float u=practice?.5f-.5f*cosf(.41f*max(0.f,t)):float(closeRanks);
 formationChange+=clamp(u-formationChange,-.23f*dt*turn,.23f*dt*turn);
 simd_float2 f={cosf(course),sinf(course)},r={-f.y,f.x};
 for(int j=0;j<count;j++){
   auto& ship=escorts[j];
   if(!ship.body){
     ship.palette=[dev newBufferWithLength:crew.length options:MTLResourceStorageModePrivate];
     ship.body=[dev newBufferWithLength:256 options:MTLResourceStorageModePrivate];
     ship.cloth=[dev newBufferWithLength:fabric.length options:MTLResourceStorageModePrivate];
     ship.paint=[dev newBufferWithLength:marks.length options:MTLResourceStorageModePrivate];
     ship.depthMap=make(768,768,MTLPixelFormatDepth32Float);
   }
   int id=(int[]){1,2,3,0}[j];
   ship.outfit=id;
   unsigned slot=(p.escortHulls>>(6*j))&63u;
   float ratio=unit(slot)/unit(p.hull);
   float astern=(float[]){27.f,24.f,68.f,68.f}[j];
   float beamOffset=(float[]){-37.f,38.f,-36.f,34.f}[j];
   // Close the aft diagonal by five units during a drill so the
   // trailing ship passes through the still-aerated wake under leeway.
   if(j==2){beamOffset+=40.f*formationChange;astern-=5.f*formationChange;}
   if(j==3)beamOffset+=6.f*formationChange;
   simd_float2 offset=(r*beamOffset-f*astern)*(1.f/unit(p.hull));
   auto traits=handling(slot,slot?0.f:plating[id],slot?0:cargo[id]);
   simd_float2 leadVel=groundVelocity-current;
   if(!fleetFrame){
     ship.station=offset;
     ship.at=track+offset;
     ship.velocity=leadVel;
     ship.yaw=p.yaw;
     ship.headway=p.speed;
     ship.drift=leewaySpeed;
     ship.turn=0;ship.sail=1;
   }
   // The station is a pilot's target in water coordinates. It can move
   // sideways during a turn, but the hull can only get there by steering.
   float response=(float[]){4.15f,2.85f,3.1f,3.47f}[j];
   auto berth=(offset-ship.station)*(.95f/traits.inertia);
   ship.station+=berth*dt;
   auto error=(track-p.move-ship.at)+ship.station;
   auto chase=leadVel+turn*(berth*.85f+error*.55f);
   float through=simd_length(leadVel);
   auto a=bearing(ship.yaw),b=across(a);
   // Forward rank has right of way. Predict the separation through the
   // next steering response. Sail less when overtaking, open the lee
   // side early when the aft diagonal is swinging through the wake.
   float guard=100.f;
   if(fleetFrame){
     for(int k=-1;k<j;k++){
       simd_float2 gap=(k<0?track:escorts[k].at)-ship.at;
       if(simd_length_squared(gap)>75.f*75.f)continue;
       auto other=k<0?leadVel:escorts[k].velocity;
       auto dir=k<0?bearing(p.yaw):bearing(escorts[k].yaw);
       float size=k<0?1.f:p.vesselSize[k];
       auto predicted=gap+(other-ship.velocity)*1.3f;
       float dx=simd_dot(gap,f),dz=simd_dot(gap,r);
       float stop=18.85f*(size+ratio)+3.f;
       float width=5.5f*(size+ratio)+5.f+
         17.f*(ratio*fabsf(simd_dot(a,r))+size*fabsf(simd_dot(dir,r)));
       float lane=SailPlan::ease((width+7.f-min(fabsf(dz),fabsf(simd_dot(predicted,r))))/9.f);
       if(dx>12.f && lane>.01f){
          float cap=simd_dot(other,f)+.73f*(dx-stop);
          guard=min(guard,max(.0f,cap)+(1.f-lane)*23.f);
       }
       float open=SailPlan::ease((stop+8.f-fabsf(simd_dot(predicted,f)))/14.f);
       if(open>0.f && lane>0.f){
          float side=dz<0?1.f:-1.f;
          chase+=r*(min(9.f,through)*side*open*lane);
       }
     }
   }

   float want=simd_length_squared(chase)>.04f?atan2f(chase.y,chase.x):ship.yaw;
   float steer=clamp(ship.headway/5.f,0.f,1.f);
   float helm=clamp(remainderf(want-ship.yaw,6.2831853f)*2.6f,-1.f,1.f);
   ship.turn=approach(ship.turn,helm*min(.39f,1.17f*traits.helm)*steer,dt,.20f*traits.inertia);
   float rudder=ship.turn;
   ship.yaw+=rudder*dt;
   a=bearing(ship.yaw);b=across(a);
   Params& v=ship.view;
   simd_float4 previous=v.brace,oldPressure=v.pressure,oldTri=v.trianglePressure;
   float sailed=fleetFrame?v.distanceRun:0;
   v=p;v.yaw=ship.yaw;v.frame=fleetFrame;
   v.liftStock=0;v.scale=p.scale*ratio;
   v.rudder=rudder;
   v.hull=slot;
   v.outfit=id;v.batteries=guns[id];v.holds=cargo[id];
   v.load=.6f+.19f*plating[id];
   if(v.hull){v.load=.6f;v.batteries=0;v.holds=0;v.outfit=1;}
   staff(v,j+1,id,t,dt);
   ShipAccount& ledger=books[j+1][slot];
   float hands=ledger.ability();
   float burden=ledger.target.mass/plane[slot][24].mass;
   traits.inertia*=clamp(.5f+.5f*burden,.83f,1.31f);
   if(!fleetFrame && hands==0){ship.velocity=0;ship.headway=ship.drift=0;}
   v.flex=0;v.spill=0;
   // Each watch trims to the wind crossing its own hull. Resolve the
   // instantaneous load before applying thrust, just as on the flagship.
   simd_float2 air=trueWindAt(ship.at);
   v.windSea={air.x,air.y,current.x,current.y};
   float windRatio=simd_length(air-current)/23.5f;
   float nominal=slot==7?12.25f:slot==8?11.7f:slot==5?13.35f:slot==6?10.68f:slot==4?11.9f:slot==3?13.8f:slot?14.2f:(float[]){14.5f,10.4f,12.f,11.6f}[j];
   // Ease the upper sails while yielding on the inside of a turn;
   // recover the ordered canvas progressively as the berth opens.
   float catchup=turn*min(9.f,.42f*simd_length(error));
   float aim=clamp(simd_dot(chase,a),0.f,through*1.54f+catchup);
   float margin=(through-min(aim,guard))/max(3.f,through);
   float requested=1.f-.39f*SailPlan::ease((margin-.06f)/.46f);
   ship.sail=approach(ship.sail,requested,dt,.56f*traits.inertia);
   ship.watch.update(v,plan.order*ship.sail*sqrtf(hands),windRatio,ship.headway/nominal,0.f,t,dt,!fleetFrame,spin||inspect);
   simd_float2 apparentWind=air-current-ship.velocity;
   float along=simd_dot(apparentWind,a),cross=simd_dot(apparentWind,b);
   float angle=clamp(sheetAngle(along,cross,v.hull,fleetFrame?previous.x:0.f),-.86f,.86f);
   float foreTrim=slot>=3?clamp(sheetAngle(along,cross,false,previous.x),-.81f,.81f):angle;
   simd_float4 target={foreTrim-.23f*rudder,.92f*angle,angle+.26f*rudder,.6f*rudder};
   if(slot>=7){
     target.x=clamp(1.13f*angle+.13f*rudder,-1.15f,1.15f);
     target.y=clamp(1.02f*angle-.18f*rudder,-1.10f,1.10f);target.z=0;
   }else if(slot>=5){
     target.x=clamp(target.x,-.691f,.691f);
     target.z=clamp(.92f*foreTrim+.11f*rudder,-.648f,.648f);
   }
   v.brace=fleetFrame?previous+(target-previous)*(1.f-expf(-dt*response*.83f*traits.sheetRate)):target;
   if(slot>=5&&slot<=6)v.brace.z=clamp(v.brace.z,v.brace.x-.235f,v.brace.x+.235f);
   v.sheet=v.brace.y;
   float slack=min(1.f,2.7f*fabsf(target.x-v.brace.x)+.47f*fabsf(rudder));
   v.spill={.56f*slack,.39f*slack,.25f*slack,slack};
   loadSails(v,oldPressure,oldTri,along,cross,dt,!fleetFrame,v.belly);
   auto load=forces(v,along,cross);
   v.fill.w=load.side;
   float down=simd_dot(air-current,a)/max(.01f,23.5f*windRatio);
   float reach=SailPlan::ease((down+(slot>=3?.626f:slot?.743f:.574f))/.59f);
   float power=max(0.f,load.ahead)*reach*windRatio*(slot>=3?1.51f:slot?1.86f:1.35f);
   float capacity=nominal*hands*clamp(1.f-.24f*(burden-1.f),.8f,1.06f)*1.64f*sqrtf(power/(.20f+.80f*power))*min(1.f,windRatio*1.73f);

   float thrust=min(guard,min(aim,capacity));
   float tau=guard<aim?.34f:thrust>.01f?.49f*traits.inertia:plan.order<.005f?.73f:1.7f*traits.inertia;
   ship.headway=approach(ship.headway,thrust,dt,tau);
   float slip=load.side*(slot?.94f:.72f)-rudder*ship.headway*traits.swayTime;
   float bound=ship.headway*.145f;
   ship.drift=clamp(approach(ship.drift,slip,dt,traits.swayTime),-bound,bound);
   ship.velocity=a*ship.headway+b*ship.drift;
   float speed=simd_length(ship.velocity);
   simd_float2 delta=fleetFrame?ship.velocity*dt:simd_float2{0,0};
   simd_float2 at=ship.at+delta;
   offset=at-track;
   v.wing={offset.x,offset.y,ratio,1};
   v.focus=p.focus+offset*p.scale;
   v.distance=v.focus.y;v.speed=speed/ratio;
   v.track=at/ratio;v.move=delta/ratio;v.travel=speed*p.scale;
   v.distanceRun=sailed+v.speed*dt;
   along=simd_dot(air-current-ship.velocity,a);
   cross=simd_dot(air-current-ship.velocity,b);
   float apparent=max(.1f,hypotf(along,cross));
   v.flow={along/apparent,cross/apparent,min(apparent/22.f,1.65f),clamp(cross/25.f,-1.f,1.f)};
   auto vel=ship.velocity;
   if(record&&t>=0)fprintf(stderr,"PILOT %.6f %d %u %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n",t,j+1,slot,air.x,air.y,along,cross,v.reef.x,v.reef.y,ship.headway,ship.drift,rudder,load.ahead,thrust,simd_length(error),convoyScale,v.reef.z,v.brace.y);
   // A short measured stern track survives changes of course. The first
   // entry is the clipping rectangle for this ship's wake, in lead space.
   simd_float2 stern=at+a*(sternWaterX[v.hull]*ratio);
   if(!fleetFrame){
     for(int n=0;n<14;n++){
       float age=(n+1)*.22f;
       simd_float2 q=stern-vel*age;
       ship.history[n]={q.x,q.y,t-age,speed};
     }
   }
   if(t-ship.history[0].z>=.22f){
     for(int n=13;n>0;n--)ship.history[n]=ship.history[n-1];
     ship.history[0]={stern.x,stern.y,t,speed};
   }
   simd_float4* stream=stations+31+j*16;
   simd_float2 lo=stern-track,hi=lo;
   stream[1]={lo.x,lo.y,0,speed};
   for(int n=0;n<14;n++){
      auto h=ship.history[n];
      simd_float2 q={h.x-track.x,h.y-track.y};
      stream[n+2]={q.x,q.y,t-h.z,h.w};
      lo=simd_min(lo,q);hi=simd_max(hi,q);
   }
   stream[0]={lo.x-17,lo.y-17,hi.x+17,hi.y+17};
   ship.at=at;
   p.escorts[j]={offset.x,offset.y,a.x,a.y};
   p.vesselSize[j]=ratio;p.vesselSpeed[j]=v.speed;
   if(record&&t>=0)fprintf(stderr,"WING %.6f %d %d %.5f %.5f %.5f %.5f %.5f %.5f\n",t,j+1,id+1,at.x,at.y,ship.yaw,speed,v.brace.x,ratio);
 }
 fleetFrame++;
}
void updateEscorts(id<MTLComputeCommandEncoder> e){
 for(int j=0;j<count;j++){
   auto& w=escorts[j];
   [e setBytes:&w.view length:sizeof(Params) atIndex:0];
   if(!w.view.hull){
   [e setComputePipelineState:clothPS];[e setBuffer:w.cloth offset:0 atIndex:1];
   [e dispatchThreadgroups:MTLSizeMake(16,1,1) threadsPerThreadgroup:MTLSizeMake(221,1,1)];
   [e setComputePipelineState:linePS];
   [e dispatchThreadgroups:MTLSizeMake(34,1,1) threadsPerThreadgroup:MTLSizeMake(13,1,1)];
   }
   [e setComputePipelineState:escortPS];[e setTexture:dis atIndex:0];[e setBuffer:w.body offset:0 atIndex:1];
   [e dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];
   if(w.view.duty)poseWatch(e,w.palette);
   [e setComputePipelineState:washPS];[e setBuffer:w.paint offset:0 atIndex:2];[e setTexture:disturbed atIndex:1];
   [e dispatchThreads:MTLSizeMake(512,1,1) threadsPerThreadgroup:MTLSizeMake(128,1,1)];
   if(!w.view.hull||w.view.hull>=5){
   [e setComputePipelineState:portPS];
   [e dispatchThreads:MTLSizeMake(56,1,1) threadsPerThreadgroup:MTLSizeMake(56,1,1)];
   }
   [e setComputePipelineState:drainPS];
   [e dispatchThreads:MTLSizeMake(140,40,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
 }
 if(count)[e setBytes:&p length:sizeof(p) atIndex:0];
}
