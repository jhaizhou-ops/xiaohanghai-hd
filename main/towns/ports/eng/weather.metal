
float3 london(Painting art, Picture cast, Picture gulls, float2 p, constant Scene& s){
    float x=p.x,y=p.y,t=s.t;
    float2 uv=p;
    bool close=placeOf(s)==11.,city=placeOf(s)==12.;
    float3 original=art.sample(ink,p).rgb;
    float breeze=.79*sin(.943*t+x*.016)+.33*sin(1.65*t-.041*y)+.19*sin(3.102*t+.032*x);
    float light=0.;
    if(city){
        // Edge of each slate-blue shade lifts independently. Pin its upper seam.
        float hem=band(y,740.,856.)*(band(x,413.,570.)+band(x,589.,733.));
        uv.y+=hem*smoothstep(742.,824.,y)*breeze*2.16;
        uv.x+=skyReach(x,254.,608.)*skyReach(y,-15.,136.)*8.4*sin(t*.18+.004*x);
        // Pale chimney smoke over the clustered pots, downwind of the dome.
        float rise=clamp((136.-y)*.007,0.,1.);
        float plume=(x-473.-rise*(93.+26.*sin(.062*y+t*.56)))/(16.+53.*rise);
        light+=.044*exp(-plume*plume)*band(y,0.,136.)*(.7+.3*sin(.066*y+.74*t));
    }else if(close){
        // The reflected light can travel under the lines; the lines themselves stay taut.
        float canvas=(band(x,94.,199.)+band(x,233.,311.))*band(y,193.,387.);
        float pressure=breeze*canvas*smoothstep(.55,.75,original.r);
        uv.x+=1.78*pressure;
        light+=.025*pressure;
        float water=max(inside(p,415.,723.,148.,98.),inside(p,170.,822.,160.,106.));
        water=max(water,band(x,490.,642.)*band(y,445.,549.));
        float wave=sin(.077*x+.72*y+1.9*t)+.75*cos(.169*x-.49*y+2.55*t);
        float strength=smoothstep(.012,.083,original.b-original.r)*water;
        uv.y+=strength*.82*wave;
        light+=strength*(.023*wave+.105*pow(saturate(.63*wave),7.));
        light+=.022*band(y,180.,266.)*band(x,585.,842.)*breeze;
    }else{
        float sky=1.-smoothstep(240.,355.,y);
        uv.x+=sky*(15.*sin(.105*t+.002*x)+5.*cos(.019*y+.18*t));
        float water=smoothstep(759.,766.,y);
        water*=1.-band(x,662.,1155.)*(1.-smoothstep(786.,804.,y));
        float v=sin(.065*x+.41*y-2.*t)+.68*cos(.076*x+.98*y+1.73*t);
        uv+=water*float2(1.4*v,.92*sin(.45*y-.052*x+t*1.81));
        light+=water*(.019*v+.088*pow(saturate(.59*v),6.));
        float ship=band(x,650.,1168.)*band(y,345.,811.);
        uv.y+=ship*(1.18*sin(t*1.16)+.0034*(x-908.)*cos(.87*t));
    }
    float3 c=art.sample(ink,uv).rgb;
    float grey=dot(c,float3(.28,.59,.13));
    c=mix(float3(grey),c,.868)*float3(.963,.992,1.012);
    c*=.988+.016*sin(.005*x+.003*y-.4*t)+light;
    if(y>(city?683.:close?470.:710.)){
        for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
            Ped k=s.people[j];
            if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.,.992,.961));continue;}
            float2 r=(p-k.motion.xy)/k.motion.z;
            if(abs(r.x)>86.||r.y>17.||r.y< -117.)continue;
            if(close){
                if(k.style.w==9. && ((x<991.&&y>569.) || abs(x-1056.)<5.))continue;
                if(k.style.w==11.&&k.motion.z<2.){
                    if(x<925.)continue;
                    if(k.motion.y<840.&&y>710.&&abs(x-1058.)<17.)continue;
                }
            }else if(city){
                if((x<744.&&y<898.-.22*(x-744.))||x>1499.)continue;
            }else if(x>676.&&x<1155.&&y>705.)continue;
            c=folkActor(cast,c,p,k,1.,float3(1.,.992,.961));
        }
    }
    if(y<190.){
        c=flight(gulls,c,p,t,close?3.4:1.8,city?43.:23.,141.,101.);
        if(!city)c=flight(gulls,c,p,t,.7,31.,121.,62.);
    }
    return saturate(c);
}
