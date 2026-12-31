// Presentation clock independent of navigation time. Sea and cloud states
// approach new targets continuously, including when W is pressed repeatedly.
float hour=getenv("HOUR")?atof(getenv("HOUR")):12.5f;
#ifdef VOYAGE97
float dayLength=getenv("DAY_CYCLE")&&!skyHeld()?max(.0f,float(atof(getenv("DAY_CYCLE")))):0;
#else
float dayLength=getenv("DAY_CYCLE")?max(.0f,float(atof(getenv("DAY_CYCLE")))):0;
#endif
#ifdef VOYAGE97
float cycleSeconds=dayLength>0?dayLength:240.f;
bool dayRests=false;                                       // 灯塔的暗号对上了，天色等着（play/lantern/sea.inc）
#else
float cycleSeconds=dayLength>0?dayLength:128.f;
#endif
bool frontDemo=getenv("FRONT")!=nullptr;
simd_float4 spectrumMix{},skyState{};
float displayHour=0,clockBias=0,elapsedVoyage=0,clockBase=0;
bool manualTime=false;
static float smoothRamp(float a,float b,float x){
 float u=clamp((x-a)/(b-a),0.f,1.f);return u*u*(3.f-2.f*u);
}
static float bell(float t,float c,float width){float a=(t-c)/width;return expf(-a*a);}
#ifdef VOYAGE97
#include "handsky.inc"
#include "opening.inc"
#include "tradewind.inc"
#include "seaflow.inc"
#include "trim120.inc"
#include "passage112.inc"
#endif
#ifdef VOYAGE97
simd_float3 sunChart97{0,1,0};bool moonUp97=false;         // 日月在罗盘上的方向：东、上、北
simd_float3 seenSun97()const{const float c=cos(nav.view),s=sin(nav.view);const auto &q=sunChart97;return {c*q.x-s*q.z,q.y,s*q.x+c*q.z};}
#endif
int climateStep(int mode,float t,float dt,unsigned frame){
#ifdef VOYAGE97
 handTurnSky();tradeWind(frame);
#endif
 // A hull or formation change restarts navigation and prerolls 45 frames.
 // Keep the previous atmosphere fixed during that preroll.
 if(!frame)clockBase=elapsedVoyage;
 bool restarting=clockBase>0 && frame<45;
 t=clockBase+(restarting?0.f:t);
 if(frame>=45)elapsedVoyage=t;
 if(restarting)dt=0.f;
#ifdef VOYAGE97
 // 天色只有 hour 这一只钟，往前加，交给海战、城里、存档的都是它一个数。热身的 45 格、标题、海战、大本营施工都不走
 if(dayLength>0&&frame>=45&&!duel&&opening97<0&&!home.busy()&&!dayRests){hour+=dt*24.f/dayLength;hour-=24*floorf(hour/24);}
 float local=hour;
#else
 float local=hour+clockBias+(dayLength>0?t*24.f/dayLength:0);
#endif
 if(!frame && !restarting && mode==3 && !manualTime && !getenv("HOUR") && !dayLength){hour=17.76f;local=hour;}
#ifdef VOYAGE97
 if(home.on&&home.sun>0)local+=home.sun*home.sun*(3-2*home.sun)*remainder(home.hour-local,24.f);      // 大本营施工：天色跟着工程走，不算游戏里的日子；进出都从近的那头绕过去
#endif
 displayHour=local-floorf(local/24.f)*24.f;
 constexpr float tau=6.28318531f;
 float sun=sinf(tau*(displayHour-6)/24.f);
 float east=cosf(tau*(displayHour-6)/24.f);
 float day=smoothRamp(-.16f,.105f,sun);
 float gold=smoothRamp(-.125f,.038f,sun)*(1.f-smoothRamp(.085f,.48f,sun));
 float moon=1.f-smoothRamp(-.47f,-.088f,sun);
#ifdef VOYAGE97
 if(home.on)day=max(day,.35f*home.sun);                // 施工的夜里月色亮一些，看得清在干什么
#endif
 p.skyTime={displayHour,day,gold,moon};
 // Fixed camera facing the forward horizon. Slide along the horizon in
 // twilight, with the moon on a separate rising/setting arc.
 float az=(-.46f*east-.055f)*day+(1-day)*(.395f+.085f*east);
 float altitude=.048f+.46f*max(0.f,sun)+.052f*moon;
#ifdef VOYAGE97
 // At sea it goes by the compass: up in the east, over by the south (north of the
 // line, by the north below it), down in the west; the full moon stands opposite.
 // They change places in the dead of twilight, when either gives a twentieth of its light.
 constexpr float LEAN=.5f;                      // 正午把它抬高一些，两面墙都照得着
 const float high=smoothRamp(.26f,.93f,sun),line=clamp(float((10000-nav.pos.y/passage::cell*16)*.009/18.),-1.f,1.f);
 const bool night=sun<-.14f;const float flip=night?-1.f:1.f;
 const simd_float3 chart=simd_normalize(simd_float3{flip*east*(1.f-LEAN*high),altitude+.419f*high,-flip*sun*line*(1.f-LEAN*high)});
 if(night!=moonUp97){moonUp97=night;newSky=true;}
 sunChart97=chart;simd_float3 dir=seenSun97();
#else
 simd_float3 dir=simd_normalize(simd_float3{az,altitude,1});
#endif
 float time=max(0.f,t);
#ifdef VOYAGE97
 auto handOver=[&](int mode,simd_float4 &target,simd_float4 &air){
#endif
 int state=mode==4?2:mode==5?3:mode;
 float cloudy=(float[]){.14,.56,1.,.30,.85,.59}[mode];
 float rain=state==2?.94f:0.f;
 float fog=mode==5?.95f:mode==2?.57f:mode==1?.17f:.044f;
 float shade=(float[]){.0,.31,1.,.07,.85,.46}[mode];
#ifdef VOYAGE97
 target=0;if(mode==1&&gentle)target[0]=.45f,target[1]=.55f;else
#else
 simd_float4 target=0;
#endif
 target[state]=1;
 if(mode==4){
    float k=fmodf(time,15.f);
#ifdef VOYAGE97
    shade=stormHeld?.88f:smoothRamp(1.35f,5.65f,min(k,15.f-k));
#else
    shade=smoothRamp(1.35f,5.65f,min(k,15.f-k));
#endif
    cloudy=.36f+.64f*shade;rain=shade;fog=.15f+.39f*shade;
 }
#ifdef VOYAGE97
  air={cloudy,rain,fog,shade};return state;};
 simd_float4 target,handAir;int state=handOver(mode,target,handAir);
 if(handVeil){simd_float4 t,a;float k=float(handSeen-floor(handSeen));handOver(handSkyAt(handSeen),target,handAir);handOver(handSkyAt(handSeen+1),t,a);target+=(t-target)*k;handAir+=(a-handAir)*k;dt=max(dt,handSkyStep);}
 if(handVeil||mode!=driftTo)driftAt=1;
 if(driftAt<1){driftAt=min(1.f,driftAt+dt/DriftSecs);const float k=driftAt*driftAt*(3-2*driftAt);simd_float4 t,a;handOver(driftFrom,t,a);target=t+(target-t)*k;handAir=a+(handAir-a)*k;}
 float cloudy=handAir.x,rain=handAir.y,fog=handAir.z,shade=handAir.w;
 if(opening97>=0)target=openingSea97();                 // 天还是晴的，浪大一些
#endif
 if(frontDemo){
    float u=fmodf(time,32.f);
    float bank=smoothRamp(2,9,u)*(1-smoothRamp(21,30,u));
    float storm=smoothRamp(6,14,u)*(1-smoothRamp(18,26,u));
    cloudy=.13f+.87f*bank;shade=.48f*bank+.52f*storm;
    rain=smoothRamp(7.5,13,u)*(1-smoothRamp(19,24,u));fog=.05f+.54f*storm;
    target={1.f-bank,bank*(1.f-storm),bank*storm,0};
 }
 if(showLines){day=1;gold=moon=0;p.skyTime={12,1,0,0};}
#ifdef VOYAGE97
 float seaBlend=(frame||restarting)?1-expf(-dt/(frontDemo?.66f:handVeil?.42f:1.47f)):1;
 float airBlend=(frame||restarting)?1-expf(-dt/(frontDemo?.44f:handVeil?.16f:.98f)):1;
#else
 float seaBlend=(frame||restarting)?1-expf(-dt/(frontDemo?.66f:1.47f)):1;
 float airBlend=(frame||restarting)?1-expf(-dt/(frontDemo?.44f:.98f)):1;
#endif
 spectrumMix+=(target-spectrumMix)*seaBlend;
 skyState+=(simd_float4{cloudy,rain,fog,shade}-skyState)*airBlend;
 float cells=fmodf(time,13.9f);
 float flash=(bell(cells,2.34f,.076f)+.39f*bell(cells,2.61f,.103f)
#ifdef VOYAGE97
               +.63f*bell(cells,10.24f,.136f))*skyState.y*.67f;
#else
               +.63f*bell(cells,10.24f,.136f))*skyState.y;
#endif
 float vapor=.52f*bell(displayHour,6.26f,1.18f);
 p.overcast=skyState.w;
 p.climate={skyState.x,skyState.y,min(1.f,skyState.z+vapor),flash};
#ifndef VOYAGE97
 // Optional world-space sun heading in the single-ship trial. All
 // surfaces, shadows, ocean and sky still use one and the same direction.
 if(Plating::forged(caravel) && !duel && !count && reviewAzimuth!=0.f){
    float a=reviewAzimuth*.01745329252f;
    float r=hypotf(dir.x,dir.z);
    dir.x=r*sinf(a);dir.z=r*cosf(a);
 }
#endif
 p.orbit={dir.x,dir.y,dir.z,spectrumMix.z};
 p.rough=simd_dot(spectrumMix,simd_float4{.16f,.65f,1,.43f});
 p.chop=simd_dot(spectrumMix,simd_float4{1.07f,1.22f,1.31f,1.18f});
 // Preserve wave energy while superposing independent phases.
 p.seaMix=simd_normalize(spectrumMix);
 if(getenv("LOG_CLIMATE") && frame>=45)
    fprintf(stderr,"SKY %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n",t,displayHour,day,gold,moon,p.rough,p.orbit.w,p.climate.x,p.climate.y,p.climate.z,p.climate.w,p.overcast);
 return state;
}
