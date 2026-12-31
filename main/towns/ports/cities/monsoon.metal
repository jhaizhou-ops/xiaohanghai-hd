// Each plate supplies a local mask. Coordinates refer to the painting,
// including the part covered by the HUD when gameplay is at rest.
float3 monsoon(Painting art,Picture cast,Picture gulls,float2 p,constant Scene &s){
    float x=p.x,y=p.y,t=s.t;
    bool dock=placeOf(s)==11.,india=padOf(s)==29,beach=padOf(s)==31;
    float3 original=art.sample(ink,p).rgb;
    float2 shift=0.;
    float sea=0.;
    float wind=sin(.021*x+.87*t)+.49*cos(1.36*t+.021*y)+.32*sin(2.43*t+.018*x);
    float green=smoothstep(.012,.084,original.g-original.b);
    if(india&&dock){
        float roll=.0021*sin(t*.843)+.00053*sin(t*1.486);
        float hull=(1.-smoothstep(701.,774.,x))*(1.-smoothstep(821.,848.,y));
        shift=hull*float2((765.-y)*roll,.73*cos(.913*t)+(x-425.)*roll);
        sea=band(y,599.,852.)*(1.-smoothstep(1220.,1230.,x));
        if(x>772.&&y>656.)sea*=1.-smoothstep(771.,778.,x)*smoothstep(656.+.21*max(x-939.,0.),663.+.21*max(x-939.,0.),y);
        sea*=1.-smoothstep(133.,177.,x)*(1.-smoothstep(650.,678.,x))*(1.-smoothstep(791.,837.,y));
        shift.x+=skyReach(x,965.,1198.)*skyReach(y,-15.,295.)*10.7*sin(.117*t);
    }else if(india){
        shift.x=skyReach(x,532.,1304.)*skyReach(y,-22.,102.)*9.27*sin(.163*t);
        shift+=green*inside(p,839.,271.,77.,58.)*float2(2.97*wind,1.59*cos(t*1.1+.055*x));
    }else if(beach&&dock){
        float hull=band(x,268.,939.)*band(y,38.,521.);
        float roll=.00286*sin(.82*t)+.0008*cos(1.34*t+.85);
        shift=hull*float2((497.-y)*roll,.921*cos(.866*t)+(x-617.)*roll);
        float head=inside(p,169.,508.,247.,207.)+inside(p,474.,707.,260.,194.)+inside(p,856.,841.,173.,205.);
        head+=inside(p,1469.,99.,285.,191.);
        shift+=head*green*float2(3.59*wind,1.51*sin(.033*x+t*1.58));
        shift.x+=skyReach(x,930.,1269.)*skyReach(y,-17.,288.)*14.8*sin(.13*t+.002*y);
        float shore=786.-.29*(x-970.)-.00031*max(0.,x-1289.)*max(0.,x-1289.);
        sea=band(y,344.,shore)*(1.-smoothstep(1341.,1554.,x));
        sea*=smoothstep(.013,.079,original.b-original.r);
        sea*=1.-band(x,305.,931.)*(1.-smoothstep(501.,514.,y));
    }else if(beach){
        shift.x=skyReach(x,838.,1270.)*skyReach(y,-4.,105.)*11.*sin(.14*t);
        shift+=green*inside(p,410.,75.,228.,97.)*float2(2.4*wind,1.04*sin(t*.974+.03*x));
        shift.y+=1.13*wind*band(x,22.,384.)*band(y,284.+.166*x,345.+.166*x);
    }else if(dock){
        float roll=.00288*cos(t*.862);
        shift=band(x,523.,993.)*band(y,11.,371.)*float2((332.-y)*roll,(x-712.)*roll+.57*sin(t*.864));
        float leaves=inside(p,439.,184.,136.,136.)+inside(p,1159.,85.,223.,167.);
        shift+=leaves*green*float2(wind*2.76,1.37*sin(t*1.54+.04*x));
        float left=max(419.,600.-.44*(y-309.));
        float right=842.+1.97*(y-422.);
        sea=band(y,368.,729.)*band(x,left,max(803.,right));
        sea=max(sea,smoothstep(720.,731.,y)*band(x,892.,right));
        sea*=1.-inside(p,1245.,648.,198.,62.);
        sea*=1.-protectedLine(p,float2(711,675),float2(719,755),10.);
        sea*=1.-protectedLine(p,float2(928,368),float2(933,473),6.);
        shift.y+=inside(p,1162.,675.,95.,31.)*.85*sin(t*1.08);
    }else{
        float tips=inside(p,805.,153.,277.,223.)+inside(p,520.,343.,295.,213.);
        shift+=green*tips*float2(3.11*wind,1.46*cos(t*1.61+.02*x));
        shift.x+=skyReach(x,936.,1330.)*skyReach(y,-8.,164.)*11.4*sin(.144*t);
        shift.x+=wind*band(x,1274.,1647.)*band(y,530.,604.)*1.37;
    }
    float3 c=afternoon(harbourWater(art,p,t,sea,shift),p,t);
    if(y>241.)for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
        Ped k=s.people[j];
        if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.03,1.,.965));continue;}
        int layer=int(k.style.w);
        if(layer>=70){
            if(layer==71&&y>903.+.17*abs(x-777.))continue;
            c=folkActor(cast,c,p,k,1.,float3(1.02,1.,.96));
            continue;
        }
        if(abs(x-k.motion.x)>70.*k.motion.z)continue;
        float2 u=p;
        float light=1.;
        if(india&&dock){
            if(layer==51){
                u+=shift;
                if(u.y>654.||abs(u.x-301.)<4.||abs(u.y-619.)<3.)continue;
            }
            if(layer==52&&x>1231.)continue;
            if(layer==53&&inside(p,751.,879.,33.,34.)>.02)continue;
        }else if(india){
            if(x>=1326.+.15*(y-423.))continue;
            light=mix(1.04,.83,smoothstep(1061.,1118.,x+.86*(y-546.)));
        }else if(beach&&dock){
            if(layer==51||layer==52){
                u+=shift;
                if(u.y>(layer==51?408.:432.)||abs(u.x-587.)<5.||abs(u.x-666.)<3.)continue;
            }else{
                if(x<972.&&green>.34)continue;
                if(k.motion.y<775.+.68*(k.motion.x-984.)&&y>770.&&y<896.&&x>983.&&x<1162.&&original.r<.541)continue;
            }
        }else if(beach){
            if(x>=1217.&&y>568.||x>=1424.||abs(x-1246.)<7.)continue;
            if(layer==54&&x<282.&&y>626.-.055*x)continue;
            if(layer==55&&y>569.-.036*(x-697.))continue;
            if(layer==54||layer==55)light=.74;
            // 屋里走过的人，只在门洞里看得见
            if(layer==56){if(x<192.5||x>322.5||x<289.&&y>626.-.055*x)continue;light=.42;}
            if(layer==57){if(x<998.||x>1064.||x<1043.&&y>569.-.036*(x-697.))continue;light=.42;}
        }else if(dock){
            if(layer==51){
                u+=shift;
                if(u.y>299.2||abs(u.x-726.)<4.)continue;
            }
            if(layer==55)light=.764;
            if(layer==54){
                light=mix(.83,1.,smoothstep(398.,535.,y));
            }
        }else{
            if(layer==55&&y>733.)continue;
            if(layer==54&&y>654.)continue;
            if(layer==1){ // BRIDGE from tracks.h
                if(x<232.&&green>.36||x>1194.)continue;
                if(protectedLine(p,float2(660,470),float2(761,886),13.)>.47||
                   protectedLine(p,float2(855,466),float2(797,882),10.)>.47)continue;
                if(y<792.&&x>835.||x>876.&&x<921.)continue;
                if(x>=922.&&x<=1089.&&y>710.&&original.r<.465)continue;
            }
            light=layer==54||layer==55?.801:layer==56?.91:1.;
        }
        c=townActor(cast,c,u,k,1.,light*float3(1.047,1.,.966));
    }
    if(dock&&y<224.){
        c=flight(gulls,c,p,t,6.34,24.91,97.,124.);
    }
    return c;
}
