// x: signed distance along the front; y: distance inland; z: land-use weight.
// The atlas and the regional plans use the same frame as their towns.
struct Croft {float2 site;float2 east;float amount;};
Croft croftSite(float2 delta,float h,float d,constant Params& p){
    Croft out={float2(0.),float2(1.,0.),0.};
    if(h<.57 || h>46. || d> -4.8)return out;
    float best=550.*550.;
    for(uint i=0;i<4;i++){
        float2 v=delta-p.sites[i].xy;
        float r=dot(v,v);
        if(r>=best-(best<550.*550.?TIE:0.))continue;
        float2 axis=p.coastAxes[i];
        float2 q=float2(dot(v,axis),v.x*axis.y-v.y*axis.x);
        float rim=144.+max(0.f,q.y-101.)*.49;
        float outside=max(smoothstep(rim-11.,rim+32.,abs(q.x)),smoothstep(320.,389.,q.y));
        out={q,axis,outside};best=r;
    }
    for(uint i=0;i<p.numTowns;i++){
        float2 v=delta-p.district[i].xy;
        float r=dot(v,v);
        if(r>=best-(best<550.*550.?TIE:0.))continue;
        // Small landfalls never seed a ring of generic European cottages.
        // The farm, the field material and its displacement use this same mask.
        if(p.wings[i].w<0.){
            best=r;out.amount=0.;continue;
        }
        if(p.apron[i].z<53.)continue;
        float2 axis=p.district[i].zw;
        float2 q=float2(dot(v,axis),v.x*axis.y-v.y*axis.x-p.apron[i].x+48.);
        float margin=max(abs(q.x)-p.apron[i].z,q.y-48.-p.apron[i].w);
        out={q,axis,smoothstep(5.,39.,margin)};best=r;
    }
    float land=smoothstep(.57,2.42,h)*(1.-smoothstep(22.,46.,h))*smoothstep(4.8,16.,-d);
    out.amount*=land*smoothstep(7.,48.,out.site.y)*(1.-smoothstep(372.*372.,528.*528.,best));
    return out;
}
// Follow a contour lane out of town. Fields drain to the lane and the
// cross paths turn at the divisions between neighbouring holdings.
float2 farmWarp(float2 at){
    float x=at.x;
    float y=at.y-94.-.14*abs(x)-15.*sin(.025*x+.3)-6.*sin(.057*x-1.2);
    return float2(x+.21*y+4.8*sin(.063*y+.026*x),y+3.9*sin(.049*y-.018*x));
}
// Sheltered landing clusters set back from the high-water margin.
// Their shore lane and the track to the drying yards share these bends.
float2 landingPath(float2 site){
    float x=site.x;
    return float2(x+5.6*sin(.073*site.y)+.14*site.y,site.y-89.-10.2*sin(.041*x)-.069*abs(x));
}
float fishingReach(float2 site){
    float2 c=landingPath(site);
    float bay=1.-smoothstep(15.,35.,abs(c.x-106.*round(c.x/106.)));
    return bay*(1.-smoothstep(21.,47.,abs(c.y)));
}
// 小村占的地：大路和岔路的路口，有的路口没有村。农庄（farms.metal.inc）和村里的泥地都看它
float hamlet(Croft c,float2 road){
    const float k=round(road.x/72.),h=hash(uint3(uint(int(k)+512),uint(int(c.east.x*997.)+1000),uint(int(c.east.y*997.)+1000)));if(h>.8)return 0.;
    return 1.-smoothstep(.55,1.,length(float2((road.x-72.*k)/(34.+14.*h),road.y/(24.+10.*h))));
}
float fieldCover(Croft c,float slope,float2 belt){
    return c.amount*(1.-smoothstep(.24,.84,slope))*(1.-max(belt.x,belt.y));
}
float3 farmland(float3 base,Croft c,float weight,float pixel,float3 g,float3 t,float4 zone){
    float2 m=farmWarp(c.site);
    float2 plots=m+float2(6.1*sin(.087*m.y+.032*m.x)+4.5*g.x,2.6*sin(.038*m.x+.016*m.y)+1.48*g.y+.69*t.y);
    float row=floor(plots.y/14.5);
    float2 uv=float2(plots.x/(23.+7.*sin(1.73*row))+.61*row,plots.y/14.5);
    float chain=sin(1.42*row+3.41*floor(uv.x));
    uv.x+=.076*chain*fract(uv.y)*(1.-fract(uv.y));
    float2 part=fract(uv);
    float2 border=min(part,1.-part)*float2(22.,14.5);
    uint2 block=uint2(int2(floor(uv))+int2(256));
    float key=hash(uint3(block,164)),age=hash(uint3(block,931));
    float2 headland=abs(float2(m.y,m.x-72.*round(m.x/72.)));
    float aa=max(.1f,pixel*.82);
    float lane=1.-smoothstep(.72,1.45+aa,headland.x);
    float path=1.-smoothstep(.28,.75+aa,headland.y);
    float bank=1.-smoothstep(.13,.51+aa,min(border.x,border.y));
    float ridge=sin((key<.48?plots.x:plots.y)*3.55+.46*t.x);
    float furrow=smoothstep(.18,.63,t.y+.53*g.x+.44);
    float3 rye=mix(float3(.166,.237,.071),float3(.57,.422,.136),key);
    float3 rice=mix(float3(.118,.202,.063),float3(.392,.369,.114),key);
    rice=mix(rice,float3(.155,.267,.218),smoothstep(.81,.93,age));
    float3 crop=mix(rye,rice,zone.z+.44*zone.w);
    crop=mix(crop,float3(.348,.241,.127),smoothstep(.78,.97,age)*(1.-zone.z));
    float ripeness=.46+.37*sin(m.x*.106+m.y*.064+6.3*t.x)+.61*t.y;
    crop*=.86+.12*age+.36*t.y+.48*g.x+.18*ripeness+.112*ridge*(1.-smoothstep(.16,.81,pixel));
    float cut=1.-smoothstep(.008,.04+.022*aa,abs(part.y-.49+.068*sin(m.x*.17)));
    crop*=1.-.17*cut*smoothstep(.28,.66,age);
    float3 dike=mix(float3(.134,.158,.058),float3(.349,.266,.126),zone.z);
    crop=mix(crop,dike,.88*bank);
    float edge=smoothstep(.48,.68,part.y)*(1.-smoothstep(.19,.72+aa,border.y));
    crop*=1.-.31*edge;
    float2 wharf=landingPath(c.site);
    float2 slab=wharf/float2(8.2,5.4);
    float2 lot=abs(fract(slab)-.5);
    float drier=1.-smoothstep(.30,.45,max(lot.x,lot.y));
    float haven=fishingReach(c.site);
    float grains=hash(uint3(uint2(int2(floor(slab))+int2(256)),238));
    float3 pad=mix(float3(.368,.284,.189),float3(.701,.542,.304),grains);
    float yard=haven*smoothstep(.13,.39,grains)*(.28+.72*drier);
    crop=mix(crop,pad*(.96+.69*t.y),.84*yard);
    float wharfLane=1.-smoothstep(.58,1.36+aa,abs(wharf.y));
    float link=abs(wharf.x-106.*round(wharf.x/106.));
    float connector=(1.-smoothstep(.52,1.16+aa,link))*smoothstep(-43.,-14.,wharf.y)*(1.-smoothstep(-2.,13.,m.y));
    // 村里踩实的泥地，边上草和碎石咬进来
    const float trodden=hamlet(c,m);
    if(trodden>0.){float3 earth=mix(float3(.315,.262,.172),float3(.478,.392,.262),saturate(.5+1.1*t.x+.7*g.y));crop=mix(crop,mix(earth,float3(.215,.238,.112),.75*smoothstep(.16,.42,g.x+.5*t.y)),.86*smoothstep(.08,.62,trodden+.42*t.y+.35*g.x));}
    float3 trail=float3(.555,.417,.253)*(.87+.47*t.x);
    float verge=1.-smoothstep(1.1,2.8+aa,headland.x);
    crop=mix(crop,dike*.71,verge*.64);
    crop=mix(crop,trail,max(max(.66*path,lane),max(wharfLane,connector)));
    // Leave some parcels fallow and interrupt distant field boundaries.
    float brush=smoothstep(.07,.42,g.x-.53*t.y+.28*(age-.5)+.19*furrow);
    crop=mix(crop,base,.47*brush*(1.-lane));
    return mix(base,crop,weight*.90);
}
