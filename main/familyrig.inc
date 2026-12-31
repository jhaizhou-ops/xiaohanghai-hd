// Each antenna has its own pivot, halyard arc, pressure and brace.
// The two sides of the rig have distinct tacks and working cleats.
#include "model/family_corners.inc"
float3 familyCorner(uint hull,int j,int k){return familyPins[hull==11?0:1+j][k];}
float3 familyRig(float3 point,thread float2 &uv,uint joint,thread uint &material,
                 thread half3 &pleat,constant Params &p){
 int j=int((joint-1u)%3u);
 int index=p.hull==11?0:j+1;
 float3 axis=familyAxis[index];
 float3 a=familyPins[index][0],b=familyPins[index][1],c=familyPins[index][2];
 float set=saturate(p.reef[j]);
 float k=(a.x-axis.x)/(a.x-b.x);
 float3 pivot=mix(a,b,k);
 float3 at=point;
 float t=p.t/.82+.42*j;
 bool collar=joint<4 && uv.y< -4.;
 if(joint>=4){
   at=uv.y<.5?a:uv.y<1.5?b:uv.y<2.5?c:pivot;
   if(uv.y==2.)at+=gatherTip(a,b,c,set);
 }else if(material==5 || material==14){
   SailPoint piece=triangularFurl(point,uv,a,b,c,set);
   at=piece.pos;
   float u=uv.x,v=uv.y;
   if(v>0. && v<1.){
     float load=p.pressure[j];
     float full=saturate(abs(load));
     float span=sin(3.14159265*v);
     float gust=saturate(p.flow.z*1.65);
     float loose=gust*(1.-full);
     float pulse=sin(3.18*t-6.7*u-5.1*v);
     float leech=smoothstep(.47,1.,u);
     float swell=load*(.19+sin(3.14159265*u))*(axis.z+.15*pulse+.14*p.rudder);
     float ripple=sin(8.*t-15.*v+4.*u)*(.53*loose+.078*full)*leech;
     float fold=sin(23.*u+6.*v+1.4*sin(9.*u-t))*(.031+.129*loose);
     at.z+=span*set*(swell+ripple+fold+.21*loose*pulse);
     at.y-=span*set*(.42*(1.-full)+.14*loose*pulse);
   }
   pleat=piece.layer;
   uv=piece.tex;
   material=material==5?69+128*j:3;
 }
 // Lower the sling and simultaneously ease the rake of the yard toward
 // the deck. Rotation keeps even the long upper spar at its true length.
 float stowed=1.-smoothstep(.043,.74,set);
 float angle=axis.y*stowed;
 float cs=cos(angle),sn=sin(angle);
 float shift=-stowed*.52+(a.x-pivot.x)*sn+(a.y-pivot.y)*(cs-1.);
 if(!collar){
   float2 d=at.xy-pivot.xy;
   at.xy=pivot.xy+float2(cs*d.x-sn*d.y,sn*d.x+cs*d.y);
 }
 at.y-=shift;
 if(joint<4 && (material>=69 || (material==3 && !collar))){
   // A soft shoulder on the bad tack preserves the bundle's clearance
   // from the mast, collar and shrouds even when the antenna is down.
   float x=at.x-axis.x;
   float keep=.692-.26*x*x;
   float blend=max(0.f,.48-abs(at.z-keep));
   at.z=max(at.z,keep)+blend*blend*(.25/.48);
 }
 float2 center=float2(axis.x,0);
 at.xz=center+swing(at.xz-center,-clamp(p.brace[j],-1.03f,1.03f)-p.fend107[j]);
 if(joint>=4){
   float3 fixed=uv.y<.5?a:uv.y<1.5?b:uv.y<2.5?c:pivot;
   float fall=sin(uv.x*3.14159265)*(.214-.152*abs(p.pressure[j]));
   return point+(at-fixed)*(1.-uv.x)-float3(0,fall,0);
 }
 return at;
}
