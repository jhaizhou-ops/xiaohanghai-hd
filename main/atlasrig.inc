// All passes consume the same stations as the Python loft. W channels are
// mast station, deck height, mast rake and cut respectively.
inline bool isGalleon(uint h){return h==0u||h==5u;}
inline uint sailSlot(uint h){return h>=18u?h-18u:h==5u?17u:!h?18u:h<5u?17u+max(h,2u):16u+h;}      // 表里先是 18 号以后的，再是 5、0，再是老船
inline bool fittedRig(uint h){return isGalleon(h)||h==29u||h==30u;}
struct AtlasPanel {float4 a,b,c,d;};
#include "model/atlas_spars.inc"
#include "model/flag_rise.inc"
#if defined(DUEL_DAMAGE)
#include "cloth55.h"
#endif
float3 atlasSwing(float3 point,AtlasPanel t,float theta){
 float2 pivot=float2(t.a.w+(point.y-t.b.w)*t.c.w,0.);
 point.xz=pivot+swing(point.xz-pivot,theta);
 return point;
}
float3 atlasRig(float3 P,thread float2& uv,uint joint,thread uint& m,
                thread half3& pleat,constant Params& p){
 if(joint==8){
    if(p.hull==30 && m==7 && P.x< -20.){
       float3 truck=P+float3(4.88*uv.x,2.46*uv.y,0.);
       float phase=p.t*8.8-uv.x*9.+1.8*uv.y;
       float3 fly=flyClear(truck,uv,4.88,2.46,.84,.16,float2(sin(phase),cos(phase)),p,false);
       fly.xz+=.174*normalize(p.flow.xy+float2(1.e-7,0));
       // In following wind the cloth folds alongside the staff.
       fly.x=min(fly.x,-19.76+.11*uv.x);
       return fly;
    }
    bool single=p.hull==21||p.hull==24;
    bool mid=m==8&&P.x+3.12*uv.x>-7.6;
    float span=single?4.14:mid?3.88:3.12;
    float h=single?1.66:mid?1.45:1.21;
    if(fittedRig(p.hull)){
       span=m==7?4.95:mid?6.54:4.15;
       h=m==7?1.78:mid?2.30:1.61;
    }
    float3 top=P+float3(span*uv.x,h*uv.y,0.);
    float phase=11.1*p.t-8.8*uv.x+1.65*uv.y+1.3*P.x;
    float2 cut=float2(uv.x,.5+(uv.y-.5)*(1.-.28*uv.x));
    // The hoist is a pair of rotating collars on the raked staff.
    float rake=atlasCuts[sailSlot(p.hull)][m==7?0:mid||p.hull==18||p.hull==25?1:2][0].c.w;
    top.x-=rake*h*uv.y;
    float3 flag=flyClear(top,cut,span,h,1.10,p.hull==21?0.:.19,float2(sin(phase),cos(phase)),p,single||mid||(m==7&&(p.hull==18||p.hull==25)));      // 10、24 号两根桅，高的是前面那根
    flag.xz+=.118*normalize(p.flow.xy+float2(1.e-7,0));
    return flag;
 }
 bool sheet=joint>=4;
 int j=int(joint)-(sheet?4:1),k=liftOf(uv.y);
 uv.y-=k*8.;
 AtlasPanel panel=atlasCuts[sailSlot(p.hull)][j][k];
 if(k==6&&j==0){const float s=float(p.sails34>>23)*.02;P.x+=sheet?s*(1.-uv.x):s;panel.a.x+=s;panel.a.w+=s;panel.b.x+=s;panel.c.x+=s;panel.d.x+=s;}      // 装了船首像，船首帆让到像前头（accounts.inc）
 bool main=k==0||k==4;
 bool square=panel.d.w==0.,lateen=panel.d.w==1.,gaff=panel.d.w==2.,jib=panel.d.w==3.;
 if(p.hull==26 && j==0 && k!=6 && ((p.liftStock>.5)!=(k>=4))){
    m=3;return float3(panel.a.w,panel.b.w+.45,0.);
 }
 float set=saturate((main?p.reef.x-.026:p.reef.y-.023)/(main?.974:.977));
 float theta=square?clamp(p.brace[j],-.82f,.82f):-clamp(p.brace[j],-1.04f,1.04f);
 if(fittedRig(p.hull))theta=clamp(theta,square?-.57f:-.72f,square?.57f:.72f);
 if(isGalleon(p.hull)&&square)theta=clamp(theta,-.48f,.48f);
 if(k==6)theta=clamp(theta,-.31f,.31f);
 if(k==4&&!square)theta=clamp(theta,-.26f,.26f);
 const bool astride=k==1&&(p.sails34>>(j<2?14+j:19)&1);                           // 底下是顺着船的帆，上帆自己找风：顺风和贴风都横着，侧风转得最多
 if(astride)theta=.78*sin(3.*clamp(p.brace[j],-1.04f,1.04f));
 theta+=square?p.fend107[j]:-p.fend107[j];
 float load=astride?.8*abs(p.pressure[j]):p.pressure[j],gust=saturate(p.flow.z*1.45),time=p.t/.82;
 float u=uv.x,v=uv.y;
 bool cloth=m==5||m==14;
 bool roll=v<0.;
 if(sheet){int pin=int(v);u=float(pin&1);v=pin>=2?1.:0.;}
 if(roll)v=gaff?1.:0.;
 if(!sheet&&!cloth){
    if(gaff&&v<.5){
       float3 hoist=mix(panel.a.xyz,panel.b.xyz,u);
       float3 tack=mix(panel.c.xyz,panel.d.xyz,u);
       P+=((tack+float3(0,.89,0))-hoist)*(1.-set);
    }
    if(jib)return P;
    return atlasSwing(P,panel,theta);
 }
 float3 yard=mix(panel.a.xyz,panel.b.xyz,u);
 float3 foot=mix(panel.c.xyz,panel.d.xyz,u);
 float3 rest=mix(yard,foot,v);
 float3 pole=gaff?foot:yard;
 float3 freeEnd=gaff?yard:foot;
 float3 run=freeEnd-pole;
 float drop=length(run);
 float3 direction=run/max(.001f,drop);
 float3 face=square?float3(1,0,0):float3(0,0,1);
 float feed=gaff?1.-v:v;
 float arc=roll?-1.-uv.y:0.;
 TakeUp coil=takeUp(u,1.-set,drop,arc,direction,face);
 float3 pos=mix(pole,freeEnd,feed*set)+coil.offset*(1.-smoothstep(.0,.36,feed));
 if(gaff){
    pos.y+=.89*feed*(1.-set);
    if(!main){
       AtlasPanel course=atlasCuts[sailSlot(p.hull)][j][k-1];
       float3 from=mix(course.a.xyz,course.b.xyz,u);
       float3 to=mix(course.c.xyz,course.d.xyz,u);
       pos+=(to-from+float3(0,.89,0))*(1.-saturate((p.reef.x-.026)/.974));
    }
 }
 float rib=sin(3.14159265*u),arch=sin(3.14159265*v);
 float t=3.83*time-4.8*u+4.2*v+j*1.73;
 float wind=sin(t)+.42*sin(2.13*t+3.66*u);
 float flutter=sin(7.93*time-11.87*v+6.9*u+j);
 float slack=1.-abs(load);
 float ripple=(.035+.076*slack)*sin(31.42*u+2.*v+1.6*wind);
 float flap=gust*smoothstep(.58,1.,u)*(.076+.193*slack)*flutter;
 float swell=load*(.35+.65*max(0.f,rib))*(2.36+.24*wind+.17*p.rudder*(u-.5));
 // Peak camber follows the pressure side of the leech. The arch
 // goes to zero at both ends, preserving the hoist and sheet anchors.
 float drive=saturate(abs(load));
 float twist=clamp(.54*theta+.46*p.rudder,-.85f,.85f);
 float bias=(1.-2.*v)*(.25+.12*drive)+.18*twist*(2.*u-1.);
 swell*=1.+bias+.085*drive*rib;
 float power=(main?1.:.68)*set;
 if(k==6)power*=.36;
 if(k==4&&lateen)power*=.39;
 if(fittedRig(p.hull) && square){
    // Cut a rising foot between the two fixed clews. Belly peaks below the yard.
    pos.y+=set*feed*max(0.f,rib)*(main?.88:.53);
    // Hold the bolt rope on the yard and sheet corners. Slight twist
    // and a scalloped foot respond to pressure, with no displacement when stowed.
    float flexD=sin(3.14159265*u)*set*feed;
    pos.y+=flexD*(.18+.23*drive)*(.51+sin(6.283185*u+.15*wind+j));
    pos.x+=arch*flexD*(.17+.12*slack)*sin(18.85*u+1.31*v+.28*wind);
    swell*=1.22-.18*v;
    pos.z+=.22*arch*(u-.5)*set;
 }
 if(fittedRig(p.hull) && jib){
    swell=(j>0?.48:k==3?1.32:.91)*p.flow.w*(.41+.59*rib);
    power=set;
 }
 pos+=face*power*arch*(swell+flap+ripple+.16*wind*gust*slack);
 pos.y+=power*(.34*abs(load)*feed*rib-.19*slack*arch+.042*arch*wind);
#if defined(DUEL_DAMAGE)&&!defined(PLAIN_SEA)
 if(p.battery50.w>0.&&!sheet&&!roll)
    pos=relax55(pos,face,u,v,set,drop,swell,load,j,k==4?0:k,p);
#endif
#if defined(DUEL_DAMAGE)&&!defined(PLAIN_SEA)
 // Cloth between laced corners loses camber and hangs from the yard.
 // Sag tapers to zero at each tie, including the foot's two clews.
 if(p.damage51.w>0.&&!sheet&&!roll){
    float depth=p.damage51.x-panel.a.w*sin(p.damage51.z);
    float gravity=smoothstep(.12,2.65,p.damage51.w);
    float soaked=smoothstep(.2,5.8,depth);
    float sag=power*gravity*max(0.f,rib)*max(.0f,arch+.38*feed);
    pos.y-=sag*min(drop*.136,1.24)*(.58+.56*soaked);
    pos+=face*(sag*.11*sin(23.*u+3.4*v+j));
 }
#endif
 if(!sheet&&!roll)pos+=P-rest;
 // The rake of each mast is used at the height of the actual vertex.
 // This keeps backed canvas clear of the spar on either tack.
 float pivot=panel.a.w+(pos.y-panel.b.w)*panel.c.w;
 if(fittedRig(p.hull) && square){
    // Backwind flattens the centre of the cloth against the stays.
    pos.x=max(pos.x,pivot+.71-.016*pos.z*pos.z);
 }
 if(square)pos.x=max(pos.x,pivot+.49-.24*pos.z*pos.z);
 if(lateen)pos.z=max(pos.z,.48-.21*(pos.x-pivot)*(pos.x-pivot));
 if(jib){
    // Stay remains fixed. Only the clew sheets to leeward.
    if(fittedRig(p.hull))pos.z+=set*v*p.flow.w*(j>0?.73:k==3?2.55:1.48);
    else pos.z-=set*v*theta*(1.-u)*3.8;
 }else{
    pos=atlasSwing(pos,panel,theta);
    if(fittedRig(p.hull) && square){
       float span=abs(pos.z);
       float shield=1.-smoothstep(2.3,4.75,span);
       pos.x=max(pos.x,pivot+.53-.31*span-(1.-shield)*1.54);
    }
 }
 if(sheet){
    float fall=.126*sin(3.14159265*uv.x)*(1.14-abs(load));
    return P+(pos-rest)*(1.-uv.x)-float3(0,fall,0);
 }
 float dye=roll?coil.feed:1.-set+feed*set;
 uv.y=gaff?1.-dye:dye;
 pleat=half3(float3(fittedRig(p.hull) && !square && !roll?u+2.:u,roll?arc:-feed-.01,coil.radial));
 m=m==14?3u:main?68u+128u*uint(j):6u;
 return pos;
}
