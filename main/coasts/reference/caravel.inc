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
float3 cvCorner(int j,uint hull,int k){
 if(hull==6)return k==0?ckLow[j]:k==1?ckPeak[j]:ckClew[j];
 if(hull==5)return k==0?lgLow[j]:k==1?lgPeak[j]:lgClew[j];
 if(hull==4)return k==0?naLow[j]:k==1?naPeak[j]:naClew[j];
 if(hull==3)return k==0?rdLow[j]:k==1?rdPeak[j]:rdClew[j];
 if(hull==2)return k==0?ltLow[j]:k==1?ltPeak[j]:ltClew[j];
 return k==0?cvLow[j]:k==1?cvPeak[j]:cvClew[j];
}
#include "ibero.inc"
#include "batten.inc"
float3 cvTurn(float3 point, int j, constant Params& p){
 float trim=clamp(p.brace[j],-.95f,.95f);
 float angle=trim*(j==1?.80:.72);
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
HullV caravelObject(HullPoint h,constant Params& p,device const Pose& q,device const float4* marks){
 float3 P=h.pos;
 float2 uv=h.uv;half3 pleat=0;
 uint joint=h.shade>>28,m=(h.shade>>24)&15;
 float3 c=float3((h.shade>>16)&255,(h.shade>>8)&255,h.shade&255)/255.;
 if(p.hull>=5 && joint==12 && m!=3){
   uint i=uint(uv.x);
   float3 mount=gunOrigin(p.hull,i);
   if(uv.y==10.){
     float gauge=(float[]){.77,.84,.91,1.,1.13,1.05}[p.ordnance];
     float lengthFactor=(float[]){.63,.82,.89,1.,1.12,.77}[p.ordnance];
     P=mount+(P-mount)*float3(gauge,gauge,lengthFactor);
   }
   if(uv.y>.5 && !p.drydock)P=stow(P,mount,marks[portBase+i].x,uint(uv.y));
   m+=16;
 }else if(p.hull>=7 && (joint==1 || joint==2)){
   int j=int(joint)-1;
   P=junkSkin(P,uv,j,m,p);
   if(m==5){m=4;uv.y/=float(panelCount(p.hull,j));pleat=half3(0,-1,0);}
   else if(m==14)m=3;
 }else if(p.hull>=7 && (joint==4||joint==5)){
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
   float3 pin=cvCorner(j,p.hull,int(uv.y));
   float3 hauled=pin;
   if(uv.y>1.5)hauled+=gatherTip(cvCorner(j,p.hull,0),cvCorner(j,p.hull,1),pin,lateenSet(j,p));
   P+=(cvTurn(hauled,j,p)-pin)*(1.-uv.x);
   P.y-=.19*sin(uv.x*3.14159265f)*(1.24-abs(p.pressure[j]));
 }else if(joint==7){
   if(p.hull>=7){
      float axis=p.hull==7?-17.96:-17.90;
      P.xz=float2(axis,0)+swing(P.xz-float2(axis,0),-p.brace.w);
      P.y+=p.liftStock*(p.hull==7?1.42:1.10);
   }else P=turnRudder(P,-p.brace.w,p.hull);
 }else if(joint==8){
   float u=uv.x;
   bool main=m==7;
   float span=main?4.76:3.05;
   float height=main?1.68:1.16;
   float phase=p.t*10.-8.55*u+uv.y*1.17;
   float2 flutter=float2(.98*sin(phase)+.24*cos(2.*phase),1.3*cos(phase));
   float3 top=P+float3(span*u,height*uv.y,0);
   P=flyClear(top,uv,span,height,main?2.53:1.69,p.hull>=7?.64:0.,flutter,p);
 }
 if(joint!=8 && P.y>9.)P=loadedRig(P,p);
 float3 R=P.x*q.a+P.y*q.b+P.z*q.c;
 return {float4(0),P,R,c,uv,m,pleat};
}
