#include "harbour_matter.metal.inc"
struct Parcel {float4 size,body;uint4 palette;};
struct Roof {
    float4 position [[position]];float3 eye;float2 uv;
    half4 tint;float2 measure;half3 n;float height;
    uint style [[flat]];uint seed [[flat]];uint face [[flat]];
};
float3 decodeTone(uint c){
    return float3((c>>16)&255,(c>>8)&255,c&255)/255.;
}
inline Roof parcelVertex(uint v,constant Params& p,Parcel b,float4 a){
    float2 size=b.size.zw;
    uint kind=b.palette.w%16;
    float h=b.body.y,roof=b.body.z;
    float2 corner=cardCorner(v);float2 st=corner;
    float u=corner.x-.5;
    uint side=(v/6)%4;
    float2 along=side==0?float2(1,0):side==1?float2(0,1):side==2?float2(-1,0):float2(0,-1);
    float2 out=float2(along.y,-along.x);
    float2 xy=(out*.5+along*u)*size;
    float top=b.body.x+h;
    bool upper=(b.palette.w&65536u)!=0u;
    float foot=b.body.x-(upper?.084:1.76+.5*float(b.palette.w>>28));
    float y=mix(kind==4?-2.:foot,top,corner.y);
    uint fabric=(b.palette.w>>8)&255u;
    if(fabric>0)st.y=(y-b.body.x)/max(.1,h);
    float2 measure=float2(dot(abs(along),size),h);
    uint face=0;
    float3 normal=float3(out.x,0.,out.y);
    bool split=(b.palette.w&0x200000u)!=0;
    uint halfIndex=(b.palette.w>>22)&1u;
    if(kind==10 && split){
        // Four of the eight sides per instance. The same eave, wall and
        // shadow geometry is shared by the reflection and colour passes.
        float az=(float(halfIndex*4+side)+corner.x)*.78539816+.39269908;
        float2 dir=float2(cos(az),sin(az));
        float mid=(float(halfIndex*4+side)+1.)*.78539816;
        normal=float3(cos(mid),0.,sin(mid));
        measure.x*=.383;
        xy=dir*size*.5;
        if(v>=48){
            y=top-.06;xy=(corner-.5)*size*.65;face=1;normal=float3(0.,1.,0.);
        }else if(v>=24){
            xy=dir*size*mix(.677,.354,corner.y);
            y=top+corner.y*roof+(1.-corner.y)*.124;
            normal=normalize(normal+float3(0.,1.65,0.));face=1;
        }
    }else if(kind==14){
        // 6 wall panels + roof, following the same 54-vertex budget.
        uint tri=(v%9)/3,m=v%3;
        uint end=tri==1?uint(m!=0):uint(m==1);
        bool raised=tri==0?m==2:tri==1?m!=1:true;
        float az=float(v/9+end)*1.04719755;
        float2 dir=float2(cos(az),sin(az));
        xy=.5*size*dir;
        if(tri==2){
            face=1;
            if(m==2)xy*=.018;
            y=top+(m==2?roof:0.);
            normal=normalize(float3(dir.x*roof,.52*size.x,dir.y*roof));
        }else{
            y=raised?top:foot;
            st=float2(float(end),float(raised));measure.x*=.5;
            normal=float3(dir.x,0.,dir.y);
        }
    }else if(kind==13){
        // The two lantern caps have a projecting lip and a tapered neck.
        uint tri=(v%9)/3;
        uint m=v%3;
        uint band=tri==0?uint(m==2):tri==1?uint(m!=0):1+uint(m==2);
        uint endpoint=uint(tri==1?m!=2:m==1);
        float az=float(v/9+endpoint)*1.04719755;
        float2 radial=float2(cos(az),sin(az));
        xy=radial*size*(band==0?.48:band==1?.55:.16);
        y=top+roof*(band==0?.0:band==1?.39:1.);
        normal=normalize(float3(radial.x,band==0?-.14:.64,radial.y));
        face=1;st=float2(az*.159155,band*.5);
    }else if(kind==6){
        // Six gores, three triangles per gore. Analytical normals keep the
        // modest dome smooth at sailing distance, using the existing 54 slots.
        constexpr uint levelRing[9]={0,0,1,1,0,1,1,1,2};
        constexpr uint edgeSide[9]={0,1,0,0,1,1,0,1,0};
        uint ring=levelRing[v%9];
        float az=float(v/9+edgeSide[v%9]+6*halfIndex)*(split?.523598776:1.04719755);
        float alt=ring==0?.0:ring==1?.69:1.5707963;
        if((b.palette.w&0x800000u)!=0u){
            uint quarter=halfIndex+2*((b.palette.w>>24)&1u);
            uint tier=(v%18)/6;
            az=float(quarter*3+v/18+uint(corner.x))*.523598776;
            alt=(float(tier)+corner.y)*.523598776;
        }
        float2 radial=float2(cos(az),sin(az))*cos(alt);
        xy=.5*size*radial;
        y=top+roof*sin(alt)-.08;
        face=1;st=float2(az*.159155,sin(alt));measure.y=roof;
        normal=float3(radial.x,sin(alt),radial.y);
    }else if(v>=24 && v<48){
        face=1;
        st.y=corner.y;
        bool narrow=kind==1;
        bool end=(side%2)==(narrow?0:1);
        float2 edge=xy*(kind==4||kind==12?1.:kind==10?1.48:kind==3?1.23:kind==11?1.17:1.076);
        float ridge=kind==5?.03:kind==1?.998:kind==3?.61:kind==2?.94:kind==4?1.:.54;
        if(kind==0 && fabric!=0){
            float spanSeed=float((b.palette.z>>16)&255u)/255.;
            ridge=.34+.45*spanSeed;
            if(fabric==13 || fabric==20){
                edge*=1.094;
                ridge=.27+.56*spanSeed;
            }
        }
        float2 summit=narrow?float2(0.,size.y*ridge):float2(size.x*ridge,0.);
        if(kind==10)summit=size*.56;
        if(kind==11)summit=size*.46;
        if(kind==12||kind==4||kind==2||kind==8||kind==9)summit=size*(kind==4?1.:.94);
        if(kind==1 && fabric!=0){
            edge=xy*float2(1.,1.044);
            summit.y=size.y*1.044;
        }
        float2 apex=(out*.5+along*u)*summit;
        xy=mix(edge,apex,corner.y);
        float shoulder=kind==3?.37:kind==10?.56:0.;
        float rise=max(.0,roof-shoulder);
        y=top+mix(shoulder,roof,corner.y);
        float span=.5*dot(abs(out),abs(edge)*2.-summit);
        normal=normalize(float3(out.x*rise,max(.012f,span),out.y*rise));
        if(kind==4)normal=float3(0.,1.,0.);
        if(kind==1 && fabric!=0 && end){
            // Hide the open wedge between the pitched roof and lime gable.
            st.x=mix(corner.x,.5,corner.y);
            xy=(out*.5+along*(st.x-.5))*size;
        }
        if(kind==1&&end){face=2;normal=float3(out.x,0.,out.y);}
        else if(kind<=3){
            // Use the true slope and local position. A normalized quad
            // stretches the tile courses at the apex of every hip.
            measure.y=length(float2(span,rise));
            st.x=.5+dot(xy,along)/max(.01,measure.x);
        }
    }else if(v>=48){
        xy=(corner-.5)*size;
        y=top-.04;face=1;normal=float3(0.,1.,0.);
        if(kind==2 || kind==8 || kind==9 || kind==12 || kind==11 || kind==10){
            xy*=kind==11?.46:kind==10?.56:.94;
            y=top+roof;st=corner;
            measure=size;
        }else if(kind==3 || (kind==0 && (fabric==13 || fabric==20))){
            xy*=kind==3?1.23:1.177;
            y=top+(kind==3?.369:.0);
            normal=float3(0.,-1.,0.);st=corner;measure=size;
        }else if(kind==4){
            st=corner;measure=size;
        }
    }
    if(kind==4 && face==0)measure.y=top+2.;
    if(face==0 && (kind==3 || (kind==10 && !split))){
        y+=corner.y*(kind==3?.37:.56);
    }
    if(face==0 && ((b.palette.w>>25)&7u)==4u){
        // Sloping masonry. The parapet sits exactly on the unscaled rim.
        xy*=1.+(1.-corner.y)*min(.24,1.74/min(size.x,size.y));
        normal.y=.105;
    }
    if(face==0 && fabric>0){
        // Alternate front, back and party wall patterns per parcel.
        if((side&1u)!=0)st.x=1.-st.x;
        st.x+=float(side)*2.;
    }
    float c=cos(b.body.w),s=sin(b.body.w);
    float2 local=b.size.xy+float2(c*xy.x-s*xy.y,s*xy.x+c*xy.y);
    float2 delta=a.xy+float2(dot(local,a.zw),local.x*a.w-local.y*a.z);
    float2 loc=toEye(delta,p)*p.chart.z+p.focus;
    float3 eye=float3(loc.x,y*p.chart.z-p.eye,loc.y);
    float2 dir=float2(c*normal.x-s*normal.z,s*normal.x+c*normal.z);
    dir=toEye(float2(dot(dir,a.zw),dir.x*a.w-dir.y*a.z),p);
    float3 base=decodeTone(face==1?b.palette.y:b.palette.x);
    uint bits=(b.palette.x>>24)|((b.palette.y>>24)<<8);
    uint occ=bits>>(side*4);
    float shelter=mix(float(occ&3u),float((occ>>2)&3u),corner.y);
    if(face!=0)shelter=float((occ>>2)&3u)*(1.-corner.y*.92);
    if(kind==14 || kind==6 || kind==13 || (kind==10 && split)){
        // These shapes use a radial vertex order rather than card corners.
        // Keep lighting continuous across their paired half shells.
        shelter=kind==14 && face==0?mix(float(occ&3u),float((occ>>2)&3u),st.y):0.;
    }
    return {projectHull(eye,p),eye,st,half4(half3(base),half(shelter/3.)),measure,half3(dir.x,normal.y,dir.y),y,b.palette.w&65535u,b.palette.z|((b.palette.w&131072u)<<14),face};
}
inline Roof massVertex(uint v,uint id,constant Params& p,device const Parcel* data,uint index){
    Parcel b=data[id];
    if((b.palette.w&0x30000u)==0x10000u){
        float f=1.-smoothstep(247.,394.,length(p.district[index].xy));
        b.body.yz*=f;
        b.size.zw*=.001+.999*sqrt(f);
    }
    // Apply one offset to the whole port, including upper storeys.
    // A pixel mask on every face made thin spires sparkle in motion.
    // At 924 the minimum displacement is 27. At 1029 it exceeds 100.
    float distance=length(p.district[index].xy);
    float sink=9.*smoothstep(526.,862.,distance)
        +27.*smoothstep(801.,978.,distance)+73.*smoothstep(927.,1029.,distance);
    b.body.x-=sink;
    if((b.palette.w&15u)==4u)b.body.x=max(-2.04f,b.body.x);
    return parcelVertex(v,p,b,p.district[index]);
}
vertex Roof skylineV(uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],
    device const Parcel* data [[buffer(1)]],constant uint& index [[buffer(3)]]){
    return massVertex(v,id,p,data,index);
}
struct BlockMark {float4 xy [[position]];float h;};
vertex BlockMark massCastV(uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],
    device const Parcel* data [[buffer(1)]],constant uint& index [[buffer(3)]]){
    Roof a=massVertex(v,id,p,data,index);
    float3 q=cityProjection(a.eye,p);
    return {float4(q.x*2.-1.,1.-q.y*2.,0.,1.),q.z};
}
fragment half massCastF(BlockMark a [[stage_in]]){return half(saturate(a.h/87.));}
constexpr sampler homeWrap(coord::normalized,s_address::repeat,t_address::clamp_to_edge,filter::linear,mip_filter::linear,max_anisotropy(2));
constexpr sampler homeTile(coord::normalized,address::repeat,filter::linear,mip_filter::linear,max_anisotropy(2));
fragment half4 skylineF(Roof a [[stage_in]],constant Params& p [[buffer(0)]],
    texture2d<half> noise [[texture(1)]],texture2d<half> sky [[texture(2)]], texture2d<half> roofs [[texture(13)]],texture2d_array<half> fronts [[texture(19)]],
    texture2d_array<half> deep [[texture(20)]],texture2d_array<half> skins [[texture(21)]]){
    float3 n=normalize(float3(a.n));
    float3 col=float3(a.tint.rgb);uint kind=a.style%16;
    float2 pos=a.uv*a.measure;
    float range=length(a.eye.xz)/p.chart.z;
    float2 offset=float2((a.seed>>8)&255,a.seed&255)*.0131;
    float3 grain=float3(noise.sample(tile,offset+pos/13.).rgb)-.46;
    float shade=float((a.seed>>10)&255)/255.;
    col*=.82+.26*shade+.24*grain.x+.16*grain.y;
    float occlusion=wallShadow(a.eye,n,p,roofs);
    float glow=0.,quayShine=0.;
    uint family=(a.seed>>24)&7u;
    uint role=(a.seed>>27)&7u;
    bool landmark=(a.seed&0x80000000u)!=0u;
    uint fabric=a.style>>8;
    bool facade=fabric!=0 && a.face==0;
    if(a.face==0 && kind==0 && a.measure.y<.35 && !fabric){
        col*=.59;
    }else if(role==7u && a.face==0){
        // Pointed louvres over blind recesses on the masonry core. Two
        // or three bays across a tower. Filter outlines by screen extent.
        float2 st=a.uv;
        float across=a.measure.x>6.5?3.:2.;
        float colX=st.x*across;
        float x=abs(fract(colX)-.5);
        float y=fract(st.y*4.);
        float aa=clamp(.51*fwidth(colX),.013,.21);
        float peak=.859-.89*x;
        float arch=(1.-smoothstep(.225-aa,.225+aa,x))*smoothstep(.09,.16,y)*
                   (1.-smoothstep(peak-aa,peak+aa,y));
        float edging=(1.-smoothstep(.31-aa,.31+aa,x))*smoothstep(.065,.12,y)*
                     (1.-smoothstep(peak+.06-aa,peak+.06+aa,y));
        float slit=1.-smoothstep(.053,.127,x);
        float lamp=smoothstep(.68,.78,st.y);
        col*=.94+.175*edging-arch*(.41+.52*lamp)+.13*arch*slit;
        col+=.09*(1.-smoothstep(.02,.061,min(y,1.-y)));
        col*=1.-.29*smoothstep(.91,.99,st.y);
    }else if(role==1 && a.face==0){
        // White Tower. The keep has grouped, round-headed reveals,
        // blank masonry at its foot and pale quoins at the returns.
        float2 st=a.uv;
        float2 bay=abs(fract(st*float2(5.,3.))-float2(.5,.56));
        float arch=length(float2(bay.x,max(0.,bay.y-.081)*1.4));
        float rim=smoothstep(.1,.28,st.y);
        float pane=(1.-smoothstep(.095,.153,arch))*rim;
        float trim=(1.-smoothstep(.172,.23,arch))*rim;
        float edge=1.-smoothstep(.036,.064,min(st.x,1.-st.x));
        col*=.87+.15*st.y+.19*edge+.14*trim-.91*pane;
    }else if(role==2 && a.face==0){
        uint floorNo=(a.style>>4)&15u;
        float2 st=a.uv;
        float xx=abs(st.x-.5);
        float archX=floorNo<=2?min(xx,abs(xx-.289)):xx;
        float dx=archX*a.measure.x;
        float dy=st.y-(floorNo==1?.0:.18);
        float top=floorNo==1?.53:.44;
        float curve=length(float2(dx,max(0.,dy-top)*a.measure.y));
        if(floorNo>=3)curve=length(float2(xx*a.measure.x,max(0.,dy-top)*a.measure.y));
        float width=floorNo==1?1.12:floorNo==2?.69:.91;
        float border=smoothstep(-.035,.05,dy)*step(2.,a.measure.x);
        float hole=(1.-smoothstep(width-.15,width+.07,curve))*border;
        float trim=(1.-smoothstep(width+.18,width+.35,curve))*border;
        float niche=(1.-smoothstep(.025,.055,abs(xx-.139)))*smoothstep(.18,.31,st.y)*(1.-smoothstep(.7,.86,st.y));
        float ribs=1.-smoothstep(.028,.081,abs(fract(st.x*6.)-.5));
        col*=1.03+.19*trim-hole*(floorNo<3?.98:.67)-.36*niche-.2*smoothstep(.82,.99,st.y);
        if(floorNo>=3)col+=.088*ribs;
        col+=float3(.135,.122,.102)*(1.-smoothstep(.03,.084,abs(st.y-.16)));
    }else if((role==3 || role==5) && a.face==0){
        float2 st=a.uv;
        float x=abs(fract(st.x*(role==5?1.:3.))-.5);
        float opening=(1.-smoothstep(.2,.3,x))*smoothstep(.15,.25,st.y)*
             (1.-smoothstep(.69,.81,st.y+(role==5?2.4:.25)*x*x));
        col*=.95-.79*opening-.27*smoothstep(.79,.98,st.y);
    }else if(landmark && kind==7 && a.face==0 && a.measure.y>22.){
        float t=abs(fract(a.uv.x*4.)-.5);
        float shaft=smoothstep(.21,.30,t)*smoothstep(.04,.18,a.uv.y)*(1.-smoothstep(.85,.91,a.uv.y));
        col*=.92-.43*shaft;
        col+=.105*smoothstep(.22,.33,t)*smoothstep(.14,.28,a.uv.y);
        float vents=(1.-smoothstep(.064,.136,abs(t-.02)))*(1.-smoothstep(.045,.13,abs(fract(a.uv.y*5.)-.5)));
        col*=1.-.62*vents*step(.37,a.uv.x)*step(a.uv.x,.51);
        col+=.086*(1.-smoothstep(.03,.09,min(a.uv.x,1.-a.uv.x)));
        col*=1.-.23*smoothstep(.92,.98,a.uv.y);
    }else if((a.seed&0x40000000u)!=0 && a.face==0){
        // The palace has two different rhythmic arcades and an upper
        // diamond-patterned ashlar wall. Filter the thin stone tracery.
        bool gallery=((a.style>>4)&15u)==2;
        float2 st=a.uv;
        float repeat=max(1.,round(a.measure.x*(kind==0?.21:gallery?.56:.28)));
        float x=abs(fract(st.x*repeat)-.5);
        float aa=clamp(fwidth(st.x*repeat)*.55,.012,.3);
        if(kind==0){
            float2 diamond=abs(fract(pos*float2(.78,.85))-.5);
            float lozenge=1.-smoothstep(.25,.41,diamond.x+diamond.y);
            col=mix(col,float3(.99,.925,.81),.78*lozenge*(1.-smoothstep(108.,260.,range)));
            float head=.76-.51*x-1.5*x*x;
            float pane=(1.-smoothstep(.121,.174,x))*smoothstep(.28,.34,st.y)*(1.-smoothstep(head-.05,head,st.y));
            float frame=(1.-smoothstep(.17,.215,x))*smoothstep(.245,.27,st.y)*(1.-smoothstep(head,head+.07,st.y));
            col=mix(col,float3(.99,.946,.82),frame*.86);
            col*=1.-.89*pane;
            col+=.099*frame*(1.-smoothstep(.012,.035,x));
            col*=1.-.18*(1.-smoothstep(.015,.066,abs(st.y-.233)))*step(x,.22);
            col*=1.-.18*smoothstep(.85,.98,st.y);
        }else{
            float head=(gallery?.77:.94)-.37*x-1.38*x*x;
            float bay=(1.-smoothstep(.36-aa,.36+aa,x))*(1.-smoothstep(head-aa,head+aa,st.y));
            // Stone returns and a varied shaded gallery behind the arches.
            float depth=hash(uint3(uint(floor(st.x*repeat)),a.seed,47));
            float reveal=(1.-smoothstep(.025,.117+aa,abs(x-.35)))*bay;
            col*=1.-(.76+.135*depth)*bay+.14*reveal;
            col*=.84+.16*smoothstep(.02,.62,st.y);
            col+=float3(.056,.041,.025)*bay*(1.-smoothstep(.08,.26,st.y));
            if(gallery){
                float2 hole=float2(.5-x,(st.y-.8)*2.);
                float petals=min(length(hole-float2(.077,0.)),length(abs(hole)-float2(0.,.077)));
                col*=1.-.75*(1.-smoothstep(.062,.132,petals))*(1.-smoothstep(155.,315.,range));
            }
            col+=.084*(1.-smoothstep(.02,.058,abs(st.y-.49)));
        }
    }else if(fabric>=21u && a.face==0){
        // Hand-built sheds and winter entries have no glass or lit windows.
        float2 st=float2(fract(a.uv.x*.5)*2.,a.uv.y);
        float bay=abs(st.x-(.33+.27*shade))*a.measure.x;
        float door=(1.-smoothstep(.58,.83,bay))*(1.-smoothstep(.64,.86,st.y));
        float grainScale=fabric==21u?2.65:4.3;
        float board=pos.x*grainScale;
        float seam=1.-smoothstep(.02,.18,abs(fract(board)-.5));
        col*=.94+.32*grain.y-.18*seam*(1.-smoothstep(.29,.78,fwidth(board)));
        col*=1.-.72*door*(1.-smoothstep(120.,295.,range))-.31*smoothstep(.79,.99,st.y);
    }else if(fabric==23u && a.face==1){
        float thatch=smoothstep(-.3,.26,grain.y+.61*grain.z+.17*shade);
        col*=.62+.31*thatch+.34*a.uv.y;
        n=normalize(n+.18*grain);
    }else if(facade){
        // 公共建筑里带门窗的房身，和民居共用一套立面（elevations.py）
        uint levels=clamp((a.style>>4)&15u,1u,4u),side=uint(floor(a.uv.x*.5));
        const float up=a.uv.y*float(levels);const uint storey=min(levels-1u,uint(max(0.,up)));
        const float run=(a.uv.x-2.*side)*max(1.,round(a.measure.x/2.15))*.25;
        const float2 uv=float2(run+.25*float(a.seed+storey&3u),1.-clamp(up-float(storey),0.,1.));
        const uint layer=(fabric-1u)*6u+((side&1u)!=0u?5u:storey==0u?(a.seed>>4&1u):2u+(storey+a.seed&1u));
        const float2 du=dfdx(float2(run,-up)),dv=dfdy(float2(run,-up));
        half4 wall=fronts.sample(homeWrap,uv,layer,gradient2d(du,dv));
        const float4 cut=float4(deep.sample(homeWrap,uv,layer,gradient2d(du,dv)));
        const float openness=1.-smoothstep(.026,.11,max(length(du),length(dv)));
        wall.rgb=mix(wall.rgb,2.h*wall.rgb*a.tint.rgb,wall.a);wall.a=half(cut.a);
        const float4 relief=float4(cut.r,cut.g,cut.b,.35);
        float3 across=float3(-n.z,0,n.x);
        n=normalize(n+openness*(across*((relief.x-.5)*1.18)+float3(0.,relief.y-.5,0.)));
        float stain=saturate(.55+.95*grain.x+.42*grain.y);
        float footing=smoothstep(-.46,.15,a.uv.y*float(levels));
        // Use the painted opening as a depth mask. Reduce contrast as
        // its footprint approaches a pixel and let shutters retain their hue.
        float scaleDetail=1.-smoothstep(.018,.087,max(length(du),length(dv)));
        float reveal=1.-smoothstep(.17,.61,float(wall.g));
        float returnLight=.5+.5*dot(float3(n.z,0,-n.x),sunDir(p));
        float shadeTop=smoothstep(.73,.99,fract(a.uv.y*float(levels)));
        float depthLoss=.17*reveal+.11*shadeTop*(1.-.55*returnLight);
        float3 colour=float3(wall.rgb)*(.88+.24*shade+.26*(stain-.5));
        float deep=openness*relief.z;
        colour*=1.-scaleDetail*depthLoss-.25*deep;
        float skyReturn=.5+.5*dot(n,sunDir(p));
        colour+=float3(.026,.045,.062)*deep*skyReturn*p.skyTime.y;
        colour*=1.-float3(.42,.33,.23)*max(0.,relief.w-.35)*(1.-deep);
        float neighbour=float((a.seed>>7)&15u)/15.-.5;
        colour*=1.+float3(.21,.139,.071)*neighbour;
        if(fabric==13u || fabric==20u || fabric==11u){
            float2 grid=pos*float2(1.08,.62);
            float frame=1.-smoothstep(.03,.12+.43*fwidth(grid.x),abs(fract(grid.x)-.5));
            colour*=1.-scaleDetail*.28*frame;
        }
        if(role==6u)colour=mix(colour,float3(.97,.91,.79)*(.94+.21*grain.y),.56*smoothstep(.24,.59,colour.g));
        col=mix(float3(.235,.199,.157)*(.74+.32*grain.z),colour,footing);
        col*=1.-((kind==1 && fabric==15 && (side&1u)==0)?.025:.17)*smoothstep(.77,.98,a.uv.y);
        if(fabric==8 || fabric==10)col=mix(col,col*float3(.97,.84,.72),.38*stain);
        col*=.88+.16*smoothstep(.0,.28,a.uv.y);
        // A narrow band of rafter shade and lime splash is measured in
        // scene units so narrow upper floors do not become black strips.
        float eave=(1.-a.uv.y)*a.measure.y;
        float shelter=1.-smoothstep(.05,(kind==3?.82:.55),eave);
        float rain=1.-smoothstep(.04,1.16,pos.y+.34*grain.x);
        col*=1.-.21*shelter-.11*rain;
        col*=mix(float3(.90,.904,.962),float3(1.089,1.008,.938),shade);
        glow=float(wall.a)*(.22+.65*shade)*(1.-p.skyTime.y);
    }else if(family==1u && kind==9u && a.face==0){
        // Arched belfry, dressed corners and a clock on the main shaft.
        float2 face=a.uv;
        float2 clock=(face-float2(.5,.632))*a.measure;
        float dial=length(clock)/max(.1f,a.measure.x);
        float opening=abs(fract(face.x*3.)-.5);
        float bell=(1.-smoothstep(.20,.31,opening))*smoothstep(.811,.84,face.y)
                   *(1.-smoothstep(.932,.96,face.y+.16*opening*opening));
        float corners=1.-smoothstep(.043,.079,min(face.x,1.-face.x));
        col=col*(.73+.17*face.y-.61*bell)+float3(.22,.183,.115)*corners;
        if(dial<.202){
            float clockFace=1.-smoothstep(.144,.174,dial);
            float hands=1.-smoothstep(.041,.108,min(abs(clock.x),abs(clock.x+clock.y*.72)));
            col=mix(float3(.71,.542,.25),float3(.068,.095,.101)+hands*.39,clockFace);
        }
    }else if(kind==15 && a.face==0){
        // Recessed arcade sized by the actual facade, for public buildings.
        float2 units=float2(max(1.,round(a.measure.x*.306)),max(1.,float((a.style>>4)&15u)));
        bool portal=((a.style>>4)&15u)==0u;
        if(portal)units.x=1.;
        float2 bay=fract(a.uv*units);
        float g=length(float2(bay.x-.5,max(0.,bay.y-.56)*1.18));
        float aa=clamp(range*.00049,.022,.16);
        float shadow=1.-smoothstep(.32-aa,.32+aa,g);
        float trim=1.-smoothstep(.4-aa,.4+aa,g);
        col*=.87+.16*trim-.8*shadow+.10*smoothstep(.88,.98,bay.y);
        if(portal){
            float reveal=1.-smoothstep(.251-aa,.251+aa,g);
            col*=1.-.52*reveal;
        }
        // Lamps burn behind some of the arches, low under the vault; a keep
        // shows a watchman's light, never a wall of fire.
        float burning=step(role==4u||landmark?.80:.55,hash(uint3(uint2(floor(a.uv*units)),a.seed)));
        float seat=length((bay-float2(.5,.30))*float2(1.5,1.));
        glow=(portal?0.:.72)*burning*shadow*exp(-7.*seat*seat)*smoothstep(1.5,3.,a.measure.x/units.x)*(1.-p.skyTime.y);
    }else if(kind==12){
        col*=.65+.34*(a.face==1?1.:a.uv.y)+.16*grain.x;
        if(a.face==0 && a.measure.y>1.95){
            col*=.95+.17*grain.y;
            float coping=abs(pos.y-(a.measure.y-.48));
            col*=1.-.22*(1.-smoothstep(.06,.27,coping));
            float wet=1.-smoothstep(.31,2.08,a.height+.44*grain.x);
            col*=mix(float3(1.),float3(.61,.67,.64),wet);
            float slit=(role==4?0.:1.)*(1.-smoothstep(.035,.095,abs(fract(pos.x*.312)-.5)))*smoothstep(.66,.71,a.uv.y)*(1.-smoothstep(.8,.87,a.uv.y));
            col*=1.-.54*slit-.23*(1.-smoothstep(.09,.65,a.uv.y));
            col*=1.-.16*smoothstep(.87,.94,a.uv.y);
        }
    }else if(role==4 && kind==14 && a.face==0){
        // Round flanking towers have narrow embrasures, not the continuous
        // glazed clerestory of a church drum. Keep the lower masonry blind.
        float u=abs(a.uv.x-.5);
        float e=abs(a.uv.y-.79);
        float slit=(1.-smoothstep(.052,.12,u))*(1.-smoothstep(.03,.071,e));
        col*=.69+.27*smoothstep(.03,.52,a.uv.y)-.66*slit;
        col*=1.-.23*smoothstep(.91,.99,a.uv.y);
        col+=.084*(1.-smoothstep(.016,.039,abs(a.uv.y-.68)));
    }else if(kind==14 && a.face==0 && a.measure.x>2.7){
        // Rows of recessed drum windows above the haunches.
        float panes=max(2.,round(a.measure.x*.58));
        float2 bay=fract(a.uv*float2(panes,max(1.,float((a.style>>4)&15u))));
        float x=abs(bay.x-.5);
        float edge=length(float2(x,max(0.,bay.y-.63)*1.16));
        float aa=clamp(.48*fwidth(a.uv.x*panes),.035,.19);
        float pier=1.-smoothstep(.31-aa,.31+aa,edge);
        float voids=1.-smoothstep(.199-aa,.199+aa,edge);
        float sill=smoothstep(.11,.23,bay.y);
        col*=.87+.21*pier-.89*voids*sill-.29*smoothstep(.85,.995,a.uv.y);
        col+=.098*(1.-smoothstep(.01,.06,abs(bay.y-.13)));
    }else if(kind==14 && a.face==0 && a.measure.y>15.){
        col*=.97-.19*smoothstep(.38,.5,abs(a.uv.x-.5));
        col*=1.-.15*smoothstep(.79,.99,a.uv.y);
    }else if(kind==10 && a.face==0 && a.measure.x<3.8){
        float t=abs(a.uv.x-.5);
        float bay=(1.-smoothstep(.147,.214,t))*smoothstep(.08,.2,a.uv.y)*(1.-smoothstep(.68,.77,a.uv.y+t*t*2.));
        col*=.97-.68*bay-.26*smoothstep(.75,.97,a.uv.y);
        col=mix(col,float3(.34,.13,.064),smoothstep(.38,.44,t));
        glow=bay*.52*(1.-p.skyTime.y);
    }else if((kind==10 || kind==11) && a.face==0){
        float t=fract(a.uv.x*(kind==10?4.:a.measure.x>5.9?4.:2.))-.5;
        float top=.69+.19*sqrt(saturate(1.-12.*t*t));
        float arch=(1.-smoothstep(.21,.32,abs(t)))*smoothstep(.09,.26,a.uv.y)*(1.-smoothstep(top-.06,top,a.uv.y));
        col*=.92-.69*arch-.32*smoothstep(.76,.99,a.uv.y);
        if(kind==10)col=mix(col,float3(.37,.136,.078),smoothstep(.33,.46,abs(t)));
        glow=arch*.49*(1.-p.skyTime.y);
    }else if(kind==4){
        // 码头、突堤：条石墙、石板台面
        const bool upright=a.face==0;const Quayed stone=quayStone(pos,upright,a.height,(1.-a.uv.y)*a.measure.y,float(a.seed&255u)*.13,noise,skins,col);
        col*=stone.tone*(upright?.86:.80);col*=.82+.18*smoothstep(.01,1.1,a.height);
        const float3 along=upright?float3(-n.z,0.,n.x):float3(1.,0.,0.),over=upright?float3(0.,1.,0.):float3(0.,0.,1.);
        n=normalize(n+along*stone.slope.x+over*stone.slope.y);
        const float3 view=normalize(-a.eye);quayShine=(upright?.03:.05+.30*stone.wet)*pow(1.-saturate(dot(n,view)),4.)+.22*stone.wet*powr(saturate(dot(n,normalize(view+sunDir(p)))),50.);
    }else if(a.face==1 && kind>=6){
        col*=.88+.15*grain.y+.065*a.uv.y;
    }else if(a.face==0 && kind>=7){
        // Whitewashed party walls, scattered reveals and a shaded roofline.
        float lintel=smoothstep(.69,.98,a.uv.y);
        float2 grid=float2(max(1.,floor(a.measure.x*.43)),max(1.,float((a.style>>4)&15u)));
        float2 wall=a.uv*grid;
        float chance=hash(uint3(uint2(floor(wall)),a.seed));
        float2 pane=abs(fract(wall)-float2(.48,.59));
        float opening=(1.-smoothstep(.075,.14,pane.x))*(1.-smoothstep(.128,.22,pane.y));
        const bool stake=a.measure.x<.95&&a.measure.y>1.6;        // 水里的木桩、灯杆：没有窗
        opening*=stake?0.:smoothstep(.18,.32,a.uv.y)*step(kind==9?.85:kind==7?.3:.48,chance);
        col*=.79+.21*smoothstep(.0,.49,a.uv.y);
        col*=1.-.17*lintel-.13*smoothstep(.91,.97,a.uv.y);
        col*=1.-opening*(.61+.29*chance);
        glow=opening*.74*(1.-p.skyTime.y);
        if(kind==7)col*=1.-.27*smoothstep(.928,.97,a.uv.y);
        if(stake){
            const float2 q=float2(a.uv.x*a.measure.x*4.+float(a.seed&63u),a.height);const float3 grainy=float3(noise.sample(tile,q*float2(.9,.09)).rgb),fleck=float3(noise.sample(tile,q*float2(2.3,.35)).rgb);
            const float line=a.height+.5*(grainy.b-.5);col=mix(float3(.30,.235,.175),float3(.46,.42,.35),smoothstep(.3,.7,grainy.g))*(.62+.75*fleck.r);
            col*=mix(1.f,.55,1.-smoothstep(.7,1.5,line));col=mix(col,float3(.09,.11,.055),.8*(1.-smoothstep(.35,.95,line)));col+=.10*exp(-7.*abs(line-1.6));
        }
        float salt=(1.-smoothstep(.12,.56,a.uv.y+.21*grain.x));
        col*=1.-salt*float3(.13,.19,.25);
        if(kind==9){
            float2 block=pos*float2(.57,1.23);
            block.x+=.5*floor(block.y);
            float seam=min(abs(fract(block.x)-.5),abs(fract(block.y)-.5));
            float2 gate=float2((a.uv.x-(.28+.4*shade))*a.measure.x,(a.uv.y-.46)*a.measure.y);
            float arch=length(float2(gate.x,max(0.,gate.y)));
            float reveal=1.-smoothstep(.87,1.04,arch);
            float jamb=1.-smoothstep(1.09,1.31,arch);
            float slit=smoothstep(.68,.71,a.uv.y)*(1.-smoothstep(.78,.83,a.uv.y))*(1.-smoothstep(.05,.097,pane.x));
            col*=(.74+.18*grain.z+.10*smoothstep(.0,.068,seam));
            col*=1.-.68*slit+.19*jamb-.82*reveal;
            col*=1.-.24*smoothstep(.91,.96,a.uv.y);
            col+=.08*smoothstep(.965,.996,a.uv.y);
        }
    }else if(a.face==1){
        col*=.65+.37*a.uv.y;
        col*=float3(.91,.93,1.)+.23*grain.z;

    }else if(a.face==0 && landmark && kind==5 && a.measure.x>5.3 && family==6 && a.measure.y<2.){
        // Brick attic over the belfry with a pale central relief.
        float2 crest=abs(a.uv-.5);
        float trim=1.-smoothstep(.33,.41,max(crest.x*1.91,crest.y));
        col=mix(col,float3(.78,.643,.395),trim*.72);
        col*=1.-.36*smoothstep(.36,.5,crest.y);
    }else if(a.face==0){
        float floors=float((a.style>>4)&15u);
        float columns=clamp(round(a.measure.x*(.41+.17*shade)),1.,8.);
        float2 v=float2(a.uv.x*columns,a.uv.y*(floors+.58));
        float2 w=abs(fract(v+float2(0.,-.05))-.5);
        float opening=(1.-smoothstep(.127,.199,w.x))*(1.-smoothstep(.17,.263,w.y))*smoothstep(.21,.33,a.uv.y);
        float random=hash(uint3(uint2(floor(v+1.)),a.seed));
        float contrast=.57+.32*random;
        float lining=(1.-smoothstep(.198,.248,w.x))*(1.-smoothstep(.226,.303,w.y));
        col+=lining*float3(.086,.074,.051);
        glow=opening*smoothstep(.61,.94,random)*(1.-p.skyTime.y)*1.17;
        col*=1.-opening*contrast*(1.-smoothstep(165.,340.,range));
        col*=.57+.43*smoothstep(.0,.56,a.uv.y);
        col*=.58+.42*smoothstep(.01,.17,1.-a.uv.y);
        col*=1.-.18*smoothstep(.32,.49,w.y);
        col+=.082*float3(.91,.79,.61)*(1.-smoothstep(.032,.09,abs(w.y-.28)))*lining;
        col*=.95+.31*grain.x+.19*grain.z;
        if(kind==3)col*=1.-.23*smoothstep(.39,.48,w.x);
    }
    // Material scale stays in metres across district sizes. Warm light
    // on the reveal, a darker plinth and breaks in uniform plaster.
    if(!facade && role==0 && family!=0u && fabric!=23u && kind!=4 && kind!=12){
        float2 cell=pos*float2(.59,.95);
        float fadeDetail=1.-smoothstep(119.,308.,range);
        float weathering=grain.y+.68*grain.x;
        float grit=smoothstep(.11,.51,abs(weathering));
        if(a.face==0){
            float base=1.-smoothstep(.21,1.7,pos.y+grain.y*.58);
            col*=1.-base*.23-.12*grit;
            float level=fract(a.uv.y*max(1.,float((a.style>>4)&15u)));
            float seam=smoothstep(.91,.968,level);
            if(family==1u){
                col*=1.-.26*seam-.12*smoothstep(.84,1.,a.uv.y);
                if(kind<=1u){
                    float gates=smoothstep(.18,.73,shade);
                    float door=1.-smoothstep(.64,.83,abs((a.uv.x-.36-.24*shade)*a.measure.x));
                    col*=1.-door*gates*(1.-smoothstep(.29,.41,a.uv.y))*.67*fadeDetail;
                }
                float reveal=1.-smoothstep(.016,.044,min(a.uv.x,1.-a.uv.x));
                col+=reveal*.075;
            }else if(family==3u || family==5u){
                float beams=1.-smoothstep(.017,.058,abs(fract(cell.x+.26)-.5));
                col=mix(col,float3(.152,.077,.046),.44*max(beams,seam));
                col*=1.-.31*smoothstep(.72,.93,a.uv.y);
                float screen=1.-smoothstep(.26,.41,abs(fract(cell.x*.73+.17)-.5));
                float panel=smoothstep(.16,.27,level)*(1.-smoothstep(.66,.79,level));
                col*=1.-.54*fadeDetail*screen*panel;
                col+=float3(.08,.06,.04)*fadeDetail*panel*step(.78,fract(cell.x*3.65));
                col+=.089*(1.-smoothstep(.02,.105,abs(level-.23)));
            }else if(family==2u || family==4u){
                col*=1.-.15*smoothstep(.89,.98,a.uv.y);
                col=mix(col,col*float3(.87,.73,.57),.49*grit+.21*base);
                float band=1.-smoothstep(.028,.082,abs(a.uv.y-.89));
                if(kind==7){
                    float2 panel=float2(fract(2.*a.uv.x),fract(3.*a.uv.y));
                    float reveal=(1.-smoothstep(.22,.32,abs(panel.x-.5)))*smoothstep(.21,.36,panel.y)*(1.-smoothstep(.68,.87,panel.y));
                    col*=1.-.33*reveal;
                    col=mix(col,float3(.08,.235,.222),.92*band);
                }
            }
        }else if(a.face==1){
            if(kind==10 || kind==3){
                col*=.73+.29*a.uv.y;
                col+=.114*smoothstep(.88,.97,a.uv.y);
            }
            col*=.89+.21*smoothstep(.05,.81,a.uv.y)+.20*weathering;
        }else if(a.face==2){
            float slope=abs(a.uv.x-.5);
            float loft=(1.-smoothstep(.074,.13,slope))*smoothstep(.08,.22,a.uv.y)*(1.-smoothstep(.55,.66,a.uv.y));
            if(fabric>=1 && fabric<=4){
                // The attic triangle used to inherit unrelated lot paint.
                // Match the selected elevation, including its brick colour.
                const float3 brick=float3(a.tint.rgb);
                float slopeEdge=1.-smoothstep(.011,.062,abs(.5*(1.-a.uv.y)-slope));
                col=brick*(.98+.20*grain.y-.65*loft-.24*slopeEdge);
                col+=float3(.147,.114,.086)*(1.-smoothstep(.02,.084,abs(a.uv.y-.09)));
            }else if(fabric==13 || fabric==20 || fabric==11 || fabric==22 || fabric==21){
                float rake=1.-smoothstep(.01,.09,abs((1.-a.uv.y)*.5-slope));
                float screen=smoothstep(.19,.32,a.uv.y)*(1.-smoothstep(.58,.74,a.uv.y))*
                    (1.-smoothstep(.066,.145,slope));
                col=float3(.342,.224,.133)*(.92+.29*grain.x-.62*screen-.42*rake);
            }else if(fabric==15 || fabric==16){
                float rake=1.-smoothstep(.017,.068,abs((1.-a.uv.y)*.5-slope));
                col=float3(.822,.792,.702)*(.89+.14*shade+.17*grain.y-.58*rake);
            }else col*=.91-.61*loft;
        }
    }
    bool pitched=a.face==1 && (kind<=3 || kind==10);
    bool masonry=a.face==0 && ((kind==12 && (a.measure.y>1.95 || (family==7u && a.measure.x>6.))) ||
                  (landmark && (kind==7 || kind==15 || kind==14)));
    if(fabric==21u && pitched){
        // Planks or earth on small timber buildings, no tile grid.
        float wash=saturate(grain.x+.51*grain.z+.42);
        col*=.76+.31*wash+.16*a.uv.y;
    }
    if(family!=0u && (pitched || masonry) && fabric!=21u){
        uint swatch=pitched?((kind==3 || kind==10)?1u:family==1?2u:0u)
                            :kind==7 && a.measure.y>22.?4u:3u;
        if(pitched && (fabric==13 || fabric==20 || fabric==22))swatch=5u;
        constexpr uint match[6]={0u,4u,1u,7u,10u,5u};
        half4 sample=skins.sample(homeTile,offset+pos/6.4,match[swatch]);
        float relief=float(sample.r)*1.6;
        float warmth=float(sample.g)-.5;
        col*=mix(1.,relief,pitched?.97:.73)*(1.+float3(.24,.029,-.22)*warmth);
        // Reconstruct a tangent frame from the eave direction. Slopes
        // average to neutral with distance in the hardware mip chain.
        if(masonry && kind==12 && role==4){
            // Mineral blooms in the joints, with darker run-off below
            // parapets. Keep these marks on the stone even in oblique sun.
            float stain=smoothstep(.11,.41,grain.x+.42*grain.z);
            col*=mix(float3(1.03,1.02,1.),float3(.76,.775,.73),stain);
            col+=float3(.068,.051,.031)*smoothstep(.23,.54,grain.y+.6*warmth);
        }
        float3 axis=float3(-n.z,0.,n.x);
        axis*=rsqrt(max(.001,dot(axis,axis)));
        float2 slopes=float2(sample.ba)-.5;
        n=normalize(n+(slopes.x*axis+slopes.y*cross(n,axis))*(pitched?.64:.39));
        if(pitched){
            if(kind==3 || kind==10 || fabric==15)
                col*=1.09+.19*smoothstep(.76,.99,a.uv.y);
            // Filter the roof edge in metres, including broad thatch
            // courses and the tighter stone coping of the tiled roofs.
            float foot=a.uv.y*a.measure.y;
            // Broad, coherent repair patches survive the distance where
            // individual tile lips are no longer resolvable.
            float batch=float((a.seed>>12)&63u)/63.;
            float exposed=smoothstep(.07,.47,grain.x+.29*grain.y+.28*warmth);
            float cold=kind==3u||kind==10u||fabric==15u||fabric==16u||fabric==17u?1.:.0;
            float3 clay=mix(float3(.98,.837,.753),float3(1.09,1.16,1.12),batch);
            float3 slate=mix(float3(.82,.884,.958),float3(1.19,1.128,1.06),batch);
            col*=mix(clay,slate,cold);
            col*=1.-float3(.221,.132,.071)*exposed;
            if(fabric==13u||fabric==20u){
                float dry=smoothstep(-.08,.32,grain.y+.62*grain.x);
                col*=mix(float3(.89,.811,.72),float3(1.18,1.12,.97),dry);
            }
            float edgeWidth=clamp(fwidth(foot),.03,1.);
            float capLine=1.-smoothstep(.055,.155+.5*edgeWidth,abs(foot-.12));
            col*=1.-.24*capLine*(1.-smoothstep(.12,.81,edgeWidth));
            if(fabric==13 || fabric==20 || fabric==22){
                float course=foot*1.54+.38*grain.z+.11*grain.y;
                float seam=1.-smoothstep(.02,.18+.33*edgeWidth,abs(fract(course)-.5));
                float exposure=1.-smoothstep(.13,.49,edgeWidth);
                col*=float3(1.10,1.06,.97)*(1.-.29*exposure*seam);
                col*=.83+.27*shade+.22*grain.x;
            }
            float hip=smoothstep(.91,.986,a.uv.y);
            float deposit=smoothstep(.09,.58,grain.z+.44*grain.x-.47*warmth);
            col*=1.-float3(.21,.135,.095)*deposit*(1.-.53*hip);
            col*=.96+.083*shade;
            float rain=smoothstep(.037,.37,grain.y+.31*grain.x-.51*warmth);
            col*=1.-float3(.142,.09,.073)*rain*(1.-.67*hip);
            col+=float3(.048,.037,.025)*hip*(1.-rain);
            col*=.82+.21*smoothstep(.01,.22,a.uv.y)+.18*hip;
        }
    }
    if(kind==12 && a.face==0 && a.measure.x>2.8){
        // Irregular tide-line on canal walls and old battery plinths.
        float height=a.height+.38*grain.y+.25*grain.x;
        float soak=1.-smoothstep(.18,1.92,height);
        col*=1.-soak*float3(.49,.38,.31);
        col+=float3(.079,.073,.061)*(1.-smoothstep(.02,.32,abs(height-1.51)));
        col*=.93+.14*grain.z+.074*shade;
    }
    if(kind==6 && a.face==1 && a.measure.x>5. && family==6){
        // Soft lead seams. Keep the vertical seams out of the polar cap.
        float line=a.uv.x*24.;
        float aa=clamp(fwidth(line),.025,.6);
        float rib=(1.-smoothstep(.045,.09+aa*.5,abs(fract(line+.5)-.5)))*
                  (1.-smoothstep(.25,.57,aa))*(1.-smoothstep(.78,.98,a.uv.y));
        col*=.91+.14*a.uv.y-.13*rib+.18*grain.x;
        col*=.77+.23*smoothstep(.02,.15,a.uv.y);
    }
    if(a.face==0 && (kind==7u || kind==9u || kind==12u || kind==14u || kind==15u)){
        // Mineral creep and the softened salt line follow the quay through
        // walls, tower drums and arcade bases. No extra texture requests.
        float wet=1.-smoothstep(.27,3.93,a.height+.47*grain.x+.61*grain.z);
        float wash=smoothstep(.09,.47,grain.y+.39*grain.z+.28*grain.x);
        col*=1.-float3(.25,.173,.095)*wet*(.47+.74*wash);
        float cap=1.-smoothstep(.03,.49,(1.-a.uv.y)*a.measure.y);
        col*=1.-.28*cap*(.55+.45*wash);
        if(a.measure.y>3. && kind!=14u){
            float side=abs(a.uv.x-.5)*2.;
            col*=1.-.18*smoothstep(.91,1.,side);
        }
    }
    float sun=saturate(dot(n,sunDir(p)));
    float fill=.465+.13*n.y+.075*n.x;sun*=1.-.93*occlusion;fill*=1.-.31*occlusion;
    float court=float(a.tint.w);
    fill*=1.-.46*court;
    sun*=1.-.18*court;
    if(a.face==1 && n.y<0.)col*=.33;
    float3 lit=col*(float3(.82,.925,1.)*fill+sunlightColor(p)*(.08+.81*sun)*(1.-p.overcast));
    lit+=col*thrownBack(n,sunDir(p),p)*((1.-.35*occlusion)*(1.-.46*court));
    lit+=quayShine*float3(.62,.74,.86)*(.35+.65*sunlightColor(p)*(1.-p.overcast)*(1.-.8*occlusion));
    // After dark doors stand open and lanterns hang along the street. They warm
    // the foot of the walls and the lip of the quay in uneven pools.
    float3 warm=glow*float3(1.30,.76,.27);
    float dark=1.-p.skyTime.y;
    if(dark>.02 && a.face==0 && range<520. && !landmark && kind!=14u && (kind==4u || (facade && a.measure.y>2.4))){
        float up=kind==4u?a.measure.y-pos.y:pos.y;
        if(up<6.){
            float2 cell=float2(floor(pos.x/8.5),fract(pos.x/8.5)-.5);
            float h=hash(uint3(uint(int(cell.x)+64),a.seed,kind==4u?29u:91u));
            float2 off=float2((cell.y+.4*(h-.5))*8.5,kind==4u?1.6*up:up-1.7);
            warm+=dark*step(kind==4u?.45:.52,h)*exp(-.24*dot(off,off))*(.35+.65*h)*(.05+.62*col)*float3(.92,.52,.21);
        }
    }
    half4 shaded=half4(half3(coastAir(sceneLight(lit,p)+warm,
        range*(1.-.078*smoothstep(235.,525.,range)*smoothstep(4.,24.,a.height)*(landmark?1.:.55)),a.height,a.position.xy,p,sky)),1.h);
    return shaded;
}
vertex Roof blockMirrorV(uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],
    device const Parcel* data [[buffer(1)]],constant uint& index [[buffer(3)]]){
    Roof a=massVertex(v,id,p,data,index);
    float3 mirror=a.eye;mirror.y=-mirror.y-2.*p.eye;
    a.position=projectHull(mirror,p);
    return a;
}
fragment half4 blockMirrorF(Roof a [[stage_in]],constant Params& p [[buffer(0)]]){
    if(a.height<-.1)discard_fragment();
    float sun=saturate(dot(float3(a.n),sunDir(p)));
    float3 tint=float3(a.tint.rgb)*(.25+.65*(1.-p.overcast)*sun);
    tint*=1.-.25*float(a.tint.w);
    if(a.face==0 && (a.style>>8)==0){
        float2 pane=abs(fract(a.uv*float2(round(a.measure.x*.48),((a.style>>4)&15u)+.58))-.5);
        tint*=.91-.48*(1.-smoothstep(.15,.29,max(pane.x,pane.y)));
    }
    // The same lamps for the water. Red without blue marks them as light that
    // must not be dimmed with the scene; see waterfrontReflection.
    float dark=1.-p.skyTime.y;
    if(dark>.02 && a.face==0 && a.measure.y>1.9){
        float2 cell=floor(float2(a.uv.x*a.measure.x/3.4,a.uv.y*a.measure.y/3.2));
        float h=hash(uint3(uint2(cell)+7u,a.seed));
        tint=mix(tint,float3(1.,.5,.12),dark*step(cell.y<1.?.80:.86,h));
    }
    return half4(half3(tint),1.h);
}
// 炮台望楼上的旗：一根杆，一幅顺风抖的布。at.xyz 旗杆脚（船的单位），at.w 升到几成；way.xy 风吹去的方向，way.z 钟，way.w 花色
struct FlagS {float4 screen [[position]];float3 ray,normal;float2 uv;float kind [[flat]];};
vertex FlagS batteryFlagV(uint id [[vertex_id]],uint part [[instance_id]],constant Params& p [[buffer(0)]],constant float4* g [[buffer(1)]]){
 const float s=p.scale,tall=15.5;const uint c=id%6,k=id/6;const float2 q=float2(c==1||c==2||c==4?1.:0.,c>1&&c!=3?1.:0.);const float2 way=normalize(g[1].xy+1e-4),eye=normalize(p.focus+g[0].xz*s);
 float3 P=g[0].xyz,N;FlagS o;
 if(part==0){P.xz+=float2(eye.y,-eye.x)*(q.x-.5)*.42;P.y+=tall*(k?0.:q.y);N=float3(-eye.x,.2,-eye.y);o.uv=q;}
 else{
   const float u=(k+q.x)/24.,L=11.8,amp=.28+1.15*u,a=u*8.4-g[1].z*6.2,b=u*15.1-g[1].z*9.7+q.y*1.3;const float side=u*(amp*sin(a)+.24*sin(b)),bend=u*(amp*8.4*cos(a)+.24*15.1*cos(b))/L,drop=.10*u*u*L*(1.+.4*sin(a*.5));
   P.xz+=way*u*L*(1.-.06*amp)+float2(-way.y,way.x)*side;P.y+=g[0].w*(tall-7.4)+.3+6.9*(1.-q.y)-drop;N=normalize(float3(-way.y,0.,way.x)-float3(way.x,0.,way.y)*bend);o.uv=float2(u,q.y);
 }
 const float3 w=float3(p.focus.x+P.x*s,P.y*s-p.eye,p.focus.y+P.z*s);o.screen=projectHull(w,p);o.ray=w;o.normal=N;o.kind=part;return o;
}
// 威尼斯的旗：深红底，金边，中间一头金色飞狮按着书，外头分成五条尾
float flagLimb(float2 p,float2 a,float2 b,float r,float s){const float2 d=b-a;return length(p-a-d*saturate(dot(p-a,d)/dot(d,d)))-mix(r,s,saturate(dot(p-a,d)/dot(d,d)));}
float3 marcoFlag(float2 q,float aa){
 if(q.x>.66){const float t=fract(q.y*5.);if(abs(t-.5)>.5-.42*smoothstep(.66,1.,q.x)-.02)discard_fragment();}
 const float2 c=(q-float2(.34,.52))*float2(1.71,-1.)*2.35;float d=flagLimb(c,float2(-.42,.02),float2(.22,.06),.15,.17);
 d=min(d,flagLimb(c,float2(.30,.18),float2(.40,.34),.20,.16));d=min(d,flagLimb(c,float2(.42,.26),float2(.60,.24),.09,.05));
 d=min(d,flagLimb(c,float2(-.42,-.02),float2(-.52,-.46),.09,.05));d=min(d,flagLimb(c,float2(-.28,-.02),float2(-.26,-.46),.08,.05));d=min(d,flagLimb(c,float2(.12,-.02),float2(.12,-.46),.08,.05));d=min(d,flagLimb(c,float2(.24,0.),float2(.50,-.16),.08,.05));
 for(int i=0;i<4;i++)d=min(d,flagLimb(c,float2(.10,.12),float2(-.06-.20*i,.78-.13*i),.09,.035));
 d=min(d,flagLimb(c,float2(-.52,.06),float2(-.78,.34),.045,.05));const float2 b=abs(c-float2(.60,-.18))-float2(.10,.13);d=min(d,max(b.x,b.y));
 const float edge=min(min(q.y,1.-q.y),q.x*1.71),gold=max(1.-smoothstep(-2.4*aa,2.4*aa,d),max((1.-smoothstep(.055-aa,.055+aa,edge)),1.-smoothstep(.012-aa,.012+aa,abs(q.x-.66)*1.71)));
 return mix(float3(.245,.022,.028),float3(.50,.335,.085),gold);
}
// 各港的旗，约 1700 年。编号和 batteries.py 里 SITES 前那一行对应。q：x 从旗杆往外，y 从上往下
inline float flagBar(float x,float half_,float aa){return 1.-smoothstep(half_-aa,half_+aa,abs(x));}
float3 portFlag(int k,float2 q,float aa){
 const float3 red=float3(.27,.026,.032),blue=float3(.045,.075,.19),white=float3(.56,.54,.49),gold=float3(.50,.335,.085),green=float3(.05,.15,.075),black=float3(.03);
 const float2 c=(q-.5)*float2(1.71,1.);                          // 正中为原点，旗高为 1
 if(k==4)return marcoFlag(q,aa);
 if(k==0){                                                       // 英国联合旗（1606 年式，没有爱尔兰的红斜十字）
   const float slope=1./1.71,d=min(abs(c.y-c.x*slope),abs(c.y+c.x*slope))*cos(atan(slope));float3 f=mix(blue,white,1.-smoothstep(.07-aa,.07+aa,d));
   const float cross_=min(abs(c.x),abs(c.y));f=mix(f,white,1.-smoothstep(.15-aa,.15+aa,cross_));return mix(f,red,1.-smoothstep(.10-aa,.10+aa,cross_));
 }
 if(k==1){                                                       // 法国王室：白底撒金百合
   const float2 g=c/float2(.30,.25)+float2(0.,0.),cell=floor(g),o=(fract(g+float2(fmod(abs(cell.y),2.)*.5,0.))-.5)*float2(.30,.25);
   const float2 m=float2(abs(o.x),o.y);float d=flagLimb(o,float2(0,-.085),float2(0,.02),.006,.026);d=min(d,flagLimb(m,float2(.012,.015),float2(.046,-.030),.013,.015));d=min(d,flagLimb(m,float2(.046,-.030),float2(.060,.002),.014,.007));d=min(d,flagLimb(m,float2(0,.024),float2(.036,.024),.009,.009));d=min(d,flagLimb(m,float2(.004,.03),float2(.020,.070),.012,.006));
   return mix(white,gold,1.-smoothstep(-aa,aa,d));
 }
 if(k==2){                                                       // 西班牙：白底红色勃艮第节枝十字
   const float r2=.707;const float2 e=float2(c.x+c.y,c.x-c.y)*r2;const float reach=.66;float d=1.;
   for(int i=0;i<2;i++){const float a=i?e.x:e.y,b=i?e.y:e.x;const float knot=abs(fract(b*4.6+.25)-.5);d=min(d,max(abs(a)-.036-.035*smoothstep(.16,.02,knot),abs(b)-reach));}
   return mix(white,red,1.-smoothstep(-aa,aa,d));
 }
 if(k==3){                                                       // 葡萄牙：白底王徽
   const float2 o=c-float2(0,.03);const float shield=max(abs(o.x)-.20,max(-o.y-.24,length(float2(o.x,max(0.f,o.y-.04)))-.20)),inner=max(abs(o.x)-.125,max(-o.y-.165,length(float2(o.x,max(0.f,o.y-.02)))-.125));
   float3 f=mix(white,red,1.-smoothstep(-aa,aa,shield));f=mix(f,white,1.-smoothstep(-aa,aa,inner));
   const float dots=min(min(length(o-float2(0,-.02)),length(o-float2(0,-.12))),min(length(o-float2(0,.08)),length(float2(abs(o.x),o.y+.02)-float2(.085,0))));f=mix(f,blue,1.-smoothstep(.030-aa,.030+aa,dots));
   const float crown=max(abs(o.x)-.17,abs(o.y+.31)-.055-.03*cos(o.x*52.));return mix(f,gold,1.-smoothstep(-aa,aa,crown));
 }
 if(k==5){const float t=smoothstep(.333-aa,.333+aa,q.y),b=smoothstep(.667-aa,.667+aa,q.y);return mix(mix(red,white,t),blue,b);}   // 荷兰三色
 if(k==6||k==7||k==9){                                           // 丹麦（挪威）、瑞典、热那亚的十字
   const float3 field=k==6?red:k==7?float3(.05,.115,.25):white,ink=k==6?white:k==7?gold:red;const float at=k==9?0.:-.27;return mix(field,ink,max(flagBar(c.x-at,.075,aa),flagBar(c.y,.075,aa)));
 }
 if(k==8)return mix(white,red,smoothstep(.5-aa,.5+aa,q.y));       // 汉萨：上白下红
 if(k==10||k==11){                                               // 奥斯曼：红底白新月；北非：绿底白新月。1613 年的海军旗实物两种都有
   const float moon=max(length(c-float2(-.10,0.))-.235,.195-length(c-float2(-.02,0.)));float3 f=k==11?green*1.25:red;
   f=mix(f,white,1.-smoothstep(-aa,aa,moon));return f;
 }
 if(k==12||k==18)return k==12?red:white;                         // 阿曼：一说 1696 年起用纯红；琉球：没查到，素白
 if(k==13||k==14){                                               // 清绿营：绿底红边；朝鲜令旗：青底红边
   const float edge=min(min(q.y,1.-q.y),min(q.x,1.-q.x)*1.71)+.035*sin(q.x*38.)*sin(q.y*31.+1.);const float3 field=k==13?float3(.055,.155,.085):float3(.05,.095,.19);
   const float ring=abs(length(c)-.20)-.028;float3 f=mix(field,k==13?gold:white,1.-smoothstep(-aa,aa,ring));return mix(f,k==13?red:float3(.36,.06,.04),1.-smoothstep(.10-aa,.10+aa,edge));
 }
 if(k==15){                                                      // 日本：白地，一圈里三个黑点的家纹
   const float r=length(c);float d=min(abs(r-.27)-.022,1.f);for(int i=0;i<3;i++){const float a=i*2.0944-1.5708;d=min(d,length(c-.125*float2(cos(a),sin(a)))-.088);}return mix(white,black,1.-smoothstep(-aa,aa,d));
 }
 if(k==16){const float t=1.-q.x,edge=abs(q.y-.5)-.5*t;return mix(gold*1.05,red,smoothstep(-.09-aa,-.09+aa,edge));}   // 南洋、印度的三角旗：黄心红边
 // 拉古札：白底，正中圣布拉斯红袍立像
 float d=flagLimb(c,float2(0,-.10),float2(0,.26),.055,.115);d=min(d,length(c-float2(0,-.22))-.06);d=min(d,flagLimb(c,float2(0,-.04),float2(.15,-.02),.035,.03));d=min(d,max(abs(c.x-.16)-.012,abs(c.y-.02)-.27));return mix(white,red,1.-smoothstep(-aa,aa,d));
}
fragment half4 batteryFlagF(FlagS in [[stage_in]],constant Params& p [[buffer(0)]],constant float4* g [[buffer(1)]],texture2d<half> light [[texture(0)]]){
 const float3 V=normalize(-in.ray),L=sunDir(p);float3 N=normalize(in.normal);if(dot(N,V)<0.)N=-N;float3 dye=float3(.20,.13,.08);const float aa=max(fwidth(in.uv.y),.004);
 if(in.kind>.5){
   if(int(g[1].w)==16&&abs(in.uv.y-.5)>.5*(1.-in.uv.x)+.01)discard_fragment();
   dye=portFlag(int(g[1].w),in.uv,aa);dye*=.93+.07*sin(in.uv.x*420.)*sin(in.uv.y*250.);
 }
 Lighting E=incidentAt(light,in.ray,p);const float face=saturate(dot(N,L)),through=in.kind>.5?.45*saturate(-dot(N,L)):0.;
 const float3 sky=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient),solar=sunlightColor(p)*float3(1.188,1.105,1.047);
 float3 col=dye*(sky*(.62+.30*N.y)+solar*E.sun*(face+through)*1.05);col=sceneLight(col,p);
 return half4(half3(shoulder(mix(col,shipVeil45(V,L,p),shipHaze45(length(in.ray.xz),8.*p.scale,p.overcast,p)))),1.h);
}
#include "terrace.metal.inc"
#include "../../../play/homeport/home.metal.inc"
#include "../../../play/landmark/mark.metal.inc"
#include "buoy.metal.inc"
#include "loft.metal.inc"
#include "tug.metal.inc"
