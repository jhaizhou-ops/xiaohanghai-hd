// 岸离这儿多远，近处是量过的岸线，远处是海图粗格，和地形（terrainSamples）同一条
float gap97(float2 at,float2 delta,constant Params& p,texture2d<half> chart,texture2d<half> local,texture2d<half> noise,texture2d<half> types){
    float d=float(chart.sample(tile,(at/96.+.5)/float2(2500,1250),level(0)).x)*96.;const float far=length(delta);
    if(far<1010.&&d<420.)d=mix(coastField(at,delta,p,chart,local,noise,types).x,d,smoothstep(817.,1010.,far));
    return d;
}
// 从高处看岸边：一圈透亮的浅水，贴着岸一道断断续续的白浪。近处的滩和碎浪归 beachWater，两边按 aloft 交替
float3 highShore(float3 col,float d,float3 point,float high,Lighting E,constant Params& p,texture2d<half> noise){
    high*=1.-smoothstep(620.,900.,length(point.xz)/p.chart.z*p.loft.x);if(d>=62.||high<=0.)return col;      // 再远的岸已经化进天边，浪边也跟着没
    const float2 rel=(point.xz-p.focus)/p.chart.z,at=p.world.xy+float2(dot(rel,p.world.zw),rel.x*p.world.w-rel.y*p.world.z);
    const float2 wide=float2(noise.sample(tile,at/310.,level(1.)).rg)-.5,fine=float2(noise.sample(tile,at/83.+.0021*p.t,level(1.)).rg)-.5;
    const float lit=.44+.36*E.ambient+.30*E.sun;
    const float shelf=1.-smoothstep(3.,12.8,d*(1.+.7*wide.x));
    col=mix(col,float3(.105,.395,.420)*lit*1.25,high*.62*shelf);
    const float roll=.5+.5*sin(1.1*p.t+9.*wide.y-.35*d),lap=1.-smoothstep(.2,4.2,abs(d-1.5+8.*fine.x-1.4*roll));
    return mix(col,float3(.83,.88,.89)*lit,high*lap*(.55+.40*roll)*smoothstep(-.22,.12,fine.y+.8*wide.y));
}
// Vertex-interpolated depth keeps the water cost local to the inner shelf.
// Crest lines advect across the fixed bathymetry and fragment over the rocks.
float3 beachWater(float px,float3 col,float3 point,float calm,float depth,float exposure,float2 forcing,float crest,
                   float2 slope,Lighting E,constant Params& p,texture2d<half> noise,texture2d<half> imprint,texture2d_array<half> shoals){
    if(depth>=51.||exposure<=.002)return col;
    float2 rel=(point.xz-p.focus)/p.chart.z;
    float2 at=p.world.xy+float2(dot(rel,p.world.zw),rel.x*p.world.w-rel.y*p.world.z);
    float drive=forcing.x;
    float hit=forcing.y;
    float t=p.t;
    float fade=exposure*(1.-smoothstep(17.,51.,depth));
    float3 a=float3(noise.sample(tile,at/33.+.004*t,level(1.1)).rgb)-.46;
    float levelSea=clamp((depth+2.2*a.r+2.63*slope.y)/(.77+.67*drive),-5.,33.);
    // The along-shore field is a signed chart distance, not a depth.
    // Estimate bottom relief from the foreshore slope and the same ridges
    // that seed the emerged blocks. Keep sediment attached to world space.
    const float2 plot=((at-depositOrigin(p))/6.+192.5)/384.;const half4 wide=shoals.sample(lin,plot,1u,level(0));
    float4 region=float4(shoals.sample(lin,plot,2u,level(0)));
    float4 kind=float4(float3(mix(shoals.sample(lin,plot,0u,level(0)).xyz,wide.xyz,half(smoothstep(2.,20.,depth)))),0.);
    float soft=softShore(kind);
    float range=length(rel);
    float3 ray=normalize(point);
    float incidence=saturate(-ray.y+.31*dot(ray.xz,slope));
    float2 lateral=float2(dot(ray.xz,p.world.zw),dot(ray.xz,float2(p.world.w,-p.world.z)));
    float2 tilt=float2(dot(slope,p.world.zw),dot(slope,float2(p.world.w,-p.world.z)));
    float bar=float(wide.w);
    float shelf=1.-smoothstep(3.,47.,depth);
    // Coral seas shelve gently under clear water. Elsewhere the bottom drops
    // away within a ship's length and the bars stay close to the beach.
    float lagoon=saturate(region.w+.12*region.y);
    float away=max(0.f,depth);
    float draft=max(.30f+.045f*away,.32+away*(.197-.076*kind.x+.079*region.x)*mix(2.1,1.,lagoon)
                    -mix(.36,1.81,lagoon)*bar*shelf*mix(1.-smoothstep(4.,17.,depth),1.,lagoon));
    float path=draft*rsqrt(.443+.557*incidence*incidence);
    float2 bed=at+path*(.74*lateral-.43*clamp(tilt,-.47f,.47f));
    float contact=0.,local=0.;
    if(kin108!=4u && range<246. && p.shoreRange<281.){                       // kin108 为 4：四周没有露头的礁石，见 imprintCoast 的 reefs
        local=(1.-smoothstep(183.,245.,range))*(1.-smoothstep(218.,281.,p.shoreRange));
        contact=float(imprint.sample(lin,.5+(at-worldOrigin(p))/512.,level(0)).r)*local;
    }
    float waterLevel=(point.y+p.eye)/p.chart.z;
    float particles=.22*region.x+.54*region.z+.98*kind.z+.25*drive+.66*p.overcast;
    float clear=(1.-.76*kind.z)*(1.-.36*region.z);
    float3 substrate=0.;float caustic=0.;
    // 水深到海底的光回不来（剩不到二百分之一）的地方，不去算海底长什么样
    if((path-2.f)*(.154f+.19f*particles+.17f*(1.f-lagoon))<5.3f){
        float detail=smoothstep(26.,180.,range);
        float3 grit=float3(noise.sample(tile,bed/58.,level(1.25+1.77*detail)).rgb);
        float3 bedrock=float3(noise.sample(tile,bed/197.+.028*grit.xy,level(.96+1.74*detail)).rgb);
        float footprint=local>0.?float(imprint.sample(lin,.5+(bed-worldOrigin(p))/512.,level(0)).r)*local:0.;
        float ledge=smoothstep(.34,.74,.48*bar+.64*bedrock.y+.19*(grit.x-.5));
        float lava=saturate(1.46*footprint+(1.-.86*kind.x)*ledge);
        path-=.88*lava;
        float3 fines=mix(float3(.37,.42,.314),float3(.878,.732,.457),.84*kind.x+.14*region.y);
        fines=mix(fines,float3(.219,.198,.089),kind.z);
        float cracks=1.-smoothstep(.018,.182,grit.z);
        float3 stone=mix(float3(.037,.103,.094),float3(.216,.299,.259),bedrock.x);
        stone*=.72+.51*grit.r-.41*cracks;
        substrate=mix(fines,stone,lava)*(.75+.53*grit.y+.18*bedrock.z);
        // Refracted light disperses with water depth. Fade the fine glints
        // before they are too small to resolve from the whole-ship camera.
        const float down=max(.09f,path+.64*waterLevel);
        if(down<6. && range<164. && clear>.3 && E.sun>.08){
            float2 flash=bed*.116+.062*a.xy+.004*t*float2(.35,1.);
            float edge=float(noise.sample(tile,flash,level(1.2+2.4*detail)).b);
            caustic=(1.-smoothstep(.01,.142,edge))*(1.-smoothstep(1.,6.,down))*(1.-smoothstep(74.,164.,range));
        }
    }
    path=max(.09f,path+.64*waterLevel);
    // Only coral water is clear enough to show sand from fathoms down.
    float3 trans=exp(-path*(float3(.519,.186,.154)+.19*particles+float3(.10,.21,.17)*(1.-lagoon)*smoothstep(1.2,4.5,path)));
    float3 scatter=mix(float3(.015,.302,.329),float3(.046,.536,.49),region.w);
    scatter=mix(scatter,float3(.032,.194,.225),region.x);
    scatter=mix(scatter,float3(.117,.235,.205),saturate(.86*kind.z+.21*region.z));
    // The light that comes back out of deep water is the open sea's own. The
    // shelf only tints it while the bottom is still near.
    float light=.55*E.ambient+.58*E.sun+.11;
    float3 body=mix(scatter*mix(.58,.90,lagoon)*light,col,1.-exp(-path*mix(.46,.13,lagoon)));
    float3 bottom=substrate*(1.+.63*caustic*E.sun)*trans*light+body*(1.-trans);
    float fresnel=powr(1.-incidence,5.);
    float reveal=fade*(.63+.28*clear)*(1.-.71*fresnel)*(.94-.34*drive);
    col=mix(col,bottom,reveal);
    col*=1.-.38*contact;
    // 离岸 15 开外、脚下又没有礁石的地方，下面算出来的浪花一定是零。
    // 位置和时间的角度数很大，用全精度；其余都在零点几到几十之间，半精度够
    if(depth<15. || (soft<.7 && depth<29. && contact>.041)){
        const half2 g=half2(a.xy);const half swell=half(clamp((point.y+p.eye)/p.chart.z,-.95,1.15)),deep=half(depth),lv=half(levelSea),reef=half(contact),loose=half(soft),clean=half(1.-.76*kind.z),blow=half(drive),knock=half(hit);
        const float turning=.694*levelSea+1.83*t+.63*sin(dot(at,float2(.26,.11))-.54*t)+2.31*a.y,beat=.82*t+.13*at.y;
        const half push=half(sin(turning))+.62h*swell+.36h*half(crest-.5);
        const half current=.43h*half(sin(.097*at.x+.182*at.y-.52*t));
        const float2 ribbon=at+.61*a.xy+t*float2(.21,-.16)+float2(.37,-.13)*float(push);
        // 一个像素盖住多大一块水，就取多粗的花纹：远处还按最细的查，查得慢，岸边还落一层盐粒似的噪点
        const float wide=log2(max(1e-4f,px*float(noise.get_width())))-1.;
        const half3 b=noise.sample(tile,ribbon/7.7,level(max(1.2f,wide-log2(7.7f)))).rgb;
        const half3 bubbles=noise.sample(tile,(ribbon+.53*float2(b.xy)-t*float2(.38,-.058))/3.2,level(max(1.37f,wide-log2(3.2f)))).xyz;
        const half web=1.h-smoothstep(.047h,.267h,b.z),pockets=1.h-smoothstep(.039h,.21h,bubbles.z);
        const half fray=.79h*(b.y-.51h)+.68h*(bubbles.x-.5h)+.43h*(bubbles.y-.5h);
        const half rocks=reef+.22h*fray+.11h*push;
        const half collide=smoothstep(.16h,.63h,rocks)*(1.h-smoothstep(.81h,1.14h,rocks));
        const half inner=smoothstep(.059h,.59h,reef);
        const half pulse=smoothstep(-.82h,.89h,.83h*half(sin(turning*.71+float(current)))+.54h*half(sin(beat))+.45h*swell);
        const half arc=inner>0.h?(1.h-smoothstep(.025h,.19h,abs(rocks-(.31h+.179h*half(sin(turning-1.2))))))*inner:0.h;
        const half rim=1.h-smoothstep(.04h,1.96h,lv+.51h*push+fray);
        const half bands=smoothstep(.29h,1.13h,push+1.13h*(b.x-.5h))*(1.h-smoothstep(2.h,11.h,lv));
        const half surf=(.63h*rim+.47h*bands)*(1.h-.49h*inner);
        const half breaking=saturate(.51h+.48h*push+.18h*current+.66h*fray);
        const half foam=collide*(.24h+.76h*breaking+.36h*pulse)+arc*(.18h+.53h*breaking);
        half lace=saturate((.44h+web*.39h+.28h*pockets+fray+.38h*g.x)*(surf+foam+.078h*half(crest)));
        const half retreat=smoothstep(.26h,.91h,b.x+.41h*g.y)*smoothstep(.1h,.65h,inner)*(1.h-pulse);
        lace=saturate(lace*(.66h+.44h*pulse)+.22h*retreat*pockets);
        col=mix(col,col*float3(.57,.71,.67),float(.74h*inner*(1.h-lace)));
        const half whitecap=smoothstep(.46h,.99h,half(sin(.97*levelSea+1.69*t+1.53*sin(.18*at.x-.13*at.y)+4.23*a.x))+fray*.74h);
        const half fan=1.h-smoothstep(0.h,3.21h,lv+.66h*half(sin(.87*t+2.3*a.x)));
        const half breakers=(whitecap*(.47h+.23h*web)+.72h*fan)*(.71h+.69h*fray+.47h*pockets);
        lace=mix(lace,saturate(breakers*(1.h-smoothstep(4.h,13.h,deep))),loose*.82h);
        lace*=1.h-.69h*half(kind.z);
        const half outerFoam=inner*collide*(.48h+.54h*breaking)*(.72h+.28h*web);
        lace=mix(lace,outerFoam,smoothstep(11.h,15.h,deep));
        const half spray=(.29h+.82h*knock)*smoothstep(.25h,.82h,blow);
        const half strike=(1.h-smoothstep(.32h,2.9h,lv))+.93h*collide;
        const half wake=whitecap*.67h*(1.h-smoothstep(4.h,14.h,deep));
        lace=saturate(lace*(.48h+1.30h*blow)+(.46h*strike+.49h*wake)*spray*(.68h+.36h*pockets+.34h*fray)*clean);
        // Surf runs in patches across the shelf. The longer backwash
        // sweeps past the foot of the rocks as the leading lip collapses.
        const half sweep=half(sin(.53*depth+1.35*t+.89*sin(.062*at.x-.103*at.y+2.4*a.y-.34*t)+2.29*a.x));
        const half burst=smoothstep(-.48h,.89h,sweep+.60h*knock);
        const half pressure=smoothstep(-.75h,.47h,deep)*(1.h-smoothstep(1.1h,5.8h,lv+fray));
        const half windrow=1.h-smoothstep(.028h,.39h,abs(sweep-.63h+.89h*fray));
        const half brokenLine=pressure*(.27h+.74h*burst)+.28h*windrow*(1.h-smoothstep(1.h,12.h,deep));
        const half spume=brokenLine*(.72h+.55h*blow)*(.41h+.64h*web+.32h*pockets+.94h*fray);
        lace=saturate(max(lace,spume*(1.h-.87h*half(kind.z)))+.17h*inner*collide*pulse);
        const half fanEdge=1.h-smoothstep(.048h,.31h,abs(rocks-.39h-.19h*push));
        const half glider=fanEdge*smoothstep(.041h,.19h,reef)*(1.h-loose);
        lace=saturate(lace+.57h*glider*(.59h+.52h*burst+.45h*fray));
        const float3 white=float3(.778,.886,.847)*(.46*E.ambient+.52*E.sun+.14);
        col=mix(col,white,max(fade,exposure*float(inner))*float(lace)*calm*(1.-smoothstep(24.,29.,depth)));
    }
    return col;
}

// Vertex-interpolated depth keeps the water cost local to the inner shelf.
// Crest lines advect across the fixed bathymetry and fragment over the rocks.
