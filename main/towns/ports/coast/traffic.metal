// Harbour boats operate on the painted waterline. Atlas cells contain the
// rig, hull and oars together, on a transparent straight-alpha ground.
float4 cargoCell(Picture atlas,float2 uv,int n,float pitch){
    if(any(uv<1.5)||any(uv>float2(254.5,126.5)))return 0.;
    float2 at=uv+float2(n%12*256,n/12*128);
    float4 a=atlas.sample(ink,at+float2(pitch,pitch)),b=atlas.sample(ink,at-float2(pitch,pitch));
    float4 c=atlas.sample(ink,at+float2(-pitch,pitch)),d=atlas.sample(ink,at+float2(pitch,-pitch));
    return .25*float4(a.rgb*a.a+b.rgb*b.a+c.rgb*c.a+d.rgb*d.a,a.a+b.a+c.a+d.a);
}
float4 launchPaint(Picture atlas,float2 local,float size,int hull,float beat){
    float2 uv=local/size+float2(128,78);
    int i=int(beat);
    float pitch=min(.97,.23/size);
    return mix(cargoCell(atlas,uv,48*hull+i,pitch),cargoCell(atlas,uv,48*hull+(i+1)%48,pitch),fract(beat));
}
float3 cargoBoat(float3 c,Picture sheet,float2 p,float t,int plate){
    bool palms=plate==31;
    float y=palms?566.:plate==45?834.:plate==46?800.:plate==47?786.:plate==48?809.:855.;
    if(palms?(p.y<278.||p.y>798.):(p.y<y-81.||p.y>y+65.))return c;
    int hull=palms?3:plate-45;
    // A run in either direction starts and ends beyond the painting.
    // On the strait the course bends out to sea beyond the sandy point.
    float run=palms?69.:plate==49?80.:plate==45?54.:plate==48?52.:48.;
    float start=palms?21.:plate==45?10.:plate==46?26.:plate==47?13.:plate==48?22.:22.;
    float travel=(t+start)/run;
    bool west=palms||((int(floor(travel))%2==1)!=(plate==46||plate==48));
    // 马六甲的小艇只从沙嘴后面驶来，由近处左边出画：往远处开，久看会觉得它没有去处
    float signX=west?-1.:1.;
    float phase=fract(travel);
    float beat=fract(t/(2.49+.09*hull)+.137*hull);
    float speed=phase*(palms?1.091:1.23);
    float bow=1910.;
    float x=mix(-245.,bow,west?1.-speed:speed)-2.3*signX*cos(beat*6.28318-1.08);
    if(abs(x-p.x)>209.)return c;
    float size=plate==45?.513:plate==46?.535:plate==47?.646:plate==48?.586:.325;
    if(palms){
        float depth=smoothstep(815.,1245.,x);   // 在沙嘴尖 (1276,383) 之前就驶到它外侧的远海
        y=mix(566.+.00022*powr(max(0.,752.-x),2.),354.,depth);
        size=mix(.505,.084,depth);
    }else if(plate==49){
        // In the channel between the headland and the anchored hull
        // the only open water is a shallow strip above the bottom bar.
        y=865.-17.*smoothstep(373.,525.,x)*(1.-smoothstep(608.,764.,x));
    }else y+=.008*(x-674.);
    float2 r=float2((p.x-x)*signX,p.y-y);
    float wave=sin(p.x*.065+t*1.47+p.y*.41)+.53*cos(p.x*.112-p.y*1.24+t*2.29);
    float angle=.009*sin(t*1.375+.9*hull)+.005*cos(beat*6.28318);
    r.y+=angle*r.x+size*.96*cos(t*1.862);
    float2 d=r/size;
    float3 wet=c;
    float keel=smoothstep(-114.,-73.,d.x)*(1.-smoothstep(83.,113.,d.x));
    float below=d.y-.95*wave;
    if(below>0.&&below<55.&&abs(d.x)<139.){
        float2 m=float2(r.x+wave*(1.+.086*below),-1.36*r.y+.68*wave);
        float4 ref=launchPaint(sheet,m,size,hull,beat*48.);
        wet+=.45*(1.-smoothstep(1.,51.,below))*(ref.rgb-c*ref.a);
    }
    wet*=1.-.34*keel*exp(-.056*below*below);
    float aft=-d.x-89.,back=band(aft,0.,154.);
    float wake=back*(1.-smoothstep(20.,147.,aft))*exp(-.28*powr(abs(below-.095*aft-1.45*wave),2.));
    float lip=band(d.x,57.,111.)*exp(-.32*powr(abs(below-1.-wave),2.));
    // The blade enters once per stroke. Ripples stay behind as the boat moves.
    float splashAge=fract(beat-.062);
    float2 ring=(d-float2(15.-splashAge*125.,16.))/(float2(1.,.305));
    float rip=exp(-.068*powr(abs(length(ring)-4.-29.*splashAge-wave),2.))*(1.-smoothstep(.14,.89,splashAge));
    wet+=float3(.233,.227,.19)*(.58*wake+.68*lip+.89*rip);
    float4 body=launchPaint(sheet,r,size,hull,beat*48.);
    float3 color=body.rgb*float3(1.092,1.035,.961);
    // The top of the blade remains visible through the shallow stroke.
    float pull=smoothstep(.0,.068,beat)*(1.-smoothstep(.367,.481,beat));
    float clear=1.-.096*smoothstep(1.,6.,below)-.78*pull*smoothstep(15.,23.,below);
    float3 v=wet+clear*(color-wet*body.a);
    float cover=1.;
    if(palms){
        cover=mix(1.,smoothstep(.008,.101,c.b-c.r),1.-smoothstep(638.,688.,p.x));
        if(p.x>1250.)cover*=smoothstep(.09,.17,c.b-c.r);   // 沙嘴和树在船前面
    }
    return mix(c,v,cover*(plate==49?.78:.925));
}
// Tiny sail in the Japanese cove. Occlude on actual land, branches and hull.
float3 baySail(float3 c,Picture canvas,float2 p,float t){
    if(p.x<663.||p.y<500.||p.y>730.)return c;
    // 从右侧画外驶来，经大船后面，藏进近处的树丛后面。越近越大、越快。
    float v=fract((t+58.)/120.);
    v=mix(v,v*v,.45);
    float x=1735.-v*880.;
    float y=548.+.141*(1735.-x)+.48*sin(t*1.23);
    float2 delta=(p-float2(x,y))/((y-470.)/124.);
    if(abs(delta.x)>52.||delta.y< -46.||delta.y>29.)return c;
    float mask=smoothstep(.037,.143,c.b-c.r)*smoothstep(667.,774.,p.x);
    float3 water=c;
    float wave=sin(.87*p.y+.16*p.x+.94*t);
    float2 r=delta;
    if(r.y>0.)r=float2(r.x+wave*(1.+.132*r.y),-1.46*r.y+.53*wave);
    float2 uv=float2(764.,496.)+(r+.021*sin(1.4*t)*float2(r.y,-r.x))/.074;
    float4 dye=0.;
    if(uv.y>9.&&uv.y<500.&&abs(r.x)<26.){
        for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++){
            float4 col=canvas.sample(ink,uv+float2(j,k)*4.42);
            dye+=float4(col.rgb*col.a,col.a)/9.;
        }
    }
    float opacity=delta.y>0.?.36*(1.-smoothstep(1.,20.,delta.y)):.88;
    water+=opacity*(mix(dye.rgb,dye.a*float3(.69,.773,.817),.17)-c*dye.a);
    water+=.146*band(delta.x,14.,50.)*exp(-.51*powr(abs(delta.y-.098*(delta.x-16.)-.43*wave),2.));
    return mix(c,water,mask);
}
