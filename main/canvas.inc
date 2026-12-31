// Shared deflection field, in hull coordinates. The mast foot, hull
// and lower deck are rigid. The same mapping moves a rope and its anchor.
float3 loadedRig(float3 P,constant Params& p){
 float fore=smoothstep(1.8,8.9,P.x);
 float aft=1.-smoothstep(-10.2,-2.1,P.x);
 float stem=mix(mix(p.flex.y,p.flex.x,fore),p.flex.z,aft);
 float h=saturate((P.y-9.)/(27.8-6.8*fore-12.8*aft));
 float shape=h*h*(1.5-.5*h);
 P.xz+=float2(stem,p.flex.w)*shape;
#if defined(DUEL_DAMAGE)
 if(p.battery50.w>0.)P.xz+=p.flex53.xy*shape;
#endif
 return P;
}
// 顶点里带的小数当编号去查表、查缓冲，一律走这一句，先夹到 0..top。
// 联发科有几代显卡不管 if，每个点都先把 if 里头的表读一遍（Arm 毛病清单 SDEN-3735689 的 3779191）：写在 if 里的查表，编号在 if 外头也得是安全的。
// 带大数的点每条船都有：船首像把法线打包放在 uv.x（figure/carved.h），能到一千六百多万；值班水手放在 uv.y，能到一百多万。
// 原样当编号，模拟器上逼着 if 两边都算，查到常量表外 160 兆、布的缓冲外 296 兆；夹住以后标题页和三局海战一处都没有。
// 内测 某位玩家 的天玑停机是这一类错，没有真机坐实
inline int keyOf(float v,int top){return int(clamp(v,0.f,float(top)));}
inline int liftOf(float y){return keyOf(floor((y+2.5)/8.),6);}      // 这一点是第几层帆：每层 uv.y 加 8，atlasCuts 一根桅七格
float2 swing(float2 xy,float angle){float c=cos(angle),s=sin(angle);return float2(c*xy.x+s*xy.y,c*xy.y-s*xy.x);}
struct LineSpec{float3 a,b;int piece,rotate,clew;};
#include "model/anchors.inc"
// Seven square sails, four triangles and five pennants. Each patch shares 221
// inertial nodes across the high detail mesh, its hem, reflection and shadow.
struct ClothNode {float4 pos,velocity;};
constant int columns=17, rows=13, points=columns*rows;
constant int lineStart=16*points;
constant float2 sizesOfCloth[]={{12.3,10.24},{8.8314,6.9},{15.1,12.9},{10.8418,8.7},{5.738,2.31},{5.12,3.27},{7.13,5.31}};
// The hull solver supplies signed pressures in each yard's local frame.
// Lines feel the magnitude, including when a sail backs against the mast.
float clothPressure(constant Params& p,int c){
 if(c>=7)return p.trianglePressure[c-7];
 return p.pressure[c<2?0:c<5?1:c==5?2:3];
}
float3 canvasRest(float2 uv,float2 size,float fill){
 float edge=sin(3.141593*uv.x);
 float sail=sin(uv.y*2.69)*(.22+edge*1.76)*size.y*.115;
 float hold=fill+(1.-fill)*powr(abs(uv.x*2.-1.),6.);
 return float3(.089*uv.y+sail*hold,-uv.y*size.y*(1.-.114*edge),size.x*(uv.x-.5)*(1.+.124*uv.y));
}
kernel void clothStep(constant Params& p [[buffer(0)]],device ClothNode* nodes [[buffer(1)]],
 uint i [[thread_index_in_threadgroup]],uint3 group [[threadgroup_position_in_grid]]){
 threadgroup float3 original[points],position[points],rest[points];
 uint c=group.x;
 int x=i%columns,y=i/columns;
 uint num=c*points+i;
 float2 uv=float2(x/16.f,y/12.f);
 bool pin=false;
 float ts=p.t/.82f;
 if(p.wing.w==1.)ts+=.028*dot(p.wing.xy,float2(.82,.57));
 float dt=min(.034f,p.dt/.82f);
 float3 layout,goal;
 float2 strain=0;
 if(c<11 && p.frame){
   int2 pair=sheets[c];
   strain=float2(nodes[lineStart+13*pair.x].pos.w,nodes[lineStart+13*pair.y].pos.w);
 }
 if(c<7){
   float2 size=sizesOfCloth[c];
   pin=y==0 || (y==12 && (x==0||x==16));
   float pressure=clothPressure(p,c);
   float load=abs(pressure);
   float yard=c<2?p.brace.x:c<5?p.brace.y:c==5?p.brace.z:.74*p.brace.x;
   float alongYard=p.flow.x*sin(yard)+p.flow.y*cos(yard);
   layout=canvasRest(uv,size,1.);
   float free=sin(3.141593*uv.x)*uv.y;
   // Keep the head and both clews at loft positions. The backing sail
   // has two shallow lobes to either side of the supporting mast.
   float backing=smoothstep(.12,.66,abs(2.*uv.x-1.));
   float draft=max(pressure,0.f)+min(pressure,0.f)*(.08+.65*backing);
   goal=canvasRest(uv,size,draft);
   goal.y-=.075*size.y*free*(1.-load);
   float flutter=sin(14.*uv.x-4.3*uv.y+7.21*ts+2.43*c)*sin(2.1*ts+.61*c);
   float gust=sin(3.2*ts-6.1*uv.y+.3*c+uv.x*4.)+.34*sin(8.7*ts+16.*uv.x);
   float luff=saturate(p.flow.z*1.7)*(1.-load);
   goal.x+=free*size.y*((.012*pressure+.035*luff)*gust+flutter*(.008*load+.052*luff));
   // Broad draft follows pressure. The crown is lower on the heavier
   // courses. Gusts arrive aloft first and leave a small ripple at the foot.
   float upper=(c==1 || c==3 || c==4 || c==5)?1.:0.;
   float wave=sin(1.83*ts+.68*c-2.4*uv.y+1.25*uv.x);
   float crown=sin(3.141593*uv.x)*sin(3.141593*uv.y);
   float twist=(uv.x-.5)*alongYard;
   goal.x+=size.y*crown*draft*(.067+.052*twist+(.013+.016*upper)*wave);
   goal.y+=size.y*free*(.022*load+.014*upper*wave);
   // Uneven sheet load propagates up the foot into the sail on the
   // following step, without detaching either pinned corner.
   float taut=mix(strain.x,strain.y,uv.x);
   goal.z+=free*size.x*(.046*alongYard+.079*p.rudder+.046*(strain.y-strain.x));
   float spill=c<2||c==6?p.spill.x:c<5?p.spill.y:p.spill.z;
   float shiver=sin(17.*ts-6.4*uv.y+7.*uv.x+.74*c);
   goal.x+=free*size.y*(.081*spill*shiver-.042*taut*draft);
   goal.y-=free*size.y*.032*taut;
 }else if(c<11){
   int j=3*(c-7);
   float3 flat=mix(mix(triAnchors[j],triAnchors[j+1],uv.x),triAnchors[j+2],uv.y);
   float bell=sin(uv.y*3.141593);
   float billow=bell*(1.-.76*uv.x);
   layout=flat+float3(.64*sin(uv.x*3.141593)*bell,0,.97*billow);
   float pressure=clothPressure(p,c);
   float load=abs(pressure);
   float impulse=pressure*(c==8?.87:1.23);
   float flap=sin(6.7*ts-6.*uv.y+3.8*uv.x+c)*(.21-.14*load)*saturate(p.flow.z*1.7);
   goal=mix(flat,layout,float3(.28+.72*load,0,0));
   goal.z+=billow*(impulse+flap)*(1.-.16*strain.x);
   goal.y-=.22*bell*(1.-load);
   pin=y==0 || y==12;
 }else{
   // Solve in the apparent wind basis. A changing wind rotates the basis,
   // but the node velocities and the slack at the fly persist.
   float len=c==12?5.25:c==11?4.05:c==13?2.71:1.96;
   float width=c==12?1.39:c==11?1.08:c==13?.95:.97;
   float reach=len*uv.x*(1.-.13*(1.-abs(2.*uv.y-1.))*powr(uv.x,3.f));
   layout=float3(reach,-width*uv.y,0);
   float a=ts*8.9-uv.x*9.5+uv.y*.93+c*2.63;
   float gust=(.65+.32*sin(ts*3.41+c)+.25*p.flow.z)*saturate(p.flow.z*2.5);
   goal=layout+uv.x*float3(-.13,.27*cos(a)*saturate(p.flow.z*2.5)-.54*(1.-min(1.f,p.flow.z)),gust*(.64*sin(a)+.16*cos(a*2.06)));
   pin=x==0;
 }
 float3 v=p.frame==0?float3(0.):nodes[num].velocity.xyz;
 float3 start=p.frame==0?goal:layout+nodes[num].pos.xyz;
 float3 next=start+dt*(v+dt*(118.*(goal-start)+float3(0,-1.65,0)))/(1.+dt*8.75+118.*dt*dt);
 original[i]=start;rest[i]=layout;position[i]=pin?layout:next;
 threadgroup_barrier(mem_flags::mem_threadgroup);
 // Tensile and diagonal constraints. The foot can curl, but the cloth
 // cannot cross the mast. Clews and headrope are boundary conditions.
 for(int k=0;k<6;k++){
    float3 a=position[i],corr=0;
    for(int j=-1;j<=1;j++)for(int l=-1;l<=1;l++){
       if((l==0&&j==0)||x+l<0||x+l>=columns||y+j<0||y+j>=rows)continue;
       int n=int(i)+l+j*columns;
       float3 d=position[n]-a;
       float inv=rsqrt(max(dot(d,d),.000001f));
       float tension=1.-length(rest[n]-layout)*inv;
       corr+=d*(l*j!=0?.067:.16)*max(-.018f,tension);
    }
    threadgroup_barrier(mem_flags::mem_threadgroup);
    a+=corr;
    if(c<7){
       a.x=max(a.x,.115-.52*abs(a.z));
       // The headstay is fixed in the hull frame. Transform the closing
       // cloth edge to that frame before enforcing the rope clearance.
       if(c==1||c==3||c==4){
          float angle=c==1?p.brace.x:p.brace.y;
          float y0=c==1?28.33:c==3?32.47:35.08;
          float y=y0+a.y;
          float3 A=c==1?float3(9.25,29.65,0):float3(-.58,36.45,0);
          float3 B=c==1?float3(26.94,10.58,0):float3(9.25,23.4,0);
          float2 L=swing(a.xz+float2(.3,0),angle);
          float g=saturate((y-A.y)/(B.y-A.y))*(B.x-A.x);
          float2 delta=L-float2(g,0);
          if(length_squared(delta)<.0225){
             float2 pushed=float2(g,0)+.15*normalize(delta+float2(.00001,0));
             a.xz+=swing(pushed-L,-angle);
          }
       }
    }
    if(c==7){
       // The lateen crosses the mizzen. Keep the cloth on the same
       // side of the spar when the wind changes tack.
       float dx=a.x+10.92;
       a.z=max(a.z,sqrt(max(0.f,.215*.215-dx*dx))-.66*max(0.f,abs(dx)-.215));
    }
    position[i]=pin?layout:a;
    threadgroup_barrier(mem_flags::mem_threadgroup);
 }
 if(dt<=0.&&p.frame)return;
 float3 motion=clamp((position[i]-original[i])/max(.001f,dt),-5.f,5.f);
 nodes[num]={float4(position[i]-layout,0),float4(motion,0)};
}
float3 clothOffset(device const ClothNode *grid,int id,float2 uv){
 float2 st=saturate(uv)*float2(16,12);
 int2 q=min(int2(st),int2(15,11));
 int i=id*points+q.x+columns*q.y;
 float2 f=st-float2(q);
 return mix(mix(grid[i].pos.xyz,grid[i+1].pos.xyz,f.x),mix(grid[i+columns].pos.xyz,grid[i+columns+1].pos.xyz,f.x),f.y);
}

// Displace the foot toward the yard. The mesh, bolt ropes and running
// sheets share the same corner map in all passes. No second cloth grid.
float exposed(int piece,constant Params& p){
 if(piece==0||piece==2||piece==7)return p.reef.x;
 return piece==4?max(.018f,p.reef.y*p.reef.y):p.reef.y;
}
#include "furl.inc"
float3 squareShift(int c,float2 uv,float set){
 float2 size=sizesOfCloth[c];
 float3 surplus=canvasRest(uv,size,1.)-canvasRest(float2(uv.x,0),size,1.);
 return -surplus*(1.-set);
}
float3 cornerShift(int c,float2 uv,float set){
 if(c<7)return squareShift(c,uv,set);
 int i=(c-7)*3;
 return gatherTip(triAnchors[i],triAnchors[i+1],triAnchors[i+2],set)*uv.y;
}
float3 haulTip(float3 a,int c,constant Params& p){
 if(c>8)return a;
 float pivot=c<2?9.25:c<5?-.58:c==6?23.42:c==8?-16.05:-10.92;
 float yaw=c<2?p.brace.x:c<5?p.brace.y:c==5?p.brace.z:c==6?.74*p.brace.x:-.62*p.brace.z;
 a.xz=float2(pivot,0)+swing(a.xz-float2(pivot,0),yaw);
 return a;
}
float3 clearSpar(float3 q,float x,float z,float r,float top){
 float2 d=q.xz-float2(x,z);
 if(q.y<top && dot(d,d)<r*r)
    q.xz=float2(x,z)+r*normalize(d+float2(.00001,0));
 return q;
}
kernel void haulLines(constant Params& p [[buffer(0)]],device ClothNode* nodes [[buffer(1)]],
 uint i [[thread_index_in_threadgroup]],uint3 group [[threadgroup_position_in_grid]]){
 threadgroup float3 pos[13];
 LineSpec spec=lines[group.x];
 int c=spec.piece;
 int idx=lineStart+group.x*13+i;
 float3 pinA=spec.a;
 if(spec.clew)pinA+=cornerShift(c,float2(spec.a.z>0?1.f:0.f,1.),exposed(c,p));
 float3 a=haulTip(pinA,c,p),b=spec.rotate?haulTip(spec.b,c,p):spec.b;
 float t=float(i)/12.,dt=min(.034f,p.dt/.82);
 float3 rest=mix(spec.a,spec.b,t)-float3(0,.11*sin(t*3.141593),0);
 float chord=distance(a,b),nominal=distance(pinA,spec.b);
 float loaded=distance(loadedRig(a,p),loadedRig(b,p));
 float fill=abs(clothPressure(p,c));
 float pull=clamp((chord-nominal+4.5*(loaded-chord))/max(nominal,.1f),-.66f,.66f);
 float tension=saturate(.16+.74*fill+pull*.73);
 float slack=(1.-tension)*min(.86f,.123*chord)+.036;
 float arc=4.*t*(1.-t);
 float3 goal=mix(a,b,t)+arc*slack*float3(.12*p.flow.x,-1.,.43*p.flow.y);
 float3 start=p.frame?rest+nodes[idx].pos.xyz:goal;
 float3 v=p.frame?nodes[idx].velocity.xyz:0;
 float3 q=start+dt*(v+dt*(162.*(goal-start)+float3(0,-6.3,0)))/(1.+dt*12.+dt*dt*162.);
 bool pin=i==0||i==12;
 float stretch=(chord+2.6*slack*slack/max(chord,.1f))/12.;
 pos[i]=pin?mix(a,b,t):q;
 threadgroup_barrier(mem_flags::mem_threadgroup);
 for(int it=0;it<8;it++){
   q=pos[i];
   if(!pin){
     float3 l=pos[i-1]-q,r=pos[i+1]-q;
     float3 f=l*max(0.f,1.-stretch/max(.001f,length(l)))+r*max(0.f,1.-stretch/max(.001f,length(r)));
     q+=.49*f+.038*(l+r);
     q=clearSpar(q,9.25,0,.33,30.);
     q=clearSpar(q,-.58,0,.39,36.8);
     q=clearSpar(q,-10.92,0,.30,24.);
     q=clearSpar(q,-16.02-.094*(q.y-9.25),0,.17,17.3);
   }
   threadgroup_barrier(mem_flags::mem_threadgroup);
   pos[i]=q;
   threadgroup_barrier(mem_flags::mem_threadgroup);
 }
 if(!p.frame||dt>0.)
   nodes[idx]={float4(q-rest,tension),float4(clamp((q-start)/max(.001f,dt),-12.f,12.f),0)};
}
