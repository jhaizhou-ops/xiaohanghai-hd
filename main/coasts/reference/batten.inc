// The same batten endpoints drive the sail, stiffeners, edging and running rig.
#include "model/junk.inc"
#include "model/coaster.inc"
float mastStation(uint h,int j){return h==8?2.8:(j==0?-2.2:10.3);}
int panelCount(uint h,int j){return h==8?7:(j==0?8:6);}
float4 sparRest(uint h,int j,int k){
 if(h==8)return coasterBatten0[k];
 if(j==0)return junkBatten0[k];
 return junkBatten1[k];
}
float junkSpread(int j,constant Params& p){
 return saturate(((j==0?p.reef.x:mix(p.reef.y,p.reef.x,.24))-.026)/.974);
}
float3 battenAt(int j,int k,float u,float set,constant Params& p){
 float4 r=sparRest(p.hull,j,k),foot=sparRest(p.hull,j,0);
 if(set>=1.)return float3(mastStation(p.hull,j)+mix(r.x,r.z,u),mix(r.y,r.w,u),.69);
 float distance=float(panelCount(p.hull,j))*(1.-set);
 float units=max(1.f,float(k));
 // Lower battens settle one at a time. The head continues rising until
 // the final crease opens. A short stagger keeps the after lines clear.
 float gathered=saturate(distance/units);
 // Change the rake of a bamboo spar without scaling its length.
 float2 direction=r.zw-r.xy;
 float2 flat=foot.zw-foot.xy;
 float2 axis=normalize(mix(normalize(direction),normalize(flat),gathered));
 float2 throat=mix(r.xy,foot.xy+float2(-.058,.262)*float(k),gathered);
 float2 v=throat+u*length(direction)*axis;
 return float3(mastStation(p.hull,j)+v.x,v.y,.69);
}
float3 turnJunk(float3 pos,int j,constant Params& p){
 float2 center=float2(mastStation(p.hull,j),0);
 pos.xz=center+swing(pos.xz-center,-p.brace[j]);return pos;
}
float3 junkSkin(float3 point,float2 uv,int j,uint m,constant Params& p){
 float u=uv.x,set=junkSpread(j,p);
 if(m==3){
   int rib=int(uv.y);
   float3 a=battenAt(j,rib,0.,set,p),b=battenAt(j,rib,1.,set,p);
   float root=(a.x-mastStation(p.hull,j))/(a.x-b.x);
   return turnJunk(mix(a,b,root)+point-battenAt(j,rib,u,1.,p),j,p);
 }
 int k=min(panelCount(p.hull,j)-1,int(uv.y));
 float t=uv.y-k;
 float3 lo=battenAt(j,k,u,set,p),hi=battenAt(j,k+1,u,set,p);
 float3 rest=mix(battenAt(j,k,u,1.,p),battenAt(j,k+1,u,1.,p),t);
 float3 pos=mix(lo,hi,t)+point-rest;
 float panel=sin(3.14159265*t);
 // Use separation perpendicular to the spar: adjacent leeches have
 // different lengths, even when two battens lie parallel in the bundle.
 float2 axis=normalize(battenAt(j,k,1.,set,p).xy-battenAt(j,k,0.,set,p).xy);
 float taut=smoothstep(.27,1.68,abs(dot(hi.xy-lo.xy,float2(axis.y,-axis.x))));
 float slack=1.-taut;
 float force=p.pressure[j];
 float wave=.04*sin(6.3*p.t+float(k)*1.8+11.*u);
 float billow=taut*force*(.38+.39*sin(3.14159*u))+.22*slack;
 float depth=(billow+wave*taut)*panel;
 // A soft limit around the mast leaves the pole clear on the reverse tack.
 float dx=pos.x-mastStation(p.hull,j);
 pos.z+=depth+slack*.09*sin(6.28318*t);
 pos.z=max(.465-.22*dx*dx,pos.z);
 pos.y-=slack*.033*panel;
 return turnJunk(pos,j,p);
}
float3 junkLead(float3 P,float2 uv,int j,constant Params& p){
 int rib=uv.y<0.?int(-uv.y-1.):int(uv.y);
 float u=uv.y<0.?0.:1.;
 float3 old=battenAt(j,rib,u,1.,p);
 float3 at=turnJunk(battenAt(j,rib,u,junkSpread(j,p),p),j,p);
 P+=(at-old)*(1.-uv.x);
 P.y-=.11*sin(3.14159*uv.x)*(1.1-abs(p.pressure[j]));
 return P;
}
float3 eastPennant(float2 v,uint m){
 float border=1.-smoothstep(.025,.06,min(v.y,1.-v.y));
 float3 c=m==7?float3(.74,.11,.046):float3(.84,.38,.054);
 return mix(c,float3(.98,.69,.21),max(border,1.-smoothstep(.04,.07,v.x)));
}
