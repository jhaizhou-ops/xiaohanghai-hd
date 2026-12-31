
// Stockholm, native coordinates of the three ~1672x941 paintings.
// Differentiate the three decks before shading water or sampling an actor.
float3 stockholm(Painting art,Picture cast,Picture birds,float2 p,constant Scene& a){
    float x=p.x,y=p.y,t=a.t;
    bool sea=placeOf(a)==11.,street=placeOf(a)==13.;
    float3 pigment=art.sample(ink,p).rgb;
    float2 uv=p;
    float wind=.67*sin(1.25*t+.014*y)+.35*sin(2.07*t+.02*x)+.18*cos(3.12*t+.055*y);
    float air=0.,leaves=0.,illum=0.;
    if(sea){
        // Tack and yard are secured. Animate the pressure bow, the loose
        // belly of the sail and transmitted light, keeping the ropes sharp.
        float sq=band(x,209.,552.)*band(y,54.,219.+.0013*(x-390.)*(x-390.));
        float lower=band(x,218.,657.)*band(y,300.,372.);
        float staysail=band(x,839.-.43*y,815.-.19*max(0.,y-185.))*band(y,158.,489.);
        float cloth=max(max(sq,lower),staysail)*smoothstep(.38,.68,pigment.g);
        float bow=cloth*(.77+.23*cos(.015*x))*sin(.013*y+.62*sin(t*.73)+t*1.39);
        uv.y+=bow*(1.4+1.4*sq);
        uv.x+=cloth*wind*1.67;
        illum+=.030*bow+.018*cloth*sin(.059*x+.71*t);
        // The distant skyline remains fixed. Ripples end at the stepped
        // timber hull, quay, jetty and the pale stone base of the fortress.
        float openWater=band(x,4.,385.)*band(y,609.,min(764.+.40*x,821.));
        float edge=942.-.088*(y-603.);
        float right=band(x,edge,1370.)*band(y,667.,885.-.333*(x-963.));
        float wake=band(x,830.+.455*(941.-y),1070.)*band(y,788.,927.-.34*(x-835.));
        float water=max(openWater,max(right,wake))*smoothstep(.012,.078,pigment.b-pigment.r);
        float ripple=sin(.06*x+.56*y-2.12*t)+.76*cos(.143*x+1.11*y+1.6*t)+.44*sin(.041*x+.21*y-2.35*t);
        // Brightness only under the running rigging. A UV offset would
        // bend the thin shrouds. Reflections may move beyond the stern.
        uv+=water*smoothstep(946.,985.,x)*float2(1.26*ripple,.92*sin(.4*y+.04*x+1.95*t));
        illum+=water*(.012*ripple+.088*pow(saturate(.49*ripple),6.));
        air=skyReach(x,886.,1358.)*skyReach(y,-20.,243.);
    }else{
        float canopy=street?max(inside(p,426,740,110,123),inside(p,1194,674,190,142)):
                       inside(p,1052,739,101,97);
        leaves=canopy*smoothstep(.001,.048,pigment.g-pigment.b)*smoothstep(-.016,.033,pigment.g-pigment.r);
        uv+=leaves*float2(2.35*wind,1.01*sin(.028*x+t*1.92));
        air=street?max(skyReach(x,345.,768.)*skyReach(y,-30.,382.),skyReach(x,957.,1315.)*skyReach(y,-30.,326.)):
                   max(skyReach(x,290.,899.)*skyReach(y,-20.,269.),skyReach(x,1051.,1430.)*skyReach(y,-24.,282.));
        illum+=leaves*.016*wind;
    }
    float drift=air*smoothstep(.48,.83,pigment.g);
    uv.x+=drift*(8.1*sin(.132*t+.003*x)+3.8*cos(.23*t+.012*y));
    float3 c=art.sample(ink,uv).rgb;
    float luma=dot(c,float3(.25,.61,.14));
    c=mix(float3(luma),c,.943)*float3(.995,1.,1.008);
    c*=.987+.019*sin(.0043*x+.005*y-.38*t)+illum;
    if(y>(sea?550.:670.)){
        for(ulong m=nearby(a,p);m;m&=m-1){uint j=ctz(m);
            Ped k=a.people[j];
            if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.03,1.,.965));continue;}
            float2 r=(p-k.motion.xy)/k.motion.z;
            if(abs(r.x)>82.||r.y>16.||r.y< -119.)continue;
            float cover=1.;
            if(sea){
                if(k.style.w==6.){
                    // Upper rail rises toward the stern.
                    float rim=x>=785.?633.-.205*(x-785.):x>768.?704.-4.18*(x-768.):716.;
                    if(x<671.||x>936.||y>rim)continue;
                }else if(k.style.w==5.){
                    if(x>637.&&y>778.-.21*(x-637.))continue;
                    if(x<430.&&abs(x-405.)<14.)continue;
                    if(abs(x-(649.-.012*(y-575.)))<11.)continue;
                    if(x>503.&&x<615.&&y>497.&&y<780.){
                        // Shrouds run from the forestay down to the ladder.
                        float d=(x-504.-.252*(y-540.))/9.9;
                        if(d>-.25&&d<4.5&&abs(d-round(d))<.114)continue;
                    }
                }
            }else if(street){
                if(x<334.||x>1335.)continue;
                if(x>1016.&&k.motion.y<876.)cover*=1.-leaves;
            }else{
                // Pass behind the real corners instead of dissolving at the edge.
                // Feet below the corner stones are in front of both houses.
                if(k.motion.y<880.){
                    if((x<540.&&y<877.+1.17*(540.-x))||x>1135.)continue;
                    if(x>1118.&&y>842.-(x-1118.)&&y<844.+.64*(x-1118.))continue;
                }
            }
            c=folkActor(cast,c,p,k,cover,(sea?.93:street?mix(.87,1.,smoothstep(719.,830.,k.motion.y)):1.)*float3(1.03,1.,.965));
        }
    }
    if(y<173.){
        c=flight(birds,c,p,t,sea?3.3:1.4,sea?22.:39.,sea?139.:-148.,98.);
        if(sea)c=flight(birds,c,p,t,1.38,33.,120.,63.);
    }
    return saturate(c);
}
