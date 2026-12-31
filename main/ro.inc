// Slots 14 (sekibune), 15 (atakebune), 16 (tekkosen), 17 (suetsugu). The lower blade of a Japanese ro stays immersed on both
// half-strokes. The oar shoulder rocks on a pin and the inboard arm
// is held by a hayao lanyard. Its upward crank is a rigid 18 degree bend.
// Mechanical references: jasnaoe.or.jp/report/2109/6 and JTCO report id 20.
void scullRo(constant Params& p,device const Pose& q,device Bone* bones,
 texture2d_array<half> sea,texture2d<half> prior,uint i){
 device Bone* b=bones+16*i;
 bool merchant=rowHull(p)==17,two=rowHull(p)>=16,covered=rowHull(p)>=15;
 uint n=rowCount(rowHull(p)),station=i%n;
 float loom=roLoom(rowHull(p));
 float sign=i<n?-1.f:1.f;
 float x=(float(station)-.5f*float(n-1))*(rowHull(p)==16?1.70f:covered?2.f:2.4f);
 float deck=(merchant?1.38f:two?1.32f:covered?1.30f:1.10f)+.225f*(x/18.f)*(x/18.f);
 float rail=merchant?3.87f:two?3.97f:covered?3.66f:2.96f;
 float3 pin=float3(x,deck+(merchant?1.02f:two?.98f:covered?1.05f:1.33f),sign*rail);
 if(shellPin(p,float(station)-.5f*float(n-1),sign,pin))x=pin.x;
 float time=p.t/.82f,delta=p.dt/.82f;
 bool present=rowingStation(i,p);
 float effort=present?saturate(i<n?p.banks.x:p.banks.y):0.f;
 float fatigue=p.rowing.w;
 float rack=saturate(p.banks.w-(p.banks.w>=1.5f?2.f:0.f));
 float raised=smoothstep(.06f,.72f,rack),parked=smoothstep(.34f,.96f,rack);
 float release=smoothstep(.015f,.30f,rack);
 // Each of the two rooms follows its caller, with a small
 // phase lag through the boundary to avoid converging sweeps.
 float lead=merchant?.079f*smoothstep(3.f,6.f,float(station)):two?.086f*smoothstep(4.f,7.f,float(station)):0.f;
 float rhythm=fract(p.rowing.x+lead+.245f+.013f*sin(1.4f*station+sign)+.007f*sign);
 float phase=6.2831853f*rhythm;
 float lift=smoothstep(.005f,.22f,effort);
 float lengthOut=merchant?6.52f:two?6.43f:covered?6.31f:5.96f;
 float work=lift*(.57f+.43f*effort)*(1.f-.14f*fatigue);
 // The atake's closer pitch and stern battery limit the sweep.
 float swing=work*cos(phase);
 float theta=merchant?mix(.640f+.196f*swing,.893f,parked):two?mix(.619f+.179f*swing,.854f,parked):covered?mix(.65f+.21f*swing,.94f,parked):mix(.713f+.273f*work*cos(phase),1.017f,parked);
 // The light escort's added aft battery sits much closer to the last ro.
 // Keep both banks in phase, easing only the extreme aft part of the stroke.
 if(rowHull(p)==14u && (p.batteries&2u)!=0u)theta-=.098f*smoothstep(.73f,1.017f,theta);
 float3 ray=float3(-sin(theta),0.f,sign*cos(theta));
 float3 pinW=oarPoint(pin,q,p);
 float3 heading=q.a*ray.x+q.c*ray.z;
 // The blade traces a figure eight and changes tack as it crosses
 // the end of the arc. It rises only for a parking order or a stop.
 float depth=mix(-.73f,.48f+effort*.20f-.113f*cos(2.f*phase+.43f),lift);
 float slope=.52f;
 if(present && raised<1.f)for(int k=0;k<(covered?4:5);k++){
    float3 tip=pinW+lengthOut*p.scale*(heading*sqrt(1.f-slope*slope)-q.b*slope);
    float h=oarWater(tip.xz,p,sea,prior);
    slope=clamp(slope+((tip.y-h)/p.scale+depth)/(lengthOut*max(.86f,q.b.y)),-.076f,merchant?.653f:two?.635f:covered?.68f:.713f);
 }
 slope=mix(slope,-.067f,raised);
 // A breaking crest can move across several FFT cells in one tick.
 // Bound angular follow speed so the rower does not teleport to it.
 if(p.frame){
   float last=-b[0].z.y;
   slope=clamp(slope,last-2.05f*delta,last+2.05f*delta);
 }
 float3 shaft=ray*sqrt(1.f-slope*slope)-float3(0,slope,0);
 float3 tang=float3(cos(theta),0.f,sign*sin(theta));
 float3 vertical=ray*slope+float3(0,sqrt(1.f-slope*slope),0);
 float flip=tanh(3.45f*sin(phase+.056f))*lift;
 float pitch=.55f*flip;
 float3 normal=vertical*cos(pitch)+tang*sin(pitch);
 b[0]={normal,cross(normal,shaft),shaft,pin};
 float3 tip=oarPoint(pin+lengthOut*shaft,q,p);
 float water=oarWater(tip.xz,p,sea,prior);
 float wet=(water-tip.y)/p.scale;
 float2 rel=(tip.xz-p.focus)/p.scale;
 float2 movement=(p.frame && delta>0)?(rel-b[12].x.xy+p.move)/delta:float2(0);
 // A moving foil drives on the push and on the pull. Reject the
 // unloaded part of each reversal and any blade that misses the wave.
 float transverse=dot(movement,q.c.xz)*sign;
 float slip=transverse*flip-.103f*max(0.f,dot(movement,q.a.xz));
 float push=effort*smoothstep(.045f,.34f,wet)*smoothstep(.02f,1.90f,slip)*(merchant?.58f:two?.62f:covered?.52f:.476f);
 if(rack>0.f || !present)push=0.f;
 float energy=.64f*push+.056f*effort*abs(flip)*smoothstep(.08f,.28f,wet);
 // Project from the submerged tip to the estimated air-water line
 // along the blade, capping it at the shoulder in rough water.
 float contactWater=water;
 float edge=clamp(wet/max(.18f,slope),0.f,2.27f);
 if(covered && wet>0.f && present && raised<1.f){
    // The long ro can meet a different part of a crest than its toe.
    // Spend the fifth surface sample on the crossing, allowing for roll.
    float3 blade=heading*sqrt(1.f-slope*slope)-q.b*slope;
    float fall=max(.18f,-blade.y);
    edge=clamp(wet/fall,0.f,2.27f);
    contactWater=oarWater(tip.xz-edge*p.scale*blade.xz,p,sea,prior);
    edge=clamp(edge+clamp((contactWater-water)/(p.scale*fall),-.49f,.49f),0.f,2.27f);
 }
 float2 surface=rel-edge*(heading.xz*sqrt(1.f-slope*slope)-q.b.xz*slope);
 float2 world=base116(surface,p);
 oarRelease(b,p,world,water,wet,energy,effort*(1.f-release),heading,sign);
 // A small new curl at each pressure change. Use the water position on
 // that tick. Never fake an emergence event while the blade stays wet.
 if(p.frame && wet>.12f && energy>.04f && b[15].y.z<.056f && push>=.056f && time-b[13].y.x>.23f)
   b[13]={float3(world.x,contactWater/p.scale+p.eye/p.scale,world.y),float3(time,effort*(covered?.40f:.56f),sign),heading,float3(movement.x,0,movement.y)};
 b[12].x=float3(rel,slip);
 // The near hand loads the loom; the other turns the short pin grip.
 float3 handle=-shaft*.951057f-vertical*.309017f;
 float3 hold=pin+1.236f*loom*handle;
 float3 peg=normalize(cross(tang,handle)*sign);
 float3 end=hold+.174f*loom*handle;
 float3 wristA=hold-.178f*loom*handle;
 float3 wristB=end+.099f*loom*peg;
 if(two){
    // Opposed stances at one loom. The after hand works the upright peg;
    // the second sculler pushes at a shorter radius, clear of the lanyard.
    float body=1.07f/p.stow.z;
    float3 axis=normalize(float3(handle.x,0,handle.z));
    float3 mid=pin+(merchant?.871f:.81f)*handle;
    float reach=0;
    for(int mate=0;mate<2;mate++){
       device Bone* actor=mate==0?b:bones+512+12*i;
       float side=mate==0?-1.f:1.f;
       float3 face=-side*tang;
       float3 width=normalize(cross(face,float3(0,1,0)));
       float3 center=mid-(merchant?.33f:.31f)*face-(merchant?.085f:.074f)*side*axis;
       float sway=.12f*work*sin(phase+.26f*side);
       float dip=(1.-smoothstep(-.055f,.426f,slope))*(1.-release);
       float3 hip=center;
       hip.x=clamp(center.x,x-.06f,x+(merchant?.89f:.80f));
       hip.z=sign*min(merchant?3.18f:3.327f,abs(center.z));
       hip.y=deck+(merchant?.738f:.694f)-.139f*dip-.033f*abs(sway)-.025f*fatigue;
       float3 up=normalize(float3(0,1,0)+face*(.13f+sway+.08f*dip)+.06f*axis);
       float3 chest=hip+up*(.436f*body);
       float3 forward=normalize(cross(up,width));
       actor[1]={forward*body,up*body,width*body,hip};
       float3 look=normalize(up+forward*(.16f+.077f*sin(1.76f*time+float(i))));
       actor[11]={cross(look,width)*body,look*body,width*body,hip+up*(.457f*body)};
       for(int j=0;j<2;j++){
          float d=j==0?-1.f:1.f;
          float3 shoulder=chest+.157f*body*d*axis;
          float3 target=mate==0?(j==0?wristA:wristB):pin+handle*loom*(j==0?.845f:1.214f);
          float3 rest=hip+.15f*d*axis+.138f*face+float3(0,.041,0);
          float3 hand=mix(target,rest,release)-.29f*release*(1.f-release)*face;
          reach=max(reach,distance(shoulder,hand));
          float3 elbow=elbowAt(shoulder,hand,d*axis-1.13f*face-float3(0,1.23,0),.315f*body,.34f*body);
          float3 foot=pin+float3(merchant?.493f:.463f,deck+.087f-pin.y,-(merchant?.838f:.774f)*sign)
                      +float3(.244f*side+.093f*d,0,sign*(.184f*side-.127f*d));
          float3 thigh=hip+.093f*body*d*axis;
          float3 knee=elbowAt(thigh,foot,face*.55f+d*axis,.445f*body,.455f*body);
          actor[2+j]=segment(shoulder,elbow,face);
          actor[4+j]=segment(elbow,hand,face);
          actor[6+j]=segment(thigh,knee,width);
          actor[8+j]=segment(knee,foot,width);
          for(int v=2+j;v<=8+j;v+=2){actor[v].x*=body;actor[v].z*=body;}
       }
       if(mate==0)b[14]={pin+lengthOut*shaft,float3(float(present),effort,hip.y),hold,float3(release,parked,rack)};
       else {actor[0]={mid,hip,float3(0,reach,lead),float3(0)};actor[10]=actor[0];}
    }
    b[15]={float3(rhythm,depth,wet),float3(surface,push),float3(energy,theta,reach),float3(lengthOut,p.rowing.z,effort)};
    return;
 }
 // Independent feet, wide stance, visible knee extension on the transfer.
 float body=1.07f/p.stow.z;
 float strain=work*sin(phase-.21f);
 float seed=sin(float(i)*7.97f);
 float breath=sin(1.83f*time+.52f*float(i));
 float stance=covered?2.415f:1.32f;
 float zshift=covered?(abs(hold.z)-2.89f)/loom:abs(hold.z)-2.f;
 // Lower the shoulders as a crest rocks the handle down towards
 // the deck. Keep both heels planted until the crew releases the grip.
 float dip=covered?(1.f-smoothstep(-.076f,.365f,slope))*(1.f-release):0.f;
 float3 pelvis=float3(x+loom*(.70f+.15f*swing),
    deck+loom*(1.17f-.083f*abs(strain)-.082f*fatigue+.011f*breath)-.147f*dip,sign*(stance+loom*.24f*zshift+.045f*dip));
 float3 up=normalize(float3(.097f+.17f*work*cos(phase),1.f,sign*(.244f+.126f*strain+.24f*zshift-.129f*release+.10f*dip)));
 float3 shoulderAxis=float3(1,0,0);
 float3 forward=normalize(cross(shoulderAxis,up))*sign;
 float3 sides=normalize(cross(up,forward));
 float3 chest=pelvis+.436f*body*up;
 b[1]={forward*body,up*body,sides*body,pelvis};
 Bone skull=orient(pelvis+.457f*body*up,sign*1.570796f+.13f*seed+.095f*breath,normalize(up+forward*.192f));
 b[11]={skull.x*body,skull.y*body,skull.z*body,skull.o};
 float reach=0.f;
 for(int j=0;j<2;j++){
    float s=j==0?-1.f:1.f;
    float3 shoulder=chest+float3(.161f*s*body,0,0);
    float3 hand=j==0?wristA:wristB;
    float3 rest=pelvis+loom*float3(.27f*s,.12f+.08f*sin(parked*6.28f),sign*.36f);
    hand=mix(hand,rest,release);
    float3 elbow=elbowAt(shoulder,hand,float3(.70f*s,-.73f,-.5f*sign),.315f*body,.34f*body);
    float3 ankle=float3(x+loom*(.70f+.302f*s),deck+.119f*loom,sign*(stance+loom*.16f*s));
    float3 thigh=pelvis+float3(.108f*body*s,0,0);
    float3 knee=elbowAt(thigh,ankle,float3(.21f*s,.05f,sign),.445f*body,.455f*body);
    reach=max(reach,distance(shoulder,hand));
    b[2+j]=segment(shoulder,elbow,forward);
    b[4+j]=segment(elbow,hand,forward);
    b[6+j]=segment(thigh,knee,shoulderAxis);
    b[8+j]=segment(knee,ankle,shoulderAxis);
    for(int v=2+j;v<=8+j;v+=2){b[v].x*=body;b[v].z*=body;}
 }
 b[14]={pin+lengthOut*shaft,float3(float(present),effort,pelvis.y),hold,float3(release,parked,rack)};
 b[15]={float3(rhythm,depth,wet),float3(surface,push),float3(energy,theta,reach),float3(lengthOut,p.rowing.z,effort)};
}
