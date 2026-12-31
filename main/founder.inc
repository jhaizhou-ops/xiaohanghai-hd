// Inside Casualty. Six independent zones store water that entered THROUGH
// the shell. Water washing across a low deck has its own, transient state.
enum Loss { Underway,Settle,RollOver,BowDown,SternDown,Parted };
Loss loss=Underway;
int cuts=0; // 1 = stern, 2 = bow. Each joint must fail on its own.
float sideBias=0,longBias=0,pace=1,stability=1,cutDelay=0,initialDraft=0;
float deckHeight=3.55f,halfBeam=4.f;
bool armored=false;
#include "rupture.inc"
float lateral=0,fore=0,potential=0;
float freeDrop83=0,velocity83=0;
// A timber ship fills over many seconds. All attitude curves below share
// this slow clock. Water, spars and spray keep real time.
static constexpr float slow84=.44f;
float lowerZ[16]{};
const char *lossName()const{
 switch(loss){
  case Settle:return "settle";case RollOver:return "capsize";case BowDown:return "bow";
  case SternDown:return "stern";case Parted:return cuts==3?"double":"split";
  default:return "sailing";
 }
}
void configure(float height,float beam,bool iron){
 deckHeight=max(.7f,height);halfBeam=max(1.f,beam);armored=iron;
 // Broader, shallower hulls have greater initial resistance to heel.
 stability=clamp((halfBeam+.6f)/(deckHeight+1.08f),.74f,1.44f);
}
void recordFrame(P at,float side,bool jamb){
 float low=1.f-ease51(.06f,deckHeight*.86f,at.y);
 float damage=.21f+.79f*low;
 float arm=clamp(at.x/12.5f,-1.f,1.f);
 potential+=damage;
 lateral+=damage*side;
 fore+=damage*arm;
 auto &c=cell[side>0][at.x>5?2:at.x< -5?0:1];
 c.stress+=damage;
 c.moment+=damage*arm;
 observe(at,side,low,jamb);
}
void resolveLoss(){
 if(loss!=Underway)return;
 initialDraft=sink;
 // A hull floats about a point a little abaft her middle, so a hole there
 // tips her neither way. Same unit as the arms: 12.5 is one.
 const float centre=-.11f;
 float total=0,sideSum=0,endSum=0;
 for(int s=0;s<2;++s)for(int j=0;j<3;++j){
    auto &c=cell[s][j];
    float mass=(c.water+.33f*c.wash)*5.f;
    float arm=c.stress>0?c.moment/c.stress:(j-1)*.78f;
    total+=mass;sideSum+=mass*(s?1:-1);endSum+=mass*(arm-centre);
 }
 // At defeat resolve trim about the centre of flotation. End strikes
 // have longer arms and affect a smaller reserve of displaced volume.
 float moment=0,capacity=0;
 for(int n=0;n<blowCount;n++){
    auto &hit=blows[n];
    float leverage=clamp(halfBeam/max(.8f,hit.z),.92f,1.65f);
    float m=hit.weight*leverage*(1.f+.5f*fabsf(hit.x)/12.f);
    capacity+=m;moment+=m*(clamp(hit.x/12.5f,-1.f,1.f)-centre);
 }
 float weight=total+potential*.38f;
 sideBias=clamp((sideSum+.38f*lateral)/max(.35f,weight),-1.f,1.f);
 // Measured flooding has more authority than estimates from dry hits.
 longBias=clamp((endSum+.125f*moment)/max(.35f,total+.125f*capacity),-1.f,1.f);
 fallSide=sideBias<0?-1:1;
 fallEnd=longBias<0?-1:1;
 locateBreaks();
 if(cuts){
    loss=Parted;
 }else if(fabsf(longBias)>.132f+.028f*fabsf(sideBias)){
    loss=longBias>0?BowDown:SternDown;
 }else if(fabsf(sideBias)>.47f*sqrtf(stability) && fabsf(sideBias)*(.1f*potential+.76f*total)>1.03f*stability){
    loss=RollOver;
 }else loss=Settle;
 pace=clamp(.92f+.19f*load+.07f*sat(potential/22.f)+.055f*(stability-1.f),.90f,1.16f);
}
float cutClock(float elapsed)const{return cuts?max(0.f,elapsed-cutDelay)*1.16f*slow84:0.f;}
float breakClock(float elapsed)const{return cuts?cutClock(elapsed):elapsed*1.16f*slow84;}
Q fracture(float elapsed)const{
 return {tearX(0),cutClock(elapsed),fallSide,tearX(1)};
}
void buoyancy(float dt,float elapsed,bool dead,float torque,float trim,float reserve,float hull){
 if(dead)resolveLoss();
 float age=dead?elapsed:0.f;
 float t=age*pace*slow84;
 // While she fights, the list from flooding stays inside what a gun can be
 // raised by, or two holed ships would lean at each other and fall silent.
 float heel=clamp(.29f*torque/stability,-.15f,.15f);
 float foreAngle=-clamp(trim*.16f,-.21f,.21f);
 float draft=reserve*(2.6f*load+.21f*sat((100.f-hull)*.01f));
 float rateK=1-expf(-dt*1.65f);
 down=ease51(.15f,8.85f,age);
 if(!dead){sink+=(draft-sink)*rateK;}
 else{
   float lag=ease51(.12f,2.75f,t);
   draft=initialDraft+(draft-initialDraft)*ease51(0.f,1.28f,t);
   float deep=ease51(3.1f,7.3f,t);
   float lower=0;
   float rollGoal=sideBias*.27f,pitchGoal=-longBias*.24f;
   switch(loss){
    case RollOver:{
      float slip=ease51(.65f,5.35f,t);
      // The low rail hangs at the waterline, then the righting arm fails.
      rollGoal=fallSide*(.43f*lag+1.26f*slip+.40f*ease51(3.65f,6.9f,t));
      pitchGoal=-longBias*.32f;
      lower=reserve*(.34f*lag+.38f*slip)+3.62f*deep;
      break;
    }
    case BowDown:case SternDown:{
      float plunge=ease51(.32f,5.8f,t);
      pitchGoal=-fallEnd*(.22f*lag+.61f*plunge+.14f*deep)*(.80f+.26f*sat(fabsf(longBias)*1.65f));
      rollGoal=sideBias*(.22f*lag+.26f*deep);
      lower=reserve*(1.35f*lag+1.8f*plunge)+8.8f*deep;
      break;
    }
    case Parted:
      rollGoal=fallSide*(.14f*lag+.61f*deep);
      pitchGoal=-fallEnd*.44f*ease51(.32f,5.65f,t);
      lower=reserve*1.16f*lag+5.4f*ease51(1.85f,7.25f,t);
      break;
    default:
      lower=deckHeight*(.43f*lag+.85f*ease51(1.2f,5.1f,t))+3.3f*deep;
      break;
   }
   float takeover=ease51(0,1.42f,t);
   heel+=(rollGoal-heel)*takeover;
   foreAngle+=(pitchGoal-foreAngle)*takeover;
   // Loss of reserve builds up over several seconds. Integrate the
   // additional plunge with quadratic drag. Keep the attitude and the
   // deliberate drop on the same clock, including the rig and both cuts.
   float inertia=sat((halfBeam-2.5f)/3.f);
   float onset=3.08f+.34f*inertia+(loss==Parted?.34f:(loss==SternDown||loss==BowDown)?-.19f:0.f);
   float limit=6.4f+load+1.12f*inertia;
   int sub=max(1,int(ceilf(120.f*dt)));
   float h=dt/sub;
   for(int j=0;j<sub;j++){
      float instant=(age+(j+.5f)*h)*pace*slow84;
      float drive=ease51(onset,onset+1.68f,instant);
      float pull=(1.72f+.52f*load+.3f*sat(potential/22.f))*drive;
      float drag=4.8f/(limit*limit);
      velocity83=(velocity83+h*pull)/(1.f+h*drag*velocity83);
      freeDrop83=min(56.f,freeDrop83+h*velocity83);
   }
   sink=max(sink,draft+lower+freeDrop83);
 }
 roll+=(heel-roll)*rateK;pitch+=(foreAngle-pitch)*rateK;
}
