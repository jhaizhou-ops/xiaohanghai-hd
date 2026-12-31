float3 windwardView(Painting art,Picture cast,Picture gulls,float2 p,constant Scene &s){
    float x=p.x,y=p.y,t=s.t;
    bool cuba=padOf(s)==41,dock=placeOf(s)==11.;
    float3 orig=art.sample(ink,p).rgb;
    float2 shift=0.;
    float green=smoothstep(.017,.104,orig.g-orig.b);
    float wind=sin(.026*x+.97*t)+.51*sin(.024*y+1.36*t)+.31*cos(.032*x+t*2.93);
    float sea=0.;
    if(cuba&&dock){
        float roll=.00189*sin(.87*t)+.00067*cos(1.34*t);
        float hull=smoothstep(896.,939.,x)*(1.-smoothstep(815.,848.,y));
        shift=hull*float2((792.-y)*roll,(x-1221.)*roll+.73*cos(.743*t));
        shift.x+=inside(p,944.,333.,12.,62.)*3.48*wind*smoothstep(263.,359.,y);
        shift.y+=inside(p,1278.,186.,124.,176.)*2.1*sin(.032*x+t*1.45);
        shift.x+=skyReach(x,562.,912.)*skyReach(y,-12.,199.)*15.3*sin(.12*t);
        sea=band(y,594.,842.)*band(x,854.-1.36*(y-594.),991.);
        sea*=smoothstep(.021,.11,orig.b-orig.r);
    }else if(cuba){
        float palms=inside(p,89.,256.,134.,102.)+inside(p,748.,242.,143.,88.)+inside(p,834.,533.,64.,66.);
        shift=green*palms*float2(3.26*wind,1.53*cos(.038*x+1.121*t));
        shift.x+=skyReach(x,213.,1103.)*skyReach(y,-14.,153.)*13.3*sin(t*.127+.003*x);
    }else if(dock){
        float roll=.0028*sin(.79*t);
        float hull=(1.-smoothstep(538.,581.,x))*(1.-smoothstep(806.,825.,y));
        if(x<162.&&y>483.+.41*x)hull=0.;
        shift=hull*float2((801.-y)*roll,(x-305.)*roll+.82*cos(1.171*t));
        shift.x+=skyReach(x,574.,878.)*skyReach(y,-20.,321.)*11.*sin(t*.178+.0017*x);
        float dry=inside(p,671.,919.,92.,41.)+inside(p,1525.,748.,145.,74.);
        shift.x+=1.23*wind*dry;
        sea=band(y,710.,939.)*band(x,501.,1099.-1.91*(y-731.));
        sea+=band(x,166.,496.)*band(y,818.,944.);
        sea*=smoothstep(.023,.128,orig.b-orig.r);
    }else{
        float tips=inside(p,922.,567.,186.,111.)+inside(p,470.,550.,113.,54.)+inside(p,1541.,496.,98.,153.);
        shift=green*tips*float2(2.07*wind,.93*sin(.024*x+t));
        shift.x+=skyReach(x,431.,1298.)*skyReach(y,-25.,217.)*12.4*sin(.139*t+.003*x);
    }
    float3 c=afternoon(harbourWater(art,p,t,sea,shift),p,t);
    if(cuba&&dock&&y>698.){
    }
    if(y>316.)for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
        Ped k=s.people[j];float h=k.motion.z;
        if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.03,1.,.965));continue;}
        int layer=int(k.style.w);
        if(abs(x-k.motion.x)>75.*h||y<k.motion.y-120.*h||y>k.motion.y+19.*h)continue;
        float2 u=p;
        float light=1.;
        if(cuba&&dock){
            if(layer==54){
                u+=shift;
                if(u.y>479.-.06*min(112.,u.x-982.))continue;
            }
            light=mix(1.,.782,smoothstep(1031.,1149.,x-.94*(y-858.)));
        }else if(cuba){
            if(x>=1239.&&y<544.+1.77*(x-1239.))continue;
            if(x<837.&&y<622.&&green>.51)continue;
            light=mix(1.003,.795,smoothstep(1101.,1176.,x-.48*max(0.,y-644.)));
        }else if(dock){
            if(layer==51){
                if(y>634.||x>1046.+1.6*(y-626.))continue;
                light=1.09;
            }else{
                u+=shift;
                if(u.y>581.-.123*(u.x-164.)||x<166.&&y>539.)continue;
                light=.898;
            }
        }else{
            if(y<664.&&x>746.&&green>.31)continue;
            if(x>=1080.&&y<872.+.46*(x-1080.))continue;
            light=mix(.781,1.009,smoothstep(825.,903.,y));
        }
        c=townActor(cast,c,u,k,1.,light*float3(1.05,1.,.976));
    }
    if(dock&&y<192.)c=flight(gulls,c,p,t,5.63,26.27,121.,118.);
    return c;
}
