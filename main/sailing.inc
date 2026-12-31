// Working sail and upper sail are fractions of exposed cloth. Ease cloth
// and handling separately: a helm order must not wait for a visual furl.
struct SailPlan {
 float order=0,previousTime=0,work=1,upper=1,secure=0,dwell=0,patrol=0,change=0;
 float reel[2]{},effort[2]{},rate[2]{};
 float found[2]{-1,-1}; // how far her sails are set as she comes from a battle
 // A line first takes up slack. The first watch raises the courses;
 // the other watch eases the small sails and gathers them first.
 void sheet(float &set,float goal,int j,float dt,bool start,float wait,float pace){
    dt*=pace;
    if(start){set=found[j]<0?goal:found[j];found[j]=-1;rate[j]=reel[j]=effort[j]=0;return;}
    if(dt<=0)return;
    float gap=goal-set;
    float direction=gap>0?1.f:-1.f;

    float want=direction*min(j?.85f:.70f,sqrtf(1.76f*fabsf(gap)));
    // Ease the last few bundled folds without snapping a hard stop.
    rate[j]=approach(rate[j],want*(1-wait),dt,.175f);
    if(gap<0)rate[j]=max(rate[j],max(7.f*gap,-2.75f*set));
    set+=clamp(rate[j]*dt,min(0.f,gap),max(0.f,gap));
 }
 static float drop(float set){
    return .009f+.991f*(sqrtf(clamp((set-.023f)/.977f,0.f,1.f)+.01f)-.1f)/.90498756f;
 }
 void pay(int j,float delta,float dt,bool start){
    if(start || dt<=0)return;
    reel[j]+=delta*(j?2.56f:3.04f);
    float effortGoal=clamp(-delta/(dt*.38f),-1.f,1.f);
    effort[j]=approach(effort[j],effortGoal,dt,.10f);
 }
 bool holding=false;
 static float ease(float x){x=clamp(x,0.f,1.f);return x*x*(3.f-2*x);}
 void update(Params &p,float order,float wind,float headway,float shock,float t,float dt,bool start,bool studio){
    this->order=order;
    float spread=clamp(order,0.f,1.f);
    float gale=max(ease((p.rough-.67f)/.32f),ease((wind-1.08f)/.47f));
    float trim=studio?1.f:1.f-gale*.635f;
    float demand=studio?1.f:spread;
    // Lift topsails first, then take in the courses. Unfurl in reverse.
    float a=.026f+.974f*trim*powf(demand,.79f);
    float b=.023f+.977f*(1.f-.906f*gale)*powf(demand,1.40f);
    float last=work,previous=upper;
    float lowerDelay=a<work?.84f*ease((upper-b)/.41f):0;
    float higherDelay=b>upper?.91f*ease((a-work)/.48f):0;
    // Cargo, upper works and a longer working drop slow the same
    // orders on a galleon. In danger the watch prioritises taking in.
    float pace=p.hull>=18?Chart::ship(p.hull).pace:p.hull==17?.87f:p.hull==16?.77f:p.hull==15?.96f:p.hull==14?1.24f:p.hull==13?.72f:p.hull==11?1.37f:p.hull==12?.84f:p.hull==10?1.18f:p.hull==9?.782f:p.hull==7?.976f:p.hull==8?1.15f:p.hull==5?.887f:p.hull==6?.707f:p.hull==3?.942f:p.hull==4?.798f:p.hull==2?1.f:p.hull==1?.866f:.744f-.058f*clamp((p.load-.6f)/.38f,0.f,1.f);
    float haste=1.f+.15f*gale;
    sheet(work,a,0,dt,start,lowerDelay,pace*(a<work?haste:1.f));
    sheet(upper,b,1,dt,start,higherDelay,pace*(b<upper?haste:1.f)*(p.hull?1.03f:1.12f));
    float prevFall=.76f*previous+.24f*last,nextFall=.76f*upper+.24f*work;
    pay(0,(p.hull==1||p.hull==2)?drop(work)-drop(last):work-last,dt,start);
    pay(1,p.hull>=18?upper-previous:p.hull>=7?(p.hull==17?nextFall-prevFall:p.hull>=14?work-last:p.hull>=12?upper-previous:p.hull==8||p.hull>=10?work-last:nextFall-prevFall):p.hull?drop(nextFall)-drop(prevFall):upper-previous,dt,start);
    p.haul={effort[0],effort[1],reel[0],reel[1]};
    float pulling=dt>0?clamp((fabsf(work-last)+fabsf(upper-previous))*.94f/dt,0.f,1.f):change;
    change=start?0:approach(change,pulling,dt,pulling>change?.12f:.53f);
    bool mustSecure=!studio && (p.rough>.92f || wind>1.37f);
    if(start){holding=mustSecure;dwell=0;secure=holding?1:0;patrol=holding?0:t;}
    if(mustSecure){holding=true;dwell=0;}
    else if(holding && dt>0){
      dwell=wind<1.24f && shock<.32f ?dwell+dt:0;
      if(dwell>1.35f)holding=false;
    }
    if(!start && dt>0){
       secure=clamp(secure+(holding?1.04f:-.84f)*dt,0.f,1.f);
       if(!holding && secure==0)patrol+=max(0.f,t-previousTime);
    }
    previousTime=t;
    p.patrol=patrol;
    p.reef={work,upper,ease(secure),change};
    // Apparent wind still sets the sign of pressure. Velocity affects
    // belly, but a becalmed vessel cannot inflate canvas by drifting.
    p.belly=clamp((.68f+.32f*sqrtf(clamp(headway,0.f,1.f)))*(.23f+.77f*sqrtf(work)),0.f,1.f);
 }
};
SailPlan plan;
bool drillSails=getenv("SAIL_DRILL")!=nullptr;
bool drillWind=getenv("WIND_DRILL")!=nullptr;
bool logSail=getenv("SAIL_LOG")!=nullptr;
