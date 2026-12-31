// Both the direct view and the filtered water reflection use the actual silhouettes.
struct CapePoint { packed_float3 pos,normal,color;float kind; };
struct PortPoint { packed_float3 pos,normal; half4 tintKind; };
static_assert(sizeof(PortPoint)==32,"port layout");
inline CapePoint unpackPort(PortPoint v){
    return {v.pos,v.normal,packed_float3(float3(v.tintKind.xyz)),float(v.tintKind.w)};
}
#include "eclipse.inc"
struct Cape {float4 screen [[position]];float3 world;float3 normal;half3 tint;float kind [[flat]];};
Cape landProject(CapePoint a,constant Params &p,float side){
    float3 P=a.pos;
    if(a.kind==28.||a.kind==35.) P.y+=.11*sin(p.t*1.76+P.x*.065+P.z*.05);
    if(a.kind==45.){
        P.y+=.11*float(a.normal.x)*sin(p.t*1.76+P.x*.065+P.z*.05);
        a.normal=packed_float3(0.,.48,-.877);
    }
    if(a.kind==29.) P.z+=float(a.normal.x)*.263*sin(P.x*2.4+p.t*3.6);
    if(a.kind==46. || a.kind==53. || a.kind==54.){
        float2 uv=float2(a.normal.xy);
        float gust=sin(.416*P.x-.283*P.z-2.05*p.t)+.38*sin(1.11*P.x-.57*p.t);
        float loose=sin(3.141593*uv.x);
        if(a.kind==46.)P.z+=(1.-uv.y)*gust*.077;
        else{
            P.y+=loose*gust*(.032+.029*p.rough);
            if(a.kind==54.)P.z+=float(a.normal.z)*gust*.066;
        }
    }
    if(a.kind==9.){
        // Only the outer tips flex. Integrate gust travel in chart space.
        float tip=smoothstep(.19,.91,1.-fract(float(a.normal.y)*4.));
        float2 w=p.breeze.xy;
        float phase=dot(P.xz-p.airOffset.xy,float2(.164,-.189))-p.t*.97;
        float pulse=.64*sin(phase)+.36*sin(phase*2.38+.47*P.z);
        P.xz+=tip*w*(.054+.13*p.rough)*pulse;
    }
    float2 xz=(P.xz-p.chart.xy)*p.chart.z;
    float3 eye=float3(xz.x,side*P.y*p.chart.z-p.eye,xz.y);
    return {projectHull(eye,p),P,float3(a.normal),half3(a.color),a.kind};
}
vertex Cape landV(uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const CapePoint *v [[buffer(1)]]){
    return landProject(v[id],p,1.);
}
vertex Cape landMirrorV(uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const CapePoint *v [[buffer(1)]]){
    return landProject(v[id],p,-1.);
}
#include "mooring.inc"
vertex Cape portV(uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const PortPoint *v [[buffer(1)]],device const BerthPose* poses [[buffer(2)]]){
    if(v[id].tintKind.w>=64.h)return boatInPort(v[id],p,poses,1.);
    return landProject(unpackPort(v[id]),p,1.);
}
vertex Cape portMirrorV(uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const PortPoint *v [[buffer(1)]],device const BerthPose* poses [[buffer(2)]]){
    if(v[id].tintKind.w>=64.h)return boatInPort(v[id],p,poses,-1.);
    // Reflection uses rigid hulls, sails and a short strip of foreground foliage.
    PortPoint a=v[id];
    float3 P=float3(a.pos);
    float k=float(a.tintKind.w);
    if(k==28.||k==35.) P.y+=.11*sin(p.t*1.76+P.x*.065+P.z*.05);
    float2 xz=(P.xz-p.chart.xy)*p.chart.z;
    float3 eye=float3(xz.x,-P.y*p.chart.z-p.eye,xz.y);
    return {projectHull(eye,p),P,float3(a.normal),a.tintKind.xyz,k};
}
fragment half4 landMirrorF(Cape a [[stage_in]],constant Params& p [[buffer(0)]],
        texture2d<half> leaves [[texture(4)]],depth2d<float> shadow [[texture(7)]]){
    if(a.world.y<0.) discard_fragment();
    float fog=1.-exp(-length(a.world.xz-p.chart.xy)*(.0013+.007*p.climate.z));
    float3 c=float3(a.tint)*.69;
    if(p.chart.w>1.5){
        float3 n=a.normal,L=sunDir(p);
        bool window=a.kind==20.||a.kind==22.;
        bool craft=a.kind==28.||a.kind==35.;
        if(window){
            n=float3(sin(n.z),0.,-cos(n.z));
            float2 bay=abs(fract(a.normal.xy)-.5);
            c*=.98-.71*(1.-smoothstep(.12,.339,max(bay.x,bay.y)));
        }
        if(a.kind==9.){
            float4 leaf=float4(leaves.sample(tile,a.normal.xy,level(2.6)));
            if(leaf.a<.29)discard_fragment();
            c*=.71+.54*leaf.x;
            n=float3(0.,.8,-.6);
        }
        if(a.kind==35. && n.z>0.)n=-n;
        float vis=(p.overcast<.998 && !craft)?townVisibility(a.world,n,L,shadow,p.chart.x):1.;
        float3 fill=float3(.438,.537,.643)*(.83+.29*n.y);
        float3 key=sunlightColor(p)*(.092+1.061*saturate(dot(n,L)))*vis*(1.-p.overcast);
        c*=fill+key;
        if(craft)c*=a.kind==35.?1.34:1.21;
        c*=.45+.55*smoothstep(-.13,craft?.66:2.6,a.world.y);
        fog*=craft?.21:.61;
    }
    // Lit panes and lanterns, red without blue: the water takes them for lamps.
    float dark=1.-p.skyTime.y;
    if(p.chart.w>1.5 && dark>.02){
        float lit=a.kind==37.?1.:0.;
        if(a.kind==20.||a.kind==22.){
            // The same rooms are lit as on shore; see portMaterial.
            float up=a.normal.y-(a.normal.y>60.?64.:0.),key=round(a.normal.z*.159154943);
            float2 q=float2(max(0.f,a.normal.x),max(0.f,up-8.*floor((up+.003)*.125))),id=floor(q),b=abs(fract(q)-.5);
            float seed=fract(dot(id,float2(.36467,.7429))+key*.46113);
            float roll=fract(.221*key+.734*id.x+.115*id.y+seed*.931);
            lit=smoothstep(.57,.821,roll)*(1.-smoothstep(.27,.42,max(b.x,b.y)));
            // Too small to tell apart, what is left is their share of the wall.
            lit=mix(lit,.17*step(a.world.y,16.),smoothstep(.35,.9,fwidth(q.x)));
        }
        // The reflected town is a plain one, without its great windows or the
        // lanterns on the quay. Hang them on the walls that face the water.
        if(a.kind==21.||(a.kind>=23. && a.kind<=25.)){
            float3 n=normalize(a.normal);
            if(abs(n.y)<.3){
                float along=dot(a.world.xz,float2(-n.z,n.x));
                bool quay=a.world.y<2.3;
                float2 q=quay?float2(along/7.5,.5):float2(along/3.4,a.world.y/3.3);
                float h=hash(uint3(uint2(int2(floor(q))+4096),quay?3u:5u));
                float2 b=abs(fract(q)-.5);
                lit=quay?step(.42,h)*exp(-55.*b.x*b.x)*smoothstep(.2,1.4,a.world.y)
                        :step(.66,h)*step(a.world.y,15.)*(1.-smoothstep(.22,.36,max(b.x,b.y)));
            }
        }
        // Walls keep their daylight paint here and would drown the lamps.
        c=mix(c*(1.-.96*dark),float3(1.,.5,.12),dark*lit);fog*=1.-.9*dark;
    }
    return half4(half3(mix(c,mist(p),fog)),1);
}
#include "rock.inc"
#include "port.inc"
template<bool trees>
inline half4 landscape(Cape a,constant Params& p,texture2d<half> light,texture2d<half> noise,
                     texture2d<half> clouds,texture2d_array<half> stone,texture2d<half> leaves,texture2d<half> ridge,texture2d<half> localLight,depth2d<float> sunDepth,texture2d<half> tideLine){
    if(trees)a.kind=9.;
    float3 P=a.world;
    float2 rel=P.xz-p.chart.xy;
    float range=length(rel);
    float3 N=normalize(float3(a.normal));
    float3 L=sunDir(p);
    float3 paint=float3(a.tint);
    float2 st=P.xz+P.y*float2(.34,1.3);
    float3 grain=float3(noise.sample(tile,st/33.).xyz)-.5;
    float3 fleck=float3(noise.sample(tile,st/7.).xyz)-.5;
    float contact=1.,sideLight=1.;
    if(a.kind==1.){
        float2 at=(P.xz+float2(400.,-96.))/float2(512.,256.);
        float fade=smoothstep(.0,.096,min(min(at.x,1.-at.x),min(at.y,1.-at.y)));
        float4 field=mix(float4(1),float4(localLight.sample(tile,at)),fade);
        contact=field.x;
        sideLight=field.w;
    }
    RockSurface stoneState={.86,0.,0.};
    float3 glow=0;
    if(a.kind>=20.)portMaterial(a,N,paint,glow,grain,fleck,p,ridge,stone);
    else if(a.kind==1. || a.kind==8. || a.kind>=10.){
        stoneState=mineralSurface(a.kind,P,N,paint,grain,fleck,p,stone,tideLine);
        if(a.kind==1. && P.y<5.){
            float strand=smoothstep(-303.,-258.,P.x)*(1.-smoothstep(-180.,-142.,P.x))*smoothstep(163.,195.,P.z);
            strand=max(strand,smoothstep(119.,154.,P.x));
            float sand=strand*(1.-stoneState.hard)*(1.-smoothstep(2.4,4.42,P.y+.63*grain.y));
            float runup=float(tideLine.sample(lin,(P.xz+float2(512.,-96.))/float2(1024,256),level(0)).g);
            float wet=1.-smoothstep(.07,.43,P.y-.62*runup+.27*grain.x);
            float3 dune=mix(float3(.413,.36,.29),float3(.82,.736,.567),1.-wet);
            paint=mix(paint,dune*(1.+.19*grain.y+.146*fleck.x),sand*.84);
        }
    }else if(trees){
        float4 mask=float4(leaves.sample(tile,float2(a.normal.xy),level(clamp(log2(max(length(dfdx(a.normal.xy)),length(dfdy(a.normal.xy)))*1024.)-.65,0.f,5.f))));
        if(mask.a<.29)discard_fragment();
        mask.xyz/=max(.2f,mask.a);
        float sunlit=mask.x*float(a.normal.z);
        paint*=.397+sunlit*1.33;
        paint+=float3(.154,.121,.032)*sunlit*sunlit;
        paint=mix(paint,float3(.172,.117,.079),mask.z);
        N=normalize(float3(mask.y-.5,sunlit-.18,-.47));
    }
    if((a.kind==25. && P.z<361. && abs(P.x)<255.) || (a.kind==40. && N.y>.81)){
        float2 uv=(P.xz+float2(256.,-108.))/float2(512.,256.);
        float mask=smoothstep(.0,.035,min(min(uv.x,uv.y),1.-max(uv.x,uv.y)));
        float4 walk=float4(tideLine.sample(aniso,uv))*mask;
        float plaza=a.kind==40.?1.:0.;
        float cover=saturate(walk.x+plaza+.16*grain.z);
        float2 q=float2(P.x+.106*P.z,P.z-.106*P.x);
        float4 flags=float4(stone.sample(aniso,(q+.047*fleck.xy)/float2(4.36,4.85),2));
        float4 soil=float4(stone.sample(aniso,(q+.21*grain.xz)/float2(7.62,6.58),0));
        float3 slab=mix(float3(.393,.335,.278),float3(.646,.571,.463),saturate(.23+flags.w*.73+.42*grain.x));
        slab*=.97+1.16*(flags.b-.55)+.611*(soil.b-.536);
        float dirt=saturate(.41+soil.w*.60+.43*grain.z+.28*fleck.x);
        float3 dust=mix(float3(.38,.297,.208),float3(.732,.583,.424),dirt);
        float3 surface=mix(slab,dust,.182+.317*walk.g+.21*soil.w);
        float2 dir=float2(P.x-.28*P.z,P.z+.28*P.x);
        float4 mud=float4(stone.sample(aniso,dir/float2(11.81,9.41),0));
        surface*=.979+.691*(mud.b-.551)+.41*grain.x;
        float silt=smoothstep(.36,.84,dirt+.261*grain.x-.11)*smoothstep(.31,.71,soil.w);
        float wetted=saturate(.344*walk.g+.51*walk.b+.39*p.climate.y+.753*walk.a+.281*silt);
        surface=mix(surface,surface*float3(.883,.846,.744),silt);
        surface*=1.-.68*wetted;
        paint=mix(paint,surface,cover);
        N=normalize(N+float3(flags.x-.5,0,flags.y-.5)*(.65*cover));
    }
    if(a.kind==27. && N.z<-.54 && P.y<3.){
        float abrasion=.33+.51*saturate(grain.y+fleck.y+.25);
        float streak=sin(81.*P.y+sin(.37*P.x)*3.1+fleck.y*7.7);
        paint*=.912+.121*abrasion+.069*streak*(1.-smoothstep(.026,.112,length(dfdx(P))));
    }
    float2 ground=rel*p.chart.z-L.xz*(min(49.f,P.y)*p.chart.z/max(.15f,L.y));
    Lighting E=incident(light,p.cam+ground,p);
    float lambert=saturate(dot(N,L));
    float vis=1.;
    if(a.kind!=2. && p.overcast<.998){
        float3 normal=trees?float3(0.,1.,0.):(a.kind>=20.?N:normalize(a.normal));
        float bias=trees?.28:.069+.162*(1.-saturate(dot(normal,L)));
        if(p.chart.w>1.5 && !trees && a.kind>=20. && a.kind<=25.){
            float3 plane=(a.kind==20.||a.kind==22.)?float3(sin(a.normal.z),0.,-cos(a.normal.z)):normalize(a.normal);
            vis=townVisibility(P,plane,L,sunDepth,p.chart.x);
        }else vis=sunVisibility(P+.163*normal,L,sunDepth,bias,p.chart.x);
    }
    if(a.kind==2.){
        // Atlas is indexed in chart coordinates. Filter the sub-triangle
        // erosion relief by the projected pixel footprint.
        float4 field=float4(ridge.sample(aniso,a.normal.xy));
        float2 tilt=field.xy*2.-1.;
        N=float3(tilt.x,sqrt(saturate(1.-dot(tilt,tilt))),tilt.y);
        float3 earth=mix(float3(.084,.216,.193),float3(.391,.366,.294),field.z);
        paint=earth*field.w*(.951+.33*grain.y+.186*fleck.y);
    }
    
    if(a.kind==4.)paint*=.72+.46*N.y;
    float side=saturate(.5+.5*N.x);
    float open=(1.-p.overcast)*(1.-.58*p.climate.z);
    float bounce=saturate(.45+.37*N.x+.4*N.y);
    float shade=(.19+.81*vis)*open;
    float3 fill=mix(float3(.194,.298,.429),float3(.593,.707,.806),bounce);
    float3 ambient=fill*E.ambient*(.79+.21*sideLight);
    float direct=(.123+.72*lambert)*shade*(.31+.69*E.sun);
    float3 col=paint*(ambient+direct*sunlightColor(p));
    float flank=saturate(dot(N,float3(.735,.594,-.329)));
    col+=paint*float3(.205,.158,.085)*open*flank*sideLight;
    if(p.chart.w>1.5){
        // Less fill under overhangs and a warmer sun-facing stone edge.
        float3 key=sunlightColor(p)*float3(1.085,1.038,.959);
        float rim=saturate(.24+.76*dot(N,float3(.71,.47,-.474)));
        col=paint*(ambient*float3(.81,.876,.929)+
            key*(.065+.944*lambert)*mix(.074,1.,vis)*open*(.26+.74*E.sun)
            +float3(.176,.127,.072)*rim*(.65+.35*vis)*E.ambient);
    }
    col*=contact;
    if(a.kind==28.||a.kind==35.)col+=paint*float3(.164,.163,.151)*E.ambient;
    if(a.kind==13.)col+=paint*float3(.212,.184,.154)*E.ambient*(.61+.39*N.x);
    if(a.kind==10.)col+=paint*float3(.093,.131,.147)*E.ambient*(1.-vis);
    
    col+=paint*float3(.052,.115,.141)*exp(-max(0.f,P.y)*.29)*open;
    if(trees){
        col+=paint*float3(.114,.136,.086)*open*(.26+.74*vis);
        if(p.chart.w>1.5)col=mix(col*float3(.839,.814,.952),float3(dot(col,float3(.24,.63,.13))),.102);
    }
    if(a.kind==2.){
       float sunlit=smoothstep(-.18,.84,dot(N,L));
       float mass=saturate(a.normal.z*.5);
       col=paint*float3(.692,.829,.873)*(.45+.32*N.y+.36*side)*E.ambient
           +paint*sunlightColor(p)*open*(.66-.29*mass)*sunlit;
    }
    if(!trees && stoneState.hard>.036){
        float3 eye=float3(-rel.x,p.eye/p.chart.z-P.y,-rel.y);
        col+=stoneSpecular(stoneState,eye,N,L,vis,E,p,clouds);
    }
    if(p.chart.w>1.5 && !trees && (a.kind<36. || a.kind==40.) && P.y<37.){
        float2 at=(P.xz+float2(256.,-88.)+.44*N.xz)/float2(512,256);
        float cover=smoothstep(.004,.048,min(min(at.x,1.-at.x),min(at.y,1.-at.y)));
        float nearH=48.*float(localLight.sample(tile,at,level(.67)).a);
        float farH=48.*float(localLight.sample(tile,at+N.xz*float2(.0039,.0078),level(2.46)).a);
        float ambientOcclusion=exp(-.25*max(0.f,nearH-P.y-.32)-.111*max(0.f,farH-P.y-.51));
        float under=cover*(1.-ambientOcclusion)*(.86-.36*vis*lambert);
        col*=1.-float3(.57,.511,.435)*under;
        col=mix(col,float3(dot(col,float3(.29,.59,.12))),.087);
    }
    if(p.chart.w>1.5 && P.y<8.5){
        float2 st=(P.xz+float2(256.,-88.))/float2(512,256);
        float4 field=float4(localLight.sample(lin,st,level(0)));
        float dusk=lampsOn(p);
        if(a.kind==37.)glow+=float3(2.34,1.38,.51)*dusk;
        glow+=float3(.7,.277,.061)*dusk*field.r*exp(-.136*abs(P.y-3.81))*paint;
        if(N.y>.91 && P.y<2.25 && a.kind==24.){
            float2 joints=abs(fract(P.xz*float2(.82,1.71)+.041*fleck.x)-.5);
            col*=1.-.077-.071*smoothstep(.39,.495,max(joints.x,joints.y));
        }
    }
    col=sceneLight(col,p)+glow;
    float3 ray=normalize(float3(rel.x,P.y-p.eye/p.chart.z,rel.y));
    float gl=saturate(dot(ray,L));
    float3 air=horizonVeil(p,gl);
    float2 skyUV=float2(a.screen.x/p.width,1.);
    float4 bank=float4(clouds.sample(lin,skyUV,level(0)));
    air=mix(air,bank.rgb,p.climate.y);
    float low=exp(-max(P.y,0.f)*.048);
    float density=.00166+.002*p.overcast+p.climate.z*(.005+.013*low);
    density+=p.climate.y*(1.-bank.a)*.004;
    if(p.chart.w>1.5){
        // Relatively clean at the quay, then a band of suspended moisture
        // between the lower town and the hill. Keep the sunward haze warm.
        float depth=smoothstep(94.,244.,range);
        density+=mix(-.00074,.00168,depth)*open+.00068*depth;
        density+=.00084*low*smoothstep(96.,181.,range)*open;
    }
    float haze=1.-exp(-max(0.f,range-45.)*density);
    float3 veil=mix(air*float3(.516,.711,.878),air,max(p.climate.z,smoothstep(180.,975.,range)));
    // Distant spurs emerge above a ragged marine inversion.
    float3 sky=bank.rgb;
    if(p.chart.w<1.5 || p.climate.z>.3 || range>1210.)
        sky=float3(clouds.sample(lin,float2(skyUV.x,min(1.f,a.screen.y/(p.height*p.horizon))),level(0)).rgb);
    // Exclude the direct disc and stars from light scattered in front of a ridge.
    float disc=(1.-smoothstep(.018,.065,length(ray.xy-L.xy)))*(1.-p.overcast);
    sky=mix(sky,air,disc);
    float fog=smoothstep(.30,.96,p.climate.z)*smoothstep(95.,497.,range);
    float vapour=float(noise.sample(tile,(P.xz+float2(1.,3.)*P.y-p.airOffset.xy)/393.).r)-.5;
    if(a.kind==2.){
        float ridges=(.74*dot(N,L)+.36*N.x+.11*vapour+.11*grain.y);
        float height=smoothstep(15.,127.,P.y-32.*vapour);
        veil*=mix(float3(.853,.899,.967),float3(.455,.614,.734),height*open);
        veil*=1.+(ridges-.24)*.124*height;
        float distanceBand=a.normal.z*.5;
        haze=mix(haze,.38+.38*distanceBand+.28*(1.-height),.74*(1.-p.climate.z));
        float valley=exp(-abs(P.y-46.+vapour*43.)*.051);
        veil+=float3(.168,.164,.141)*valley*open*p.skyTime.y;
        veil=mix(veil,sky,.052+.081*low);
    }
    veil=mix(veil,sky,fog*.66);
    haze=1.-powr(max(.0001f,1.-haze),max(.45f,1.+vapour*.97));
    veil+=p.skyTime.z*powr(gl,19.f)*float3(.22,.092,.031)*(1.-p.overcast);
    // Sea breeze carries a thin scattering layer around the base of the headland.
    float drift=saturate(.41+vapour+.45*grain.y);
    haze+=low*(1.-haze)*(.036+.119*p.rough+.17*p.climate.y)*drift;
    if(a.kind==2.){
        // Broken low cloud catches the upwind side of the distant divide.
        float vapor=saturate(.52+vapour*1.8+grain.x*.25);
        float wash=smoothstep(8.,58.,P.y)*smoothstep(410.,770.,range);
        float cap=exp(-abs(P.y-73.+vapour*61.)*.049);
        veil=mix(veil,air,.093*wash);
        haze=mix(haze,.81,cap*vapor*.79);
        col*=mix(float3(1.),float3(.8,.956,1.08),wash);
    }
    if(p.chart.w>1.5){
        // Warm roof clusters and cool recessed alleys stay legible above the rig.
        float basin=1.-smoothstep(7.,32.,P.y-12.*vapour);
        float belt=smoothstep(112.,257.,range);
        float sunward=gl*gl*gl*gl;
        float soft=basin*(.37+.37*sunward+.32*vapour);
        haze+=(1.-haze)*belt*open*(.235*soft+.056);
        // Preserve the cool recesses of the lanes and the warm ridge light.
        veil=mix(veil,air*float3(.603,.754,.89),.76*open*(1.-p.skyTime.z)*belt);
        veil+=float3(.142,.112,.071)*belt*soft*open*p.skyTime.y;
        float lum=dot(col,float3(.27,.61,.12));
        float high=smoothstep(.34,.98,lum);
        // Cool the fill light on north faces. Retain the local warmth of sunlit stone.
        float lit=saturate(lambert*vis*open);
        col*=mix(float3(.844,.929,1.033),float3(1.084,1.044,.983),lit);
        col=mix(col,float3(lum),(.072+.065*high+.11*belt)*p.skyTime.y);
        float rim=smoothstep(.012,.703,lit);
        col*=1.+(.202*rim-.071)*open*p.skyTime.y;
        veil=mix(veil,air*float3(.861,.866,.846),.39*p.skyTime.y);
    }
    float3 display=mix(shoulder(mix(col,veil,haze)),sky,fog*.86);
    display=mix(display,sky,smoothstep(1210.,1810.,range));
    return half4(half3(display),1);
}
fragment half4 landF(Cape a [[stage_in]],constant Params& p [[buffer(0)]],
 texture2d<half> light [[texture(0)]], texture2d<half> noise [[texture(1)]],texture2d<half> clouds [[texture(2)]],
 texture2d_array<half> stone [[texture(3)]],texture2d<half> leaves [[texture(4)]],texture2d<half> ridge [[texture(5)]],texture2d<half> localLight [[texture(6)]],depth2d<float> sunDepth [[texture(7)]],texture2d<half> tideLine [[texture(8)]]){
    return landscape<false>(a,p,light,noise,clouds,stone,leaves,ridge,localLight,sunDepth,tideLine);
}
fragment half4 treeF(Cape a [[stage_in]],constant Params& p [[buffer(0)]],
 texture2d<half> light [[texture(0)]], texture2d<half> noise [[texture(1)]],texture2d<half> clouds [[texture(2)]],
 texture2d_array<half> stone [[texture(3)]],texture2d<half> leaves [[texture(4)]],texture2d<half> ridge [[texture(5)]],texture2d<half> localLight [[texture(6)]],depth2d<float> sunDepth [[texture(7)]],texture2d<half> tideLine [[texture(8)]]){
    return landscape<true>(a,p,light,noise,clouds,stone,leaves,ridge,localLight,sunDepth,tideLine);
}
// Chart-space wave phase bends with the shallow shelf. The same phase
// drives the geometric crest, broken foam and delayed return flow.
float breakerPhase(float d,float2 q,float t){
    return .597*d+1.77*t+dot(q,float2(.103,.076))+.71*sin(dot(q,float2(.227,-.156))-.61*t);
}
float breakerRise(float2 rel,float spacing,constant Params& p,texture2d<half> tide){
    float2 q=rel/p.chart.z+p.chart.xy;
    if(p.chart.w>1.5)return 0.;
    if(q.y<93. || q.y>353. || abs(q.x)>460. || spacing>4.*p.chart.z)return 0.;
    float d=float(tide.sample(lin,(q+float2(512.25,.25))/float2(1024,512),level(0)).r);
    if(d< -3. || d>22.)return 0.;
    float a=breakerPhase(d,q,p.t);
    float slow=sin(a);
    float shoal=smoothstep(-3.,2.1,d)*(1.-smoothstep(5.,22.,d));
    float filter=1.-smoothstep(1.8,4.,spacing/p.chart.z);
    return (.32+.56*p.rough)*p.chart.z*filter*shoal*(slow+.27*slow*slow-.19*sin(2.*a));
}
// Bathymetry and returning wash. Keep the foam attached to the chart during currents.
float3 littoral(float3 c,float3 pos,float2 slope,float crest,float px,Lighting e,
                constant Params& p,texture2d<half> tide,texture2d<half> noise,texture2d<half> mirror,texture2d<half> dockLights,float portGap){
    float2 xz=pos.xz/p.chart.z+p.chart.xy;
    float2 uv=(xz+float2(512.25,.25))/float2(1024,512);
    if(any(uv<0.)||any(uv>1.))return c;
    // Resolve the exact foam contact at the wall and on open coasts.
    float d=portGap;
    if(p.chart.w<1.5 || d<7.)d=float(tide.sample(lin,uv,level(0)).r);
    if(d>109.)return c;
    float2 screen=float2(.5+pos.x*focal*.5625/pos.z,p.horizon-pos.y*focal/pos.z);
    float2 distort=slope*float2(.126,.253)*(1.+p.rough);
    float3 shorePattern=0.;
    float wet=0.,contactSharpness=0.;
    if(p.chart.w>1.5){
        // Resolve the reflected image at its contact point. With distance
        // from the pier or hull the same slope sweeps a larger footprint.
        if(d<32.){
            float2 at=(xz+float2(256.,-88.))/float2(512,256);
            wet=.86*float(dockLights.sample(lin,at,level(0)).b);
        }
        contactSharpness=max(1.-smoothstep(.52,13.,d),smoothstep(.005,.49,wet));
        shorePattern=float3(noise.sample(tile,(xz+float2(.21,.29)*p.t)/9.6,level(1.)).xyz);
        float2 rip=shorePattern.xy-.5;
        // Short lateral ripples interrupt the long swell. Integrate the
        // footprint of a reflection, especially as the view grazes the quay.
        float spread=mix(1.,.135,contactSharpness);
        distort=spread*(distort*float2(.192,.347)+rip*float2(.009,.023));
    }
    float lodMirror=1.24+1.42*p.rough;
    if(p.chart.w>1.5)lodMirror=max(0.f,lodMirror-1.137-.77*contactSharpness+.89*smoothstep(11.,57.,d)+.41*smoothstep(.05,.33,px));
    float4 refl=float4(mirror.sample(tile,clamp(screen+distort,.002f,.998f),level(lodMirror)));
    float fade=(1.-smoothstep(43.,109.,d))*smoothstep(0.,.044,min(uv.x,1.-uv.x));
    float facing=saturate(.36+1.94*slope.y+.44*(shorePattern.x-.5));
    float reflected=mix(.497,.918,facing)*(1.-.51*smoothstep(13.,76.,d));
    reflected=mix(reflected,.65,contactSharpness*.59);
    c+=fade*(refl.rgb-c*refl.a)*(p.chart.w>1.5?reflected:.56);
    if(p.chart.w>1.5){
        float wash=0.;
        float delta=1.-smoothstep(2.,52.,d);
        float3 jade=float3(.079,.313,.282)*e.ambient;
        c=mix(c,jade,.216*delta);
        float2 ribbon=shorePattern.xy-.5;
        float shelf=smoothstep(.7,4.,d)*(1.-smoothstep(8.,32.,d+11.*ribbon.r));
        c+=float3(.044,.093,.058)*shelf*e.sun*(.47+.95*ribbon.g);
        c*=1.-.134*delta*(1.-facing);
        c+=float3(.181,.226,.231)*smoothstep(.66,.95,facing)*shelf*e.sun;
        // Piers and moorings share a soft, chart-locked contact field.
        // A returning crest reaches the stones, stalls, then leaves patches
        // of foam around piles and the foot of the stairs.
        if(d<32.){
            c*=1.-wet*(1.-.49*refl.a)*float3(.873,.828,.772);
            float gapEdge=smoothstep(.087,.27,wet)*(1.-smoothstep(.32,.51,wet));
            float rub=1.-smoothstep(.08,.36,shorePattern.z);
            wash=gapEdge*rub*smoothstep(.39,.78,crest+.57*ribbon.r)*.53;
            if(d<5.){
                float beat=sin(.416*xz.x+1.22*p.t+1.48*ribbon.y);
                float surge=sin(.87*xz.x-1.88*p.t+.38*beat);
                float run=d+.37*surge+.77*ribbon.x;
                float line=1.-smoothstep(.08,.62,run);
                float retreat=1.-smoothstep(.053,.533,abs(run-1.09-.69*beat-ribbon.y));
                float filaments=(.36+.64*rub)*smoothstep(.16,.69,.47+1.49*ribbon.g+.21*surge);
                float patch=smoothstep(.29,.703,.413+.721*ribbon.x+.431*ribbon.g+.19*beat);
                wash=max(wash,(.17+.28*crest+.39*filaments)*line+(.13+.69*patch)*retreat*filaments);
                c*=.566+.434*smoothstep(.05,3.36,d+.39*ribbon.r);
            }
        }
        return mix(c,float3(.689,.799,.751)*e.ambient,.66*saturate(wash));
    }
    if(d>75.)return c;
    float lod=clamp(log2(px*12./p.chart.z),0.f,7.f);
    float3 a=float3(noise.sample(tile,xz/47.,level(lod)).rgb)-.5;
    float3 b=float3(noise.sample(tile,(xz+float2(.26,.42)*p.t)/12.,level(lod+1.6)).rgb)-.5;
    // Sand bars transition obliquely across the shelf. Shade submerged
    // rock, then break the returning crest into patches of aerated water.
    float marl=smoothstep(-.19,.23,a.x+.66*a.y+.38*b.y);
    float shelf=(1.-smoothstep(4.,65.,d+a.y*18.))*(.55+.29*e.sun);
    shelf*=1.-smoothstep(49.,75.,d);
    float strand=smoothstep(-307.,-263.,xz.x)*(1.-smoothstep(-178.,-139.,xz.x))*smoothstep(158.,193.,xz.y);
    float3 jade=mix(float3(.019,.221,.28),float3(.117,.672,.599),saturate(crest*.42+.42+a.x*.58+b.z*.24));
    jade=mix(jade*float3(.63,.77,.9),jade*float3(1.33,1.17,1.054),marl);
    strand=max(strand,smoothstep(140.,184.,xz.x)*(1.-smoothstep(0.,44.,abs(xz.x-197.))));
    float bars=.5+.5*sin(.42*d+.071*xz.x+4.2*a.x+2.35*a.y);
    float rockPool=smoothstep(.09,.336,a.x*.77+a.y+b.x*.41);
    float tint=smoothstep(.41,.92,bars)*(.5+.5*marl);
    jade*=1.-.29*rockPool;
    jade+=float3(.017,.141,.114)*tint*e.sun;
    jade+=float3(.19,.114,.037)*bars*strand;
    // Attenuate sand and rock differently. A shallow ledge is lit
    // through two crossing families of moving ripple lenses.
    float2 lensUV=(xz+slope*1.4+a.xy*1.8)/37.;
    float lensA=float(noise.sample(tile,lensUV+.0027*p.t,level(lod)).b);
    float lensB=float(noise.sample(tile,lensUV.yx*.86-.0023*p.t,level(lod)).b);
    float focus=(1.-smoothstep(.027,.18,min(lensA,lensB)))*(1.-smoothstep(.14,.44,px));
    jade+=float3(.084,.139,.088)*e.sun*focus*(.43+.57*marl);
    c=mix(c,jade*e.ambient,shelf*.63);
    if(d>29.)return c;
    float phase=breakerPhase(d,xz,p.t);
    float swash=sin(phase+1.36*a.x+.75*b.y);
    float life=saturate((22.-d)/20.);
    float2 drift=float2(.167,-.234)*p.t+.39*slope;
    float2 threadUV=(xz+drift+a.xy*1.88)/24.;
    float3 pores=float3(noise.sample(tile,threadUV,level(max(0.f,lod-.81))).xyz);
    float3 cells=float3(noise.sample(tile,threadUV*1.813+b.xy*.014,level(lod+.27)).xyz);
    float lace=1.-smoothstep(.023,.24,pores.z+.34*cells.z);
    float ragged=(pores.y-.5)*2.65+(cells.x-.5)*1.55+b.y;
    float set=.54+.46*sin(.62*p.t+.124*xz.x+2.7*a.y);
    float up=clamp((pos.y+p.eye)/p.chart.z,-1.4,1.4);
    float into=d-1.16*up+ragged-.62*swash;
    // Reflected set, smaller than the incoming wave and travelling out
    // to sea. The two trains cross obliquely at exposed corners.
    float outgoing=sin(.83*d-1.37*p.t+.16*xz.x+3.*a.y+1.38*b.x);
    float rebound=smoothstep(.52,.97,outgoing)*life*life*(1.-strand);
    float edge=1.-smoothstep(-.19,2.64+2.14*p.rough,into);
    float crestLine=smoothstep(.46,.964,swash+.28*ragged);
    float run=1.-smoothstep(3.,mix(11.,23.,strand),d);
    float head=crestLine*run*(.64+.41*set);
    float back=smoothstep(.29,.83,cos(phase-.84*ragged))*life;
    float wash=saturate(edge+head+life*.38*back);
    float films=saturate((.37+.71*lace+1.41*ragged)*life*(.42+.58*set));
    float rime=smoothstep(.29,.69,.46*pores.x+.54*cells.x-.34*pores.z+.1*b.x);
    float foam=saturate(wash*(.66+.42*lace+.46*ragged+.26*rime)+films*.56);
    float density=foam*(1.-smoothstep(18.,27.,d));
    c*=1.-.22*run*max(0.f,-swash);
    c+=float3(.062,.195,.149)*(head+.22*back)*e.ambient;
    // A larger meandering return ribbon surrounds the fine cell walls.
    float scour=1.-smoothstep(.07,.24,abs(sin(phase*.52+.65*ragged+.32*a.x)));
    float net=saturate(.71*lace+.77*rime);
    float runback=1.-smoothstep(.07,.69,abs(into-4.2+1.9*sin(phase+.89*ragged)));
    density+=runback*.37*net+rebound*.61*(.15+.85*net);
    density=saturate(density*(.81+.26*net)+life*scour*net*.65);
    float3 surf=whiteWater(e,crest,.96)*(.872+.16*pores.x+.16*lace+.14*rime);
    float flock=smoothstep(.173,.722,net+.31*ragged);
    c+=float3(.012,.132,.097)*rebound*e.ambient;
    return mix(c,surf,saturate(density*(.87+.18*flock)));
}
