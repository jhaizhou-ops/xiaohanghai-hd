// Presentation clock independent of navigation time. Sea and cloud states
// approach new targets continuously, including when W is pressed repeatedly.
float hour=getenv("HOUR")?atof(getenv("HOUR")):12.5f;
float dayLength=getenv("DAY_CYCLE")?max(.0f,float(atof(getenv("DAY_CYCLE")))):0;
float cycleSeconds=dayLength>0?dayLength:128.f;
bool frontDemo=getenv("FRONT")!=nullptr;
simd_float4 spectrumMix{},skyState{};
float displayHour=0,clockBias=0,elapsedVoyage=0,clockBase=0;
bool manualTime=false;
static float smoothRamp(float a,float b,float x){
 float u=clamp((x-a)/(b-a),0.f,1.f);return u*u*(3.f-2.f*u);
}
static float bell(float t,float c,float width){float a=(t-c)/width;return expf(-a*a);}
int climateStep(int mode,float t,float dt,unsigned frame){
 // A hull or formation change restarts navigation and prerolls 45 frames.
 // Keep the previous atmosphere fixed during that preroll.
 if(!frame)clockBase=elapsedVoyage;
 bool restarting=clockBase>0 && frame<45;
 t=clockBase+(restarting?0.f:t);
 if(frame>=45)elapsedVoyage=t;
 if(restarting)dt=0.f;
 float local=hour+clockBias+(dayLength>0?t*24.f/dayLength:0);
 if(!frame && !restarting && mode==3 && !manualTime && !getenv("HOUR") && !dayLength){hour=17.76f;local=hour;}
 displayHour=local-floorf(local/24.f)*24.f;
 constexpr float tau=6.28318531f;
 float sun=sinf(tau*(displayHour-6)/24.f);
 float east=cosf(tau*(displayHour-6)/24.f);
 float day=smoothRamp(-.16f,.105f,sun);
 float gold=smoothRamp(-.125f,.038f,sun)*(1.f-smoothRamp(.085f,.48f,sun));
 float moon=1.f-smoothRamp(-.47f,-.088f,sun);
 p.skyTime={displayHour,day,gold,moon};
 // Fixed camera facing the forward horizon. Slide along the horizon in
 // twilight, with the moon on a separate rising/setting arc.
 float az=(-.46f*east-.055f)*day+(1-day)*(.395f+.085f*east);
 float altitude=.048f+.46f*max(0.f,sun)+.052f*moon;
 // From the eastern horizon, climb over the coast, then move behind
 // the eye at local noon. Retain the original twilight and moon bearings.
 float high=smoothRamp(.26f,.93f,sun);
 simd_float3 dir=simd_normalize(simd_float3{az-.81f*east*high,altitude+.419f*high,1.f-1.68f*high});
 float time=max(0.f,t);
 int state=mode==4?2:mode==5?3:mode;
 float cloudy=(float[]){.14,.56,1.,.30,.85,.59}[mode];
 float rain=state==2?.94f:0.f;
 float fog=mode==5?.95f:mode==2?.57f:mode==1?.17f:.044f;
 float shade=(float[]){.0,.31,1.,.07,.85,.46}[mode];
 simd_float4 target=0;
 target[state]=1;
 if(mode==4){
    float k=fmodf(time,15.f);
    shade=smoothRamp(1.35f,5.65f,min(k,15.f-k));
    cloudy=.36f+.64f*shade;rain=shade;fog=.15f+.39f*shade;
 }
 if(frontDemo){
    float u=fmodf(time,32.f);
    float bank=smoothRamp(2,9,u)*(1-smoothRamp(21,30,u));
    float storm=smoothRamp(6,14,u)*(1-smoothRamp(18,26,u));
    cloudy=.13f+.87f*bank;shade=.48f*bank+.52f*storm;
    rain=smoothRamp(7.5,13,u)*(1-smoothRamp(19,24,u));fog=.05f+.54f*storm;
    target={1.f-bank,bank*(1.f-storm),bank*storm,0};
 }
 if(showLines){day=1;gold=moon=0;p.skyTime={12,1,0,0};}
 float seaBlend=(frame||restarting)?1-expf(-dt/(frontDemo?.66f:1.47f)):1;
 float airBlend=(frame||restarting)?1-expf(-dt/(frontDemo?.44f:.98f)):1;
 spectrumMix+=(target-spectrumMix)*seaBlend;
 skyState+=(simd_float4{cloudy,rain,fog,shade}-skyState)*airBlend;
 float cells=fmodf(time,13.9f);
 float flash=(bell(cells,2.34f,.076f)+.39f*bell(cells,2.61f,.103f)
               +.63f*bell(cells,10.24f,.136f))*skyState.y*.67f;
 float vapor=.52f*bell(displayHour,6.26f,1.18f);
 p.overcast=skyState.w;
 p.climate={skyState.x,skyState.y,min(1.f,skyState.z+vapor),flash};
 p.orbit={dir.x,dir.y,dir.z,spectrumMix.z};
 p.rough=simd_dot(spectrumMix,simd_float4{.16f,.65f,1,.43f});
 p.chop=simd_dot(spectrumMix,simd_float4{1.07f,1.22f,1.31f,1.18f});
 // Preserve wave energy while superposing independent phases.
 p.seaMix=simd_normalize(spectrumMix);
 if(getenv("LOG_CLIMATE") && frame>=45)
    fprintf(stderr,"SKY %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n",t,displayHour,day,gold,moon,p.rough,p.orbit.w,p.climate.x,p.climate.y,p.climate.z,p.climate.w,p.overcast);
 return state;
}
