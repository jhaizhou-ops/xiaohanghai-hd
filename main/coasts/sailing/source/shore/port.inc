// Bay atlas is bound instead of the mountain atlas in the Lisbon chart.
// plain：只有常见的九种（21 32 屋顶，23 24 25 石作和地面，27 木，34 37 39 零碎），见 stream.inc 的 commonStuff。
// 别的二十来种各有一段，编在里面就拖慢每个像素
template<bool plain> void portMaterial(Cape a,thread float3& N,thread float3& paint,thread float3& glow,
                  float3 grain,float3 fleck,constant Params& p,texture2d<half> bays,texture2d_array<half> finish){
    float3 P=a.world;
    float width=max(length(dfdx(P)),length(dfdy(P)));
    float close=1.-smoothstep(.068,.287,width);
    float speck=.28*grain.y+.34*fleck.x;
    float stain=smoothstep(.101,.42,grain.y+.43*fleck.y-.215*grain.z);
    float3 sunfade=mix(float3(1.032,.993,.963),float3(.692,.657,.57),stain);
    if((!plain&&a.kind==20.)||(!plain&&a.kind==22.)){
        // Integer multiples of tau carry the house plan. The visible plane
        // retains its true orientation. V encodes the storey count as well.
        bool upper=a.normal.y>60.;
        float levelY=a.normal.y-(upper?64.:0.);
        float floors=floor((levelY+.003)*.125);
        float2 uv=float2(max(0.f,a.normal.x),max(0.f,levelY-8.*floors));
        float pix=max(length(dfdx(uv)),length(dfdy(uv)));
        float key=round(a.normal.z*.159154943);
        float angle=a.normal.z-key*6.2831853;
        N=float3(sin(angle),0.,-cos(angle));
        float3 T=float3(-N.z,0.,N.x);
        float2 wallUV=float2(dot(P,T),P.y);
        float4 plaster=float4(finish.sample(aniso,wallUV/float2(6.16,5.83),0));
        float4 wash=float4(finish.sample(tile,(wallUV+.45*grain.xy)/float2(11.72,17.15),0));
        float family=key-8.*floor(key*.125);
        float door=floor(key*.125)-8.*floor(key*.015625);
        float2 id=floor(uv);
        float seed=fract(dot(id,float2(.36467,.7429))+key*.46113);
        float roll=fract(.221*key+.734*id.x+.115*id.y+seed*.931);
        float row=family;
        if(family>=5.)row=roll<(family==5.?.41:.73)?7.:0.;
        else if(family<4.){
            if(!upper && id.y==0.)row=id.x==door?(family<1.5?6.:5.):(roll<.29?7.:0.);
            else if(id.y==floors-1. && floors>=3. && family==3.)row=0.;
            else if(family==2. && roll<.54)row=1.;
            else if(family==1. && roll>.88)row=2.;
        }
        float2 cell=float2(floor(15.999*seed),row);
        float2 place=(cell+.06+.88*fract(uv))/float2(16.,8.);
        float lod=clamp(log2(max(1.f,pix*43.)),0.,3.12);
        float4 bay=float4(bays.sample(tile,place,level(lod)));
        // Suppress contrast gradually as each window drops below a few
        // pixels in the locked view. Keep the folded blinds readable nearby.
        float far=max(smoothstep(.198,.57,pix),.38*smoothstep(.119,.354,width*p.height/1080.));
        // Age adjacent houses as coherent blocks while the light inside
        // each opening varies independently. Do not move the encoded bay.
        float house=fract(.317283*key+.1817*floor(key*.125));
        float sunwash=smoothstep(.19,.68,wash.a+.17*grain.x+.11*fleck.y);
        float mullion=abs(fract(uv.x)-.5);
        float reveal=(1.-smoothstep(.031,.145+pix*.31,abs(mullion-.191)))*
                     smoothstep(.08,.24,fract(uv.y))*(1.-smoothstep(.72,.96,fract(uv.y)));
        float grazing=saturate(.55-.74*dot(T,shoreSun(p))*sign(fract(uv.x)-.5));
        bay.rgb*=1.-reveal*(1.-far)*(.088+.22*grazing);
        bay.rgb*=1.+float3(.244,.171,.078)*(house-.46);
        bay.rgb*=1.-float3(.135,.089,.067)*sunwash*smoothstep(.33,.68,bay.g);
        float3 facade=mix(.093+.907*bay.rgb,float3(.778,.764,.738),far);
        float lime=smoothstep(.18,.68,bay.g);
        float erosion=saturate(.415*wash.w+.54*plaster.w+.27*grain.y);
        float patch=smoothstep(.37,.63,wash.a+.37*grain.y+.22*plaster.a);
        float scaling=smoothstep(.39,.61,plaster.a+.36*wash.a-.133*grain.x);
        float wear=lime*saturate(.63*patch+.55*scaling);
        paint=mix(paint,float3(.692,.595,.463)*(.985+.26*grain.y),.39*wear);
        paint*=1.-.069*scaling*lime;
        float sill=upper?0.:1.-smoothstep(.0,.67,uv.y+.19*fleck.x);
        float soffit=1.-smoothstep(.014,.258,floors-uv.y);
        float scale=1.038+.32*speck+(.56*(plaster.z-.55)+.281*(wash.z-.55))*lime;
        float3 salt=mix(float3(1.),float3(.687,.663,.587),erosion*lime);
        paint*=facade*scale*salt*(1.-.417*sill)*(1.-.52*soffit);
        N=normalize(N+(T*(plaster.x-.5)+float3(0,plaster.y-.5,0))*(.43*lime));
        float2 view=normalize(p.chart.xy-P.xz);
        float crossing=dot(view,T.xz);
        float sheen=smoothstep(.34,.73,fract(uv.y)+.32*crossing+.32*roll);
        float shutters=smoothstep(.55,.9,seed)*smoothstep(.11,.53,roll);
        paint+=float3(.181,.135,.081)*shutters*bay.a*p.skyTime.y;
        paint+=float3(.152,.209,.248)*bay.a*(.11+.59*sheen)*p.skyTime.y;
        // Read jamb depth from this particular opening, not a screen-space
        // grid. Steer the sun-side reveal and the drip mark below the lintel.
        float2 panel=fract(uv);
        float aa=clamp(pix*.49,.013,.15);
        float axis=dot(T,shoreSun(p));
        float timber=1.-smoothstep(.16,.58,bay.g);
        float shadow=1.-smoothstep(.24,.73,panel.y+.23*axis*(panel.x-.5));
        float side=abs(panel.x-.5);
        float drip=smoothstep(.15-aa,.15+aa,side)*(1.-smoothstep(.30-aa,.30+aa,side));
        float ledge=(1.-smoothstep(.018,.09+aa,abs(panel.y-.16)))*(1.-smoothstep(.27,.38,side));
        float variation=(roll-.47)*.15+.086*fleck.y;
        float depth=timber*(.14+.29*shadow+.13*axis*(panel.x-.5));
        float stain2=lime*drip*smoothstep(.74,.93,panel.y)*(.12+.18*wash.a);
        paint*=1.+(1.-far)*(variation*lime-depth-stain2+.16*ledge);
        float lamp=smoothstep(.57,.821,roll);
        glow=lampsOn(p)*float3(1.15,.54,.147)*lamp*bay.a*(.95-.54*far);
    }else if(a.kind==21.||a.kind==32.){
        float3 T=abs(N.y)>.998?float3(1,0,0):normalize(float3(-N.z,0.,N.x));
        float3 B=normalize(cross(T,N));
        float2 uv=float2(dot(P,T),dot(P,B));
        float4 tileNormal=float4(finish.sample(aniso,uv/float2(4.31,4.69),1));
        float4 dirt=float4(finish.sample(tile,P.xz/13.7,0));
        float scar=smoothstep(.362,.676,dirt.a+.42*grain.x+.18*tileNormal.w);
        float aging=saturate(.79*tileNormal.w+.65*dirt.w+.43*grain.z);
        if(a.kind==21.){
            float streak=smoothstep(.34,.61,tileNormal.w*.63+dirt.a*.49+.22*fleck.x);
            paint*=mix(float3(.963,.987,1.027),float3(.829,.871,.892),scar);
            paint=mix(paint,float3(.274,.219,.147),.17*streak);
        }
        // Group the rows of repairs in the pitch direction. Integrate
        // the tile rims before they shrink below a pixel at sea level.
        float phase=uv.x*2.67+.026*fleck.x;
        float aa=clamp(fwidth(phase),.018,1.);
        float row=cos(phase*6.2831853)*(1.-smoothstep(.21,.92,aa));
        float moss=smoothstep(.21,.61,.54*dirt.a+.47*tileNormal.w+.45*grain.y);
        float repairs=smoothstep(.36,.63,.46+grain.x+.27*fleck.y);
        paint*=1.+.092*row;
        paint*=mix(float3(1.045,.96,.887),float3(.758,.825,.858),moss);
        paint+=float3(.046,.032,.016)*repairs*(1.-moss);
        float deposits=saturate(.37+1.63*(dirt.b-.55)+.84*grain.x);
        paint*=mix(float3(1.089,.993,.924),float3(.696,.818,.841),deposits);
        paint*=mix(float3(1.021,1.048,1.014),float3(.734,.798,.846),aging);
        paint*=1.037+1.065*(tileNormal.b-.547)+.348*speck+.456*(dirt.b-.55);
        N=normalize(N+T*((tileNormal.r-.5)*1.21)+B*((tileNormal.g-.5)*.75));
        // Runoff follows the actual pitch. Broad deposits survive the
        // locked full-ship camera while narrow ridges filter out to sea.
        float wash=clamp(.51+fleck.x+.48*grain.z-.63*(dirt.g-.48),0.f,1.f);
        float rough=1.-smoothstep(.23,.93,width);
        paint*=1.+rough*(float3(.15,.087,.029)*(wash-.41)-.084*scar);
        paint*=1.-.135*(1.-saturate(N.y))*smoothstep(.29,.66,aging);
        if(a.kind==32.)paint*=float3(1.074,1.226,1.261);
    }else if(a.kind==23. || a.kind==24. || a.kind==25.){
        float3 T=abs(N.y)>.82?float3(1,0,0):normalize(float3(-N.z,0.,N.x));
        float3 B=normalize(cross(T,N));
        float2 uv=float2(dot(P,T),dot(P,B));
        float4 blocks=float4(finish.sample(aniso,uv/(a.kind==23.?float2(7.63,5.38):float2(4.51,5.39)),2));
        float4 dirt=float4(finish.sample(tile,(uv+.28*grain.xy)/float2(6.28,8.24),0));
        if(a.kind==23. && abs(N.y)<.76){
            // The line of dressed stone stays level on inclined bastions.
            float2 local=float2(uv.x*.657,P.y*1.61);
            float2 footprint=fwidth(local);
            float course=floor(local.y);
            local.x+=.5*course+.028*grain.y;
            float2 gap=abs(fract(local)-.5);
            float2 joint=smoothstep(.435-.32*footprint,.49+.21*footprint,gap);
            joint*=1.-smoothstep(.19,.89,footprint);
            float coping=1.-smoothstep(.13,.75,abs(P.y+.26*grain.y-.97));
            float patina=smoothstep(.0,.31,grain.y-.34*fleck.y+.13*blocks.w);
            float chip=fract(.73*floor(local.x)+.537*course);
            paint*=.968+.108*(chip-.5)*(1.-smoothstep(.36,.92,max(footprint.x,footprint.y)));
            paint*=1.-.192*max(joint.x,joint.y);
            paint*=1.-float3(.201,.13,.08)*patina;
            paint+=float3(.058,.049,.038)*coping;
        }
        float mortar=a.kind==23.?1.:a.kind==25.?.46:.618;
        float ageing=saturate(.46*blocks.w+.56*dirt.w+.54*grain.x);
        paint*=mix(float3(1.089,1.052,.973),float3(.757,.786,.777),ageing);
        paint*=1.028+speck*.593+.961*mortar*(blocks.b-.553)+.61*(dirt.b-.546);
        float saltY=P.y+.648*grain.x+.21*fleck.y+.338*(blocks.w-.5);
        float aged=smoothstep(.19,.72,dirt.w+.57*grain.z-.28*fleck.x);
        float capillary=(1.-smoothstep(1.06,4.19,saltY))*(1.-smoothstep(.54,.87,N.y));
        paint*=1.-float3(.24,.14,.074)*capillary*aged;
        paint+=float3(.075,.068,.048)*capillary*(1.-aged)*smoothstep(.83,1.53,saltY);
        float tide=1.-smoothstep(.043,1.34,saltY);
        float algae=(1.-smoothstep(.036,.328,abs(saltY-.386)))*smoothstep(.21,.63,dirt.w+.29*grain.z);
        paint*=mix(float3(1.),float3(.253,.326,.313),tide);
        paint*=mix(float3(1.),float3(.613,.795,.571),algae);
        paint*=1.+.147*(1.-smoothstep(.037,.165,abs(saltY-1.13)));
        N=normalize(N+(T*(blocks.r-.5)+B*(blocks.g-.5))*(.837*mortar));
        if(a.kind==25.)paint=mix(paint,paint*float3(1.79,1.209,1.83),1.-smoothstep(2.,4.3,P.y));
    }else if((!plain&&a.kind==55.)){
        float2 uv=a.normal.xy;
        N=float3(sin(a.normal.z),0.,-cos(a.normal.z));
        float room=fract(round(a.normal.z*.159155)*.61803);
        float2 pane=uv*float2(4.,6.);
        float2 edge=abs(fract(pane)-.5);
        float border=1.-smoothstep(.411,.493,max(edge.x,edge.y));
        float seed=fract(sin(dot(floor(pane),float2(41.371,73.449)))*643.81);
        float reveal=smoothstep(.016,.151,min(uv.x,1.-uv.x))*smoothstep(.016,.19,min(uv.y,1.-uv.y));
        float2 view=normalize(p.chart.xy-P.xz);
        float tilt=dot(view,float2(-N.z,N.x));
        float sheen=smoothstep(.44,.86,uv.y+.09*grain.x+.091*seed-.244*tilt);
        float glass=1.-smoothstep(.061,.176,width);
        float stripe=.641+.19*sin(uv.x*26.+.66*cos(uv.y*5.))*glass;
        float curtain=1.-smoothstep(.042,.13,min(uv.x,1.-uv.x)-.064*cos(5.4*uv.y));
        float shop=.5+.5*sin(P.x*1.37+P.y*.71);
        float3 chamber=mix(float3(.083,.104,.098),float3(.273,.349,.392),sheen*(.53+.47*seed));
        chamber*=.68+.21*shop+.674*room;
        float drape=smoothstep(.45,.61,room)*smoothstep(.43,.58,uv.x+.21*tilt+.185*room);
        chamber=mix(chamber,float3(.566,.468,.324)*stripe,drape*.78);
        chamber=mix(chamber,float3(.694,.494,.294)*stripe,curtain*.69);
        paint=mix(float3(.128,.165,.177),mix(float3(.151,.097,.046),chamber,border)*(.51+.58*reveal),glass);
        float candle=.057+.85*smoothstep(.31,.73,room);
        glow=lampsOn(p)*float3(1.19,.591,.213)*mix(.75,border,glass)*candle*reveal*(.511+.62*uv.y);
    }else if((!plain&&a.kind==59.)){
        float2 uv=a.normal.xy;
        float angle=uv.x*6.283185;
        float taper=.254-uv.y*.64;
        N=normalize(float3(cos(angle),-taper,sin(angle)));
        float4 grainMap=float4(finish.sample(aniso,float2(uv.y*.48,uv.x),3));
        paint*=.819+1.49*(grainMap.b-.42)+.087*grain.x;
        float hoops=abs(fract(uv.y*3.66+.075)-.5);
        paint*=1.-.49*(1.-smoothstep(.053,.171,hoops));
    }else if((!plain&&a.kind==57.)){
        float2 uv=a.normal.xy;
        float angle=uv.x*6.283185;
        float cane=.5+.5*cos(angle*21.);
        float weft=.5+.5*cos(uv.y*172.+.99*sin(angle*21.));
        N=normalize(float3(cos(angle),.23+.43*(weft-.5),sin(angle)));
        paint*=.776+close*(.174*cane+.234*weft)+.104*(1.-close);
    }else if((!plain&&a.kind==58.)){
        if(N.z>0.)N=-N;
        paint*=1.13+.31*fleck.y;
    }else if((!plain&&a.kind==53.)||(!plain&&a.kind==54.)){
        float2 uv=a.normal.xy;
        float pleat=cos(6.283185*uv.x*12.);
        float edge=1.-smoothstep(.047,.066,min(uv.y,1.-uv.y));
        if((!plain&&a.kind==53.)){
            N=normalize(float3(.12*pleat,1.,-.857*cos(3.14159*uv.y)));
            float seam=smoothstep(.911,.995,pleat);
            float weave=cos(313.*uv.x)*cos(144.*uv.y);
            float dirt=smoothstep(.41,.777,grain.y+.48*fleck.x+.27*cos(uv.x*5.1));
            paint*=.869+.111*pleat-.216*edge+.238*grain.x-.216*seam-.177*dirt;
            paint*=1.+close*.046*weave;
            float stripe=1.-smoothstep(.008,.024,abs(min(uv.y,1.-uv.y)-.096));
            paint=mix(paint,float3(.441,.218,.112),.62*stripe);
        }else{
            N=normalize(float3(.08*pleat,.19,-1.));
            paint=mix(paint,float3(.864,.673,.382),.75*smoothstep(.951,.998,pleat));
        }
    }else if((!plain&&a.kind==46.)){
        float2 uv=a.normal.xy;
        float2 q=abs(uv-.5);
        float band=min(.5-q.x,.5-q.y);
        float stripe=smoothstep(.022,.06,band)*(1.-smoothstep(.08,.104,band));
        float weave=abs(fract((q.x+q.y)*5.1)-.5);
        float border=smoothstep(.132,.15,band)*(1.-smoothstep(.165,.189,band));
        float lozenge=1.-smoothstep(.167,.2,q.x+.78*q.y);
        float fibers=max(stripe,max(.75*border,lozenge*(.43+.57*smoothstep(.24,.34,weave))));
        paint=mix(paint,float3(.959,.741,.422),fibers);
        N=normalize(float3(.392*cos(15.708*uv.x),.061,-1.));
    }else if(a.kind==37.){
        float dark=1.-lampsOn(p);
        paint=mix(paint,float3(.338,.289,.183)*(.81+grain.y),dark*.81);
    }else if(a.kind==39.){
        if(N.y<0.)N=-N;
        paint*=.923+speck*.62;
    }else if((!plain&&a.kind==29.)){
        float2 u=(a.normal.xy-.5)*float2(1.91,1.);
        float band=max(abs(u.x)-.252,max(u.y-.306,-u.y-.313+.52*abs(u.x)));
        float2 q=abs(u);
        float shields=min(length(u),min(length(q-float2(.096,0)),length(q-float2(0,.13))));
        paint=band<0.?float3(.748,.129,.066):paint;
        if(band<-.076)paint=float3(.987,.917,.772);
        if(shields<.049)paint=float3(.046,.121,.237);
        N=normalize(float3(.32*sin(P.x*2.4+p.t*3.6),.29,-1.));
    }else if((!plain&&a.kind>=47.&&a.kind<=52.)||(!plain&&a.kind==38.)||(!plain&&a.kind==36.)||(!plain&&a.kind>=41.&&a.kind<=44.)){
        N=normalize(mix(N,float3(0.,.37,-.87),.37));
    }else if((!plain&&a.kind==30.)){
        float warm=smoothstep(.32,.81,fract(dot(floor(P.xz*.383),float2(.731,.334))+floor(P.y*.293)*.28));
        paint*=1.+.29*grain.y;
        glow=lampsOn(p)*float3(1.22,.638,.241)*(.13+.83*warm)*(.81+speck);
    }else if((!plain&&a.kind==33.)){
        // A narrow glazed painted frieze, limited by the projected footprint.
        float2 uv=float2((P.x+.89*P.z)*3.23,P.y*4.21);
        float2 q=abs(fract(uv)-.5);
        float motif=1.-smoothstep(.28,.43,q.x+q.y);
        float fade=1.-smoothstep(.053,.168,width);
        paint*=mix(float3(.519,.586,.582),mix(float3(.237,.383,.42),float3(.807,.732,.575),motif),fade);
    }else if(a.kind==34.)paint*=.982+speck;
    else if((!plain&&a.kind==35.)){
        float panel=dot(P.xz,float2(.84,.53))*2.9+.28*P.y;
        float cloth=1.-smoothstep(.077,.297,width);
        paint*=.941+.14*grain.y+.181*fleck.x-.135*cloth*pow(abs(cos(panel*3.14159)),14.);
        paint*=.913+.128*abs(dot(N,shoreSun(p)));
        paint*=mix(float3(.691,.636,.565),float3(1.),smoothstep(.37,1.7,P.y));
        if(N.z>0.)N=-N;}
    else if(a.kind==27.||(!plain&&a.kind==28.)){
        if((!plain&&a.kind==28.)){
            float row=P.y*4.88+.09*grain.z;
            float groove=1.-smoothstep(.012,.129,abs(fract(row+.5)-.5));
            float dry=smoothstep(.01,.4,P.y+.117*fleck.x);
            paint*=mix(float3(.54,.64,.68),float3(1.08,1.04,1.),dry);
            paint*=1.033+.77*speck-.26*groove*(1.-smoothstep(.044,.174,width));
        }else paint*=1.073+speck+.119*close*sin(39.7*P.y+2.*grain.z+fleck.y);
        if(a.kind==27. && P.y<1.29){
            float soak=1.-smoothstep(.236,.998,P.y+.133*grain.y);
            paint*=mix(float3(1.),float3(.237,.349,.327),soak);
        }
    }else paint*=sunfade*(.988+speck);
}
