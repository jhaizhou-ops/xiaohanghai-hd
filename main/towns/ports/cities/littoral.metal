float3 elminaView(Painting art,Picture cast,Picture gulls,float2 p,constant Scene &s){
    float x=p.x,y=p.y,t=s.t;
    float2 drift=0.;
    float water=0.;
    bool dock=placeOf(s)==11.;
    if(dock){
        // Keep all five yards rigid, turning very slightly around the
        // foot of the mainmast. The landing stair belongs to the wall.
        float angle=.00227*sin(.893*t)+.00071*sin(1.66*t+.4);
        float bottom=mix(701.,675.,smoothstep(342.,466.,x));
        float sail=(1.-smoothstep(1032.,1084.,x))*(1.-smoothstep(bottom-24.,bottom,y));
        drift=sail*float2((662.-y)*angle,(x-707.)*angle+.74*cos(t*.88));
        drift.x+=band(x,30.,312.)*band(y,20.,178.)*5.8*sin(.17*t);
        water=band(y,590.,692.)*(1.-smoothstep(169.,201.,x));
        water+=band(x,480.,601.)*band(y,507.,554.);
        water+=band(x,1031.,1096.)*band(y,490.,653.);
    }else{
        drift.x=skyReach(x,829.,1160.)*skyReach(y,-40.,306.)*11.4*sin(.147*t+.003*x);
        float tuft=band(x,30.,405.)*band(y,614.,733.)+band(x,1089.,1329.)*band(y,674.,796.);
        drift.y=tuft*1.08*(sin(.047*x+1.71*t)+.43*sin(.083*x+2.14*t));
    }
    float3 c=afternoon(harbourWater(art,p,t,water,drift),p,t);
    if(y>(dock?555.:447.))for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
        Ped k=s.people[j];float2 at=p;
        if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.053,1.,.957));continue;}
        float light=1.;
        if(dock){
            if(k.style.w==51.){
                at+=drift;
                if(at.y>643.||at.y>604.&&at.y<615.||abs(at.x-657.)<3.)continue;
            }
            if(x>1183.-.14*(y-847.))continue;
            light=mix(.79,1.,smoothstep(781.,819.,k.motion.y));
        }else{
            if(x>=1170.-.14*(y-523.)&&k.motion.y<660.)continue;
            if(k.motion.y<677. && x<814.)continue;
            if(x>1078.&&y>678.+.23*(x-1078.))continue;
            if(x<394.&&y>609.&&y<724.)continue;
            light=mix(.76,1.03,1.-smoothstep(653.,678.,k.motion.y)*smoothstep(911.,1026.,x-.46*(809.-y)));
            if(k.motion.y>=665.&&x<911.)light=.788;
        }
        c=townActor(cast,c,at,k,1.,light*float3(1.053,1.,.957));
    }
    if(y<191.&&dock)c=flight(gulls,c,p,t,3.7,23.,-117.,113.);
    return c;
}
// Eight sets of 48 poses; two wooden stands and all the joints of the
// worker are projected using the identical lens and ground planes.
float3 tradeCoast(Painting art,Picture cast,Picture gulls,float2 p,constant Scene &s){
    bool palm=padOf(s)==25,dock=placeOf(s)==11.;
    float x=p.x,y=p.y,t=s.t;
    float2 at=p;
    float sea=0.,wind=sin(.019*x+.97*t)+.55*cos(1.32*t+.029*y)+.24*sin(2.66*t+.01*x);
    float3 orig=art.sample(ink,p).rgb;
    float leaves=smoothstep(.009,.112,orig.g-orig.b);
    float3 c;
    if(palm&&dock){
        float cover=(1.-smoothstep(705.,751.,x))*(1.-smoothstep(667.,727.,y));
        float roll=.00214*sin(.89*t)+.0009*cos(t*1.43);
        at+=cover*float2((712.-y)*roll,.62*sin(t)+(x-400.)*roll);
        at.x+=skyReach(x,704.,1564.)*skyReach(y,-16.,245.)*16.3*sin(t*.113+.003*x);
        at.x+=leaves*(inside(p,1335.,574.,164.,77.)+inside(p,1232.,370.,201.,67.))*2.38*wind;
        sea=band(x,703.,1193.)*band(y,452.,726.);
        sea*=1.-smoothstep(967.,1087.,x)*smoothstep(593.,677.,y);
        sea+=band(y,587.,727.)*(1.-smoothstep(87.,108.,x));
        sea+=smoothstep(889.,913.,y)*(1.-smoothstep(1307.,1411.,x));
    }else if(palm){
        float fan=max(inside(p,269.,317.,245.,240.),inside(p,475.,222.,296.,266.));
        float tips=smoothstep(45.,260.,distance(p,float2(479.,157.)));
        at+=leaves*fan*tips*float2(3.86*wind,2.3*sin(t*1.7+.038*x));
        at.x+=skyReach(y,-18.,154.)*skyReach(x,798.,1391.)*15.*sin(.155*t+.004*y);
    }else if(dock){
        float dhow=band(x,356.,1048.)*band(y,101.,669.)*(1.-smoothstep(476.+.268*(x-303.),501.+.268*(x-303.),y));
        float roll=.0024*sin(t*.933);
        at+=dhow*float2((657.-y)*roll,.84*sin(1.231*t)+(x-766.)*roll);
        at.x+=skyReach(x,-15.,560.)*skyReach(y,-20.,286.)*8.65*sin(.201*t);
        sea=band(y,372.,653.)*(1.-smoothstep(280.,299.,x));
        sea=max(sea,band(x,294.,577.)*band(y,607.+.422*(x-304.),700.+.422*(x-304.)));
        sea=max(sea,band(x,1053.,1220.)*band(y,483.,591.));
        float dates=max(inside(p,1260.,694.,190.,134.),inside(p,1515.,747.,141.,125.));
        at+=dates*leaves*float2(3.47*wind,.941*cos(.052*x+.85*t));
        float boats=inside(p,326.,803.,128.,114.)*smoothstep(.036,.123,orig.b-orig.r);
        at.y+=.78*boats*cos(t*1.18);
    }else{
        at.x+=skyReach(x,589.,696.)*skyReach(y,-20.,211.)*7.5*sin(.26*t);
        float canopy=inside(p,1486.,363.,229.,238.);
        at+=leaves*canopy*float2(2.57*wind,1.1*cos(.02*x+t*1.15));
    }
    c=afternoon(harbourWater(art,p,t,sea,at-p),p,t);
    if(y>342.)for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
        Ped k=s.people[j];
        if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.034,1.,.969));continue;}
        if(abs(x-k.motion.x)>71.*k.motion.z)continue;
        int layer=int(k.style.w);
        float2 u=p;
        float brightness=1.;
        if(palm&&dock){
            if(layer==54){
                if(at.y>681.||abs(at.x-454.)<4.)continue;
                u=at;
            }
            // Trunks and fronds only: the sand is just as yellow, but bright.
            if(layer==55&&x<1512.&&y<743.&&dot(orig,float3(.333))<.66&&
               (orig.g-orig.r>.06||orig.g-orig.b>.045&&orig.g>orig.r))continue;
        }else if(palm){
            if(x>1367.||x>1350.&&y>729.)continue;
            if(x<574.&&y<743.+.484*(574.-x))continue;
            if(y>447.&&abs(x-(505.-.00037*(y-831.)*(y-831.)))<18.)continue;
            brightness=mix(1.02,.834,smoothstep(1184.,1266.,x));
        }else if(dock){
            if(layer==57){if(y>586.+.36*(x-700.)||abs(at.x-767.)<5.)continue;u=at;}
        }else{
            if(k.motion.y<711.&&x<558.)continue;
            if(x>1479.&&x<1594.&&y<859.&&orig.r<.44)continue;
            brightness=mix(.761,1.,smoothstep(676.,737.,x+.8*(y-729.)));
        }
        c=townActor(cast,c,u,k,1.,brightness*float3(1.034,1.,.969));
    }
    if(y<176.){
        c=flight(gulls,c,p,t,5.17,24.,-101.,99.);
    }
    return c;
}
