// The same batten endpoints drive the sail, stiffeners, edging and running rig.
// 桅位、几格、竹条都从 model/shells.metal.inc 按船型查，那里说了为什么不能写成一串 ?:
constant BambooPlan& bambooPlan(uint h){return bambooPlans[bambooOf[min(h,34u)].x];}
float mastStation(uint h,int j){return bambooPlan(h).mast[clamp(j,0,2)];}
int panelCount(uint h,int j){return int(bambooPlan(h).count[clamp(j,0,2)]);}
float4 sparRest(uint h,int j,int k,uint shell){             // 第 j 根桅第 k 根竹条的两头。j、k 夹在这一型的根数里：哪个点带着别的意思的 uv 走到这儿，也读不到表外
 j=clamp(j,0,2);constant ShellPlan& own=shellPlans[shell];
 const uint from=own.kind.z?own.batten[j]:bambooPlan(h).from[j];
 return shellBatten[from+uint(clamp(k,0,panelCount(h,j)))];
}
float junkSpread(int j,constant Params& p){
 float spread=saturate(((j==0?p.reef.x:mix(p.reef.y,p.reef.x,j==2?.44:.24))-.026)/.974);
#ifdef DUEL_DAMAGE
 if(p.damage51.w>0.){
    // Water reaches the low end first. Halyard release moves every
    // batten and its lead together, leaving the wooden mast full length.
    float depth=p.damage51.x-mastStation(p.hull,j)*sin(p.damage51.z);
    float soak=smoothstep(1.15,8.4,depth)*smoothstep(.28,2.45,p.damage51.w);
    float slack=smoothstep(.42,3.46,p.damage51.w);
    // Keep the upper bays spread as the foot meets the water.
    spread*=1.-.13*slack-.195*soak;
 }
#endif
 return spread;
}
float3 battenAt(int j,int k,float u,float set,constant Params& p){
 float4 r=sparRest(p.hull,j,k,shellOf(p)),foot=sparRest(p.hull,j,0,shellOf(p));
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
#if defined(DUEL_DAMAGE)&&!defined(PLAIN_SEA)
 if(p.damage51.w>0.){
    // Rotate each stiff stave about its sliding parrel. Sample its long
    // end once, independent of u, so even a two-vertex bamboo rod stays
    // straight, and the leads and entry probes have identical endpoints.
    float x=mastStation(p.hull,j);
    float2 end=throat+length(direction)*axis;
    float hinge=p.rig51[x>5.?0:x< -5.?2:1];
    float roll=p.damage51.y-hinge;
    float heel=abs(hinge)>.0001?(plankAt(p,x).x+.12)*(cos(p.damage51.y)-cos(roll)):0.;
    float2 tip=swing(float2(end.x,.69),-p.brace[j]-p.fend107[j]);
    float height=(x+tip.x)*sin(p.damage51.z)
                +(heel+end.y*cos(roll)-tip.y*sin(roll))*cos(p.damage51.z)-p.damage51.x;
    float caught=(1.-smoothstep(-1.8,5.9,height))*smoothstep(.12,1.7,p.damage51.w);
    float swivel=.39*caught*sin(roll);
    float cant=.192*caught*cos(roll);
    float root=throat.y-throat.x*axis.y/axis.x;
    float2 reach=swing(v-float2(0,root),cant);
    float2 trail=swing(float2(reach.x,0),-swivel);
    return float3(x+trail.x,root+reach.y,.69+trail.y);
 }
#endif
 return float3(mastStation(p.hull,j)+v.x,v.y,.69);
}
float3 turnJunk(float3 pos,int j,constant Params& p){
 float2 center=float2(mastStation(p.hull,j),0);
 pos.xz=center+swing(pos.xz-center,-p.brace[j]-p.fend107[j]);return pos;
}
float3 junkSkin(float3 point,float2 uv,int j,uint m,constant Params& p){
 float u=uv.x,set=junkSpread(j,p);
 if(m==3){
   int rib=keyOf(uv.y,15);
   float3 a=battenAt(j,rib,0.,set,p),b=battenAt(j,rib,1.,set,p);
   float root=(a.x-mastStation(p.hull,j))/(a.x-b.x);
   return turnJunk(mix(a,b,root)+point-battenAt(j,rib,u,1.,p),j,p);
 }
 int k=min(panelCount(p.hull,j)-1,keyOf(uv.y,15));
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
 // Air reaches the exposed high panels first. The lee edge responds
 // more freely, while both sides of a spar keep a shared rigid anchor.
 float altitude=(float(k)+.5)/float(panelCount(p.hull,j));
 float gust=min(1.35f,p.flow.z);
 float storm=p.orbit.w;
 float phase=p.t*(3.5+1.64*gust)+altitude*4.7-float(j)*1.71;
 float pulse=sin(phase-3.42*u)+.36*sin(2.07*phase+1.94*k-6.1*u);
 float force=p.pressure[j]*(.79+.29*altitude+(.034+.108*storm)*pulse);
 float lip=smoothstep(.66,1.,u);
 float flutter=sin(phase*2.16+float(k)*1.67-9.*u);
 float tail=gust*(.022+.13*storm+.084*(1.-abs(p.pressure[j])))*lip*flutter;
 float belly=taut*(force*(.31+.51*sin(3.14159*u))+tail);
 float gather=(.18+.055*cos(u*24.+k*.76))*slack;
 float depth=(belly+gather)*panel;
 pos.y+=taut*panel*lip*.069*gust*flutter;
 // A soft limit around the mast leaves the pole clear on the reverse tack.
 float dx=pos.x-mastStation(p.hull,j);
 pos.z+=depth+slack*.09*sin(6.28318*t);
 pos.z=max(.465-.22*dx*dx,pos.z);
 pos.y-=slack*.033*panel;
 return turnJunk(pos,j,p);
}
float3 junkLead(float3 P,float2 uv,int j,constant Params& p){
 int rib=uv.y<0.?keyOf(-uv.y-1.,15):keyOf(uv.y,15);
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
