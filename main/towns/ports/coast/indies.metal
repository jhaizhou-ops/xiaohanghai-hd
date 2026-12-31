// The dry quay never moves. The hull and spars use one small roll about
// the waterline; a separate displacement only affects reflected paint.
float3 roadstead(Painting art,Picture cast,Picture birds,float2 p,constant Scene &s){
    float t=s.t,x=p.x,y=p.y;
    bool far=x<482.;
    float pivot=far?312.:744.,line=far?806.:832.;
    float roll=.0047*sin(t*(far?1.21:.87)+float(far))+.0013*sin(t*1.74);
    float lift=(far?1.:1.52)*cos(t*(far?1.21:.87)+float(far));
    float2 drift=float2((line-y)*roll,lift+(x-pivot)*roll);
    float coverage=far?band(x,207.,474.)*smoothstep(614.,637.,y):
                          band(x,487.,1148.)*smoothstep(247.,264.,y);
    coverage*=1.-smoothstep(line,line+7.,y);
    float2 uv=p+coverage*drift;
    float sky=(1.-smoothstep(773.,794.,y))*(1.-smoothstep(0.,72.,y-677.));
    uv.x+=sky*band(y,550.,788.)*aside(x,201.,1152.)*5.2*sin(t*.18);
    float glint=0.;
    if(y>790.&&y<847.){
        float silhouette=far?band(x,219.,407.):band(x,491.,957.);
        float edge=mix(792.,line,silhouette);
        float sea=smoothstep(edge,edge+6.,y)*(1.-smoothstep(836.,847.,y));
        sea*=1.-max(inside(p,117.,846.,18.,19.),max(inside(p,1199.,844.,19.,19.),inside(p,1624.,845.,19.,18.)));
        float a=sin(.52*y+.028*x+t*1.5+.73*sin(.07*x+.2*y));
        float b=cos(1.55*y-.043*x-t*2.34);
        uv+=sea*float2(1.92*a+1.85*b,.7*b+.36*a);
        glint=sea*(.114*smoothstep(1.38,2.,a+b)+.012*b);
    }
    float3 c=art.sample(ink,uv).rgb;
    c=mix(c,float3(dot(c,float3(.28,.58,.14))),.141)*float3(.986,.992,.978);
    c+=glint*float3(.91,1.,1.);
    if(y<170.){
        c=flight(birds,c,p,t,3.,24.,-122.,117.);
        c=flight(birds,c,p,t,1.7,32.,-113.,67.);
    }
    if(y<734.)return c;
    for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
        Ped k=s.people[j];
        if(k.style.w>=90.){c=parader(art,cast,c,p,k,float3(1.026,1.,.968));continue;}
        bool deck=k.motion.y<810.;
        float2 r=((deck?uv:p)-k.motion.xy)/k.motion.z;
        if(abs(r.x)>64.||r.y< -119.||r.y>12.)continue;
        if(deck&&uv.y>781.)continue;
        c=folkActor(cast,c,deck?uv:p,k,1.,float3(1.026,1.,.968));
    }
    return saturate(c*(.991+.009*cos(.31*t+.004*x)));
}
