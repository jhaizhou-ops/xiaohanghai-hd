// Offsets in the world grid. Positive v points inland from the first
// dry cross section of the surveyed coast. No reference to the camera.
float2 crossing(float2 delta,uint i,constant Params& p){
    float4 axes=p.district[i],dims=p.apron[i];
    float2 q=delta-axes.xy;
    float u=dot(q,axes.zw);
    float4 wings=p.wings[i];
    float radius=wings.x>0.?wings.x:dims.z;
    float coast=dims.x+dims.y*u*u;
    float t=abs(u)-radius;
    if(wings.x>0. && t>0.){
        coast=dims.x+dims.y*radius*radius+t*(u<0.?wings.y:wings.z)
             +3.65*sin(.069*t)*min(1.f,t/22.);
    }else coast+=p.reliefTown[i].z*(1.-smoothstep(.0,.51*radius,abs(u-p.reliefTown[i].w)));
    return float2(u,q.x*axes.w-q.y*axes.z-coast);
}
float2 townRim(float u,uint i,constant Params& p){
    float k=clamp(12.+12.*u/p.apron[i].z,0.f,23.999f);
    uint j=25*i+uint(k);
    return mix(float2(p.rim[j]),float2(p.rim[j+1]),fract(k))*float2(1.,1./255.);
}
float developed(float2 delta,constant Params& p){
    float occupied=0.;
    for(uint i=0;i<p.numTowns;i++){
        float2 q=crossing(delta,i,p);float4 d=p.apron[i];
        float side=1.-smoothstep(d.z-2.,d.z+16.,abs(q.x));
        if(side<=0. || q.y< -12. || q.y>d.w+24.)continue;
        float2 rim=townRim(q.x,i,p);
        float back=1.-smoothstep(rim.x-15.,rim.x+10.,q.y);
        float landing=mix(rim.y,1.,smoothstep(3.,22.,q.y));
        occupied=max(occupied,side*back*landing*smoothstep(-12.,-3.,q.y));
    }
    return occupied;
}
// Local river mouths are cut on the city side of the existing pilot
// contour. Match the analytic centreline in districts.py at all LODs.
float inletDistance(float2 q,float4 form,float4 d,float core){
    // A negative width selects Dejima. Keep the channel inside the
    // surveyed coast. The two cuts converge towards the landward bridge.
    if(form.z<0.){
        float edge=25.-.125*clamp(q.y,0.,24.);
        float sides=min(3.38-abs(abs(q.x)-edge),27.-q.y);
        float moat=min(4.68-abs(q.y-24.),24.-abs(q.x));
        return max(sides,moat);
    }
    // P18 uses the unused shoulder centre (the lagoon has no hill).
    // Three independent cuts, in the same coordinates as lagoon_channels().
    if(form.y>400.){
        float a=13.7-4.6*smoothstep(0.,64.,q.y)-abs(q.x+34.-10.*sin(.045*q.y));
        float b=5.45-abs(q.x-62.-6.*sin(.06*q.y));
        float c=6.1-abs(q.x+92.+5.*sin(.051*q.y));
        // Arsenale: a water gate through to a wider basin, then a
        // separate tidal cut around the Dorsoduro warehouse quarter.
        float yard=min(6.9+9.*smoothstep(15.,30.,q.y)-abs(q.x-157.),65.-q.y);
        float creek=5.2-abs(q.x+200.+2.5*sin(.073*q.y))-12.*smoothstep(70.,98.,q.y);
        return max(max(yard,creek),max(a,max(b,c))-18.*smoothstep(131.,166.,q.y));
    }
    float mid=form.w+clamp(q.y/22.,0.,1.)*sin(q.y*.047)*min((core>0.?core:d.z)*.063,7.);
    float tip=smoothstep(d.w*.56,d.w*.82,q.y);
    return form.z*(1.-tip)-abs(q.x-mid)-tip*5.;
}
float bankDistance(float2 delta,float original,float rough,constant Params& p){
    if(original>14.)return rough;
    for(uint i=0;i<p.numTowns;i++){
        float2 q=crossing(delta,i,p);float4 d=p.apron[i];
        if(abs(q.x)>d.z+28.||q.y< -62.||q.y>d.w+24.)continue;
        // A shallow lowland berth needs a longer merge with the old
        // shore. Preserve natural headlands on steep coasts and the flanks.
        float apron=(1.-smoothstep(.035,.115,p.reliefTown[i].x))*(1.-smoothstep(.45,.89,abs(q.x)/d.z))*(1.-p.reliefTown[i].y);
        float mask=(1.-smoothstep(d.z-1.,d.z+28.,abs(q.x)))*smoothstep(-31.-30.*apron,-7.-16.*apron,q.y)*(1.-smoothstep(d.w,d.w+24.,q.y));
        // On a steep coast the quay may stand well inside the old shore. Off the middle
        // of the town whatever is left of that goes too, or it stays behind as an islet.
        if(original<6. && p.landform[i].z==0.)
            mask=max(mask,(1.-smoothstep(.3,.45,abs(q.x)/d.z))*(1.-smoothstep(-3.,6.,original))*smoothstep(-60.,-42.,q.y)*(1.-smoothstep(d.w,d.w+24.,q.y)));
        // The protected part of the channel remains water. Outlying
        // stations retain a short natural slope at each side.
        float2 rim=townRim(q.x,i,p);
        float natural=(1.-rim.y)*(1.-smoothstep(-2.,8.,q.y));
        float beach=mix(-q.y,-q.y*.78,p.reliefTown[i].y);
        // Expose irregular wash at unbuilt ends, retain the same protected channel.
        beach+=natural*clamp(rough-beach,-6.f,4.f)*.62;
        rough=mix(rough,beach,mask*(1.-smoothstep(5.,13.7,original)));
        if(p.landform[i].z!=0. && q.y> -7.)rough=max(rough,inletDistance(q,p.landform[i],d,p.wings[i].x));
    }
    return rough;
}
float terrace(float2 delta,float gap,float height,constant Params& p){
    for(uint i=0;i<p.numTowns;i++){
        float2 q=crossing(delta,i,p);float4 d=p.apron[i];
        float low=1.-smoothstep(.024,.12,p.reliefTown[i].x);
        // A ridge on one flank can coexist with a low alluvial plain.
        float shoulder=1.-smoothstep(22.,133.,abs(q.x-p.landform[i].y));
        low*=1.-.84*shoulder*smoothstep(2.,9.,p.landform[i].x);
        float reach=1.-smoothstep(d.z+170.,d.z+548.,abs(q.x));
        height=mix(height,min(7.f,height*.237f),low*.97*reach*(1.-smoothstep(760.,1028.,length(p.district[i].xy)))*smoothstep(-81.,18.,q.y)*(1.-smoothstep(d.w+340.,d.w+715.,length(delta-p.district[i].xy))));
        if(abs(q.x)>d.z+36.||q.y< -13.||q.y>d.w+46.)continue;
        float side=1.-smoothstep(d.z-1.,d.z+36.,abs(q.x));
        float2 rim=townRim(q.x,i,p);
        float back=1.-smoothstep(rim.x,rim.x+57.,q.y);
        float rise=p.reliefTown[i].x;
        float y=1.52+max(q.y,0.f)*rise;
        y+=saturate((q.y-5.)/23.)*min(1.f,rise*11.f)*(.94*sin(q.x*.059+q.y*.07)+.51*cos(q.y*.184-q.x*.029));
        float4 form=p.landform[i];
        y+=form.x*smoothstep(6.,73.,q.y)*(1.-smoothstep(0.,60.,abs(q.x-form.y)));
        if(form.z<0.)y=mix(y,1.65+.047*max(0.,q.y-23.),(1.-smoothstep(24.,40.,abs(q.x)))*(1.-smoothstep(29.,60.,q.y)));
        float raw=1.-rim.y;
        float land=smoothstep(-.73,1.37+raw*3.,mix(q.y,-gap,raw));
        side*=1.-raw*.53*(1.-smoothstep(0.,8.,q.y));
        if(p.reliefTown[i].y>.5){
            // Keep the bank at the natural waterline between working landings.
            land=smoothstep(.02,5.,mix(q.y,-gap,raw*.78));
        }
        y=mix(-max(.12f,.27f*gap),y,land);
        height=mix(height,y,side*back*smoothstep(-13.,-2.,q.y)*(1.-smoothstep(2.,9.,gap)));
        // Keep the visible quay face free where the coarse shoreline
        // intersects a sloping district. This cut can only lower dry ground.
        float working=side*rim.y*smoothstep(-13.,-7.,q.y)*(1.-smoothstep(2.,6.,q.y));
        float limit=mix(-1.36,1.39,smoothstep(.63,2.6,q.y));
        height=mix(height,min(height,limit),working);
        if(form.z!=0. && q.y> -7.){
            float cut=smoothstep(-1.92,1.33,inletDistance(q,form,d,p.wings[i].x));
            height=mix(height,min(height,-2.15),cut);
        }
    }
    return height;
}

float2 toEye(float2 v,constant Params& p);
float3 cityProjection(float3 eye,constant Params& p){
    float3 x=float3(eye.x-p.focus.x,eye.y+p.eye,eye.z-p.focus.y)/p.chart.z;
    // 图钉在世界里：castFrom.xy 是画图那一刻的太阳斜多少，zw 是船从图心走开了多远。转镜头、
    // 船晃、太阳挪一丝都不用重画（projectBlocks）
    float2 q=toEye(x.xz,p)-p.castFrom.xy*x.y+p.castFrom.zw;
    return float3(.5+q/655.36,x.y);
}
// 影子到船四周 320 为止，越靠边越淡。按船算，不按图算
float castEdge(float2 uv,constant Params& p){
    const float2 q=abs((uv-.5)*655.36-p.castFrom.zw)/640.;return smoothstep(0.,.12,.5-max(q.x,q.y));
}
float townShadow(float3 pos,constant Params& p,texture2d<half> roofs){
    float3 at=cityProjection(pos,p);
    float v=float(roofs.sample(lin,at.xy,level(0)).r)*87.;
    float border=castEdge(at.xy,p);
    return smoothstep(.53,2.4,v-at.z)*border*(1.-p.overcast);
}
// A wall the sun runs along falls on less than one texel of that map, and would be in and
// out of its own roof's shadow as she moves. It is asked for a step out from the wall.
float wallShadow(float3 pos,float3 n,constant Params& p,texture2d<half> roofs){
    return townShadow(pos+float3(n.x,0.,n.z)*(1.1*p.chart.z),p,roofs);
}
bool groundCoverMask(float2 delta,constant Params& p){
    for(uint i=0;i<p.numTowns;i++){
        float2 q=crossing(delta,i,p);
        if(abs(q.x)<p.apron[i].z && q.y<19.&&q.y> -12. && townRim(q.x,i,p).y>.26)return true;
    }
    return false;
}
// Bank coverage includes the spaces between working quays. A town's
// occupancy mask intentionally excludes unpaved stretches of this strip.
float waterEdge80(float2 delta,constant Params& p){
    float blend=0.;
    for(uint i=0;i<p.numTowns;i++){
        float2 loc=crossing(delta,i,p);
        float width=1.-smoothstep(p.apron[i].z-6.,p.apron[i].z+9.,abs(loc.x));
        blend=max(blend,width*(1.-smoothstep(.75,5.8,abs(loc.y-.83))));
    }
    return blend;
}
// 这一处的水离码头有多近，1 在脚下，四十来步外是 0。在水面网格上算好（waterMesh），格子之间补平
float quayContact(float2 delta,constant Params& p){
    float contact=0.;
    for(uint i=0;i<p.numTowns;i++){const float2 loc=crossing(delta,i,p);contact=max(contact,(1.-smoothstep(p.apron[i].z-6.,p.apron[i].z+9.,abs(loc.x)))*(1.-smoothstep(4.,42.,abs(loc.y))));}
    return contact;
}
float breakerPulse(float2 at,constant Params& p);
template<bool lit> float3 waterfrontReflection(float contact,float3 color,float3 sky,float3 pos,float2 slope,float distance,float2 uv,
                     constant Params& p,texture2d<half> reflections,texture2d<half> noise,
                     float px, Lighting light,float2 forcing){
    const float open=floor(p.quayMirror*.5)*2.,weight=p.quayMirror-open;const bool roads=open>0.;
    float2 view=(pos.xz-p.focus)/p.chart.z;
    float2 eye=float2(.5+pos.x*focal*p.height/p.width/pos.z,skyline(p)-pos.y*focal/pos.z);
    // The mirrored town is already mipmapped. Clamp at both edges and
    // filter between levels rather than resolving the full-detail facade.
    constexpr sampler glance80(coord::normalized,address::clamp_to_edge,filter::linear,mip_filter::nearest);
    constexpr sampler waterMirror80(coord::normalized,address::clamp_to_edge,filter::linear,mip_filter::linear);
    // One coarse look first: most of a night sea has no lamp above it.
    float lamplit=0.;
    if(lit && (p.quayMirror>.001||p.worldWeight>0.) && p.skyTime.y<.9){
        lamplit=(1.-p.skyTime.y)*(1.-smoothstep(260.,520.,length(view)));
        if(lamplit>0.){
            float3 glance=float3(reflections.sample(waterMirror80,eye-float2(0.,.03),level(4.2)).rgb);
            lamplit*=step(.004,glance.r-1.3*glance.b);
        }
    }
    if(!roads && lamplit<=0. && (weight<.001||distance>=51.))return color;
    float2 delta=float2(dot(view,p.world.zw),view.x*p.world.w-view.y*p.world.z);
    float foot=0.;
    if(weight<=.001||distance>=51.)contact=0.;
    else if(contact>0.&&abs(distance)<8.)foot=waterEdge80(delta,p);
    contact*=1.-smoothstep(40.,51.,distance);
    // Out of reach of the bank, of the roads and of every lamp the rest adds nothing.
    float far=.335*(open/400.)*(1.-smoothstep(135.,260.,length(view)));
    if(far<=0. && lamplit<=0. && contact<=.001)return color;
    // Leave space for reflected shapes in the sheltered foreground. Use
    // the physical world coordinate for ripple drift across a camera turn.
    float2 rip=0.;
    float bank=weight*foot*(1.-smoothstep(2.,8.,abs(distance)));
    float lod=clamp(log2(max(1.f,17.*px)),.65,4.25);
    if(contact>.001){
        float2 uv0=seaPoint(uv,p)*(1./16.)-p.waveOffset.xy*.012;
        rip=(float2(noise.sample(tile,uv0,level(lod)).rg)-.5)*smoothstep(.001,.16,contact);
    }
    float2 wobble=(float2(.047,.092)*slope+.010*rip)*
                  (.36+.67*p.rough+.51*(1.-contact))*(1.-.56*bank);
    float spread=.72+.93*p.rough+.21*bank+.38*smoothstep(.08,.59,px);
    float4 mirror=contact>0.?float4(reflections.sample(waterMirror80,eye+wobble,level(spread))):0.;
    float3 shade=mirror.rgb-color*mirror.a;
    float bankside=.535*contact*weight;
    float3 c=color+shade*bankside-color*.117*contact*weight;
    // One coarse look first: over most of the roads nothing stands that could show.
    if(far>bankside && reflections.sample(glance80,eye+wobble*2.2,level(5.)).a>.002){
        // Out in the roads every wave throws a sail its own way, mostly up and
        // down. It takes the place of the sky there, never of the water's own light.
        float2 throwing=wobble*2.2,apart=float2(.004,.026)*(.5+p.rough);
        float4 sail=.5*(float4(reflections.sample(waterMirror80,eye+throwing*.8-apart,level(spread+1.9)))
                       +float4(reflections.sample(waterMirror80,eye+throwing*1.2+apart,level(spread+1.9))));
        c+=.5*(far-bankside)*(sail.rgb-sail.a*sky);
    }
    // Every wave between the quay and the eye throws a lamp once. Rough water
    // draws it out into a broken column that reaches well past the bank.
    if(lit && lamplit>0.){
        float facet=mix(powr(saturate(.50+2.6*slope.y),2.6),.42,smoothstep(.12,.7,px));
        // Nor does a face turned away from the bank show one.
        lamplit*=.05+2.2*facet;
        if(lamplit>.09){
            float3 lamps=0.;float up=.004,sum=0.;
            for(int i=0;i<4;i++){
                float2 at=eye+float2(wobble.x*.9+.0025*(i&1?1.:-1.),-up+.35*wobble.y);
                float3 m=float3(reflections.sample(waterMirror80,at,level(1.2+.45*i)).rgb);
                float w=exp(-13.*up);
                lamps+=w*max(0.,m.r-1.6*m.b-.015)*float3(1.,.55,.20);sum+=w;up=up*2.1+.005;
            }
            c+=ownLight(lamps/sum*((p.worldWeight>0.?2.6:1.7)*lamplit),p);
        }
    }
    if(bank>.002){
        // Fine backwash laps the actual foot of the bank. Break the rim
        // in space, then vary its width with arrival and retreat.
        float2 st=float2(p.world.x,-p.world.y)+float2(delta.x,-delta.y);
        float3 swash=float3(noise.sample(tile,st/9.+float2(.006,-.009)*p.t,level(lod+.58)).rgb)-.5;
        float h=clamp((pos.y+p.eye)/p.chart.z,-.68,.82);
        float front=saturate(.43+.69*forcing.y+.29*h+.87*swash.x);
        float line=distance-.52-1.18*front+1.04*rip.x+.68*swash.z;
        float rim=1.-smoothstep(.13,1.11+front,abs(line));
        float network=smoothstep(-.18,.36,swash.y+.61*rip.y+.55*swash.z+.32*front);
        float wash=smoothstep(.22,.89,front+.42*rip.y+.38*swash.x);
        float amount=bank*rim*network*(.29+.82*wash)*(.25+.44*front+.14*forcing.x);
        float3 foam=whiteWater(light,.62,.64);
        float3 shallow=float3(.077,.309,.31)*(.68*light.ambient+.29*light.sun);
        c=mix(c,shallow,.39*bank);
        c=mix(c,foam,amount);
    }
    return c;
}
