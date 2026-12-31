// Work in source pixels. The rocking transform is rigid up the mast;
// attenuate only in the sky, then shear reflections below the waterline.
float3 anchorage(Painting art,Picture cast,Picture gulls,float2 p,constant Scene &s){
    float x=p.x,y=p.y,t=s.t;
    bool jet=padOf(s)==47,monsoon=padOf(s)==48,karst=padOf(s)==49;
    float2 uv=p;
    float side=jet?smoothstep(461.,481.,x):smoothstep(949.,956.,x);
    float cx=jet?mix(229.,605.,side):mix(776.,1043.,side);
    float water=jet?mix(664.,704.,side):733.;
    if(monsoon){cx=882.;side=0.;water=751.;}
    if(karst){cx=954.;side=0.;water=847.;}
    float wave=(jet?.49:.21)+t*(.91+side*.22)+side*3.42;
    float roll=.0039*sin(wave)+.0018*sin(t*1.97+.7);
    float bob=1.47*cos(wave)+.31*sin(1.76*t);
    if(karst)roll*=.76;
    float2 rigid=float2((water-y)*roll,bob+(x-cx)*roll);
    float top=jet?mix(298.,135.,side):mix(310.,458.,side);
    if(monsoon)top=197.;
    float mask=(jet?band(x,31.,823.):band(x,616.,1153.))*smoothstep(top,top+17.,y);
    if(monsoon)mask=smoothstep(197.,213.,y)*band(x,665.,1055.);
    if(karst){
        float hull=band(x,673.,1187.);
        float bow=band(x,533.,774.)*(1.-smoothstep(658.+.66*(x-532.),704.+.66*(x-532.),y));
        mask=smoothstep(388.,400.,y)*max(bow,hull);
    }
    mask*=1.-smoothstep(water+1.,water+13.,y);
    float pier=jet?band(y,568.,651.)*(band(x,405.,482.)+band(x,815.,918.)):0.;
    mask*=1.-pier;
    uv+=rigid*mask;
    float sky=(1.-smoothstep(top-62.,top-12.,y))*aside(x,cx-110.,cx+110.);
    uv.x+=sky*6.2*sin(.18*t+.004*x);
    float shore=monsoon?722.:jet?637.:712.;
    if(karst)shore=x<446.?849.:x>1366.?820.:830.;
    float nearBoat=jet?max(band(x,49.,394.),band(x,476.,821.)):band(x,630.,1151.);
    if(monsoon)nearBoat=band(x,676.,1018.);
    if(karst)nearBoat=band(x,737.,1183.);
    float depth=smoothstep(mix(shore,water,nearBoat),mix(shore,water,nearBoat)+16.,y);
    float gleam=0.;
    if(depth>0.){
        float v=(y-shore)/(941.-shore);
        float a=sin(.36*y+.022*x+1.4*t+1.62*sin(.067*y-.76*t));
        float b=sin(1.12*y-.038*x-2.1*t+1.36*sin(.021*x+.73*t));
        float c=sin(.027*x+.109*y+.89*t);
        uv+=depth*float2((a+1.12*b+1.7*c)*(1.6+v),.93*a+.76*b+.52*c);
        gleam=depth*(.093*smoothstep(2.23,2.91,a+b+c)+.013*(a+c));
    }
    float3 rgb=art.sample(ink,uv).rgb;
    float3 col=mix(rgb,float3(dot(rgb,float3(.28,.58,.14))),.136);
    col=col*float3(.989,.991,.986)*(.991+.009*cos(t*.41+.005*x))+gleam*float3(.95,1.,1.);
    if((karst&&y>741.&&y<832.)||(!karst&&y>551.&&y<723.)){
        for(ulong m=nearby(s,p);m;m&=m-1){uint j=ctz(m);
            Ped a=s.people[j];
            if(a.style.w>=90.){col=parader(art,cast,col,p,a,float3(1.04,1.,.94));continue;}
            bool onBoard=jet?(a.motion.y<603.&&a.motion.x<700.)||a.motion.y==614.:a.motion.y<=690.;
            if(monsoon)onBoard=a.motion.y<680.;
            if(karst)onBoard=a.motion.y<804.;
            float2 point=onBoard?uv:p;
            float2 r=(point-a.motion.xy)/a.motion.z;
            if(abs(r.x)>51.||r.y>8.||r.y< -118.)continue;
            if(jet&&a.motion.y>=605.&&a.motion.y<=613.&&!((x>416.&&x<478.)||(x>812.&&x<910.)))continue;
            if(onBoard&&r.y> -20.)continue;
            if(karst&&onBoard&&uv.y>784.)continue;
            if(monsoon&&onBoard&&uv.y>646.-.25*max(0.,uv.x-945.))continue;
            col=folkActor(cast,col,point,a,1.,float3(1.04,1.,.94));
        }
    }
    if(y<143.){
        col=flight(gulls,col,p,t,jet?6.5:4.2,23.,135.,94.);
        col=flight(gulls,col,p,t,1.7,32.,-114.,57.);
    }
    return saturate(col);
}
