// Shared actor projection in 1672x941 painting coordinates. Each composition
// supplies its own foreground mask, shadow and attachment to moving objects.
float3 townActor(Picture people,float3 c,float2 p,Ped k,float fade,float3 hue){
    return folkActor(people,c,p,k,fade,hue);
}
float protectedLine(float2 p,float2 a,float2 b,float width){
    float2 ab=b-a;
    float2 d=p-a-clamp(dot(p-a,ab)/dot(ab,ab),0.,1.)*ab;
    return 1.-smoothstep(width,width+4.,length(d));
}
float3 harbourWater(Painting art,float2 p,float t,float sea,float2 drift){
    float sparkle=0.;
    if(sea>0.){
        float a=sin(.042*p.x+.37*p.y+t*1.08+1.67*sin(.037*p.y+.63*t));
        float b=cos(.076*p.x-.93*p.y+1.59*t+.72*sin(.02*p.x+.63*t));
        float wave=sin(.012*p.x+.11*p.y+t*.68);
        drift+=sea*float2(1.57*a+1.04*b+1.26*wave,.63*a+.54*b);
        sparkle=sea*(.127*smoothstep(2.34,2.94,a+b+wave)+.013*(a+wave));
    }
    return art.sample(ink,p+drift).rgb+sparkle*float3(.95,1.,1.);
}
float3 afternoon(float3 c,float2 p,float t){
    c=mix(c,float3(dot(c,float3(.285,.594,.121))),.135);
    float glow=.989+.013*cos(.004*p.x+.0031*p.y+t*.408+.32*cos(.73*t));
    return saturate(c*float3(.986,.997,1.013)*glow);
}
float3 sevilla(Painting art,Picture cast,Picture gulls,float2 p,constant Scene &s){
    float x=p.x,y=p.y,t=s.t;
    float3 c;
    if(placeOf(s)==11.){
        // Protect the two bow stays, mast, boat and the white stone merlons.
        float high=1.-smoothstep(805.,830.,y);
        float sea=band(y,378.,852.)*high;
        if(y<462.&&x<468.)sea*=smoothstep(445.,462.,y);
        // Exact stays, spars, and the sheer line share the same rig
        // displacement. Never run a refraction sample across a line.
        if(sea>.0){
            sea*=1.-smoothstep(940.,961.,x);
            if(x>424.&&y<650.){
                sea*=1.-protectedLine(p,float2(450,474),float2(828,632),16.);
                sea*=1.-protectedLine(p,float2(501,495),float2(674,334),7.);
                sea*=1.-protectedLine(p,float2(526,501),float2(542,544),5.);
                sea*=1.-protectedLine(p,float2(612,549),float2(873,331),8.);
                sea*=1.-protectedLine(p,float2(634,554),float2(878,332),8.);
                sea*=1.-protectedLine(p,float2(614,547),float2(965,495),5.);
                sea*=1.-protectedLine(p,float2(615,548),float2(835,605),5.);
                sea*=1.-protectedLine(p,float2(821,604),float2(961,333),7.);
                sea*=1.-protectedLine(p,float2(859,604),float2(977,333),7.);
            }
            sea*=1.-protectedLine(p,float2(537,522),float2(848,692),6.);
            sea*=1.-smoothstep(685.,704.,x)*smoothstep(575.,599.,y);
            sea*=1.-protectedLine(p,float2(283,790),float2(472,612),9.);
            sea*=1.-protectedLine(p,float2(237,765),float2(478,824),6.);
            sea*=1.-protectedLine(p,float2(471,560),float2(471,681),6.);
            sea*=1.-protectedLine(p,float2(544,598),float2(544,680),6.);
            sea*=1.-band(x,398.,607.)*smoothstep(583.,616.,y);
            sea*=1.-band(x,314.,664.)*smoothstep(773.,798.,y);
        }
        float ship=band(x,-15.,478.)*(1.-smoothstep(441.,458.,y));
        float roll=.00265*sin(t*.88);
        float2 leftDrift=ship*float2((438.-y)*roll,1.12*sin(t*1.21)+(x-237.)*roll);
        // Cloth and timber sway as one up to the edge of the parapet.
        float hull=band(x,441.,1508.)*(1.-smoothstep(481.,520.,y));
        float2 drift=leftDrift+hull*float2(.0024*(468.-y)*sin(.7*t),.61*cos(t*1.2));
        drift.x+=skyReach(x,455.,769.)*skyReach(y,-20.,98.)*5.4*sin(.17*t);
        float launch=inside(p,492,730,133,183);
        drift.y+=launch*1.1*cos(1.53*t);
        c=harbourWater(art,p,t,sea,drift);
        if(y>265.)for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
            Ped k=s.people[j];
            if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.,1.,.977));continue;}
            int layer=int(k.style.w);
            bool fore=layer==21;
            if(fore&&y>632.+.24*(x-765.))continue;
            if(layer==22&&(x<610.||x>880.||y>939.))continue;
            if(layer==23&&(x>568.||x<371.||y>=911.))continue;
            float2 at=p+(layer==20?leftDrift:float2(0.));
            if(layer==20&&(y>388.||y>376.&&(y<380.||abs(fract((x-137.5)/9.5+.5)-.5)<.1)))continue;      // 船尾栏杆后面，空当里看得见腿
            c=townActor(cast,c,at,k,1.,float3(1.,1.,.977));
        }
        // Two gulls over the sea, passing behind the near ship's rigging.
        if(y<159.){
            c=flight(gulls,c,p,t,3.24,27.,-119.,86.);
            c=flight(gulls,c,p,t,1.95,36.,-116.,71.);
        }
    }else{
        float3 base=art.sample(ink,p).rgb;
        float leaf=smoothstep(.012,.082,base.g-base.b);
        float vine=inside(p,142.,736.,171.,218.)+inside(p,140.,493.,183.,66.)+
                   inside(p,847.,592.,152.,45.)+inside(p,413.,585.,134.,28.);
        float breeze=sin(.047*y+1.22*t)+.38*cos(.058*x+2.63*t);
        float2 uv=p+float2(1.72*breeze,.77*sin(t*1.48+.054*x))*saturate(vine)*leaf;
        uv.x+=skyReach(x,13.,476.)*skyReach(y,-12.,238.)*10.5*sin(.184*t);
        uv.x+=skyReach(x,686.,1269.)*skyReach(y,-10.,177.)*6.27*sin(.167*t);
        c=art.sample(ink,uv).rgb;
        if(y>595.)for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
            Ped k=s.people[j];
            if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.074,1.028,.988));continue;}
            if(x<279.+.019*(y-768.))continue;
            if(k.motion.y<814.&&x>=741.)continue;
            float shade=smoothstep(312.,455.,x);
            c=townActor(cast,c,p,k,1.,mix(float3(.8,.865,.91),float3(1.074,1.028,.988),shade));
        }
        if(y<167.)c=flight(gulls,c,p,t,8.2,37.,-86.,91.);
    }
    return afternoon(c,p,t);
}
float3 liguria(Painting art,Picture cast,Picture gulls,float2 p,constant Scene &s){
    float x=p.x,y=p.y,t=s.t;
    bool quay=placeOf(s)==11.;
    float wind=sin(.031*x+1.17*t)+.45*sin(.042*y-2.1*t)+.29*cos(.069*x+1.83*t);
    float2 drift=0.;
    float water=0.;
    if(quay){
        // Smooth current inside the two basins. Leave the squared pier,
        // rope ladder, near stern and the planks under the crew dry.
        float edge=741.+.00485*(y-698.)*(y-698.);
        float mouth=band(x,edge,1180.)*smoothstep(765.,784.,y);
        float curve=774.+.0115*(630.-y)*(630.-y);
        float inner=band(y,558.,665.)*band(x,curve,859.);
        water=max(mouth,inner);
        water+=band(x,1170.,1311.)*band(y,536.,583.)*smoothstep(9.,18.,abs(y-(594.-.48*(x-1152.))));
        drift.y+=band(x,853.,1145.)*band(y,362.,670.)*.98*sin(.92*t);
        float canopy=inside(p,301.,797.,87.,55.)+inside(p,128.,863.,85.,62.);
        drift.y+=canopy*1.59*wind;
        drift.x+=skyReach(x,590.,1388.)*skyReach(y,-50.,244.)*9.87*sin(.16*t+.0023*x);
    }else{
        drift.x+=skyReach(x,429.,1104.)*skyReach(y,-26.,212.)*11.91*sin(.15*t+.0017*x);
    }
    float3 c=afternoon(harbourWater(art,p,t,water,drift),p,t);
    if(y>(quay?475.:573.)){
        for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
            Ped k=s.people[j];
            if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.053,1.02,.975));continue;}
            if(abs(k.motion.x-x)>k.motion.z*64.)continue;
            if(!quay&&k.motion.y<703.&&x<894.)continue;
            float side=quay?smoothstep(487.,633.,x):smoothstep(866.,966.,x+22.*sin(y*.044));
            float fade=1.;
            if(quay&&k.motion.y<690.&&x>996.)
                fade*=1.-band(x,1001.,1011.)*band(y,450.,622.);
            c=townActor(cast,c,p,k,fade,mix(float3(.814,.872,.929),float3(1.053,1.02,.975),side));
        }
    }
    if(y<157.){
        c=flight(gulls,c,p,t,3.9,32.,-101.,77.);
        if(quay)c=flight(gulls,c,p,t,7.8,39.,129.,88.);
    }
    return c;
}
float3 piraeus(Painting art,Picture cast,Picture gulls,float2 p,constant Scene &s){
    float x=p.x,y=p.y,t=s.t;
    float2 at=p;
    float3 c;
    if(placeOf(s)==11.){
        // Long diagonal pier. Shore and jetty stay fixed while the rig
        // rotates from the step of the mast, all three yards together.
        float body=band(x,523.,1158.)*(1.-smoothstep(360.,440.,y));
        body=max(body,inside(p,826.,540.,136.,213.));
        float rise=sin(.87*t+.56);
        float2 ship=float2(.00178*(712.-y)*rise,.00178*(x-831.)*rise+.735*sin(1.04*t));
        at+=body*ship;
        float sky=skyReach(x,0.,521.)*skyReach(y,-40.,128.)+skyReach(x,1013.,1197.)*skyReach(y,-20.,83.);
        at.x+=8.4*sky*sin(.19*t+.0034*x);
        float water=0.;
        if(y>=248.){
            // Stay away from the shrouds of the narrow main vessel and
            // from the upper edge of the left wall and recessed launch.
            float main=band(x,464.+max(0.,y-757.)*.32,535.)*band(y,263.,795.);
            float side=band(x,348.,479.)*band(y,502.,526.);
            float near=band(x,432.,562.)*band(y,467.,768.);
            float sea=band(x,1048.,1658.)*band(y,336.,509.);
            float mid=band(x,957.,1049.)*band(y,346.,510.);
            float deep=band(x,1231.,1367.)*band(y,528.,710.);
            water=max(max(main,side),max(max(sea,mid),max(near,deep)));
            water=max(water,band(x,548.,699.)*band(y,439.,508.));
            water*=1.-protectedLine(p,float2(1393,396),float2(1506,599),17.);
            at.y+=band(x,1225.,1465.)*band(y,35.,295.)*1.36*sin(t*1.2);
            at.y+=band(x,287.,439.)*band(y,324.,501.)*.74*cos(1.49*t);
        }
        c=afternoon(harbourWater(art,p,t,water,at-p),p,t);
        if(y>349.){
            for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
                Ped k=s.people[j];
                if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.044,1.,.942));continue;}
                int layer=int(k.style.w);
                if(layer==26&&x>276.)continue;
                if(layer==27&&(x>925.||y>628.))continue;
                if(layer==28&&y>503.&&x>949.+(834.-y)*.48&&k.motion.x>1100.)continue;
                c=townActor(cast,c,layer==27?at:p,k,1.,layer==27?float3(.936,.95,.97):float3(1.044,1.,.942));
            }
        }
        if(y<185.){
            c=flight(gulls,c,p,t,5.8,21.,-106.,77.);
            c=flight(gulls,c,p,t,4.1,35.,-99.,91.);
        }
    }else{
        float3 original=art.sample(ink,p).rgb;
        float leaves=band(y,235.,335.)*band(x,345.,1076.)*smoothstep(.039,.114,original.g-original.b);
        float sway=sin(.074*x+t*1.41)+.4*sin(.058*y+2.12*t);
        float sky=skyReach(x,65.,840.)*skyReach(y,-30.,79.)+skyReach(x,16.,238.)*skyReach(y,80.,182.);
        at+=float2(8.1*sky*cos(t*.157+.003*x)+leaves*.72*sway,.64*leaves*sin(.051*x+1.8*t));
        c=afternoon(art.sample(ink,at).rgb,p,t);
        // An upstairs window opens onto the short central balcony.
        if(y>553.){
            for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
                Ped k=s.people[j];
                if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.0,.99,.97));continue;}
                bool balcony=k.style.w==29.;
                if(balcony){
                    if(y>709.||x<687.||x>790.)continue;
                    if(y>679.&&(y<684.||y>=705.||abs(fract((x-704.)/10.6)-.5)>.267))continue;
                }else if(x<303.||x>1331.)continue;
                c=townActor(cast,c,p,k,1.,balcony?float3(1.09,1.076,1.05):float3(.78,.823,.881));
            }
        }
        if(y<148.)c=flight(gulls,c,p,t,1.3,28.,122.,59.);
    }
    return c;
}
float3 bosphorus(Painting art,Picture cast,Picture gulls,float2 p,constant Scene &s){
    float x=p.x,y=p.y,t=s.t,sea=0.;
    float2 shift=0.;
    float2 vessel=0.;
    if(placeOf(s)==11.){
        float roll=.0039*sin(.913*t)+.00152*cos(1.748*t);
        float hull=(1.-smoothstep(756.,774.,x))*(1.-smoothstep(615.,629.,y));
        float low=1.-smoothstep(745.,780.,x);
        vessel=float2((610.-y)*roll,1.4*sin(.87*t)+(x-329.)*roll);
        shift+=vessel*hull;
        shift.x+=skyReach(x,552.,773.)*skyReach(y,-22.,181.)*7.8*cos(.241*t);
        sea=smoothstep(615.,636.,y)*(1.-smoothstep(786.,827.,y)*smoothstep(1011.,1103.,x));
        sea=max(sea,band(x,678.,935.)*band(y,466.,643.));
        sea=max(sea,band(x,800.,1116.)*band(y,573.,705.));
        sea*=1.-smoothstep(1051.,1085.,x);
        sea*=1.-smoothstep(775.,815.,y)*smoothstep(779.,938.,x);
        float launch=inside(p,997.,896.,119.,91.);
        shift.y+=launch*1.46*sin(1.24*t);
    }else{
        float3 src=art.sample(ink,p).rgb;
        float sky=skyReach(y,-18.,202.)*(skyReach(x,351.,492.)+skyReach(x,561.,763.)+skyReach(x,888.,1280.));
        shift.x+=11.45*sky*cos(.123*t+.003*y);
        float bottom=717.+.19*(x-705.);
        float wedge=band(x,713.,868.)*band(y,bottom-76.,bottom+11.);
        float apricot=band(x,895.,1037.)*band(y,bottom-73.,bottom+18.);
        float stripes=band(x,1051.,1151.)*band(y,765.,859.);
        float wind=sin(.036*x+1.43*t)+.59*sin(.091*x-2.9*t)+.39*cos(.023*y+.6*t);
        shift.y+=wind*(wedge+apricot+stripes)*smoothstep(bottom-60.,bottom,y)*2.49;
    }
    float3 c=afternoon(harbourWater(art,p,t,sea,shift),p,t);
    if(y>379.)for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
        Ped k=s.people[j];
        if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.039,1.014,.975));continue;}
        float layer=k.style.w;
        float2 at=p;
        float shadow=1.;
        if(placeOf(s)==11.){
            if(layer==31.){
                at+=vessel;
                float rail=min(530.,536.2-.11*(at.x-148.));
                if(at.y>=rail||abs(at.x-188.)<6.||abs(at.x-319.)<4.5)continue;
            }
            if(layer==32.&&x>1137.)continue;
            if(layer==33.){
                at+=shift;
                if(at.y>937.-.33*(at.x-952.))continue;
            }
        }else{
            if(layer==37.){
                if(y>598.+.11*(x-783.)||abs(fract((x-784.)/48.)-.5)>.43)continue;
                shadow=.72;
            }else{
                if(x<581.)continue;
                if(x<698.&&y>741.)continue;
                if(y>795.+.615*(x-666.)&&x<793.)continue;
                if(y>857.&&x<793.)continue;
                if(x>1194.&&y>947.-.82*(x-1183.))continue;
                if(layer==36.&&x>720.)continue;
                shadow=mix(.711,1.,smoothstep(665.,799.,x));
            }
        }
        c=townActor(cast,c,at,k,1.,float3(1.039,1.014,.975)*shadow);
    }
    if(y<173.){
        c=flight(gulls,c,p,t,7.,27.,-124.,101.);
        if(placeOf(s)==11.)c=flight(gulls,c,p,t,2.68,39.,97.,66.);
    }
    return c;
}
float3 alexandriaView(Painting art,Picture cast,Picture gulls,float2 p,constant Scene &s){
    float x=p.x,y=p.y,t=s.t;
    bool dock=placeOf(s)==11.;
    float2 offset=0.;
    float sea=0.;
    if(dock){
        float stern=band(x,942.,1381.)*(1.-smoothstep(857.,876.,y));
        float roll=.00194*sin(t*.91);
        offset=stern*float2((831.-y)*roll,.976*cos(t*.73)+(x-1191.)*roll);
        offset.x+=skyReach(x,612.,942.)*skyReach(y,-30.,376.)*8.27*sin(.18*t+.003*y);
        float basin=band(x,581.,974.)*band(y,514.,548.);
        float inlet=band(x,958.-2.073*(y-552.),982.)*band(y,555.,610.);
        float deep=band(x,1015.-.97*(y-677.),965.)*smoothstep(694.,717.,y);
        sea=max(max(basin,inlet),deep);
        sea=max(sea,band(x,1373.,1694.)*smoothstep(512.,552.,y));
        sea=max(sea,band(x,1031.,1187.)*smoothstep(863.,875.,y));
    }else{
        offset.x+=skyReach(y,-24.,221.)*skyReach(x,425.,711.)*9.5*sin(t*.216+.002*x);
        float canvas=band(x,978.,1107.)*band(y,766.,862.)*smoothstep(761.,841.,y);
        offset.y+=canvas*(1.73*sin(.039*x-t*1.71)+.93*cos(.058*x+2.8*t));
        float shade=band(x,-15.,355.)*band(y,696.,768.);
        offset.y+=shade*1.65*cos(.024*x+1.13*t);
    }
    float3 c=afternoon(harbourWater(art,p,t,sea,offset),p,t);
    if(y>(dock?478.:690.)){
        for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
            Ped k=s.people[j];
            if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.067,1.022,.976));continue;}
            if(abs(x-k.motion.x)>64.*k.motion.z)continue;
            float illumination;
            if(dock){
                if(k.motion.y<634.&&x<581.)continue;
                if(k.motion.y<601.&&x>919.-1.61*(k.motion.y-549.))continue;
                float shade=1.-smoothstep(724.-1.71*x,799.-.8*x,y);
                illumination=mix(1.,.791,shade);
            }else{
                if(k.style.w==41.&&(y>=848.||x<111.||x>265.))continue;
                if(k.motion.y<885.&&(x<487.||x>716.))continue;
                illumination=mix(.762,1.042,smoothstep(509.,641.,x));
            }
            c=townActor(cast,c,p,k,1.,float3(1.067,1.022,.976)*illumination);
        }
    }
    if(y<205.){
        c=flight(gulls,c,p,t,6.,31.,-116.,93.);
        if(dock)c=flight(gulls,c,p,t,3.1,27.,102.,65.);
    }
    return c;
}
