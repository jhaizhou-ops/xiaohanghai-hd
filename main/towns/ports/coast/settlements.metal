float fruitTree(float2 p,float2 base,float tall){
    float2 d=(p-base)/tall;
    float u=inside(d,0,-.352,.287,.209)+inside(d,.017,-.595,.221,.208)
        +inside(d,-.018,-.811,.164,.167);
    return saturate(u);
}
float3 hamlet(Painting art,Picture people,Picture birds,float2 p,constant Scene &s){
    float x=p.x,y=p.y,t=s.t;
    bool built=(padOf(s)&1u)!=0;
    uint plate=padOf(s)&~1u;
    float2 at=p;
    float gust=sin(.034*x+1.15*t)+.53*cos(.052*y+2.35*t)+.18*cos(.078*x+.77*t);
    float tree=0.,trunk=0.,water=0.,shine=0.;
    if(plate==52){
        float air=skyReach(y,-8.,146.)*aside(x,188.,334.)+band(x,660.,1600.)*band(y,147.,207.);
        if(built)air*=smoothstep(686.,739.,x);
        at.x+=6.2*sin(.23*t+.004*x)*air;
        tree=inside(p,273.,177.,62.,134.)+inside(p,1354.,260.,81.,106.)+inside(p,130.,219.,96.,75.);
        float2 d=p-float2(533.,211.);
        if(abs(d.x)<41.&&d.y>0.&&d.y<95.){
            float swing=sin(2.56*t)*(.025+.042*pow(.5+.5*cos(.28*t),12.));
            at.x+=d.y*swing*band(x,499.,built?538.:567.)*band(y,213.,307.);
        }
    }else if(plate==54){
        tree=inside(p,415.,331.,75.,41.)+inside(p,651.,466.,120.,55.)+inside(p,309.,550.,62.,76.);
        float f=band(x,757.,907.)*band(y,404.,676.);
        shine=.017*f*sin(.08*y+.03*x+1.48*t);
    }else if(plate==56){
        float cloud=skyReach(y,-20.,363.);
        if(built)cloud*=1.-(1.-aside(x,1177.,1279.))*smoothstep(152.,177.,y);
        at.x+=cloud*13.7*sin(.19*t+.002*x);
        float3 grove[]={float3(622,750,177),float3(779,794,198),float3(969,818,217),float3(1190,862,283),float3(1373,932,305)};
        if(built){
            grove[0]=float3(620,745,171);grove[1]=float3(773,791,192);
            grove[2]=float3(963,813,215);grove[3]=float3(1187,860,275);
            grove[4]=float3(1371,932,306);
        }
        for(int i=0;i<5;i++){
            float3 v=grove[i];
            tree+=fruitTree(p,v.xy,v.z);
            trunk=max(trunk,(1.-smoothstep(2.2,5.,abs(x-v.x)))*band(y,v.y-.29*v.z,v.y+2.));
        }
        float left=clamp(125.-(y-630.)*1.91,0.,383.);
        float right=331.+.0044*(y-733.)*(y-733.);
        water=smoothstep(586.,617.,y)*smoothstep(left-8.,left+17.,x)*(1.-smoothstep(right-16.,right+2.,x));
        if(built){
            float arch=712.+.0014*max(0.,x-106.)*max(0.,x-106.);
            water*=max(1.-smoothstep(617.,626.,y),smoothstep(arch,arch+16.,y));
        }
        float h=band(x,708.,928.)*band(y,251.,388.);
        float spread=12.+.19*(377.-y);
        float smoke=(x-915.+(377.-y)*.43+7.*gust)/spread;
        if(built)at.x+=2.58*gust*inside(p,802.,445.,16.,19.);
        else shine=.057*h*exp(-smoke*smoke)*(.61+.36*sin(.089*y+t*1.4));
    }else{
        at.x+=skyReach(y,-20.,155.)*10.8*sin(.15*t+.003*x);
        tree=inside(p,1368.,619.,123.,128.)+inside(p,1631.,635.,135.,109.)+inside(p,845.,595.,79.,72.);
        float edge=clamp(426.-(y-436.)*.55,346.,493.);
        float river=(1.-smoothstep(edge-15.,edge,x))*band(y,333.,569.);
        float keep=smoothstep(282.,311.,x)*(1.-smoothstep(675.,710.,y));
        water=river*max(keep,1.-smoothstep(512.,541.,y));
        water=max(water,band(y,564.,707.)*band(x,293.,333.));
    }
    at+=min(1.,tree)*float2(1.87*gust,.82*cos(.036*x+t*1.23));
    if(water>0.){
        float a=sin(.161*y+.032*x+1.75*t+.93*cos(y*.35+.24*t));
        float b=sin(.436*y-.041*x-2.12*t+1.19*sin(x*.027+t*.86));
        at+=water*float2(2.8*a+1.37*b,1.2*b+.49*a);
        shine+=water*(.036*a+.075*smoothstep(1.54,2.,a+b));
    }
    float3 src=art.sample(ink,at).rgb;
    float3 c=mix(src,float3(dot(src,float3(.27,.6,.13))),plate==54?.19:.155)*float3(.985,.984,.997);
    c=mix(c,float3(.64,.769,.829),.043)+shine;
    float occult=0.;
    if(plate==56&&y>548.)occult=max(trunk,tree*smoothstep(.014,.077,src.g-src.b));
    if(plate==52&&y>510.)occult=smoothstep(170.,176.,x-(882.-y)*.62)*(1.-smoothstep(950.,970.,x));
    if(plate!=54&&y<148.){
        c=flight(birds,c,p,t,2.1,36.,-111.,75.);
    }
    if(y>430.&&occult<.999){
        for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
            Ped k=s.people[j];
            if(k.style.w>=90.){c=parader(art,people,c,p,k,float3(1.03,1.01,.965));continue;}
            float2 d=(p-k.motion.xy)/k.motion.z;
            if(abs(d.x)>59.||d.y< -118.||d.y>11.)continue;
            if(built&&plate==56&&k.motion.x<428.&&p.x<415.&&p.y>668.+.00013*(p.x-103.)*(p.x-103.))continue;
            float mask=(1.-saturate(occult))*k.style.z;
            float dusk=plate==54?smoothstep(764.,811.,k.motion.y):plate==52?1.-smoothstep(138.,281.,k.motion.x):0.;
            c=folkActor(people,c,p,k,mask/max(k.style.z,.01),mix(float3(1.05,1.02,.962),float3(.814,.897,.98),dusk));
        }
    }
    float patch=cos(.006*x+.003*y-.385*t+.63*sin(.008*y));
    return saturate(c*(.985+.018*patch));
}
