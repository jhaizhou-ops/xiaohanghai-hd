// What a batch is made of, told to the compiler: 1, timber that never leaves
// the hull; 2, crew; 0, anything. Nine vertices in ten are plain timber, and
// their program then carries no sail, rope or gun.
constant uint kin108 [[function_constant(108)]];
// Lateen yards, boltrope hems, clews and sheets share this mapping in all passes.
// The upper nibble is the moving assembly. Only 1..3 are canvas assemblies.
#include "model/lateen.inc"
#include "model/latina.inc"
#include "model/redonda.inc"
#include "model/nao.inc"
#include "model/light.inc"
#include "model/carrack.inc"
float lateenPivot(int j,uint hull){return hull==6?ckPivot[j]:hull==5?lgPivot[j]:hull==4?naPivot[j]:hull==3?rdPivot[min(j,1)]:hull==2 ?ltPivot[min(j,1)]:cvPivot[j];}
float lateenSet(int j,constant Params& p){
 bool main=j==(p.hull>=2?0:1);
 return main?p.reef.x:mix(p.reef.y,p.reef.x,p.hull==1&&j==0?.62:.24);
}
#include "galley_rig.inc"
#include "familyrig.inc"
#include "galleass_rig.inc"
#include "seki_rig.inc"
#include "atlasrig.inc"
float3 cvCorner(int j,uint hull,int k){
 if(hull==13)return galleassPins[j][k];
 if(hull==11||hull==12)return familyCorner(hull,j,k);
 if(hull==10)return galleyCorner(k);
 if(hull==6)return k==0?ckLow[j]:k==1?ckPeak[j]:ckClew[j];
 if(hull==5)return k==0?lgLow[j]:k==1?lgPeak[j]:lgClew[j];
 if(hull==4)return k==0?naLow[j]:k==1?naPeak[j]:naClew[j];
 if(hull==3)return k==0?rdLow[j]:k==1?rdPeak[j]:rdClew[j];
 if(hull==2)return k==0?ltLow[j]:k==1?ltPeak[j]:ltClew[j];
 return k==0?cvLow[j]:k==1?cvPeak[j]:cvClew[j];
}
#include "ibero.inc"
#include "batten.inc"
#include "reedrig.inc"
float3 cvTurn(float3 point, int j, constant Params& p){
 float trim=clamp(p.brace[j],-.95f,.95f);
 float angle=trim*(j==1?.80:.72)+p.fend107[j];
 float2 pivot=float2(lateenPivot(j,p.hull),0);
 point.xz=pivot+swing(point.xz-pivot,-angle);
 return point;
}
float3 cvCloth(float3 P, int j, float2 uv, constant Params& p){
 // Luff tied to the yard; all three corners fixed. The apparent wind
 // gives more curvature in the centre, with the most flutter at the leech.
 float u=uv.x,v=uv.y;
 float pressure=p.pressure[j];
 float fill=abs(pressure);
 float t=p.t/.82;
 float twist=.67*pressure+.32*p.rudder;
 float shape=v<=0.||v>=1.?0.:sin(3.14159265f*v);
 // A loaded sail rounds off sooner at the leech and builds depth
 // gradually on the way out of the roll.
 shape*=1.-.16*cos(v*3.14159)*fill;
 float breeze=sin(3.5*t+1.74*j-6.4*u-4.7*v);
 float leech=smoothstep(.60,1.,u);
 float weight=p.hull>=2?(j==0?1.07:.68):j==1?1.:j==0?.79:.59;
 float gust=.25*breeze+.11*sin(7.1*t+11.*v+j*.8);
 float gustScale=saturate(p.flow.z*1.7);
 float belly=(.25+sin(3.14159265f*u))*pressure*(2.20+gust+.39*twist*(u-.5));
 float luff=(1.-fill)*gustScale;
 float flap=(.14*fill+.52*luff)*leech*sin(6.23*t-14.*v+u+j);
 float set=lateenSet(j,p);
 float folds=(1.-set)*sin(uv.y*27.+.54*sin(uv.x*18.))*(.11+.16*uv.y);
 // Creases radiate from the cringles. Slack fabric falls, tight cloth
 // twists along the leech; the corners remain exactly on their sheets.
 float radial=sin(18.*u+6.*v+1.12*sin(7.*u-.8*v));
 float tensionFan=radial*(.032+.097*(1.-fill))*(.4+1.26*v);
 float strain=sin(15.*v+3.*u+.47*sin(4.*t+u*7.));
 float slack=(1.-fill)*(.37+.63*gustScale);
 float sway=shape*(set*weight*(belly+flap+.19*luff*breeze+tensionFan
                      +.11*slack*strain+.36*twist*(u-.5))+folds);
 P.y-=shape*set*(.36*slack+.078*radial*(1.-.66*fill));
 // On the bad tack the mast cuts into the bag of the sail.
 // Retain a band around the spar and allow the free panels to pass it.
 float distance=P.x-lateenPivot(j,p.hull);
 float dx=sqrt(distance*distance+.81)-.9;
 float clearance=.475-dx*(.24+.105*dx);
 float raw=P.z+sway;
 // Blend curvature into the spar contact instead of a knife-edge crease.
 float band=max(.0001f,(.47+.87*fill)*shape*set);
 float arc=saturate(1.-abs(raw-clearance)/band);
 P.z=max(raw,clearance)+.25*band*arc*arc;
 P.y+=set*weight*shape*(.30*fill-.26+.15*twist+.12*breeze*gustScale);
 return P;
}
#if defined(DUEL_DAMAGE)
#include "model/naval34/mastSteps.inc"
inline int sparPiece(constant Params& p,int j){return hullBand52(stepX34[p.hull][j],p.fracture52);}
inline uint mastHeel(uint h,uint j){
    if(h>=18||h==0||h==5)return j;
    float x=stepX34[h][j];
    return x>5?0u:x< -5?2u:1u;
}
inline float heelHeight(constant Params& p,uint j){
    return p.hull>=18||p.hull==5||!p.hull?atlasCuts[sailSlot(p.hull)][j][0].b.w:plankAt(p,stepX34[p.hull][j]).x;
}
float3 fold52(float3 P,uint band,constant Params& p){
    float hinge=heelHeight(p,band)+.12;
    float2 yz=P.yz-float2(hinge,0);
    float a=p.rig51[mastHeel(p.hull,band)],c1=cos(a),s1=sin(a);
    P.yz=float2(hinge,0)+float2(c1*yz.x+s1*yz.y,-s1*yz.x+c1*yz.y);
    return P;
}
#endif
#if defined(DUEL_DAMAGE)
#include "sailDrag.inc"
#include "scar55.inc"
#include "hold55.inc"
#endif
HullV caravelObject(HullPoint h,constant Params& p,device const Pose& q,device const float4* marks TIDE88){
 float3 P=h.pos;
 float2 uv=h.uv;const float2 carved112=h.uv;half3 pleat=0;
 uint joint=kin108==1u?0u:h.shade>>28,m=(h.shade>>24)&15;
#if defined(DUEL_DAMAGE)
 const bool capped=joint==0&&uv.y>-6560.&&uv.y<-6100.;if(capped)uv.y+=7000.;       // 硬帆新船桅尖那点描金：“第几根桅”的记号压在 -7000 底下，先提上来认，认完放回去
 int flag34=joint==8?int(clamp(floor(uv.y/16.),-1.f,3.f)):0;
 if(joint==8)uv.y-=16.*flag34;
 int standing=p.battery50.w>0. && (p.hull>=18||p.hull==5||!p.hull) && joint>=9 && joint<=11?int(joint)-9:-1;
 if(joint==0 && uv.y>=440. && uv.y<900.){
    standing=keyOf(round((uv.y-512.)/128.),2);uv.y-=512.+128.*standing;
 }
 if(standing>=0)joint=0;
 int spar=standing>=0?standing:joint==8?(flag34==3?-1:flag34):
    (joint>=1 && joint<=6)?int((joint-1)%3):-1;
 if(p.hull==4 && spar==2)spar=0;
 if(p.hull==6 && standing<0 && (joint==9||joint==11||(joint==12&&m==3)))spar=2;
#endif
 // 郑和宝船的九根桅：三组帆各带三根。先退回那一组原来的位置，照原样转、收、倒，再放回自己的桅位（model/legend.py、nine.inc）
 // 新船添的第四根桅也走这条路，桅位接在宝船的九根后头（shellPlans 的 kind.w）
 const uint added=shellPlans[shellOf(p)].kind.w;
 const float each=added?1024.:64.;
 int nine=((p.crest.x>>4&3u)==1u||added)&&joint<=8u&&uv.x>(added?600.:40.)&&uv.y>-900.?keyOf((uv.x+8.)/each,15):0;
 if(nine){uv.x-=each*nine;if(added)nine+=int(added)-1;P=nineHome(P,nine);}
#if defined(DUEL_DAMAGE)
 if(capped)uv.y-=7000.;
#endif
 float3 c=float3((h.shade>>16)&255,(h.shade>>8)&255,h.shade&255)/255.;
 if(joint==8)for(uint j=0;j<3;j++)if(p.sails34>>(16+j)&1){                         // 桅接高了挂上帆，旗升到新杆顶
    const float4 up=flagRise[sailSlot(p.hull)][j];if(up.y>0.&&abs(P.x+up.y*uv.x-up.x)<.3)P.xy+=up.zw;
 }
 if(eastBattery(p.hull) && joint==0 && uv.y==-92.){
    // Carry the eye, carved cheek and rope fenders outside the new shell.
    P.z+=sign(P.z)*(p.load>.88f?.387f:p.load>.7f?.189f:0.);
    uv=0.;
 }
 if(rebated(p.hull) && joint==0 && (uv.y==-71. || uv.y==-72. || uv.y==-75. || uv.y==-76.)){
    bool lower=uv.y==-71.||uv.y==-75.;
    if(uv.y< -74. && p.load>.7f)P.y+=p.load>.88f?.092f:.047f;
    if(p.load>.7f){
       float outshift=p.load>.88f?(lower?.345f:.324f):(lower?.179f:.166f);
       if(p.hull!=30u)outshift=p.load>.88f?.328f:.173f;
       if(m==9||m==11||m==12)outshift-=p.load>.88f?.071f:.035f;
       P.z+=sign(P.z)*outshift;
    }
    uv.y=0.;
    if(m==9)uv=float2(73.+round((P.x+14.)*1.77),35.);
 }
 if(rebated(p.hull) && m==11 && joint==0)uv=P.xy;
 if(p.hull!=1u && joint==12 && m!=3){
   uint i=uint(keyOf(uv.x,59));
   float3 mount=p.battery50.w>0.&&endSeat(p.hull,i)?chase34(p.hull,i-sideSeats(p.hull)):gunOrigin(p.hull,i);
   // Rotate from the same rebated-port basis onto either end of the ship.
   bool chase=endSeat(p.hull,i);
   float d=chase?sign(mount.x):sign(mount.z);
   float3 normal=chase?float3(d,0,0):float3(0,0,d);
   float3 across=chase?float3(0,0,-d):float3(1,0,0);
   float travel=p.drydock?0.f:marks[portBase+i].x;
   float4 bed=gunBed(p.hull,i);
   bool openDeck=bed.x>0.;
   if(uv.y==10.||(openDeck&&uv.y==12.)){
     float gauge=(float[]){.84,.91,.77,1.,1.13,1.05}[p.ordnance];
     float lengthFactor=(float[]){.82,.89,.63,1.,1.12,.77}[p.ordnance];
     float3 delta=P-mount;
     float axial=dot(delta,normal);
     float3 axis=normal;
     float kick=0;
     if(p.battery50.w>0. && i<60u){
        float4 lay=float4(p.aimC[i]);
        if(dot(lay.xyz,normal)>.1)axis=openDeck?normalize(lay.xyz):normalize(mix(lay.xyz,normal,smoothstep(.04,.38,travel)));
        if(lay.w>=0.)kick=.71*smoothstep(0.,.12,lay.w)*(1.-smoothstep(.13,.65,lay.w));
     }
     float hand=chase?1.:d;
     float3 right=normalize(cross(float3(0,1,0),axis))*hand;
     float3 up=cross(axis,right)*hand;
     P=mount+gauge*(right*dot(delta,across)+up*delta.y)+axis*(axial*lengthFactor-kick);
     if(openDeck){
       // Short exposed recoil on the runners, never through the helmsman.
       float run=max(kick*(bed.w/.71),bed.z*smoothstep(0.,.53,travel));
       float3 offset=-normal*run-float3(0,bed.y*run,0);
       if(uv.y==12.){
         float3 flat=normalize(float3(axis.x,0,axis.z));
         P=mount+right*dot(delta,across)+float3(0,delta.y,0)+flat*axial;
       }else P+=axis*kick;
       P+=offset;
     }else P-=normal*((p.hull==14u||galley34(p.hull))?1.194f:1.79f)*smoothstep(0.,.53,travel);
   }else if(rebated(p.hull) && uv.y==11.){
     if(rebated(p.hull) && p.load>.7f && (m==9||m==11||m==12))
        P.z-=d*(p.load>.88f?.071f:.035f);
     float3 axis=yard34(p.hull)?pivot34(p.hull,i):p.hull==18?hinge24[i]:p.hull==19?hinge25[i]:p.hull==20?hinge26[i]:p.hull==14?hinge30[i]:p.hull==15?hinge31[i]:p.hull==16?hinge33[i]:p.hull==17?hinge32[i]:p.hull==8?hinge27[i]:p.hull==7?hinge28[i]:p.hull==9?hinge29[i]:p.hull==5?hinge5[i]:!p.hull?hinge6[i]:p.hull==29?hinge14[i]:hinge15[i];
     float extra=0.;
     if(rebated(p.hull) && p.load>.7f){
        float lift=p.load>.88f?.092f:.047f;
        extra=p.load>.88f?.094f:.045f;
        axis.y+=lift;
        if(m==2 && P.y-mount.y>.315f)P.y+=lift;
     }
     float theta=(1.866+extra+.053*sin(float(i)*7.1))*(1.-smoothstep(.55,1.,travel));
     P.yz=axis.yz+swing(P.yz-axis.yz,d*theta);
   }else if(uv.y>.5 && !p.drydock)P=stow(P,mount,travel,uint(uv.y));
   // After rotating, carry the complete leaf, hauling eye and both
   // endpoints of the line outward together. The bore stays aligned.
   if(rebated(p.hull) && !chase && (uv.y==11.||uv.y==0.) && p.load>.7f){
      bool heavy=p.load>.88f,lower=mount.y<2.5;
      float seat=heavy?(lower?.345f:.324f):(lower?.179f:.166f);
      if(uv.y==0. && lower)seat=heavy?.547f:.284f;
      if(p.hull!=30u){
         seat=heavy?.328f:.173f;
         if(uv.y==0. && !wasenGun(p.hull)&&!arabHull(p.hull)&&!yard34(p.hull))seat=(p.hull==9u?lower:p.hull==0u?lower:false)?(heavy?.471f:.253f):.096f;
      }
      P.z+=d*seat;
      if(m==9)uv=float2(130.+float(i),35.);
   }
   if(rebated(p.hull) && m==11)uv=chase?h.pos.zy:h.pos.xy;
   if(rebated(p.hull) && m==10)uv=float2(dot(h.pos-mount,normal),h.pos.y-mount.y);
   m+=16;
 }else if(p.hull<18u&&joint>=4u&&joint<=6u&&uv.y<56.&&(p.sails34>>(16u+joint)&1u)){
   P=float3(0,-40,0);                                           // 这张帆换掉了，吊帆尖的那根绳收起来
 }else if(((isGalleon(p.hull)||p.hull>=18) && ((joint>=1&&joint<=6)||joint==8)) || (joint>=1&&joint<=6&&uv.y>56.)){
   const bool added108=uv.y>56.;if(added108)uv.y-=64.;           // 老船上换得出来的帆，model/sails34.py 接的，uv 多加了 64，最小 62。船首帆的缭绳自己就写到 51，别当成换上的
   if(added108&&joint<=3u&&reedMast(p.hull,joint)){              // 硬帆船：照它自己的主帆裁、照它的布染，见 reedrig.inc
      const ReedCut cut=reedPanel(uv,joint,p);const uint was=m;const float v=uv.y-8.*cut.k,lift=reedShape(P,uv,cut);
      constant ReedCloth& own=reedCloth(p);c=was==5u?own.cloth.rgb:was==14u?own.cloth.rgb*.52:own.cane.rgb;
      P=atlasRig(P,uv,joint,m,pleat,p);P.y+=lift;
      if(was==5u){m=4u;pleat=half3(half(max(0.f,v)*cut.bays),half(-3.+cut.bars),half(float(joint-1u)+cut.bays/32.));}
   }else{
      if(added108&&m==5u&&joint<=3u&&stripedJib(shellOf(p),uv,p.hull,joint))c=float3(-1.,0,0);      // 红白条的船，三角帆也是条纹：顶点太稀，到像素上再画
      P=atlasRig(P,uv,joint,m,pleat,p);
   }
 }else if(p.hull>=14 && (joint==1||joint==4||joint==8)){
   P=sekiRig(P,uv,joint,m,pleat,p);
 }else if(p.hull==13 && joint>=1 && joint<=6){
   P=galleassRig(P,uv,joint,m,pleat,p);
 }else if((p.hull==11||p.hull==12)&&(joint==1||joint==2||joint==4||joint==5)){
   P=familyRig(P,uv,joint,m,pleat,p);
 }else if(p.hull==10 && (joint==1||joint==4)){
   P=galleyRig(P,uv,joint,m,pleat,p);
 }else if(p.hull>=7 && (joint==1 || joint==2 || joint==3)){
   int j=int(joint)-1;
   P=junkSkin(P,uv,j,m,p);
   if(m==5){
      m=4;
      pleat=half3(half(uv.y),half(-1),half(j));
      uv.y/=float(panelCount(p.hull,j));
   }
   else if(m==14)m=3;
 }else if(p.hull>=7 && (joint==4||joint==5||joint==6)){
   P=junkLead(P,uv,int(joint)-4,p);
 }else if(p.hull>=3 && (joint==1 || joint==3 || joint==9 || joint==10)){
   int j=joint>=9?int(joint)-6:int(joint)-1;
   if(m==5||m==14){
      SailPoint panel=squarePanel(P,uv,j,p);
      P=panel.pos;uv=panel.tex;pleat=panel.layer;
      m=m==14?3:(squareUpper(j,p)?6:68);
   }
   P=squareTurn(P,j,p);
 }else if(p.hull>=3 && (joint==4||joint==6||joint==11||joint==12)){
   P=squareLine(P,uv,joint>=11?int(joint)-8:int(joint)-4,p);
 }else if(joint>=1&&joint<=3){
   int j=int(joint)-1;
   if(m==5||m==14){
      float3 a=cvCorner(j,p.hull,0),b=cvCorner(j,p.hull,1),c=cvCorner(j,p.hull,2);
      float set=lateenSet(j,p);
      SailPoint sheet=triangularFurl(P,uv,a,b,c,set);
      P=sheet.pos;
      if(uv.y>=0.)P=cvCloth(P,j,uv,p);
      else P.z=max(P.z,.465-.62*max(0.f,abs(P.x-lateenPivot(j,p.hull))-.94));
      pleat=sheet.layer;
      uv=sheet.tex;
      m=m==14?3:(69+128*j);
   }
   P=cvTurn(P,j,p);
 }else if(joint>=4&&joint<=6){
   int j=int(joint)-4;
   float3 pin=cvCorner(j,p.hull,keyOf(uv.y,3));
   float3 hauled=pin;
   if(uv.y>1.5)hauled+=gatherTip(cvCorner(j,p.hull,0),cvCorner(j,p.hull,1),pin,lateenSet(j,p));
   P+=(cvTurn(hauled,j,p)-pin)*(1.-uv.x);
   P.y-=.19*sin(uv.x*3.14159265f)*(1.24-abs(p.pressure[j]));
 }else if(joint==7){
   if(p.hull>=7&&p.hull<=9){
      float axis=p.hull==9?-18.45:p.hull==7?-17.96:-17.90;
      P.xz=float2(axis,0)+swing(P.xz-float2(axis,0),-p.brace.w);
      P.y+=p.liftStock*(p.hull==9?1.49:p.hull==7?1.42:1.10);
   }else P=turnRudder(P,-p.brace.w,p.hull);
 }else if(joint==8){
   float u=uv.x;
   bool main=m==7;
   float span=main?4.76:3.05;
   float height=main?1.68:1.16;
   float phase=p.t*10.-8.55*u+uv.y*1.17;
   float2 flutter=float2(.98*sin(phase)+.24*cos(2.*phase),1.3*cos(phase));
   float3 top=P+float3(span*u,height*uv.y,0);
   if(p.hull>=10){
      // Two points at the fly, a narrow swallowtail at sea. Reconstruct
      // the baked pin first so altering the fly never moves the hoist.
      float hoist=main?1.68:p.hull>=12?1.52:1.16;
      float width=main?mix(1.f,.54f,u):1.;
      float notch=main?.385*u*u*(1.-abs(2.*uv.y-1.)):0.;
      // Venetian trial livery. Six streamers in the stern flag, with a
      // continuous hoist. Use the 18 vertical intervals of this mesh.
      if(!main && p.hull==13 && p.identity==4u){
         float slit=step(.002,uv.y)*step(uv.y,.998)*step(.97,cos(37.699112*uv.y));
         notch=.306*u*u*u*slit;
         flutter.y+=.34*u*sin(phase+uv.y*21.);
      }
      float2 cut=float2(u-notch,.5+(uv.y-.5)*width);
      float run=main?min(span,5.30/p.stow.z):span;
      P=flyClear(top,cut,run,hoist,main?2.53:1.69,0.,flutter,p,main);
      // Only the player's ship flies the squadron standard at the stern.
      if(!main && p.wing.w==1.)P=float3(-16.,1.6,0);
   }else P=flyClear(top,uv,span,height,main?2.53:1.69,p.hull>=7?.64:0.,flutter,p,main);
 }
 if(joint!=8 && P.y>9.)P=loadedRig(P,p);
#if defined(DUEL_DAMAGE)
 if(p.battery50.w>0. && spar>=0){
    // A solid spar, all its canvas, stays and pennant turn about one heel.
    // Keep the mast-step shoe on the planking.
    if(standing<0||h.pos.y>heelHeight(p,spar)+.12)P=fold52(P,uint(spar),p);
 }
#endif
 if(nine)P=nineAway(P,nine);
#if defined(DUEL_DAMAGE)
 if(p.battery50.w>0.){
    int piece=hullBand52(joint==12&&m!=3&&h.uv.x<float(sideSeats(p.hull))?gunOrigin(p.hull,uint(keyOf(h.uv.x,59))).x:h.pos.x,p.fracture52);
    if(h.uv.y>1900.){
       float dir=h.uv.y-2000.f;
       float age=separation52(p.fracture52,dir);
       piece=int(h.uv.x);
       if(age<=0.)P=float3(0.);
       else P.x=mix(station52(p.fracture52,dir),P.x,smoothstep(.22,1.54,age));
       uv=0.;
    }else if(spar>=0)piece=sparPiece(p,spar);
    else if(joint==8)piece=hullBand52(-17.f,p.fracture52);
#ifndef PLAIN_SEA
    if(h.uv.y<1900.)scar55(P,c,h,p);
#endif
    if(h.uv.y>1900.)m|=endCap55;
    else if((h.shade>>28)==0u && (as_type<uint>(h.uv.x)&0x80000000u)){
       m|=backed55;uv.x=abs(uv.x);
    }
    if(p.fracture52.y>.42 && joint==0 && standing<0){
       float dir=closest52(P.x,p.fracture52);
       float dx=abs(P.x-station52(p.fracture52,dir));
       if(dx<1.15){
          float age=separation52(p.fracture52,dir);
          float ripple=sin(P.y*8.8+p.hull*.76)+.63*sin(5.46*P.z+P.y);
          P.x+=(1.-smoothstep(.0,1.15,dx))*smoothstep(.08,.81,age)*ripple*.214;
       }
    }
    float3 part52=section52(P,piece,p);
    float3 rel52=part52.x*q.a+part52.y*q.b+part52.z*q.c;
    if(p.damage51.w>0. && spar>=0 && standing<0){
       uint cloth=(h.shade>>24)&15u;
       if(!nine&&(cloth==5u||cloth==14u) && (joint<=3 || joint==9 || joint==10))
          rel52=sailDrag(rel52,h,spar,p,q,tide88);
    }
    if(carved112.y<carvedMark){pleat=carvedNormal(carved112,m&15u);pleat=half3(q.a*pleat.x+q.b*pleat.y+q.c*pleat.z);}
    return {float4(0),P,rel52,c,uv,m|crestMark(h,p,q),pleat};
 }
#endif
 float3 R=P.x*q.a+P.y*q.b+P.z*q.c;
 if(carved112.y<carvedMark){pleat=carvedNormal(carved112,m);pleat=half3(q.a*pleat.x+q.b*pleat.y+q.c*pleat.z);}
 return {float4(0),P,R,c,uv,m|crestMark(h,p,q),pleat};
}
