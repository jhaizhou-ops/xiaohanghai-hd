// Navigation coordinates are x,z. All bearings are the direction of travel.
// The water grid travels with the current; chart positions add its integral.
float windGain=getenv("WIND_GAIN")?clamp(float(atof(getenv("WIND_GAIN"))),0.f,1.65f):1.f;
simd_float2 current={getenv("CURRENT_X")?float(atof(getenv("CURRENT_X"))):0.f,
                     getenv("CURRENT_Z")?float(atof(getenv("CURRENT_Z"))):0.f};
simd_float2 tideOffset{},groundVelocity{},groundPosition{},lowAir{},highAir{},front{};
int currentMode=0;
float shortAngle=0,chopAngle=0,chopHeight=1,rippleHeight=1,airAngle=0,airStrength=0;

bool steady=getenv("STEADY")!=nullptr;
bool sweep=getenv("SWEEP")!=nullptr;
bool displayWind=false;
static float approach(float old,float goal,float dt,float tau){
 return old+(goal-old)*(1.f-expf(-dt/tau));
}
static float turnToward(float old,float goal,float dt,float tau){
 return old+remainderf(goal-old,6.283185307f)*(1.f-expf(-dt/tau));
}
static simd_float2 bearing(float a){return {cosf(a),sinf(a)};}
static simd_float2 across(simd_float2 a){return {-a.y,a.x};}
simd_float2 trueWindAt(simd_float2 position){
 simd_float2 uv=(position-front);
 float gust=steady?0.f:.056f*sinf(.081f*uv.x+.052f*uv.y)+.032f*cosf(.133f*uv.y-.049f*uv.x);
 return bearing(airAngle)*(airStrength*(1.f+gust));
}
simd_float2 weatherStep(float t,float dt,unsigned frame){
 // B veers about a chosen axis. SWEEP is the repeatable validation reach.
 float oscillation=steady?0.f:.057f*sinf(.914f*t)+.036f*sinf(.55f*t+1.4f);
 float input=wind+oscillation+(veer?.99f*sinf(.648f*t-1.57f):0.f);
 if(sweep){
    float u=clamp((t-2.7f)/3.6f,0.f,1.f);
    input=wind+1.98f*u*u*(3.f-2.f*u);
 }
 // The leading wind gust reaches the ship slightly before peak swell.
 float weatherWind=1.f+(frontDemo?.23f:.12f)*p.orbit.w+(frontDemo?.09f:0.f)*p.climate.y;
 float strength=windGain*weatherWind*(22.8f+4.1f*p.rough)*(steady?1.f:1.f+.084f*sinf(.825f*t)+.038f*sinf(1.85f*t));
 airAngle=frame?turnToward(airAngle,input,dt,.22f):input;
 airStrength=frame?approach(airStrength,strength,dt,.52f):strength;
 simd_float2 synoptic=airStrength*bearing(airAngle);
 if(!frame){front=0;tideOffset=0;p.airOffset=0;p.waveOffset=0;}
 float elapsed=frame?dt:0.f;
 front+=(synoptic-current)*(.42f*elapsed);
 simd_float2 windNow=trueWindAt(track);
 p.windSea={windNow.x,windNow.y,current.x,current.y};
 simd_float2 overWater=windNow-current;
 float speed=simd_length(overWater);
 float direction=speed>.05f?atan2f(overWater.y,overWater.x):airAngle;
 float gain=clamp(speed/23.5f,0.f,1.55f);
 shortAngle=frame?turnToward(shortAngle,direction,elapsed,.63f):direction;
 chopAngle=frame?turnToward(chopAngle,direction,elapsed,3.7f):direction;
 rippleHeight=frame?approach(rippleHeight,gain,elapsed,1.16f):gain;
 chopHeight=frame?approach(chopHeight,gain,elapsed,6.4f):gain;
 auto fine=bearing(shortAngle),medium=bearing(chopAngle);
 p.breeze={fine.x,fine.y,rippleHeight,simd_dot(medium,fine)};
 p.windWaves={medium.x,medium.y,chopHeight,rippleHeight};
 // Relative velocities are integrated, not multiplied by absolute time.
 // Cloud translation is independent of the viewpoint and sail trim.
 simd_float2 warm=synoptic*.21f;
 simd_float2 cold=(synoptic*.287f+across(synoptic)*.071f);
 lowAir=frame?lowAir+(warm-lowAir)*(1.f-expf(-elapsed/1.68f)):warm;
 highAir=frame?highAir+(cold-highAir)*(1.f-expf(-elapsed/5.6f)):cold;
 auto lo=lowAir-current*.699f,hi=highAir-current*.699f;
 p.airOffset+=simd_float4{lo.x,lo.y,hi.x,hi.y}*elapsed;
 p.waveOffset+=simd_float4{fine.x*.32f*rippleHeight,fine.y*.32f*rippleHeight,overWater.x*.195f,overWater.y*.195f}*elapsed;
 return overWater;
}
// Signed normal pressure, with a bounded coefficient at high relative speeds.
// Tension is the magnitude; a negative normal load is not useful forward thrust.
static float normalLoad(float normal){
 float u=clamp(normal/16.f,-1.f,1.f);
 return u*fabsf(u);
}
static float sheetAngle(float along,float side,bool lateen,float lastTrim){
 if(lateen){
   float incidence=atan2f(side,along);
   float command=clamp((3.14159265f-fabsf(incidence))*.47f,0.f,.93f);
   // On a dead run keep the last tack until the transverse wind
   // crosses a small dead band. Otherwise both lateen sails go edge-on.
   if(along>.1f && fabsf(side)<1.45f)return copysignf(command,lastTrim==0?.5f:lastTrim);
   return -command*tanhf(side*.92f);
 }
 return -.81f*atan2f(side,max(3.f,along));
}
static void loadSails(Params& s,simd_float4 prior,simd_float4 priorTri,float along,float side,
                      float dt,bool reset,float cloth){
 auto signedForce=[&](float old,float normal,float unload,float lag){
   float q=normalLoad(normal)*unload*cloth;
   float tau=q*old<0?.052f:(fabsf(q)<fabsf(old)?.10f:lag);
   return reset?q:approach(old,q,dt,tau);
 };
 for(int j=0;j<4;j++){
   float a=j==3?.74f*s.brace.x:s.brace[j];
   float n=along*cosf(a)-side*sinf(a);
   if((s.hull==3||s.hull==4) && j==2)n=along*cosf(s.brace.x)-side*sinf(s.brace.x);
   if(s.hull>=7)n=side*cosf(a)-along*sinf(a);
   else if(s.hull==1 || s.hull==2 || (s.hull>=3 && j==1)){
      a=clamp(a,-.95f,.95f)*(j==1?.80f:.72f);
      n=side*cosf(a)-along*sinf(a);
   }
   float loose=1.f-s.spill[j==3?0:j];
   s.pressure[j]=signedForce(prior[j],n,loose,j==1?.27f:.181f);
   if(s.hull>=7 && j>=(s.hull==7?2:1))s.pressure[j]=0;
   if((s.hull==2 || s.hull==3) && j>=2)s.pressure[j]=0;
   if(j<3)s.fill[j]=fabsf(s.pressure[j]);
   float yaw=j<2?-.62f*s.brace.z:0.f;
   s.trianglePressure[j]=signedForce(priorTri[j],side*cosf(yaw)+along*sinf(yaw),1.f-s.spill[j<2?2:j-2],.192f);
 }
}
