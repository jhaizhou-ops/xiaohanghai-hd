// 30 / 31 · Japanese single yard. The moving collar lowers along the mast.
// The pigment is fixed to the cloth, feeding out from a gathered foot.
#include "model/seki_corners.inc"
#include "model/atake_corners.inc"
#include "model/tekko_corners.inc"
#include "model/sue_corners.inc"
struct JapaneseYard {
 float Mast,Offset,Head,Foot,Width,Panels;
 float3 Streamer;
};
JapaneseYard yardFor(uint hull){
 if(hull==17)return {sueMast,sueOffset,sueHead,sueFoot,sueWidth,suePanels,sueStreamer};
 if(hull==16)return {tekkoMast,tekkoOffset,tekkoHead,tekkoFoot,tekkoWidth,tekkoPanels,tekkoStreamer};
 if(hull==15)return {atakeMast,atakeOffset,atakeHead,atakeFoot,atakeWidth,atakePanels,atakeStreamer};
 return {sekiMast,sekiOffset,sekiHead,sekiFoot,sekiWidth,sekiPanels,sekiStreamer};
}
float3 sekiTurn(float3 P,float a,JapaneseYard g){
 P.xz=float2(g.Mast,0)+swing(P.xz-float2(g.Mast,0),a);
 return P;
}
float3 sekiCloth(float3 point,thread float2 &uv,thread half3 &pleat,constant Params& p){
 JapaneseYard g=yardFor(p.hull);
 float u=uv.x,v=uv.y;
 bool wrap=v<0.;
 float row=wrap?1.f:v;
 float set=clamp((p.reef.x-.026f)/.974f,0.f,1.f);
 float t=p.t/.82,load=p.pressure.x;
 float tension=abs(load),gust=saturate(p.flow.z*1.58);
 float slack=1.-tension;
 float drop=g.Head-g.Foot;
 float3 rest=float3(g.Mast+g.Offset,g.Head-drop*row,(u-.5)*g.Width);
 float3 P=rest;
 if(!wrap)P+=point-rest;
 P.y-=drop*(1.-row)*(1.-set);
 float side=sin(3.14159265*u);
 float arch=sin(3.14159265*row);
 float wind=sin(3.82*t-5.2*u+3.5*row);
 float bolt=.5-.5*cos(6.28318531*g.Panels*u);
 float belly=load*(.49+.51*side)*(2.71+.24*wind+.12*p.rudder*(u-.5));
 float loose=gust*slack*(.32*sin(7.11*t+9.81*u-4.*row)+.14*wind);
 float fold=(.042+.069*slack)*sin(33.31*u+2.*row+2.*wind);
 float cuff=(1.-smoothstep(0.,.12,min(u,1.-u)))*gust*.18*cos(4.31*t+7.*row);
 P.x+=set*(arch*(belly+loose+fold+.12*bolt*load+cuff)+row*side*load*.45);
 P.y+=set*(.56*tension*row*side-.18*slack*arch);
 // The backed face can wrap around either side, but not pierce the mast.
 float minimum=g.Mast+.554-.105*P.z*P.z;
 P.x=max(P.x,minimum)+.082*powr(saturate(1.-abs(P.x-minimum)/.52),2.);
 TakeUp coil=takeUp(u,1.-set,drop,wrap?-1.-v:0.,float3(0,-1,0),float3(1,0,0));
 P+=coil.offset*smoothstep(.72f,1.f,row);
 uv.y=wrap?1.-coil.feed:row*set;
 pleat=half3(float3(u,wrap?-1.-v:row-1.01,coil.radial));
 return P;
}
float3 sekiRig(float3 P,thread float2 &uv,uint joint,thread uint &m,thread half3 &pleat,constant Params& p){
 JapaneseYard g=yardFor(p.hull);
 float angle=clamp(p.brace.x,-.91f,.91f)+p.fend107.x;
 float travel=(g.Head-g.Foot)*(1.-saturate((p.reef.x-.026)/.974));
 if(joint==1){
   if(m==5||m==14){
      P=sekiCloth(P,uv,pleat,p);
      m=m==14?3u:68u;
   }else P.y-=travel;
   P=sekiTurn(P,angle,g);
 }else if(joint==4){
   uint end=uint(uv.y);
   if(end==4u){
      // The two sheaves stay fixed, their far ends follow the rotating
      // parrel as well as its vertical travel. Rest runs never cross z=0.
      float3 pin=float3(g.Mast+g.Offset,g.Head+.178,copysign(.29f,P.z));
      float3 moved=sekiTurn(pin,angle,g);
      moved.y-=travel;
      P+=(moved-pin)*(1.-uv.x);
   }
   else{
      float2 corner=float2(float(end%2u),end<2u?1.:0.);
      float3 pin=float3(g.Mast+g.Offset,mix(g.Head,g.Foot,corner.y),g.Width*(corner.x-.5));
      half3 unused=0;
      float3 next=sekiTurn(sekiCloth(pin,corner,unused,p),angle,g);
      P+=(next-pin)*(1.-uv.x);
   }
   P.y-=.096*sin(uv.x*3.14159265)*(1.20-abs(p.pressure.x));
 }else{
   float u=uv.x,v=uv.y,t=p.t/.82;
   if(m==7){
     float wave=10.2*t-9.*u+1.41*v;
     float2 cut=float2(u,.5+(v-.5)*(1.-.38*u));
     return flyClear(p.hull==17&&P.x<0.?float3(-4.9,28.,0):g.Streamer,cut,5.60,1.01,1.52,0.,float2(sin(wave),cos(wave)),p,true);
   }
   if(p.crest.x&64u)return float3(0,-40,0);                                // 俘来拖着的只在主桅挂一面，船尾的竖旗收了
   // A nobori is fixed on two adjacent edges. The stave and the
   // crossbar constrain the upper corner even during an abrupt tack.
   float wave=5.1*t-7.4*v+4.6*u;
   float free=u*v*saturate(p.flow.z*1.69);
   float bow=.43*p.flow.y+.17*sin(wave)+.075*sin(11.*t+9.*v);
   P.z+=free*bow;
   P.x+=.12*free*max(0.f,p.flow.x);
   P.y-=free*(.065+.064*cos(wave));
   return loadedRig(P,p);
 }
 return P;
}
