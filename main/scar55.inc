#pragma once
// Attach the permanent buckle to the damaged gun station in ship space.
// The pressure bows the bulwark before the heavier beams lift and settle.
// burst.power is zero on fresh hulls and after a cancelled ignition. The
// age sentinel 99 is also reached on long voyages, so never expire a scar.
inline float pressure55(constant Params& p){
   float age=p.blastInfo54.x;
   if(p.blastLocal54.w<=0. || age<=0.)return 0.;
   return min(1.18f,p.blastLocal54.w)*smoothstep(.0f,.145f,age)
        *(1.+.26*(1.-smoothstep(.15f,.58f,age)));
}
inline void buckle55(thread float3& point,constant Params& p){
   float power=pressure55(p);
   if(power<=0.)return;
   float3 src=p.blastLocal54.xyz;
   float side=sign(src.z);
   float dx=point.x-src.x;
   float rim=side*point.z;
   if(abs(dx)>=3.48 || rim<1.48 || point.y<src.y-1.24)return;
   // Use the continuous sheer of the main weather deck here. Adjacent
   // vertices on either side of a raised quarterdeck share one warp.
   float deck=deck34[p.hull]+deckSheer(point.x,p);
   float rel=point.y-deck;
   float reach=(1.-smoothstep(.47f,3.48f,abs(dx)))*smoothstep(1.48f,abs(src.z)-.81f,rim);
   float low=smoothstep(src.y-1.24f,src.y-.08f,point.y);
   float rise=smoothstep(-1.25f,.0f,rel);
   float rail=smoothstep(.025f,.93f,rel);
   float bow=power*reach*low;
   // Two shoulders of the broken cap spring apart. Keep the surface
   // continuous across oak, wales, coaming and applied armour.
   float flap=.32+.36*smoothstep(-1.65f,1.23f,dx);
   point.y+=bow*(rise*flap-rail*(.71-.15*dx));
   point.z+=side*bow*(.24+.17*rise+.64*rail);
   point.x+=bow*(.065*dx+.13*rail);
}
inline bool snapRail55(float3 pt,constant Params& p){
   if(p.blastInfo54.x<.09 || p.blastLocal54.w<=0.)return false;
   float3 src=p.blastLocal54.xyz;
   float dx=pt.x-src.x;
   if(abs(dx)>1.95 || pt.z*sign(src.z)<abs(src.z)-.82)return false;
   float h=pt.y-(p.hull>=18?atlasFloor(pt.x,p.hull):deck34[p.hull]+deckSheer(pt.x,p));
   if(h<.33 || h>1.94)return false;
   // Widen from the centre after the initial pressure rise. A torn
   // bevel on each side leaves a stump above the buckled gunwale.
   float torn=abs(dx+.31*h-.25)+.11*sin(h*28.+dx*6.);
   return torn<1.51*smoothstep(.09f,.195f,p.blastInfo54.x)*smoothstep(.33f,.78f,h);
}
inline void scar55(thread float3& P,thread float3& color,HullPoint h,constant Params& p){
   uint joint=h.shade>>28;
   if((joint!=0u&&joint!=12u)||p.blastLocal54.w<=0.||p.blastInfo54.x<=0.)return;
   float3 src=p.blastLocal54.xyz;
   float3 rest=h.pos;
   if(rest.z*src.z<=0.||abs(rest.x-src.x)>4.56||rest.y<src.y-2.4)return;
   // Transform each moving piece as a whole. This preserves the round
   // bore and lid even during a wave-driven retraction.
   if(joint==12u && h.uv.y>=10. && ((h.shade>>24)&15u)!=3u){
      const uint i=uint(keyOf(h.uv.x,59));float3 pin=endSeat(p.hull,i)?chase34(p.hull,i-sideSeats(p.hull)):gunOrigin(p.hull,i);
      float3 d=P-pin;
      float3 shift=pin;
      buckle55(shift,p);
      if(abs(pin.x-src.x)<.04 && abs(pin.y-src.y)<.04){
         float side=sign(pin.z);
         float u=pressure55(p);
         float pitch=(h.uv.y==10.?-.53:.66)*side*u;
         float yaw=.38*sign(pin.x)*side*u;
         float c=cos(pitch),s=sin(pitch);
         d.yz=float2(c*d.y+s*d.z,c*d.z-s*d.y);
         c=cos(yaw);s=sin(yaw);
         d.xz=float2(c*d.x+s*d.z,c*d.z-s*d.x);
         shift.y-=u*.125;
      }
      P=shift+d;
   }else buckle55(P,p);
   float soot=(1.-smoothstep(.28f,4.28f,abs(rest.x-src.x)))
      *smoothstep(-2.4f,-.58f,rest.y-src.y)*smoothstep(.78f,abs(src.z)-.7f,abs(rest.z));
   color*=mix(float3(1.),float3(.285,.225,.196),soot*smoothstep(.035f,.31f,p.blastInfo54.x));
}
