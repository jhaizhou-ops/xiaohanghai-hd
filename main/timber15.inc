// A broken ochre strake laid over the actual hull planks, no separate floating ribbon.
if(fittedRig(p.hull)||((eastBattery(p.hull)||arabHull(p.hull)||yard34(p.hull))&&(m==10||m==12))){
 float2 xy=P.xy;
#ifdef FORGE_SHIP
 float2 dr=float2(9.);                                      // 炮口在哪儿船自己知道，不照旧船的炮窗表
#else
 float2 dr=eastBattery(p.hull)?float2(0):isGalleon(p.hull)?nearestGalleon(xy,p.hull):p.hull==29?nearest14(xy):nearest15(xy);
#endif
 float2 q15=float2(P.x+.42*P.z,P.y+.12*P.z);
 float broad15=grit15(q15*float2(.073,.13),noise);
 float pores15=grit15(q15*float2(.71,1.72),noise);
 float run15=grit15(float2(P.x+.13*P.z+.035*sin(P.y*8.),P.y*.14)*.88,noise);
 float flank15=smoothstep(.45,.90,side)*smoothstep(1.12,2.65,abs(P.z));
 float4 scuff15=float4(craft.sample(aniso,float2(P.x*.11+.02*P.z,P.y*.16),1));
 float rain15=smoothstep(.30,.94,scuff15.g+.12*run15);
 float rough15=saturate(.6*broad15+.23*pores15+.3*run15-.04);
 if(m==1&&flank15>0.&&P.y<4.98){
    float curve15=deckSheer(P.x,p);
    float rows=(P.y-curve15-.14)/.305;
    float row=floor(rows);
    float seed=boardSeed(row,floor(P.x/4.8+boardSeed(row,4.)));
    float band=abs(dr.y-(isGalleon(p.hull)?.04:.26)*curve15+.009*(pores15-.5));
    float border=1.-smoothstep(.544,.588,band);
    border*=1.-smoothstep(14.18,15.1,abs(P.x));
    if(!p.hull)border*=1.-smoothstep(11.18,12.85,abs(P.x));
    float seams=abs(fract(rows+.5)-.5);
    float aa=fwidth(rows);
    float shadow=(1.-smoothstep(.008,.032+.46*aa,seams))*(1.-smoothstep(.16,.72,aa));
    float4 fibres=float4(craft.sample(aniso,float2(P.x*.175+seed,rows*.163),0));
    float end=abs(fract((P.x+.41*P.z)/4.8+boardSeed(row,4.)+.5)-.5);
    float scarf=(1.-smoothstep(.001,.004+.6*fwidth(end),end))*(1.-smoothstep(.04,.15,fwidth(end)));
    float nib=length(float2((end-.016)*4.8,(seams-.21)*.305));
    float nail=(1.-smoothstep(.010,.022+.38*fwidth(P.x),nib))*(1.-smoothstep(.025,.09,fwidth(P.x)));
    float edge=1.-smoothstep(.025,.123,seams);
    float chipped=smoothstep(.7,.944,rough15+.35*(fibres.g-.5)+.093*edge+.12*abs(dr.y));
    float3 oak15=base*float3(1.23,1.144,1.026)+float3(.022,.011,.005);
    float3 ochre=mix(float3(.631,.405,.212),float3(.939,.728,.411),.5*seed+.5*broad15);
    if(p.hull==29)ochre=mix(float3(.64,.505,.324),float3(.964,.846,.596),.5*seed+.5*broad15);
    if(!p.hull)ochre=mix(float3(.49,.205,.085),float3(.915,.612,.253),.46*seed+.54*broad15);
    if(p.hull==5)ochre=mix(float3(.59,.42,.255),float3(.99,.828,.58),.41*seed+.59*broad15);
    if(const uint fame=p.crest.x>>4&3u)ochre=fame==3u?mix(float3(.078,.070,.070),float3(.135,.122,.118),.5*seed+.5*broad15):fame==2u?mix(float3(.085,.094,.094),float3(.20,.215,.205),.5*seed+.5*broad15):mix(float3(.40,.050,.036),float3(.56,.085,.055),.5*seed+.5*broad15);      // 终极船的炮甲板不留木色
    if(shellOf(p)>4u)ochre=oak15*(.96+.16*seed);                    // 船厂卖的新船木色各不相同，炮窗一带不刷这道旧赭漆，只留新旧深浅
    float weather=1.+.88*(fibres.r-.51)+.13*(pores15-.5)+.22*(seed-.5);
    float curl=saturate(.37*pores15+.55*scuff15.g+.12*run15+.085*edge);
    float peel=smoothstep(.675,.787,curl+.068*abs(dr.y)+.07*exp(-abs(abs(dr.x)-.446)*18.));
    float3 coat=mix(ochre*weather,oak15,.81*chipped);
    coat*=float3(1.06,1.014,.938)*(1.+.54*(scuff15.r-.49));
    coat=mix(coat,float3(.315,.165,.077)*weather,peel*.64);
    coat+=float3(.115,.104,.077)*smoothstep(.615,.676,curl)*(1.-peel)*edge;
    float nick=smoothstep(.69,.815,scuff15.g+.125*rough15+.085*edge);
    oak15=mix(oak15,oak15*1.27+float3(.087,.05,.023),nick*.63);
    oak15*=1.+.34*(scuff15.r-.45);
    base=mix(base,mix(oak15,coat,border),flank15);
    base*=1.-flank15*(.31*shadow+.26*scarf+.38*nail);
    float2 d=abs(dr)-float2(.445,.39);
    float near=length(max(d,float2(0)));
    float outline=exp(-near*16.);
    float apron=exp(-near*4.8)*smoothstep(-.15,.40,dr.y);
    float dirt=smoothstep(.38,.81,rough15+.20*run15);
    float hinges=exp(-abs(abs(dr.x)-.266)*23.)*smoothstep(.08,.39,-dr.y)*exp(-1.68*max(.0f,-dr.y-.42));
    float drain=hinges*(.26+.52*run15+.73*rain15);
    drain+=exp(-abs(abs(dr.x)-.341+.018*(pores15-.5))*18.)*smoothstep(.24,.49,-dr.y)*rain15;
    float area=1.-smoothstep(13.51,14.06,abs(P.x));
    float live=p.hull==29?step(2.f,abs(P.x))*step(abs(P.x),8.84f):step(4.f,abs(P.x))*step(abs(P.x),7.93f);
    float smoke=area*apron*(.155+.37*live)*(.33+.81*dirt);
    base=mix(base,float3(.227,.095,.033),.44*area*drain);
    base*=1.-area*(.19*outline+.056*run15+.048*dirt)-smoke;
    float anchor=exp(-1.8*abs(P.x-13.67+.16*sin(1.7*P.y)))*smoothstep(.56,2.21,P.y);
    base=mix(base,float3(.213,.101,.056),.49*anchor*run15);
    float tideLine=P.y+.16*(pores15-.5)+.43*(broad15-.5);
    float saltEdge=exp(-abs(tideLine-.44)*4.35);
    float soaked=1.-smoothstep(.033,.958,tideLine);
    base=mix(base,float3(.174,.199,.115),.39*soaked*dirt);
    base+=float3(.102,.099,.076)*saltEdge*(.14+.87*run15);
    float barnacle=smoothstep(.64,.827,scuff15.g+.19*pores15);
    base+=saltEdge*float3(.27,.24,.17)*barnacle;
    base*=1.-.25*soaked;
    base*=1.-.105*rain15*smoothstep(.17,.63,-dr.y);
    gloss+=.054*soaked;
    gloss*=1.-.54*chipped;
 }else if(m==1 && side<.42){
    float foot=length(float2((P.x-4.73)*.43,P.z));
    float beneath=1.-smoothstep(.49,1.29,foot);
    float mast=min(length(P.xz-float2(-.5,0)),min(length(P.xz-float2(10.9,0)),length(P.xz-float2(-11.7,0))));
    if(p.hull==29)mast=min(length(P.xz),min(length(P.xz-float2(10.8,0)),length(P.xz-float2(-11.3,0))));
    if(isGalleon(p.hull))mast=min(abs(P.x+.8),min(abs(P.x-10.23),abs(P.x+11.32)))+.6*abs(P.z);
    float shade15=.35*beneath+.48*exp(-1.91*mast);
    base*=float3(.94,.93,.91)*(.89+.18*broad15+.19*(pores15-.5)-shade15);
 }else if(m==10){
    float4 iron15=float4(craft.sample(aniso,float2(P.z*.62,P.x*.91+P.y*.44),2));
    float pit=smoothstep(.54,.95,iron15.g+.32*rough15);
    float bore=float(base.r<.1);
    finishN=normalize(N+.23*(q.b*(iron15.a-.5)+q.a*(iron15.b-.5)));
    base=mix(base*float3(.86,.896,.907),float3(.216,.124,.059),pit*.38);
    base*=.83+.49*(iron15.r-.48)+.17*broad15;
    base=mix(base,float3(.014,.011,.009),bore);
    hardness=33.+41.*(1.-pit);gloss=(.51-.19*pit)*(1.-bore);
    float glancing=powr(1.-saturate(dot(N,V)),2.f);
    base+=float3(.115,.125,.135)*(1.-bore)*(glancing+.30*saturate(localN.y))*(.81+.36*rough15);
    base*=1.-.26*abs(localN.z);
    float ridge=exp(-abs(v.x-.757)*48.)+exp(-abs(v.x-.436)*56.)+.75*exp(-abs(v.x+.032)*45.);
    float high=powr(saturate(dot(localN,normalize(float3(-.42,.89,.11)))),7.f);
    float scale15=smoothstep(.34,.82,v.x);
    float fleck=smoothstep(.56,.87,iron15.r+.22*iron15.g);
    base+=float3(.23,.193,.134)*ridge*(.67+.46*fleck)*(1.-bore);
    base+=float3(.22,.239,.262)*(.86+.36*fleck)*high*(1.-bore);
    base*=.71+.27*scale15+.18*(iron15.g-.45);
    ao=clamp(ao+.16*scale15*(1.-bore),.065,1.);
    ao*=1.-.83*bore;
 }else if(m==11||m==12){
    float2 t15=m==11?v:q15;
    float4 fibres=float4(craft.sample(aniso,float2(.3*t15.x,t15.y*.99),0));
    float chip=smoothstep(.57,.94,pores15*.47+fibres.g*.41+.22*rough15);
    base=mix(base,float3(.248,.126,.054),chip*.47);
    base*=1.005+.68*(fibres.r-.51)+.20*(broad15-.5);
    if(m==11){
       float f=abs(fract((t15.y-.14)/.304+.5)-.5);
       float drop=exp(-abs(abs(dr.x)-.265)*37.)*exp(-max(0.f,.38-dr.y)*1.81);
       float4 flakes=float4(craft.sample(aniso,t15*float2(.135,.244),1));
       float water=smoothstep(.54,.81,flakes.g+.17*rough15);
       base*=1.-.26*drop*(.5+run15)-.074*(1.-smoothstep(.0,.1,f))+.58*(flakes.r-.48);
       base=mix(base,float3(.312,.137,.064),.34*water);
       if(base.g<base.r*.53)base*=float3(1.27,1.13,1.07);
    }
    if(m==12)base*=.91;
    gloss=.025+.042*broad15;hardness=26.;
    finishN=normalize(N+.22*(q.b*(fibres.a-.5)+q.a*(fibres.b-.5)));
 }else if(m==3){
    float turn=dot(P,float3(23.,39.,29.));
    float braid=sin(turn)*(1.-smoothstep(.94,3.9,fwidth(turn)));
    base*=float3(1.15,1.06,.92)*(.91+.14*braid+.19*(broad15-.5));
    gloss=.016;
 }else if(m==0 || m==2){
    base*=.91+.16*(pores15-.5)+.16*broad15;
    if(m==0&&base.r<.47&&P.y<8.5){
       base*=1.+.48*(scuff15.r-.5);
       base+=float3(.095,.051,.025)*smoothstep(.61,.80,scuff15.g+.14*rough15);
    }
    gloss*=.66;
 }
}
