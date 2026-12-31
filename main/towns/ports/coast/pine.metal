// A distant bay seen over a temple roof. The pine trunk, roof, summit
// and headlands stay fixed. The ship's spars follow one rotation.
float3 pineBay(Painting art,Picture cast,Picture birds,float2 p,constant Scene &s){
    float t=s.t,x=p.x,y=p.y;
    float2 uv=p;
    float air=sin(.028*y+t*1.19)+.48*sin(.046*x+t*2.1)+.24*cos(.082*y-t*2.84);
    if(y<440.){
        float sky=smoothstep(814.,968.,x)*(1.-smoothstep(263.,359.,y));
        uv.x+=sky*(12.*sin(.101*t+.002*x)+3.*sin(.13*t+.004*y));
        float tips=inside(p,721.,122.,146.,60.)+inside(p,168.,133.,122.,105.);
        uv+=tips*float2(1.92*air,1.29*cos(.017*x+1.5*t));
    }
    float light=0.;
    if(y>443.){
        float bayTop=498.+7100./max(68.,x-608.);
        float bayEnd=min(770.,603.+.29*(x-904.));
        float water=band(x,741.,1690.)*smoothstep(bayTop+5.,bayTop+29.,y)*(1.-smoothstep(bayEnd-24.,bayEnd,y));
        float ship=band(x,1103.,1418.)*band(y,452.,697.);
        if(ship>0.){
            float a=.0047*sin(.93*t)+.0013*cos(1.75*t);
            uv+=ship*float2((692.-y)*a,(x-1287.)*a+1.15*cos(1.16*t));
        }
        float sea=water*(1.-ship)*(1.-inside(p,1335.,753.,29.,49.))*(1.-inside(p,1548.,736.,90.,103.));
        if(sea>0.){
            float r=sin(y*.39+x*.046-1.19*t+.8*sin(y*.47+.011*x));
            float k=sin(.98*y-.061*x+2.31*t);
            uv+=sea*float2(1.03*r+1.65*k,.81*r+.41*k);
            light=sea*(.024*r+.099*smoothstep(1.63,1.98,r+k));
        }
        float shrub=inside(p,146.,736.,153.,184.)+inside(p,492.,836.,133.,101.)+
            inside(p,921.,660.,93.,57.)+inside(p,1147.,724.,80.,44.);
        float crown=inside(p,502.,608.,155.,93.)+inside(p,232.,551.,53.,48.);
        uv+=float2(air*2.08,1.16*sin(.031*x+t*1.72))*(shrub+.51*crown);
    }
    float3 rgb=art.sample(ink,uv).rgb;
    float3 c=mix(rgb,float3(dot(rgb,float3(.27,.61,.12))),.203);
    c=mix(c,float3(.765,.841,.865),.043)*(.978+.016*cos(.004*x-.51*t))+light;
    if(y<206.)c=flight(birds,c,p,t,1.4,28.,-80.,86.);
    if(y>612.&&y<658.){
        for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
            Ped a=s.people[j];
            if(a.style.w>=90.){c=parader(art,cast,c,p,a,float3(1.));continue;}
            float2 d=(uv-a.motion.xy)/a.motion.z;
            if(d.y> -19.||d.y< -118.||abs(d.x)>50.)continue;
            c=folkActor(cast,c,uv,a,1.,float3(1.));
        }
    }
    return saturate(c);
}
