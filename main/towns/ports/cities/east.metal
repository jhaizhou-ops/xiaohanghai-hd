bool redGate(float2 p){
    float x=p.x,y=p.y;
    if(y<483.&&x>=817.&&x<=1073.)return true;
    if(y<516.&&x>=681.&&x<=1226.&&(x<846.||x>1050.))return true;
    if(y<682.&&(abs(x-694.)<12.||abs(x-1211.)<12.))return true;
    return y<693.&&(abs(x-839.)<14.||abs(x-1058.)<14.);
}
float3 eastView(Painting art,Picture cast,Picture birds,float2 p,constant Scene &s){
    bool dock=placeOf(s)==11.,lake=padOf(s)==35,bay=padOf(s)==37;
    float x=p.x,y=p.y,t=s.t;
    float3 orig=art.sample(ink,p).rgb;
    float foliage=smoothstep(.054,.142,orig.g-orig.b);
    float blue=smoothstep(.022,.127,orig.b-orig.r);
    float wind=sin(.026*x+.98*t)+.45*sin(.034*y+1.24*t)+.23*cos(.049*x+2.54*t);
    float2 shift=0.;
    float water=0.;
    if(lake&&dock){
        float leaf=inside(p,141.,476.,269.,288.)*foliage;
        shift=leaf*float2(3.35*wind,1.7*sin(.027*x+.834*t));
        float sway=.00261*sin(.78*t);
        shift+=band(x,1184.,1622.)*band(y,-12.,360.)*float2((345.-y)*sway,.71*sin(t*.88)+(x-1372.)*sway);
        shift.x+=skyReach(x,38.,1148.)*skyReach(y,-26.,168.)*13.*sin(.142*t+.004*y);
        water=blue*band(x,400.,790.)*band(y,301.,507.)*(1.-smoothstep(618.,646.,x)*smoothstep(373.,398.,y));
        water*=1.-smoothstep(417.+.54*(x-393.),427.+.54*(x-393.),y);
        water+=blue*band(x,1293.,1661.)*band(y,354.,408.);
    }else if(lake){
        float leaf=inside(p,793.,420.,273.,247.)*foliage;
        shift=leaf*float2(2.98*wind,1.7*sin(.039*y+t));
        shift.x+=skyReach(x,170.,1120.)*skyReach(y,-32.,163.)*15.1*cos(.143*t+.0017*x);
        float banner=band(y,715.,841.)*band(x,1009.,1037.);
        shift.x+=banner*2.2*sin(.036*y-t*1.4)*smoothstep(712.,834.,y);
    }else if(bay&&dock){
        float roll=.00128*cos(t*.894);
        shift=band(x,810.,1699.)*band(y,-21.,620.)*float2((590.-y)*roll,.51*sin(.71*t)+(x-1150.)*roll);
        shift+=inside(p,426.,293.,116.,89.)*foliage*float2(2.49*wind,1.51*cos(t*.89+.034*x));
        shift.x+=skyReach(x,773.,1088.)*skyReach(y,-21.,84.)*10.*cos(.148*t);
        water=blue*band(x,642.,1689.)*band(y,747.,916.);
        water+=blue*band(x,707.,811.)*band(y,548.,640.);
        water+=blue*band(x,1458.,1679.)*band(y,576.,751.);
    }else if(bay){
        float tips=inside(p,354.,222.,222.,168.)+inside(p,1285.,302.,102.,99.);
        shift=foliage*tips*float2(3.64*wind,1.08*cos(.034*x+t*1.24));
        shift.x+=skyReach(x,600.,1221.)*skyReach(y,-11.,162.)*14.*sin(.126*t+.003*x);
    }else if(dock){
        float roll=.00195*sin(.843*t);
        shift=band(x,687.,1691.)*band(y,-18.,501.)*float2((481.-y)*roll,(x-1176.)*roll+.92*cos(.94*t));
        shift.x+=skyReach(x,-21.,631.)*skyReach(y,-6.,141.)*10.*cos(.162*t);
        float sea=band(x,195.,940.)*band(y,392.,535.);
        sea+=band(x,579.,1691.)*band(y,534.,700.);
        sea+=band(x,225.,583.)*band(y,684.,729.);
        sea+=band(x,1078.,1682.)*band(y,497.,537.);
        water=blue*min(sea,1.)*(1.-smoothstep(1296.,1421.,x)*smoothstep(609.,668.,y));
        shift.y+=.78*sin(t*.934)*band(x,811.,1216.)*band(y,698.,813.);
    }else{
        shift.x=skyReach(x,510.,1242.)*skyReach(y,-14.,210.)*14.6*cos(t*.138+.003*x);
        shift.y=band(x,652.,746.)*band(y,471.,508.)*.53*sin(t*1.06);
    }
    float3 c=afternoon(harbourWater(art,p,t,water,shift),p,t);
    if(y>166.)for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
        Ped k=s.people[j];
        if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.03,1.,.965));continue;}
        float2 u=p;
        int layer=int(k.style.w);
        float feet=k.motion.y,h=k.motion.z;
        if(abs(x-k.motion.x)>100.*h||y<feet-143.*h||y>feet+31.*h)continue;
        float light=1.;
        if(lake&&dock){
            if(feet<696.&&redGate(p))continue;
            if(layer==51){
                if(abs(x-314.)<6.||abs(x-442.)<6.||foliage>.33&&y<729.)continue;
                light=.816;
            }
            if(layer==52&&(x<539.||x>=1302.&&x<=1502.||x>=886.&&x<=939.&&y>577.))continue;
        }else if(lake){
            if(layer==54){
                // 栏杆是红的，格子空当里看得见腿
                float top=x<650.?486.-.066*(x-200.):477.;
                if(y>top+33.||y>top&&orig.r-orig.g>.08||abs(x-288.)<5.)continue;
                light=.731;
            }else if(layer==55){
                if(x<271.&&(y>=685.||y<626.&&orig.r>.38))continue;
                if(x>=1057.&&(y<=725.||y>814.||abs(x-1250.)<6.))continue;
                light=.819;
            }else{
                if(feet<850.&&(abs(x-(816.5-.04*(y-671.)))<10.+.1*abs(y-671.)&&y>=628.||
                    x>561.&&x<1021.&&y<645.&&foliage>.38))continue;
                if(x>1005.&&x<1041.&&y>=703.&&y<=846.&&feet<872.)continue;
                light=mix(.849,1.,smoothstep(690.,788.,y+.13*(x-397.)));
            }
        }else if(bay&&dock){
            if(layer==54||layer==55){
                u+=shift;
                if(u.y>(layer==54?484.:551.)||abs(u.x-915.)<6.)continue;
            }
            if(layer==58&&x<546.&&y<405.&&foliage>.33)continue;
        }else if(bay){
            if(feet<552.&&(x<859.||x>=895.))continue;
            light=mix(.728,1.024,smoothstep(742.,784.,x+.39*(y-662.)));
        }else if(dock){
            if(layer==54||layer==55){
                u+=shift;
                if(layer==54){                       // 栏杆后面，立柱空当里透出天的地方看得见腿
                    float3 rail=art.sample(ink,u).rgb;
                    if(u.y>262.||u.y>221.&&rail.b<rail.r+.02)continue;
                }else if(u.y>329.5+.035*(u.x-1250.))continue;
                if(abs(u.x-1081.)<6.)continue;
            }
            if(layer==56){u+=shift;if(u.y>789.+.124*(x-806.))continue;}
            if(layer==52&&x<161.&&y<581.)continue;
            if(layer==53&&x<204.)continue;
            // 码头前沿的过路人：左边走到近屋墙后和檐下，右边走到近处瓦顶后
            if(layer==57&&(x<(y>823.?198.6:237.-(y-799.5)*1.6)||x>1107.8+(940.5-y)*.77))continue;
        }else{
            if(x>=1264.&&feet<745.)continue;           // 右屋角柱
            if(x<1061.5&&feet<609.5)continue;          // 远处横街的左屋角
            light=mix(1.,.804,smoothstep(1152.,1221.,x+.93*(y-652.)));
        }
        c=townActor(cast,c,u,k,1.,light*float3(1.024,1.,.955));
    }
    if(dock&&y<175.)c=flight(birds,c,p,t,5.33,24.56,-111.,94.);
    return c;
}
